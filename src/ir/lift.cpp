#include "donkey/ir/lift.h"

#include "donkey/ir/abi.h"
#include "donkey/ir/libc_models.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "donkey/analysis/cfg.h"
#include "format_string.h"
#include "lift_internal.h"
#include "registers.h"

namespace donkey {
namespace {

/// The x86-64 register families a call may change under System V. Win64's caller-saved set is a
/// subset of it except for the XMM registers it keeps (xmm6-xmm15), which are their own set
/// (win64_caller_saved_families) because the frame check does not follow their saves.
const std::set<std::string>& caller_saved_families() {
  static const std::set<std::string> families = internal::sysv_caller_saved_families();
  return families;
}

/// The Win64 caller-saved families: rax, rcx, rdx, r8-r11 and xmm0-xmm5. xmm6-xmm15 are
/// nonvolatile under Win64, but the frame check follows only their low 64 bits, so they are
/// treated as clobbered too: a caller that reads one after a call stays Partial rather than
/// trusting a save the check cannot prove.
const std::set<std::string>& win64_caller_saved() {
  static const std::set<std::string> families = internal::win64_caller_saved_families();
  return families;
}

/// The AAPCS64 caller-saved families (G21 for AArch64): x0-x18, x30, v0-v7 and v16-v31.
const std::set<std::string>& aapcs64_caller_saved() {
  static const std::set<std::string> families = internal::aapcs64_caller_saved_families();
  return families;
}

}  // namespace

struct CallSummaryCache::Impl {
  /// What a call to a resolved callee needs and what it changes (G21-T2).
  struct Summary {
    /// A stack-passed integer argument (G21-T3): `offset` bytes above the callee's entry stack
    /// pointer (8 for the first on x86-64, whose return address takes the first word; 0 on
    /// AArch64), `width` bytes wide.
    struct StackParameter {
      std::int64_t offset = 0;
      std::uint8_t width = 8;
    };
    std::vector<IrParameter> parameters;  // the callee's System V integer arguments, in order
    std::vector<StackParameter> stack_parameters;  // after them, in order
    std::uint8_t return_width = 0;                 // the integer result's width; 0 for none
    std::vector<std::string> writes;  // every register family the callee's code may write
    std::size_t height = 1;           // 1 + the tallest callee below it; 1 for a leaf
  };
  /// The verdict of a summary for the budget it is asked with. Positive: a summary of height at
  /// most the budget exists (the one stored). Negative: none exists at any budget. Cut: none of
  /// height at most `cut_at` exists (one may exist above it).
  enum class Verdict : std::uint8_t { Positive, Negative, Cut };
  struct Entry {
    Verdict kind = Verdict::Negative;
    Summary summary;           // Positive only
    std::uint64_t cut_at = 0;  // Cut only: the largest budget it was cut at
  };
  /// A function being lifted, with the budget it is lifted at (its callees are asked with one
  /// less). `saw_*` record how its calls answered.
  struct Frame {
    std::uint64_t address = 0;
    std::uint64_t budget = 0;
    bool saw_negative = false;
    bool saw_cut = false;
  };
  std::unordered_map<std::uint64_t, Entry> entries;
  // The functions being lifted, outermost first. A call back to one of them is a cycle.
  std::vector<Frame> path;
};

class CallSummaryAccess {
 public:
  static CallSummaryCache::Impl& impl(CallSummaryCache& cache) { return *cache.impl_; }
};

CallSummaryCache::CallSummaryCache() : impl_(std::make_unique<CallSummaryCache::Impl>()) {}

CallSummaryCache::~CallSummaryCache() = default;

namespace {

/// `0x1149`: an address as the notes print it.
std::string hex_address(std::uint64_t value) {
  char buffer[24];
  std::snprintf(buffer, sizeof(buffer), "0x%llx", static_cast<unsigned long long>(value));
  return std::string(buffer);
}

// A callee's incoming stack arguments (G21-T3): the seventh and later integer arguments, at entry
// rsp + 8 and up on x86-64; the ninth and later, at entry sp and up on AArch64, which puts no
// return address on the stack. `stack_pointer` is the stack pointer's family and `first_argument`
// the offset of the first stack argument from its entry value. The check runs a dataflow over the
// callee's IR (the lift without passes): every register is tracked as an offset from the entry
// stack pointer when it holds a stack address, and each read through one is mapped to an offset
// from the entry stack pointer. Returns one parameter per 8-byte slot from the first argument up
// to the highest slot read (a slot in between that is not read refuses: its width is unknown),
// each as wide as the bytes read in it. Returns nullopt when a stack address cannot be followed
// (an indexed access, a stack address stored or passed to a call, an unknown offset) or a read
// straddles slots: such a callee stays unresolved, never resolved on a guess.
using StackParameter = CallSummaryCache::Impl::Summary::StackParameter;
std::optional<std::vector<StackParameter>> incoming_stack_parameters(
    const IrFunction& function, const std::string& stack_pointer, std::int64_t first_argument) {
  // A register family's value: absent (not a stack address), a known offset from the entry rsp, or
  // nullopt (a stack address of unknown offset).
  using StackValues = std::map<std::string, std::optional<std::int64_t>>;
  const std::size_t count = function.blocks.size();
  if (count == 0) {
    return std::vector<StackParameter>{};
  }
  std::vector<std::optional<StackValues>> entry(count);
  entry[0] = StackValues{{stack_pointer, 0}};
  bool refused = false;
  /// One read through a stack address at or above the first argument.
  struct Read {
    std::int64_t offset = 0;
    std::int64_t size = 0;
  };
  std::vector<Read> reads;

  auto join = [](const StackValues& a, const StackValues& b) {
    StackValues out;
    for (const auto& [family, value] : a) {
      const auto other = b.find(family);
      if (other == b.end()) {
        out[family] = std::nullopt;
      } else {
        out[family] = value == other->second ? value : std::nullopt;
      }
    }
    for (const auto& [family, value] : b) {
      if (a.find(family) == a.end()) {
        out[family] = std::nullopt;
      }
    }
    return out;
  };
  auto same = [](const StackValues& a, const StackValues& b) { return a == b; };

  // `access` is false for a lea, which only computes the address; `reads_value` says whether the
  // operand's bytes are read (a store's address operand writes them instead). An access covers
  // the operand's bytes, so it reaches an argument when any of them is at entry rsp + 8 or above.
  auto check_memory = [&](const IrOperand& operand, const StackValues& values, bool access,
                          bool reads_value) {
    if (operand.kind != IrOperandKind::Memory) {
      return;
    }
    const std::string base =
        operand.reg.empty() ? std::string() : internal::register_family(operand.reg);
    const std::string index =
        operand.index.empty() ? std::string() : internal::register_family(operand.index);
    if (!index.empty() && values.count(index) != 0) {
      refused = true;  // an indexed stack address
    }
    if (base.empty()) {
      return;
    }
    const auto found = values.find(base);
    if (found == values.end()) {
      return;
    }
    if (!found->second.has_value()) {
      refused = true;
      return;
    }
    if (!index.empty()) {
      // A stack base with an index: nothing bounds the index, so the access can reach the incoming
      // stack arguments whatever the displacement is.
      refused = true;
      return;
    }
    const auto displacement = static_cast<std::int64_t>(operand.constant);
    const std::int64_t first = *found->second + displacement;
    const std::int64_t size = access ? (operand.width == 0 ? 8 : operand.width) : 1;
    if (first + size <= first_argument) {
      return;  // below the arguments: the return address and the callee's own saves
    }
    if (!access || first < first_argument) {
      refused = true;  // a lea of an argument's address, or an access that starts below it
      return;
    }
    if (reads_value) {
      reads.push_back(Read{first, size});
    }
  };

  auto transfer = [&](const IrStatement& statement, StackValues& values) {
    const bool lea = statement.op == IrOp::Lea;
    const bool store = statement.op == IrOp::Store;  // `a` is the address written, not read
    check_memory(statement.dest, values, true, true);
    check_memory(statement.a, values, !lea, !store);
    check_memory(statement.b, values, true, true);
    check_memory(statement.c, values, true, true);
    auto tracked = [&](const IrOperand& operand) {
      return operand.kind == IrOperandKind::Register &&
             values.count(internal::register_family(operand.reg)) != 0;
    };
    if (statement.op == IrOp::Call) {
      for (const IrOperand& argument : statement.call_arguments) {
        if (tracked(argument)) {
          refused = true;  // a stack address escapes into the callee
        } else if (argument.kind == IrOperandKind::Memory) {
          check_memory(argument, values, true, true);  // the argument is read there
        }
      }
    }
    // The statements the tracking models: a move, an add or subtract of a constant, a lea, a load
    // and a call. Any other statement that reads a stack address (including a store of one, which
    // would let a later load read it back) is not followed: it is refused.
    const bool modelled = statement.op == IrOp::Assign || statement.op == IrOp::Lea ||
                          statement.op == IrOp::Load || statement.op == IrOp::Call ||
                          ((statement.op == IrOp::Add || statement.op == IrOp::Sub) &&
                           statement.b.kind == IrOperandKind::Constant);
    if (!modelled) {
      for (const IrOperand* operand : {&statement.a, &statement.b, &statement.c}) {
        if (tracked(*operand)) {
          refused = true;
        }
      }
    }
    if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
      return;
    }
    const std::string dest = internal::register_family(statement.dest.reg);
    // A write that can keep the destination's old value, in part or on some path (a conditional
    // move, an 8- or 16-bit write, a merge into the register), leaves a stack address the register
    // held in it: the tracking does not follow that, so it is refused.
    const bool keeps_old_value = statement.op == IrOp::CondAssign || statement.merged_width != 0 ||
                                 (statement.dest.width != 0 && statement.dest.width < 4);
    if (keeps_old_value && values.count(dest) != 0) {
      refused = true;
      return;
    }
    // The value the statement gives the destination: outer optional: is it a stack address; inner:
    // its offset from the entry rsp, when known.
    using StackAddress = std::optional<std::optional<std::int64_t>>;
    StackAddress result;
    auto source_value = [&](const IrOperand& operand) -> StackAddress {
      if (operand.kind != IrOperandKind::Register) {
        return std::nullopt;
      }
      const auto found = values.find(internal::register_family(operand.reg));
      if (found == values.end()) {
        return std::nullopt;
      }
      return found->second;
    };
    if (statement.op == IrOp::Assign) {
      result = source_value(statement.a);
    } else if ((statement.op == IrOp::Add || statement.op == IrOp::Sub) &&
               statement.b.kind == IrOperandKind::Constant) {
      const auto source = source_value(statement.a);
      if (source.has_value()) {
        if (!source->has_value()) {
          result = std::optional<std::int64_t>{};
        } else {
          const auto amount = static_cast<std::int64_t>(statement.b.constant);
          result = statement.op == IrOp::Add ? **source + amount : **source - amount;
        }
      }
    } else if (statement.op == IrOp::Lea && statement.a.kind == IrOperandKind::Memory) {
      // The address of a memory operand. With an index register the offset is not known: refuse
      // when the index or the base is a stack address; otherwise the base and displacement give it.
      const bool index_tracked = !statement.a.index.empty() &&
                                 values.count(internal::register_family(statement.a.index)) != 0;
      const auto base = statement.a.reg.empty()
                            ? values.end()
                            : values.find(internal::register_family(statement.a.reg));
      const bool base_tracked = base != values.end();
      if (index_tracked || (base_tracked && !statement.a.index.empty())) {
        refused = true;
      } else if (base_tracked) {
        if (!base->second.has_value()) {
          result = std::optional<std::int64_t>{};
        } else {
          const auto displacement = static_cast<std::int64_t>(statement.a.constant);
          result = *base->second + displacement;
        }
      }
    }
    if (result.has_value() && statement.dest.width != 0 && statement.dest.width < 8) {
      // A write narrower than the pointer keeps only the low bits of a stack address (a 4-byte
      // write zero-extends), so the register no longer holds the address it seems to: refuse.
      refused = true;
      return;
    }
    if (result.has_value()) {
      values[dest] = *result;
    } else {
      values.erase(dest);
    }
  };

  std::vector<std::size_t> worklist{0};
  while (!worklist.empty() && !refused) {
    const std::size_t block = worklist.back();
    worklist.pop_back();
    if (!entry[block].has_value()) {
      continue;
    }
    StackValues values = *entry[block];
    for (const IrStatement& statement : function.blocks[block].statements) {
      transfer(statement, values);
      if (refused) {
        return std::nullopt;
      }
    }
    const IrStatement& terminator = function.blocks[block].statements.back();
    std::vector<std::size_t> successors;
    if (terminator.op == IrOp::Branch) {
      successors.push_back(terminator.a.block);
    } else if (terminator.op == IrOp::CondBranch) {
      successors.push_back(terminator.b.block);
      successors.push_back(block + 1);
    } else if (terminator.op == IrOp::Switch) {
      return std::nullopt;  // not followed through a jump table
    }
    for (const std::size_t successor : successors) {
      if (successor >= count) {
        return std::nullopt;
      }
      if (!entry[successor].has_value()) {
        entry[successor] = values;
        worklist.push_back(successor);
      } else {
        StackValues merged = join(*entry[successor], values);
        if (!same(merged, *entry[successor])) {
          entry[successor] = std::move(merged);
          worklist.push_back(successor);
        }
      }
    }
  }
  if (refused) {
    return std::nullopt;
  }
  // One parameter per 8-byte slot: each read fits in one slot, and every slot from the first
  // argument up to the highest one read is there.
  std::map<std::int64_t, std::pair<std::int64_t, std::int64_t>> slots;
  for (const Read& read : reads) {
    if (read.size <= 0 || read.size > 8) {
      return std::nullopt;
    }
    const std::int64_t slot = (read.offset - first_argument) / 8;
    const std::int64_t start = first_argument + slot * 8;
    if (read.offset + read.size > start + 8) {
      return std::nullopt;  // it reads two slots: a wider argument, or a misaligned one
    }
    auto [found, inserted] =
        slots.emplace(slot, std::make_pair(read.offset, read.offset + read.size));
    if (!inserted) {
      found->second.first = std::min(found->second.first, read.offset);
      found->second.second = std::max(found->second.second, read.offset + read.size);
    }
  }
  std::vector<StackParameter> parameters;
  const std::int64_t highest = slots.empty() ? -1 : slots.rbegin()->first;
  for (std::int64_t slot = 0; slot <= highest; ++slot) {
    const auto found = slots.find(slot);
    if (found == slots.end()) {
      return std::nullopt;  // a gap: the slot in between is not read, so its width is unknown
    }
    parameters.push_back(
        StackParameter{found->second.first,
                       static_cast<std::uint8_t>(found->second.second - found->second.first)});
  }
  return parameters;
}

using namespace donkey;

/// Name of the pseudo-register that holds the stack-protector canary (G21-T8). It is read-only, 8
/// bytes wide and has no ABI role; the oracle gives it the value the compiled code reads.
constexpr const char* kCanaryRegister = "__stack_chk_guard";

std::uint8_t register_width(const std::string& name) {
  if (name == kCanaryRegister) {
    return 8;
  }
  static const std::unordered_map<std::string, std::uint8_t> kWidths = {
      {"rax", 8},  {"rbx", 8},  {"rcx", 8},  {"rdx", 8},  {"rsi", 8},  {"rdi", 8},  {"rbp", 8},
      {"rsp", 8},  {"r8", 8},   {"r9", 8},   {"r10", 8},  {"r11", 8},  {"r12", 8},  {"r13", 8},
      {"r14", 8},  {"r15", 8},  {"eax", 4},  {"ebx", 4},  {"ecx", 4},  {"edx", 4},  {"esi", 4},
      {"edi", 4},  {"ebp", 4},  {"esp", 4},  {"r8d", 4},  {"r9d", 4},  {"r10d", 4}, {"r11d", 4},
      {"r12d", 4}, {"r13d", 4}, {"r14d", 4}, {"r15d", 4}, {"ax", 2},   {"bx", 2},   {"cx", 2},
      {"dx", 2},   {"si", 2},   {"di", 2},   {"bp", 2},   {"sp", 2},   {"al", 1},   {"bl", 1},
      {"cl", 1},   {"dl", 1},   {"ah", 1},   {"bh", 1},   {"ch", 1},   {"dh", 1},   {"sil", 1},
      {"dil", 1},  {"bpl", 1},  {"spl", 1},  {"r8b", 1},  {"r9b", 1},  {"r10b", 1}, {"r11b", 1},
      {"r12b", 1}, {"r13b", 1}, {"r14b", 1}, {"r15b", 1}, {"r8w", 2},  {"r9w", 2},  {"r10w", 2},
      {"r11w", 2}, {"r12w", 2}, {"r13w", 2}, {"r14w", 2}, {"r15w", 2}, {"x0", 8},   {"x1", 8},
      {"x2", 8},   {"x3", 8},   {"x4", 8},   {"x5", 8},   {"x6", 8},   {"x7", 8},   {"x8", 8},
      {"x9", 8},   {"x10", 8},  {"x11", 8},  {"x12", 8},  {"x13", 8},  {"x14", 8},  {"x15", 8},
      {"x16", 8},  {"x17", 8},  {"x18", 8},  {"x19", 8},  {"x20", 8},  {"x21", 8},  {"x22", 8},
      {"x23", 8},  {"x24", 8},  {"x25", 8},  {"x26", 8},  {"x27", 8},  {"x28", 8},  {"x29", 8},
      {"x30", 8},  {"w0", 4},   {"w1", 4},   {"w2", 4},   {"w3", 4},   {"w4", 4},   {"w5", 4},
      {"w6", 4},   {"w7", 4},   {"w8", 4},   {"w9", 4},   {"w10", 4},  {"w11", 4},  {"w12", 4},
      {"w13", 4},  {"w14", 4},  {"w15", 4},  {"w16", 4},  {"w17", 4},  {"w18", 4},  {"w19", 4},
      {"w20", 4},  {"w21", 4},  {"w22", 4},  {"w23", 4},  {"w24", 4},  {"w25", 4},  {"w26", 4},
      {"w27", 4},  {"w28", 4},  {"w29", 4},  {"w30", 4},  {"sp", 8},   {"wsp", 4},  {"fp", 8},
      {"lr", 8},   {"pc", 8},   {"xzr", 8},  {"wzr", 4},
  };
  const auto found = kWidths.find(name);
  if (found != kWidths.end()) {
    return found->second;
  }
  // An XMM register is modelled by its low 8 bytes (the scalar lane); a
  // YMM register is a whole 256-bit value (G08-T3 stage 4).
  if (name.rfind("ymm", 0) == 0) {
    return 32;
  }
  return name.rfind("xmm", 0) == 0 ? 8 : 0;
}

std::uint8_t operand_width(const Operand& operand) {
  if (operand.size != 0) {
    return operand.size;
  }
  if (operand.kind == OperandKind::Register) {
    return register_width(operand.reg);
  }
  return 0;
}

/// Note for an instruction with an fs- or gs-relative memory operand (x86 thread-local storage and
/// the stack-protector canary).
const std::string kSegmentRelativeNote =
    "fs- or gs-relative memory (thread-local storage) is not modelled";

/// True when an operand of the instruction is a memory access with an fs or gs segment override.
bool has_segment_memory_operand(const Instruction& instruction) {
  for (const Operand& operand : instruction.structured_operands) {
    if (operand.kind == OperandKind::Memory && !operand.memory.segment.empty()) {
      return true;
    }
  }
  return false;
}

/// The thread-block offset of the canary in the glibc and musl x86-64 TLS layout.
constexpr std::int64_t kCanaryOffset = 0x28;

/// True for the one stack-protector idiom G21-T8 models: an 8-byte read of exactly `fs:0x28` as
/// the source of `mov`, `sub`, `xor` or `cmp` into or against a 64-bit register, on an ELF x86-64
/// image. Every other fs- or gs-relative access, and any other format, is not this idiom.
bool is_canary_read(const Instruction& instruction, const BinaryImage& image) {
  if (image.architecture != Architecture::X86_64 || image.format != BinaryFormat::Elf) {
    return false;
  }
  const std::string& m = instruction.mnemonic;
  if (m != "mov" && m != "sub" && m != "xor" && m != "cmp") {
    return false;
  }
  const auto& ops = instruction.structured_operands;
  if (ops.size() != 2 || ops[0].kind != OperandKind::Register || operand_width(ops[0]) != 8 ||
      ops[1].kind != OperandKind::Memory) {
    return false;
  }
  const MemoryOperand& mem = ops[1].memory;
  return mem.segment == "fs" && mem.base.empty() && mem.index.empty() &&
         mem.displacement == kCanaryOffset && ops[1].size == 8;
}

/// The instruction with its canary operand replaced by the canary pseudo-register.
Instruction with_canary_register(const Instruction& instruction) {
  Instruction rewritten = instruction;
  Operand& source = rewritten.structured_operands[1];
  source.kind = OperandKind::Register;
  source.reg = kCanaryRegister;
  source.size = 8;
  source.memory = MemoryOperand{};
  return rewritten;
}

/// G21-T8. A function that reads the canary is compared by the oracle only on executions where the
/// canary stays what it was, so two cases are handled here, on the lifter's own output:
///  - the address of the saved copy is taken (`lea` of its slot): the function is Partial, because
///    the slot could then be written through a pointer the frame model does not follow;
///  - a store through a pointer that is not a frame slot: the result keeps the labelled assumption
///    that the canary is unmodified, as `signature_inferred` is labelled.
void note_canary_assumptions(IrFunction& function) {
  // Frame addresses are tracked as offsets from the entry rsp. rsp changes in the entry block
  // (prologue) are followed; a change anywhere else but a returning block (the epilogue) makes
  // rsp unknown, and then every frame address is unresolved. rbp is a frame base only after
  // `rbp = rsp` in the entry block.
  bool rsp_known = true;
  std::int64_t rsp_delta = 0;
  bool rbp_known = false;
  std::int64_t rbp_delta = 0;
  std::set<std::string> copies;           // register families that hold the canary
  std::vector<std::int64_t> saved_slots;  // entry-relative addresses of saved canary copies
  bool saved_unresolved = false;          // a copy was stored through an unresolved frame address
  bool wild_store = false;
  std::vector<std::int64_t> lea_addresses;  // every resolved frame address taken by a lea
  bool frame_lea_unresolved = false;

  // The entry-relative address of a frame-based memory operand, when it is one and resolvable.
  auto frame_address = [&](const IrOperand& operand) -> std::optional<std::int64_t> {
    if (!operand.index.empty()) {
      return std::nullopt;
    }
    const std::string family = internal::register_family(operand.reg);
    const auto displacement = static_cast<std::int64_t>(operand.constant);
    if (family == "rsp" && rsp_known) {
      return rsp_delta + displacement;
    }
    if (family == "rbp" && rbp_known) {
      return rbp_delta + displacement;
    }
    return std::nullopt;
  };
  auto is_frame_register = [](const IrOperand& operand) {
    const std::string family = internal::register_family(operand.reg);
    return operand.index.empty() && (family == "rsp" || family == "rbp");
  };

  for (std::size_t block_index = 0; block_index < function.blocks.size(); ++block_index) {
    const IrBlock& block = function.blocks[block_index];
    const bool entry = block_index == 0;
    const bool returning = !block.statements.empty() && block.statements.back().op == IrOp::Return;
    const bool rsp_known_before = rsp_known;
    const bool rbp_known_before = rbp_known;
    for (const IrStatement& statement : block.statements) {
      // Reads first: stores and address-taking use the state before this statement's write.
      if (statement.op == IrOp::Store && statement.a.kind == IrOperandKind::Memory) {
        const bool stores_copy = statement.b.kind == IrOperandKind::Register &&
                                 copies.count(internal::register_family(statement.b.reg)) != 0;
        const std::optional<std::int64_t> address = frame_address(statement.a);
        if (stores_copy && address.has_value()) {
          saved_slots.push_back(*address);
        } else if (stores_copy && is_frame_register(statement.a)) {
          saved_unresolved = true;
        } else if (!address.has_value()) {
          wild_store = true;
        }
      }
      if (statement.op == IrOp::Lea && statement.a.kind == IrOperandKind::Memory) {
        const std::optional<std::int64_t> address = frame_address(statement.a);
        if (address.has_value()) {
          lea_addresses.push_back(*address);
        } else if (is_frame_register(statement.a)) {
          frame_lea_unresolved = true;
        }
      }
      // Then the write: it invalidates whatever the destination register held.
      if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
        continue;
      }
      const std::string family = internal::register_family(statement.dest.reg);
      const bool copy_source = statement.op == IrOp::Assign &&
                               statement.a.kind == IrOperandKind::Register &&
                               (statement.a.reg == kCanaryRegister ||
                                copies.count(internal::register_family(statement.a.reg)) != 0) &&
                               statement.dest.width == 8;
      if (copy_source) {
        copies.insert(family);
      } else {
        copies.erase(family);
      }
      if (family == "rsp") {
        const bool step = (statement.op == IrOp::Sub || statement.op == IrOp::Add) &&
                          statement.a.kind == IrOperandKind::Register &&
                          internal::register_family(statement.a.reg) == "rsp" &&
                          statement.b.kind == IrOperandKind::Constant;
        if (entry && rsp_known && step) {
          const auto amount = static_cast<std::int64_t>(statement.b.constant);
          rsp_delta += statement.op == IrOp::Sub ? -amount : amount;
        } else if (!entry && returning) {
          rsp_known = false;  // an epilogue: unresolved to the block's end, restored after it
        } else {
          rsp_known = false;
        }
      } else if (family == "rbp") {
        if (entry && rsp_known && statement.op == IrOp::Assign &&
            statement.a.kind == IrOperandKind::Register &&
            internal::register_family(statement.a.reg) == "rsp") {
          rbp_known = true;
          rbp_delta = rsp_delta;
        } else {
          rbp_known = false;  // in a returning block this lasts to the block's end only
        }
      }
    }
    if (!entry && returning) {
      rsp_known = rsp_known_before;
      rbp_known = rbp_known_before;
    }
  }
  // A lea may come before the store that saves the canary, so compare after the whole scan.
  bool slot_address_taken = false;
  for (const std::int64_t address : lea_addresses) {
    for (const std::int64_t slot : saved_slots) {
      slot_address_taken = slot_address_taken || address == slot;
    }
  }
  if (slot_address_taken ||
      ((saved_unresolved || (frame_lea_unresolved && !saved_slots.empty())))) {
    function.add_note("canary_address_taken",
                      "the address of the saved stack-protector canary is taken");
    function.partial = true;
  }
  if (wild_store) {
    function.add_note(
        "canary_assumption",
        "assumes the stack-protector canary is not modified by a store through a pointer");
  }
}

IrOperand memory_operand(const Operand& operand, const Instruction& instruction) {
  IrOperand result;
  result.kind = IrOperandKind::Memory;
  result.width = operand_width(operand);
  result.reg = operand.memory.base;
  result.index = operand.memory.index;
  result.scale = operand.memory.scale == 0 ? 1 : operand.memory.scale;
  if (result.reg == "rip") {
    result.reg.clear();
    const std::uint64_t resolved = instruction.address + instruction.length +
                                   static_cast<std::uint64_t>(operand.memory.displacement);
    result.constant = resolved;
  } else {
    result.constant = static_cast<std::uint64_t>(operand.memory.displacement);
  }
  return result;
}

IrOperand to_ir_operand(const Operand& operand, const Instruction& instruction,
                        std::uint8_t default_width) {
  switch (operand.kind) {
    case OperandKind::Register:
      return IrOperand::register_ref(operand.reg, register_width(operand.reg));
    case OperandKind::Immediate:
      return IrOperand::constant_value(
          static_cast<std::uint64_t>(operand.immediate),
          operand_width(operand) == 0 ? default_width : operand_width(operand));
    case OperandKind::Memory:
      return memory_operand(operand, instruction);
    case OperandKind::Unknown:
      break;
  }
  return IrOperand::none();
}

IrCondition branch_condition(const std::string& mnemonic) {
  if (mnemonic == "jz" || mnemonic == "je") {
    return IrCondition::Zero;
  }
  if (mnemonic == "jnz" || mnemonic == "jne") {
    return IrCondition::NonZero;
  }
  if (mnemonic == "jb" || mnemonic == "jc" || mnemonic == "jnae") {
    return IrCondition::UnsignedLess;
  }
  if (mnemonic == "jae" || mnemonic == "jnb" || mnemonic == "jnc") {
    return IrCondition::UnsignedGreaterEqual;
  }
  if (mnemonic == "ja" || mnemonic == "jnbe") {
    return IrCondition::UnsignedGreater;
  }
  if (mnemonic == "jbe" || mnemonic == "jna") {
    return IrCondition::UnsignedLessEqual;
  }
  if (mnemonic == "jl" || mnemonic == "jnge") {
    return IrCondition::SignedLess;
  }
  if (mnemonic == "jge" || mnemonic == "jnl") {
    return IrCondition::SignedGreaterEqual;
  }
  if (mnemonic == "jg" || mnemonic == "jnle") {
    return IrCondition::SignedGreater;
  }
  if (mnemonic == "jle" || mnemonic == "jng") {
    return IrCondition::SignedLessEqual;
  }
  if (mnemonic == "jp" || mnemonic == "jpe") {
    return IrCondition::Parity;  // unordered after an FP comparison
  }
  if (mnemonic == "jnp" || mnemonic == "jpo") {
    return IrCondition::NoParity;
  }
  if (mnemonic == "js") {
    return IrCondition::Negative;
  }
  if (mnemonic == "jns") {
    return IrCondition::Positive;
  }
  if (mnemonic == "jo") {
    return IrCondition::Overflow;
  }
  if (mnemonic == "jno") {
    return IrCondition::NoOverflow;
  }
  return IrCondition::None;
}

/// Condition of a cmovcc / setcc mnemonic, through the jcc table.
IrCondition suffix_condition(const std::string& mnemonic, std::size_t prefix) {
  if (mnemonic.size() <= prefix) {
    return IrCondition::None;
  }
  return branch_condition("j" + mnemonic.substr(prefix));
}

bool is_cmov(const std::string& mnemonic) {
  return mnemonic.rfind("cmov", 0) == 0 && suffix_condition(mnemonic, 4) != IrCondition::None;
}

bool is_setcc(const std::string& mnemonic) {
  return mnemonic.rfind("set", 0) == 0 && suffix_condition(mnemonic, 3) != IrCondition::None;
}

/// The name of the high 64-bit lane of an XMM register. The IR keeps the two lanes of
/// an XMM register as two registers, so an instruction that changes the high lane names it.
std::string high_lane(const std::string& xmm) {
  return xmm + "_hi";
}

/// Scalar single and double SSE instructions that the lifter models, the packed
/// logical operations that combine both lanes of two registers, and the packed
/// single/double arithmetic and moves of G08-T1 and the packed integer moves and
/// wrap-around add/subtract of G08-T2, which are lowered lane by lane.
bool is_scalar_sse(const std::string& mnemonic) {
  static const char* const kNames[] = {
      "addss",
      "addsd",
      "subss",
      "subsd",
      "mulss",
      "mulsd",
      "divss",
      "divsd",
      "sqrtss",
      "sqrtsd",
      "movss",
      "movsd",
      "movaps",
      "movapd",
      "cvtsi2ss",
      "cvtsi2sd",
      "cvttss2si",
      "cvttsd2si",
      "cvtss2sd",
      "cvtsd2ss",
      "ucomiss",
      "ucomisd",
      "comiss",
      "comisd",
      "xorps",
      "xorpd",
      "pxor",
      "andps",
      "andpd",
      "andnps",
      "andnpd",
      "orps",
      "orpd",
      "cmpltsd",
      "addps",
      "addpd",
      "subps",
      "subpd",
      "mulps",
      "mulpd",
      "divps",
      "divpd",
      "movups",
      "movupd",
      "movdqa",
      "movdqu",
      "paddb",
      "paddw",
      "paddd",
      "paddq",
      "psubb",
      "psubw",
      "psubd",
      "psubq",
      "movq",
      "movd",
      "movlps",
      "movhps",
      "movlpd",
      "movhpd",
      "movlhps",
      "movhlps",
      "paddsb",
      "paddsw",
      "paddusb",
      "paddusw",
      "psubsb",
      "psubsw",
      "psubusb",
      "psubusw",
      "pmullw",
      "pmulld",
      "pmuludq",
      "pcmpeqb",
      "pcmpeqw",
      "pcmpeqd",
      "pcmpeqq",
      "pand",
      "por",
      "pandn",
      // The high multiplies, the paired multiply-add and the horizontal
      // add/subtract (G08-T2 remainder, high-multiply slice).
      "pmulhw",
      "pmulhuw",
      "pmaddwd",
      "phaddw",
      "phaddd",
      "phsubw",
      "phsubd",
      // Packed shifts and the SSSE3 byte shuffle (G08-T2 shifts slice).
      "psrlw",
      "psraw",
      "psllw",
      "psrld",
      "psrad",
      "pslld",
      "psrlq",
      "psllq",
      "psrldq",
      "pslldq",
      "pshufb",
      // Legacy SSE2 dword shuffle and low/high unpacks (G08-T2 shuffle slice).
      "pshufd",
      "punpcklbw",
      "punpcklwd",
      "punpckldq",
      "punpcklqdq",
      "punpckhbw",
      "punpckhwd",
      "punpckhdq",
      "punpckhqdq",
      // Legacy SSE/SSE2 word shuffles, two-operand FP shuffles and FP unpacks (#102).
      "pshuflw",
      "pshufhw",
      "shufps",
      "shufpd",
      "unpcklps",
      "unpckhps",
      "unpcklpd",
      "unpckhpd",
      // VEX-encoded packed forms (G08-T3 stage 4): the three-operand
      // 256-bit and 128-bit forms of the packed arithmetic and moves
      // above, and vzeroupper. Every other VEX form stays Unsupported.
      "vaddps",
      "vaddpd",
      "vsubps",
      "vsubpd",
      "vmulps",
      "vmulpd",
      "vdivps",
      "vdivpd",
      "vpshufd",
      "vpshuflw",
      "vpshufhw",
      "vshufps",
      "vshufpd",
      "vpunpcklbw",
      "vpunpcklwd",
      "vpunpckldq",
      "vpunpcklqdq",
      "vpunpckhbw",
      "vpunpckhwd",
      "vpunpckhdq",
      "vpunpckhqdq",
      "vunpcklps",
      "vunpckhps",
      "vunpcklpd",
      "vunpckhpd",
      "vandps",
      "vandpd",
      "vorps",
      "vorpd",
      "vxorps",
      "vxorpd",
      "vandnps",
      "vandnpd",
      "vpbroadcastb",
      "vpbroadcastw",
      "vpbroadcastd",
      "vpbroadcastq",
      "vbroadcastss",
      "vbroadcastsd",
      "vpaddb",
      "vpaddw",
      "vpaddd",
      "vpaddq",
      "vpsubb",
      "vpsubw",
      "vpsubd",
      "vpsubq",
      "vmovaps",
      "vmovapd",
      "vmovups",
      "vmovupd",
      "vmovdqa",
      "vmovdqu",
      // VEX packed shifts and byte shuffle (G08-T2 shifts slice).
      "vpsrlw",
      "vpsraw",
      "vpsllw",
      "vpsrld",
      "vpsrad",
      "vpslld",
      "vpsrlq",
      "vpsllq",
      "vpsrldq",
      "vpslldq",
      "vpshufb",
      // VEX forms of the remainder slice (G08-T2): saturating add/subtract,
      // the low/widening multiplies, compare-to-mask and the integer
      // logicals.
      "vpaddsb",
      "vpaddsw",
      "vpaddusb",
      "vpaddusw",
      "vpsubsb",
      "vpsubsw",
      "vpsubusb",
      "vpsubusw",
      "vpmullw",
      "vpmulld",
      "vpmuludq",
      "vpcmpeqb",
      "vpcmpeqw",
      "vpcmpeqd",
      "vpand",
      "vpor",
      "vpxor",
      "vpandn",
      // The high multiplies, the paired multiply-add and the horizontal
      // add/subtract in their VEX forms (G08-T2 remainder, high-multiply
      // slice).
      "vpmulhw",
      "vpmulhuw",
      "vpmaddwd",
      "vpcmpeqq",
      "vphaddw",
      "vphaddd",
      "vphsubw",
      "vphsubd",
      "vzeroupper",
  };
  return std::find(std::begin(kNames), std::end(kNames), mnemonic) != std::end(kNames);
}

/// The comparisons that set the flags from an FP comparison.
bool is_sse_compare(const std::string& mnemonic) {
  return mnemonic == "ucomiss" || mnemonic == "ucomisd" || mnemonic == "comiss" ||
         mnemonic == "comisd";
}

/// Instructions that leave the flags exactly as they were.
bool preserves_flags(const std::string& mnemonic) {
  return mnemonic == "mov" || mnemonic == "movabs" || mnemonic == "movzx" || mnemonic == "movsx" ||
         mnemonic == "movsxd" || mnemonic == "lea" || mnemonic == "push" || mnemonic == "pop" ||
         mnemonic == "nop" || mnemonic == "endbr64" || mnemonic == "endbr32" ||
         mnemonic == "cdqe" || mnemonic == "cdq" || mnemonic == "cqo" || mnemonic == "cwde" ||
         mnemonic == "cbw" || mnemonic == "cwd" || mnemonic == "not" || is_cmov(mnemonic) ||
         is_setcc(mnemonic) ||
         (is_scalar_sse(mnemonic) && !is_sse_compare(mnemonic) && mnemonic != "cmpltsd");
}

/// xchg of two registers: a swap that leaves the flags alone. The memory forms
/// need a load and a store, so they are not register exchanges.
bool is_register_exchange(const Instruction& instruction) {
  const std::vector<Operand>& operands = instruction.structured_operands;
  return instruction.mnemonic == "xchg" && operands.size() == 2 &&
         operands[0].kind == OperandKind::Register && operands[1].kind == OperandKind::Register;
}

/// Conditions that read only ZF and SF, which every flag-setting arithmetic
/// instruction derives from its result alone.
bool zero_sign_condition(IrCondition condition) {
  return condition == IrCondition::Zero || condition == IrCondition::NonZero ||
         condition == IrCondition::Equal || condition == IrCondition::NotEqual ||
         condition == IrCondition::Negative || condition == IrCondition::Positive;
}

/// Conditions that read only CF (jb, jae, setb, cmovae, ...), and adc/sbb. A
/// Compare's unsigned conditions are exactly the carry: `a <u b` is CF after
/// `cmp a, b`, and the lifter writes jb / setb as UnsignedLess.
bool carry_condition(IrCondition condition) {
  return condition == IrCondition::Carry || condition == IrCondition::NoCarry ||
         condition == IrCondition::UnsignedLess || condition == IrCondition::UnsignedGreaterEqual;
}

bool is_bitwise_or_arithmetic(const std::string& mnemonic) {
  return mnemonic == "add" || mnemonic == "sub" || mnemonic == "and" || mnemonic == "or" ||
         mnemonic == "xor" || mnemonic == "shl" || mnemonic == "sal" || mnemonic == "shr" ||
         mnemonic == "sar" || mnemonic == "imul";
}

IrOp arithmetic_op(const std::string& mnemonic) {
  if (mnemonic == "add" || mnemonic == "inc") {
    return IrOp::Add;
  }
  if (mnemonic == "sub" || mnemonic == "dec") {
    return IrOp::Sub;
  }
  if (mnemonic == "and") {
    return IrOp::And;
  }
  if (mnemonic == "or") {
    return IrOp::Or;
  }
  if (mnemonic == "xor") {
    return IrOp::Xor;
  }
  if (mnemonic == "shl" || mnemonic == "sal") {
    return IrOp::Shl;
  }
  if (mnemonic == "shr") {
    return IrOp::Shr;
  }
  if (mnemonic == "sar") {
    return IrOp::Sar;
  }
  if (mnemonic == "imul") {
    return IrOp::Mul;
  }
  return IrOp::Nop;
}

/// The budget of a top-level call (G21-T2): a direct call resolves when the callee's summary has
/// height at most this. It is the evaluator's call depth: kMaxCallDepth in eval.cpp is 8, and it
/// runs a callee at depth 1 to 8. The budget falls by one at each level, so the summaries being
/// computed are never more than kMaxCallHeight + 1 levels deep.
constexpr std::uint64_t kMaxCallHeight = 8;

using KnownCallee = CallSummaryCache::Impl::Summary;
using Verdict = CallSummaryCache::Impl::Verdict;

/// Pushes a function being lifted, with its budget, for the length of the lift.
class PathFrame {
 public:
  PathFrame(CallSummaryCache::Impl& cache, std::uint64_t address, std::uint64_t budget)
      : cache_(cache) {
    CallSummaryCache::Impl::Frame frame;
    frame.address = address;
    frame.budget = budget;
    cache_.path.push_back(frame);
  }
  ~PathFrame() { cache_.path.pop_back(); }
  PathFrame(const PathFrame&) = delete;
  PathFrame& operator=(const PathFrame&) = delete;

 private:
  CallSummaryCache::Impl& cache_;
};

Result<IrFunction> lift_body(const BinaryImage& image, const AnalysisResult& analysis,
                             const Function& function, const LiftOptions& options);

/// Lifts `callee` at `budget` and classifies it (G21-T2). A Negative callee makes it Negative for
/// every budget. Otherwise a Cut callee makes it Cut at this budget. Only when all its calls
/// resolved does its own lift decide: Positive, with height one more than its tallest callee, or
/// Negative. The caller caches the result.
CallSummaryCache::Impl::Entry compute_summary(CallSummaryCache::Impl& cache,
                                              const BinaryImage& image,
                                              const AnalysisResult& analysis,
                                              const Function& callee, std::uint64_t budget,
                                              const LiftOptions& options) {
  CallSummaryCache::Impl::Entry negative;
  CallSummaryCache::Impl::Entry cut;
  cut.kind = Verdict::Cut;
  cut.cut_at = budget;
  PathFrame frame(cache, callee.address, budget);
  const std::size_t self = cache.path.size() - 1;
  LiftOptions nested = options;
  // The signature must not depend on how the caller is lifted: always with passes.
  nested.run_passes = true;
  auto lifted = lift_body(image, analysis, callee, nested);
  if (cache.path[self].saw_negative) {
    return negative;
  }
  if (cache.path[self].saw_cut) {
    return cut;
  }
  if (!lifted || lifted.value().partial || lifted.value().return_floating_point) {
    return negative;
  }
  // The integer arguments must be the ABI's first argument registers, in order: rdi, rsi, rdx, rcx,
  // r8 and r9 under System V; rcx, rdx, r8 and r9 under Win64 (the image format selects it, not a
  // guess); x0 to x7 (read as x<n> or w<n>) under AAPCS64. A floating-point parameter fails this
  // check on every convention: it is placed by its own register (G01), which the call does not
  // pass.
  const bool aarch64 = image.architecture == Architecture::AArch64;
  const bool win64 = image.architecture == Architecture::X86_64 && image.format == BinaryFormat::Pe;
  static const std::array<std::string, 6> kSysV = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
  static const std::array<std::string, 4> kWin64 = {"rcx", "rdx", "r8", "r9"};
  for (std::size_t i = 0; i < lifted.value().parameters.size(); ++i) {
    const IrParameter& parameter = lifted.value().parameters[i];
    const bool in_order =
        aarch64 ? i < 8 && !parameter.floating_point &&
                      internal::register_family(parameter.abi_register) == "x" + std::to_string(i)
        : win64
            ? i < kWin64.size() && !parameter.floating_point && parameter.abi_register == kWin64[i]
            : i < kSysV.size() && parameter.abi_register == kSysV[i];
    if (!in_order) {
      return negative;
    }
  }
  // The passes remove a register write that nothing reads (dead-register removal), but the
  // compiled callee still makes it, so the write set comes from the callee's lift without passes.
  LiftOptions unoptimised = nested;
  unoptimised.run_passes = false;
  auto raw = lift_body(image, analysis, callee, unoptimised);
  if (cache.path[self].saw_negative) {
    return negative;
  }
  if (cache.path[self].saw_cut) {
    return cut;
  }
  if (!raw || raw.value().partial) {
    return negative;
  }
  // A callee that reads a stack-passed argument has more parameters than the registers show, and
  // they are passed too (G21-T3) when they are provable: one per 8-byte slot read. The first
  // stack argument is at entry rsp + 8 on System V (the return address) and at entry rsp + 40 on
  // Win64 (the return address and the 32-byte shadow space); AArch64 puts no return address on
  // the stack.
  auto stack_parameters = aarch64 ? incoming_stack_parameters(raw.value(), "sp", 0)
                          : win64 ? incoming_stack_parameters(raw.value(), "rsp", 40)
                                  : incoming_stack_parameters(raw.value(), "rsp", 8);
  if (!stack_parameters.has_value()) {
    return negative;
  }
  // A caller keeps its callee-saved registers and its stack pointer across the call, and the call
  // returns to it: the callee's own code must show that (the frame check), not the ABI's promise.
  if (internal::check_frame(raw.value(), image.architecture, internal::FrameContract::Callee,
                            image.format)
          .has_value()) {
    return negative;
  }
  CallSummaryCache::Impl::Entry result;
  result.kind = Verdict::Positive;
  KnownCallee& summary = result.summary;
  summary.parameters = lifted.value().parameters;
  summary.stack_parameters = std::move(*stack_parameters);
  summary.return_width = lifted.value().return_width;
  std::size_t tallest = 0;
  for (const IrBlock& block : raw.value().blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty()) {
        summary.writes.push_back(internal::register_family(statement.dest.reg));
      }
      if (statement.op == IrOp::Call && !statement.call_model.empty()) {
        // A modelled C library call (G21-T7) may change every caller-saved register (on AArch64
        // with x30, which its bl writes).
        const std::set<std::string>& clobbered =
            aarch64 ? aapcs64_caller_saved() : caller_saved_families();
        summary.writes.insert(summary.writes.end(), clobbered.begin(), clobbered.end());
        continue;
      }
      if (statement.op != IrOp::Call || !statement.signature_inferred) {
        continue;
      }
      // A resolved call of the callee: what its own callee writes changes here too, and its height
      // counts. A resolved callee is Positive in the table, with a height within its budget.
      summary.writes.insert(summary.writes.end(), statement.call_writes.begin(),
                            statement.call_writes.end());
      if (!statement.indirect_targets.empty()) {
        // A resolved indirect call (G21-T6-S3): every proven target was answered Positive when
        // the call resolved, and the tallest of them is this call's depth.
        for (const std::uint64_t target : statement.indirect_targets) {
          const auto below = cache.entries.find(target);
          if (below == cache.entries.end() || below->second.kind != Verdict::Positive) {
            return negative;
          }
          tallest = std::max(tallest, below->second.summary.height);
        }
        continue;
      }
      if (statement.a.kind != IrOperandKind::Constant) {
        return negative;
      }
      const auto below = cache.entries.find(statement.a.constant);
      if (below == cache.entries.end() || below->second.kind != Verdict::Positive) {
        return negative;
      }
      tallest = std::max(tallest, below->second.summary.height);
    }
  }
  std::sort(summary.writes.begin(), summary.writes.end());
  summary.writes.erase(std::unique(summary.writes.begin(), summary.writes.end()),
                       summary.writes.end());
  summary.height = 1 + tallest;
  return result;
}

/// The answer of a summary query: Positive with its summary, Negative, or Cut.
struct Answer {
  Verdict verdict = Verdict::Negative;
  const KnownCallee* summary = nullptr;
};

/// What a stored entry answers for `budget`. A Cut entry is not decided here (see answer_for).
Answer answer_from(const CallSummaryCache::Impl::Entry& entry, std::uint64_t budget) {
  Answer answer;
  if (entry.kind == Verdict::Positive) {
    if (entry.summary.height <= budget) {
      answer.verdict = Verdict::Positive;
      answer.summary = &entry.summary;
    } else {
      answer.verdict = Verdict::Cut;  // exists, but taller than this budget
    }
  } else {
    answer.verdict = entry.kind;
  }
  return answer;
}

/// The answer for the function at `target` asked with `budget` (G21-T2). A cycle (the function is
/// being lifted) is Negative. A Cut entry answers any budget up to the one it was cut at, and is
/// computed again above it: a Cut is never final.
Answer answer_for(const BinaryImage& image, const AnalysisResult& analysis, std::uint64_t target,
                  std::uint64_t budget, const LiftOptions& options) {
  CallSummaryCache::Impl& cache = CallSummaryAccess::impl(*options.call_summaries);
  Answer none;
  none.verdict = Verdict::Cut;
  if (budget == 0) {
    return none;  // no summary has height 0
  }
  if (const auto known = cache.entries.find(target); known != cache.entries.end()) {
    if (known->second.kind != Verdict::Cut || budget <= known->second.cut_at) {
      return answer_from(known->second, budget);
    }
  }
  for (const CallSummaryCache::Impl::Frame& frame : cache.path) {
    if (frame.address == target) {
      Answer cycle;
      cycle.verdict = Verdict::Negative;  // a function on a cycle is never resolved
      return cycle;
    }
  }
  const Function* callee = nullptr;
  for (const Function& candidate : analysis.functions) {
    if (candidate.address == target) {
      callee = &candidate;
      break;
    }
  }
  if (callee == nullptr) {
    cache.entries[target] = CallSummaryCache::Impl::Entry{};
    return answer_from(cache.entries[target], budget);
  }
  CallSummaryCache::Impl::Entry computed =
      compute_summary(cache, image, analysis, *callee, budget, options);
  CallSummaryCache::Impl::Entry& stored = cache.entries[target];
  stored = std::move(computed);
  return answer_from(stored, budget);
}

/// The summary of the function at `target` when a call to it resolves (G21-T2): Positive at the
/// budget the calling function's lift is asked with one less. The call's answer is recorded on
/// the calling function's frame, so a caller's summary is never more optimistic than its calls.
std::optional<KnownCallee> known_callee_at(const BinaryImage& image, const AnalysisResult& analysis,
                                           const LiftOptions& options, std::uint64_t target) {
  CallSummaryCache::Impl& cache = CallSummaryAccess::impl(*options.call_summaries);
  if (cache.path.empty()) {
    return std::nullopt;
  }
  const std::size_t caller = cache.path.size() - 1;
  const std::uint64_t budget = cache.path[caller].budget - 1;
  const Answer answer = answer_for(image, analysis, target, budget, options);
  // The query may have reallocated the path, so the caller's frame is found by index again.
  if (answer.verdict == Verdict::Negative) {
    cache.path[caller].saw_negative = true;
  } else if (answer.verdict == Verdict::Cut) {
    cache.path[caller].saw_cut = true;
  }
  if (answer.verdict != Verdict::Positive) {
    return std::nullopt;
  }
  return *answer.summary;
}

/// The summary of the callee of a direct call to a function of this image (G21-T2), when the
/// call resolves. x86-64 and AArch64.
std::optional<KnownCallee> known_callee_of(const BinaryImage& image, const AnalysisResult& analysis,
                                           const LiftOptions& options,
                                           const Instruction& instruction) {
  if ((image.architecture != Architecture::X86_64 && image.architecture != Architecture::AArch64) ||
      !options.resolve_calls || !options.call_summaries || !instruction.direct_target.has_value()) {
    return std::nullopt;
  }
  return known_callee_at(image, analysis, options, instruction.direct_target.value());
}

/// The agreed signature of an indirect call's proven targets (G21-T6-S3): the targets'
/// summaries when they agree on the ABI, with the union of their write sets.
struct IndirectCallee {
  KnownCallee summary;
  std::vector<std::uint64_t> targets;
};

/// What known_indirect_callee found: the agreed callee, or why a complete target record gave
/// none (a note the lifters add).
struct IndirectCallResolution {
  std::optional<IndirectCallee> callee;
  std::string failure;
};

/// Whether two summaries describe the same call ABI (G21-T6-S3): the same parameters (ABI
/// register, width and integer/float class, in order), the same stack parameters and the same
/// result width. Write sets and heights may differ: the agreement takes their union and maximum.
bool signatures_agree(const KnownCallee& left, const KnownCallee& right) {
  if (left.return_width != right.return_width ||
      left.parameters.size() != right.parameters.size() ||
      left.stack_parameters.size() != right.stack_parameters.size()) {
    return false;
  }
  for (std::size_t i = 0; i < left.parameters.size(); ++i) {
    const IrParameter& a = left.parameters[i];
    const IrParameter& b = right.parameters[i];
    if (a.abi_register != b.abi_register || a.width != b.width ||
        a.floating_point != b.floating_point) {
      return false;
    }
  }
  for (std::size_t i = 0; i < left.stack_parameters.size(); ++i) {
    if (left.stack_parameters[i].offset != right.stack_parameters[i].offset ||
        left.stack_parameters[i].width != right.stack_parameters[i].width) {
      return false;
    }
  }
  return true;
}

/// The agreed summary of an indirect call whose target set the analysis proved (G21-T6-S3).
/// Only a complete record is read; every target must answer Positive at the remaining budget and
/// the summaries must agree on parameters, stack parameters and return width. The call keeps its
/// indirect operand either way: nothing here replaces it with a constant.
IndirectCallResolution known_indirect_callee(const BinaryImage& image,
                                             const AnalysisResult& analysis,
                                             const LiftOptions& options,
                                             const Instruction& instruction) {
  IndirectCallResolution out;
  if ((image.architecture != Architecture::X86_64 && image.architecture != Architecture::AArch64) ||
      !options.resolve_calls || !options.call_summaries || instruction.direct_target.has_value()) {
    return out;
  }
  const IndirectCallTargets* record = analysis.cfg.indirect_call_at(instruction.address);
  if (record == nullptr || !record->complete()) {
    return out;  // no record, or a lower bound: never read for a signature
  }
  std::vector<KnownCallee> summaries;
  summaries.reserve(record->targets.size());
  for (const std::uint64_t target : record->targets) {
    const std::optional<KnownCallee> summary = known_callee_at(image, analysis, options, target);
    if (!summary.has_value()) {
      out.failure =
          "an indirect call's target has no summary at this depth; the call keeps its operand";
      return out;
    }
    summaries.push_back(*summary);
  }
  if (summaries.empty()) {
    return out;  // complete() implies a non-empty set; nothing is ever guessed
  }
  for (std::size_t i = 1; i < summaries.size(); ++i) {
    if (!signatures_agree(summaries.front(), summaries[i])) {
      out.failure =
          "an indirect call's targets disagree on their signature; the call keeps its operand";
      return out;
    }
  }
  IndirectCallee agreed;
  agreed.summary = summaries.front();
  agreed.summary.writes.clear();
  agreed.summary.height = 0;
  for (const KnownCallee& summary : summaries) {
    agreed.summary.writes.insert(agreed.summary.writes.end(), summary.writes.begin(),
                                 summary.writes.end());
    agreed.summary.height = std::max(agreed.summary.height, summary.height);
  }
  std::sort(agreed.summary.writes.begin(), agreed.summary.writes.end());
  agreed.summary.writes.erase(
      std::unique(agreed.summary.writes.begin(), agreed.summary.writes.end()),
      agreed.summary.writes.end());
  agreed.targets = record->targets;
  out.callee = std::move(agreed);
  return out;
}

/// Gives a call statement the callee's signature: the arguments are the caller's registers at the
/// call, in the callee's ABI order, then its stack arguments as the caller's stack slots (G21-T3),
/// and the result is the whole of `result_register` (rax, or x0). Reads after the call are checked
/// by check_call_clobbers, not assumed here. `indirect_targets`, when given, is the proven target
/// set of an indirect call (G21-T6-S3): the statement keeps its indirect operand and records the
/// set next to the agreed signature it carries.
void apply_known_callee(IrStatement& statement, const KnownCallee& callee,
                        const char* result_register, const char* stack_pointer,
                        std::uint8_t return_address_size,
                        const std::vector<std::uint64_t>* indirect_targets = nullptr) {
  for (const IrParameter& parameter : callee.parameters) {
    statement.call_arguments.push_back(IrOperand::register_ref(
        parameter.abi_register, parameter.width == 0 ? 8 : parameter.width));
  }
  for (const KnownCallee::StackParameter& parameter : callee.stack_parameters) {
    // The callee's argument at entry sp + k is the caller's at its own sp + k, less the return
    // address x86 pushes (AArch64 pushes none).
    statement.call_arguments.push_back(IrOperand::memory_reference(
        stack_pointer, std::string(), 1,
        parameter.offset - static_cast<std::int64_t>(return_address_size), parameter.width));
  }
  if (callee.return_width > 0) {
    // After the call, the caller's result register is the callee's: all 64 bits, whatever width
    // the callee's return value has. The inferred width (from the callee's last write in block
    // order) can be narrower than what a path leaves in rax (`mov eax, 0x100; mov al, 1` leaves
    // 0x101 with a width of 1), so a write of that width would keep stale bits of the caller's
    // register above it.
    statement.dest = IrOperand::register_ref(result_register, 8);
  }
  statement.signature_inferred = true;
  statement.call_writes = callee.writes;
  if (indirect_targets != nullptr) {
    statement.indirect_targets = *indirect_targets;
  }
}

/// The C library functions whose variadic arguments are a printf-family format
/// string, by import name (G21-T4). The format is their last fixed parameter.
/// A variadic function not here (open, execl, ioctl...) has arguments with no
/// format, so none is read.
bool is_printf_family(std::string_view name) {
  static constexpr std::array<std::string_view, 18> kNames = {
      "printf",        "fprintf",        "sprintf",       "snprintf",      "dprintf",
      "asprintf",      "syslog",         "err",           "errx",          "warn",
      "warnx",         "__printf_chk",   "__fprintf_chk", "__sprintf_chk", "__snprintf_chk",
      "__dprintf_chk", "__asprintf_chk", "__syslog_chk"};
  return std::find(kNames.begin(), kNames.end(), name) != kNames.end();
}

/// The C library functions whose variadic arguments are a scanf-family format string, by import
/// name (G21-T4). The format is their last fixed parameter, as for the printf family. The wide
/// variants (`wscanf`) are not here: their format is a wide string, which a byte reader would
/// misread.
bool is_scanf_family(std::string_view name) {
  static constexpr std::array<std::string_view, 7> kNames = {
      "scanf",          "fscanf",          "sscanf",         "__scanf_chk",
      "__isoc99_scanf", "__isoc99_fscanf", "__isoc99_sscanf"};
  return std::find(kNames.begin(), kNames.end(), name) != kNames.end();
}

/// The import name of the function at `address` (a PLT stub or an import thunk),
/// or empty: a function the image defines itself is no import, even through its
/// stub.
std::string import_name_at(const AnalysisResult& analysis, std::uint64_t address) {
  for (const Function& function : analysis.functions) {
    if (function.address == address) {
      return function.import_name;
    }
  }
  return {};
}

/// The constant value the register `family` holds at the end of `block`,
/// following the last write of the family backwards through a move of another
/// family, a lea of a constant address and adds or subtracts of a constant.
/// Nothing when that write is anything else (a load, a call's result, a value
/// from another block): a value is never guessed. A 4-byte write is exact (x86-64
/// and AArch64 zero-extend it); a narrower one merges into the register and is
/// not followed.
std::optional<std::uint64_t> constant_register_value(const IrBlock& block, std::string family) {
  std::uint64_t addend = 0;
  std::set<std::string> followed;
  for (std::size_t at = block.statements.size(); at-- > 0;) {
    const IrStatement& statement = block.statements[at];
    if (statement.op == IrOp::Call || statement.op == IrOp::Unsupported) {
      return std::nullopt;  // may write any register: what came before it is stale
    }
    if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty() ||
        internal::register_family(statement.dest.reg) != family) {
      continue;
    }
    if (statement.op == IrOp::Assign && statement.a.kind == IrOperandKind::Constant &&
        (statement.width == 4 || statement.width == 8)) {
      return statement.a.constant + addend;
    }
    if (statement.op == IrOp::Lea && statement.width == 8 &&
        statement.a.kind == IrOperandKind::Memory && statement.a.reg.empty() &&
        statement.a.index.empty()) {
      return statement.a.constant + addend;
    }
    if ((statement.op == IrOp::Add || statement.op == IrOp::Sub) && statement.width == 8 &&
        statement.a.kind == IrOperandKind::Register &&
        statement.b.kind == IrOperandKind::Constant &&
        internal::register_family(statement.a.reg) == family) {
      addend += statement.op == IrOp::Add ? statement.b.constant : 0 - statement.b.constant;
      continue;  // the value before this statement is the same family
    }
    if (statement.op == IrOp::Assign && statement.width == 8 &&
        statement.a.kind == IrOperandKind::Register && !statement.a.reg.empty() &&
        statement.a.reg == internal::register_family(statement.a.reg)) {
      const std::string next = internal::register_family(statement.a.reg);
      if (!followed.insert(next).second) {
        return std::nullopt;  // a cycle of moves
      }
      family = next;
      continue;
    }
    return std::nullopt;
  }
  return std::nullopt;
}

/// The NUL-terminated bytes at `address` in the loaded file, at most `limit`
/// bytes. Nothing when the address is not file-backed, or no NUL comes first.
std::optional<std::string> c_string_at(const BinaryImage& image, std::span<const std::byte> file,
                                       std::uint64_t address, std::size_t limit) {
  const std::optional<FileLocation> location = file_location_of(image, address);
  if (!location.has_value() || location->offset >= file.size()) {
    return std::nullopt;
  }
  const std::uint64_t available =
      std::min<std::uint64_t>(location->remaining, file.size() - location->offset);
  std::string text;
  for (std::uint64_t i = 0; i < available && text.size() < limit; ++i) {
    const char c = static_cast<char>(file[static_cast<std::size_t>(location->offset + i)]);
    if (c == '\0') {
      return text;
    }
    text.push_back(c);
  }
  return std::nullopt;
}

struct Lifter {
  const BinaryImage& image;
  const AnalysisResult& analysis;
  const Function& function;
  const LiftOptions& options;

  std::vector<const BasicBlock*> blocks;
  std::unordered_map<std::uint64_t, std::uint32_t> block_by_address;
  IrFunction out;
  std::size_t statement_count = 0;
  std::uint32_t temporary = 0;
  std::uint8_t pointer_width = 8;
  const char* stack_pointer = "rsp";
  const char* frame_pointer = "rbp";
  const char* return_register = "rax";

  Lifter(const BinaryImage& image_in, const AnalysisResult& analysis_in,
         const Function& function_in, const LiftOptions& options_in)
      : image(image_in),
        analysis(analysis_in),
        function(function_in),
        options(options_in),
        pointer_width(image_in.architecture == Architecture::X86 ? 4 : 8),
        stack_pointer(image_in.architecture == Architecture::X86 ? "esp" : "rsp"),
        frame_pointer(image_in.architecture == Architecture::X86 ? "ebp" : "rbp"),
        return_register(image_in.architecture == Architecture::X86 ? "eax" : "rax") {}

  std::uint32_t temporary_id() { return temporary++; }

  IrOperand temp_operand(std::uint32_t id, std::uint8_t width) {
    return IrOperand::register_ref("var_" + std::to_string(id), width);
  }

  bool limit_reached() const { return statement_count >= options.max_statements; }

  void push(IrBlock& block, IrStatement statement) {
    // A block needs its terminator even when the statement budget is spent, or the IR does not
    // verify. Anything else dropped at the limit makes the function Partial, so a truncated body
    // is never reported as Complete.
    const bool terminator = statement.op == IrOp::Branch || statement.op == IrOp::CondBranch ||
                            statement.op == IrOp::Switch || statement.op == IrOp::Return;
    if (limit_reached() && !terminator) {
      out.partial = true;
      return;
    }
    if (statement.width == 0) {
      statement.width = pointer_width;
    }
    // Never emit an operand the verifier would reject. An unknown register
    // width is a modelling gap, so the statement becomes an explicit opaque
    // effect instead of malformed IR.
    auto bad_width = [](const IrOperand& operand) {
      if (operand.kind == IrOperandKind::None || operand.kind == IrOperandKind::Block) {
        return false;
      }
      // Widths 16 and 32 are modelled widths (G08-T3 stages 1, 3 and 4);
      // the verifier confines them to the moves and packed arithmetic that
      // may use them.
      return operand.width != 1 && operand.width != 2 && operand.width != 4 && operand.width != 8 &&
             operand.width != 16 && operand.width != 32;
    };
    if (bad_width(statement.dest) || bad_width(statement.a) || bad_width(statement.b)) {
      const std::uint64_t address = statement.source_address;
      statement = IrStatement{};
      statement.op = IrOp::Unsupported;
      statement.width = pointer_width;
      statement.source_address = address;
      statement.text = "operand width is not modelled";
      out.partial = true;
    }
    block.statements.push_back(std::move(statement));
    ++statement_count;
  }

  std::set<std::string> seen_note_texts;
  std::set<std::tuple<std::string, std::string, std::optional<std::uint64_t>>>
      seen_structured_notes;

  void note(std::string text, std::string code = "note",
            std::optional<std::uint64_t> address = std::nullopt) {
    seen_note_texts.insert(text);
    seen_structured_notes.emplace(code, text, address);
    out.add_note(std::move(code), std::move(text), address);
  }

  /// Append a structured note unless an identical `(code, text, address)` has already been
  /// recorded during this lift, and keep `out.notes` deduplicated by text in O(log n) (#402).
  void add_note_once(std::string code, std::string text,
                     std::optional<std::uint64_t> address = std::nullopt) {
    if (!seen_structured_notes.emplace(code, text, address).second) {
      return;
    }
    out.structured_notes.push_back(IrNote{std::move(code), text, address});
    if (seen_note_texts.insert(text).second) {
      out.notes.push_back(std::move(text));
    }
  }

  /// A result that depends on the MXCSR rounding mode. The caller may set a mode other than round
  /// to nearest, and this lifter does not model MXCSR, so the function is reported Partial with
  /// the assumption written down, once.
  void mark_rounding_dependent() {
    static const std::string kNote =
        "floating-point results assume the MXCSR rounding mode is round to nearest; a caller "
        "may set another mode, which is not modelled";
    add_note_once("mxcsr_rounding", kNote);
    out.partial = true;
  }

  /// True when the function reads the stack-protector canary (G21-T8).
  bool uses_canary = false;

  void mark_partial(std::string text, std::string code = "partial",
                    std::optional<std::uint64_t> address = std::nullopt) {
    note(std::move(text), std::move(code), address);
    out.partial = true;
  }

  /// mark_partial for a reason that every call of a kind gives: deduplicated per `(code, text,
  /// address)` in `structured_notes` and per `text` in `notes`.
  void mark_partial_once(const std::string& text, std::string code = "partial",
                         std::optional<std::uint64_t> address = std::nullopt) {
    add_note_once(std::move(code), text, address);
    out.partial = true;
  }

  void unsupported(IrBlock& block, const Instruction& instruction) {
    IrStatement statement;
    statement.op = IrOp::Unsupported;
    statement.source_address = instruction.address;
    statement.width = pointer_width;
    statement.text = instruction.mnemonic;
    if (!instruction.operands.empty()) {
      statement.text += " " + instruction.operands;
    }
    push(block, std::move(statement));
    out.partial = true;
  }

  void lift_mov(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 2) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand source = to_ir_operand(operands[1], instruction, pointer_width);
    const IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);

    if (destination.kind == IrOperandKind::Register) {
      IrStatement statement;
      statement.op = IrOp::Assign;
      statement.dest = destination;
      statement.a = source;
      statement.width = destination.width;
      statement.source_address = instruction.address;
      push(block, std::move(statement));
      return;
    }
    if (destination.kind == IrOperandKind::Memory) {
      IrStatement statement;
      statement.op = IrOp::Store;
      statement.a = destination;
      statement.b = source;
      statement.width = destination.width;
      statement.source_address = instruction.address;
      push(block, std::move(statement));
      return;
    }
    unsupported(block, instruction);
  }

  void lift_extend(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 2 || operands[0].kind != OperandKind::Register) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);
    const IrOperand source = to_ir_operand(operands[1], instruction, pointer_width);
    if (destination.kind != IrOperandKind::Register || destination.width <= source.width ||
        source.width == 0) {
      // An extend must widen: the verifier requires a destination strictly wider than its
      // source. movsxd with a 32-bit destination from a 32-bit source (found by the PE fuzzer,
      // ir.malformed_extend) is not a widening, so it is not modelled rather than mis-typed.
      unsupported(block, instruction);
      return;
    }
    IrStatement statement;
    statement.op = instruction.mnemonic == "movzx" ? IrOp::ZeroExtend : IrOp::SignExtend;
    statement.dest = destination;
    statement.a = source;
    statement.width = destination.width;
    statement.source_address = instruction.address;
    push(block, std::move(statement));
  }

  void lift_lea(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 2 || operands[1].kind != OperandKind::Memory) {
      unsupported(block, instruction);
      return;
    }
    IrStatement statement;
    statement.op = IrOp::Lea;
    statement.dest = to_ir_operand(operands[0], instruction, pointer_width);
    statement.a = memory_operand(operands[1], instruction);
    statement.width = statement.dest.width;
    statement.source_address = instruction.address;
    push(block, std::move(statement));
  }

  /// What the IR knows about the flags a later jcc / cmovcc / setcc / adc reads.
  /// Exact: every flag. ZeroSign: ZF and SF only. CarryOnly: CF only (the last
  /// Compare holds the operands that give CF exactly, but not ZF or SF).
  enum class FlagsState { Unknown, Exact, ZeroSign, CarryOnly };
  FlagsState flags_state = FlagsState::Unknown;

  /// True when the modelled flags give `condition` exactly.
  bool flags_readable(IrCondition condition) const {
    switch (flags_state) {
      case FlagsState::Unknown:
        return false;
      case FlagsState::Exact:
        return true;
      case FlagsState::ZeroSign:
        return zero_sign_condition(condition);
      case FlagsState::CarryOnly:
        return carry_condition(condition);
    }
    return false;
  }

  IrStatement flags_test_of(const IrOperand& value, std::uint64_t address) const {
    IrStatement test;
    test.op = IrOp::Test;
    test.a = value;
    test.b = value;
    test.width = value.width;
    test.source_address = address;
    return test;
  }

  /// `consumer` is the condition the next flag reader in this block uses (if
  /// any reads these flags before they are overwritten). Flags are modelled
  /// only where the IR can state them exactly: logic operations clear CF/OF
  /// so a test of the result is exact; a subtraction keeps its operands in a
  /// comparison; other arithmetic gives exact ZF/SF only.
  void lift_arithmetic(IrBlock& block, const Instruction& instruction,
                       std::optional<IrCondition> consumer) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    const std::string& mnemonic = instruction.mnemonic;
    const IrOp op = arithmetic_op(mnemonic);
    const FlagsState prior_flags = flags_state;
    flags_state = FlagsState::Unknown;
    if (op == IrOp::Nop || operands.empty()) {
      unsupported(block, instruction);
      return;
    }
    if (mnemonic == "imul" && operands.size() == 1) {
      unsupported(block, instruction);  // rdx:rax = rax * src: no double-width result in the IR
      return;
    }

    IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);
    IrOperand left = destination;
    IrOperand source;
    if (mnemonic == "imul" && operands.size() == 3) {
      // imul dst, src, imm: dst = src * imm (the destination is not an input).
      left = to_ir_operand(operands[1], instruction, pointer_width);
      source = to_ir_operand(operands[2], instruction, pointer_width);
    } else if (operands.size() >= 2) {
      source = to_ir_operand(operands[1], instruction, pointer_width);
    } else {
      source = IrOperand::constant_value(1, destination.width);  // inc / dec
    }
    const bool shift = op == IrOp::Shl || op == IrOp::Shr || op == IrOp::Sar;
    const bool logic = op == IrOp::And || op == IrOp::Or || op == IrOp::Xor;
    const bool subtract = mnemonic == "sub";
    if (shift && source.kind == IrOperandKind::Constant) {
      // x86 masks the count to 5 bits (6 for 64-bit operands): `shl eax, 32`
      // shifts by 0. Emit the effective count.
      source.constant &= destination.width >= 8 ? 0x3FU : 0x1FU;
    }
    // A shift by an effective count of zero (a register may hold one) changes
    // neither the destination nor the flags, so its flags are not defined here.
    const bool flags_defined =
        mnemonic != "imul" &&
        (!shift || (source.kind == IrOperandKind::Constant && source.constant != 0));
    if (shift && source.kind == IrOperandKind::Constant && source.constant == 0) {
      // Known not to touch the flags: the previous flag writer's Compare/Test
      // is still the last one in the block, so whatever it modelled holds.
      flags_state = prior_flags;
    }

    if (destination.kind == IrOperandKind::Register) {
      std::optional<IrOperand> saved;
      // The flags are derived from the operands the operation read. An operand
      // that is also the destination is overwritten by the operation, so it is
      // copied first: `sub x, x` and `add x, x` need the original value.
      const bool carry_add = mnemonic == "add" && consumer && carry_condition(*consumer);
      const bool needs_operands =
          consumer && flags_defined && (subtract ? !zero_sign_condition(*consumer) : carry_add);
      auto copy_before = [&](const IrOperand& value) {
        const IrOperand copy_of = temp_operand(temporary_id(), value.width);
        IrStatement copy;
        copy.op = IrOp::Assign;
        copy.dest = copy_of;
        copy.a = value;
        copy.width = value.width;
        copy.source_address = instruction.address;
        push(block, std::move(copy));
        return copy_of;
      };
      if (needs_operands && subtract) {
        // Keep the minuend: the condition compares it with the subtrahend.
        saved = copy_before(destination);
      }
      // The Compare reads the source again after the destination is written. A
      // source that the destination is part of (a register, or a memory address
      // formed from it, as in `add rax, [rax]`) must be copied before the write.
      std::optional<IrOperand> saved_source;
      const std::string destination_family = internal::register_family(destination.reg);
      const bool source_uses_destination =
          source.kind == IrOperandKind::Register
              ? internal::register_family(source.reg) == destination_family
              : source.kind == IrOperandKind::Memory &&
                    (internal::register_family(source.reg) == destination_family ||
                     internal::register_family(source.index) == destination_family);
      if (needs_operands && source_uses_destination) {
        saved_source = copy_before(source);
      }
      IrStatement statement;
      statement.op = op;
      statement.dest = destination;
      statement.a = left;
      statement.b = source;
      statement.width = destination.width;
      statement.source_address = instruction.address;
      push(block, std::move(statement));
      if (needs_operands) {
        const IrOperand compared = saved_source ? *saved_source : source;
        IrStatement compare;
        compare.op = IrOp::Compare;
        compare.b = compared;
        compare.width = destination.width;
        compare.source_address = instruction.address;
        if (saved) {
          compare.a = *saved;
          compare.condition = IrCondition::Equal;
          push(block, std::move(compare));
          flags_state = FlagsState::Exact;
        } else {
          // add: the carry out is set exactly when the sum is below the addend.
          compare.a = destination;
          compare.condition = IrCondition::UnsignedLess;
          push(block, std::move(compare));
          flags_state = FlagsState::CarryOnly;
        }
      } else if (consumer && flags_defined) {
        push(block, flags_test_of(destination, instruction.address));
        flags_state = logic ? FlagsState::Exact : FlagsState::ZeroSign;
      }
      return;
    }

    if (destination.kind == IrOperandKind::Memory) {
      // Read-modify-write through a temporary: the IR has no memory-to-memory
      // forms and must not pretend the destination is a register.
      const std::uint32_t id = temporary_id();
      IrStatement load;
      load.op = IrOp::Assign;
      load.dest = temp_operand(id, destination.width);
      load.a = destination;
      load.width = destination.width;
      load.source_address = instruction.address;
      push(block, std::move(load));

      IrStatement compute;
      compute.op = op;
      compute.dest = temp_operand(id, destination.width);
      compute.a = temp_operand(id, destination.width);
      compute.b = source;
      compute.width = destination.width;
      compute.source_address = instruction.address;
      push(block, std::move(compute));

      IrStatement store;
      store.op = IrOp::Store;
      store.a = destination;
      store.b = temp_operand(id, destination.width);
      store.width = destination.width;
      store.source_address = instruction.address;
      push(block, std::move(store));
      if (consumer && flags_defined) {
        push(block, flags_test_of(temp_operand(id, destination.width), instruction.address));
        flags_state = logic ? FlagsState::Exact : FlagsState::ZeroSign;
      }
      return;
    }
    unsupported(block, instruction);
  }

  /// popcnt, tzcnt, lzcnt and bswap (register destination; popcnt, tzcnt and
  /// lzcnt take a register or memory source). popcnt, tzcnt and lzcnt write
  /// flags that are not modelled. bswap leaves the flags alone. Memory
  /// destinations and the 8- and 16-bit forms are Unsupported.
  void lift_bit_operation(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    const std::string& mnemonic = instruction.mnemonic;
    if (mnemonic == "bt" || mnemonic == "bts" || mnemonic == "btr" || mnemonic == "btc") {
      lift_bit_test(block, instruction);
      return;
    }
    const bool swap = mnemonic == "bswap";
    if (!swap) {
      flags_state = FlagsState::Unknown;
    }
    if (operands.size() != (swap ? 1U : 2U) || operands[0].kind != OperandKind::Register ||
        (!swap && operands[1].kind != OperandKind::Register &&
         operands[1].kind != OperandKind::Memory)) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);
    if (destination.width != 4 && destination.width != 8) {
      unsupported(block, instruction);
      return;
    }
    IrOperand source = destination;
    if (!swap) {
      source = to_ir_operand(operands[1], instruction, pointer_width);
      if (source.kind == IrOperandKind::Memory) {
        // The memory operand is read first, into a temporary of the operation's width.
        const IrOperand value = temp_operand(temporary_id(), destination.width);
        IrStatement load;
        load.op = IrOp::Load;
        load.dest = value;
        load.a = source;
        load.width = destination.width;
        load.source_address = instruction.address;
        push(block, std::move(load));
        source = value;
      }
    }
    if (mnemonic == "bsf" || mnemonic == "bsr") {
      lift_bit_scan(block, instruction, destination, source);
      return;
    }
    IrStatement statement;
    if (mnemonic == "popcnt") {
      statement.op = IrOp::PopCount;
    } else if (mnemonic == "tzcnt") {
      statement.op = IrOp::CountTrailingZeros;
    } else if (mnemonic == "lzcnt") {
      statement.op = IrOp::CountLeadingZeros;
    } else {
      statement.op = IrOp::ByteSwap;
    }
    statement.dest = destination;
    statement.a = source;
    statement.width = destination.width;
    statement.source_address = instruction.address;
    push(block, std::move(statement));
  }

  /// The compare or test whose flags are still current at the end of `previous`,
  /// a block that falls through into the next one. Scanning back from its end,
  /// the first instruction that writes flags must be a two-operand cmp or test of
  /// registers and immediates. Everything after it must keep the flags and must
  /// not write a register the compare reads. Returns its index in
  /// analysis.instructions.
  std::optional<std::uint32_t> carried_flag_writer(const BasicBlock& previous) const {
    const std::uint32_t first = previous.first_instruction;
    const std::uint32_t end = previous.first_instruction + previous.instruction_count;
    if (previous.instruction_count == 0 || end > analysis.instructions.size()) {
      return std::nullopt;
    }
    std::optional<std::uint32_t> writer;
    for (std::uint32_t i = end; i-- > first;) {
      const Instruction& candidate = analysis.instructions[i];
      if (candidate.classification == InstructionClass::ConditionalJump) {
        continue;  // reads the flags and writes none; it can only end the block
      }
      if (candidate.classification != InstructionClass::Other) {
        return std::nullopt;
      }
      if (!preserves_flags(candidate.mnemonic)) {
        writer = i;
        break;
      }
    }
    if (!writer) {
      return std::nullopt;
    }
    const Instruction& compare = analysis.instructions[*writer];
    // A float compare (ucomis*, comis*) may read memory. The block after it re-reads that
    // memory, so nothing after the compare may access memory: a store could change it.
    const bool float_compare = is_sse_compare(compare.mnemonic);
    if ((compare.mnemonic != "cmp" && compare.mnemonic != "test" && !float_compare) ||
        compare.structured_operands.size() != 2) {
      return std::nullopt;
    }
    bool compare_reads_memory = false;
    std::vector<std::string> read;
    for (const Operand& operand : compare.structured_operands) {
      if (operand.kind == OperandKind::Register) {
        read.push_back(internal::register_family(operand.reg));
      } else if (operand.kind == OperandKind::Memory && float_compare) {
        compare_reads_memory = true;
        if (!operand.memory.base.empty()) {
          read.push_back(internal::register_family(operand.memory.base));
        }
        if (!operand.memory.index.empty()) {
          read.push_back(internal::register_family(operand.memory.index));
        }
      } else if (operand.kind != OperandKind::Immediate) {
        return std::nullopt;  // a memory operand could change before the next block
      }
    }
    for (std::uint32_t i = *writer + 1; i < end; ++i) {
      const Instruction& later = analysis.instructions[i];
      if (later.classification == InstructionClass::ConditionalJump && i + 1 == end) {
        continue;  // the block's terminator
      }
      if (compare_reads_memory) {
        for (const Operand& operand : later.structured_operands) {
          if (operand.kind == OperandKind::Memory) {
            return std::nullopt;  // the memory the compare read may have changed
          }
        }
      }
      // cdq, cqo, cdqe, cwde, cbw and cwd write rax or rdx without an operand.
      if (later.classification != InstructionClass::Other || !preserves_flags(later.mnemonic) ||
          later.mnemonic == "cdq" || later.mnemonic == "cqo" || later.mnemonic == "cdqe" ||
          later.mnemonic == "cwde" || later.mnemonic == "cbw" || later.mnemonic == "cwd") {
        return std::nullopt;
      }
      const auto reads = [&read](const std::string& family) {
        return std::find(read.begin(), read.end(), family) != read.end();
      };
      if ((later.mnemonic == "push" || later.mnemonic == "pop") && reads("rsp")) {
        return std::nullopt;
      }
      if (!later.structured_operands.empty() &&
          later.structured_operands[0].kind == OperandKind::Register &&
          reads(internal::register_family(later.structured_operands[0].reg))) {
        return std::nullopt;
      }
    }
    return writer;
  }

  /// True when `block` has no predecessor but `previous`, the block just before it
  /// in address order, and `previous` reaches it by falling through: either it does
  /// not end in a branch, or it ends in a conditional branch whose not-taken edge
  /// is `block`. An unresolved indirect branch in the function could reach any
  /// block, so it rules this out. Calls and jumps from elsewhere count as
  /// predecessors, which is conservative.
  bool single_fallthrough_predecessor(const BasicBlock& previous, const BasicBlock& block) const {
    if (function.estimated) {
      return false;
    }
    const Instruction& last =
        analysis.instructions[previous.first_instruction + previous.instruction_count - 1];
    std::size_t predecessors = 0;
    bool from_previous = false;
    for (const CfgEdge& edge : analysis.cfg.edges) {
      if (edge.to != block.address) {
        continue;
      }
      ++predecessors;
      if (edge.from == last.address && edge.kind == CfgEdgeKind::ConditionalFalse) {
        from_previous = true;
      }
    }
    if (last.classification == InstructionClass::Other) {
      // A plain fall-through is the edge from `last` counted above. Without one (the CFG records
      // it only between contiguous blocks), the fall-through still reaches `block`.
      if (!from_previous) {
        ++predecessors;
        from_previous = true;
      }
    } else if (last.classification != InstructionClass::ConditionalJump) {
      return false;
    }
    return from_previous && predecessors == 1;
  }

  /// bsf and bsr: the index of the lowest or highest set bit. For a nonzero source
  /// they are tzcnt and width-1 minus lzcnt. For a zero source the architecture
  /// leaves the destination undefined, and this lifter does not model that case,
  /// so the function is Partial. ZF is not modelled either, so the flags are
  /// unknown afterwards.
  void lift_bit_scan(IrBlock& block, const Instruction& instruction, const IrOperand& destination,
                     const IrOperand& source) {
    mark_partial(
        "bsf and bsr with a zero source leave the destination undefined; that case is not "
        "modelled",
        "bit_scan_zero_undef", instruction.address);
    IrStatement statement;
    statement.dest = destination;
    statement.width = destination.width;
    statement.source_address = instruction.address;
    if (instruction.mnemonic == "bsf") {
      statement.op = IrOp::CountTrailingZeros;
      statement.a = source;
      push(block, std::move(statement));
      return;
    }
    const IrOperand leading = temp_operand(temporary_id(), destination.width);
    IrStatement count;
    count.op = IrOp::CountLeadingZeros;
    count.dest = leading;
    count.a = source;
    count.width = destination.width;
    count.source_address = instruction.address;
    push(block, std::move(count));
    statement.op = IrOp::Sub;
    statement.a = IrOperand::constant_value(static_cast<std::uint64_t>(destination.width) * 8U - 1U,
                                            destination.width);
    statement.b = leading;
    push(block, std::move(statement));
  }

  /// bt, bts, btr and btc with a register destination and a register or immediate
  /// bit index. CF becomes the selected bit, and the other flags are undefined.
  /// The IR states CF as `0 <u bit`, which is the CarryOnly state. bts, btr and
  /// btc then set, clear or flip that bit. A memory destination, whose bit can
  /// lie outside the operand, is Unsupported.
  void lift_bit_test(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    flags_state = FlagsState::Unknown;
    if (operands.size() != 2 || operands[0].kind != OperandKind::Register ||
        (operands[1].kind != OperandKind::Register && operands[1].kind != OperandKind::Immediate)) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand value = to_ir_operand(operands[0], instruction, pointer_width);
    if (value.width != 4 && value.width != 8) {
      unsupported(block, instruction);
      return;
    }
    const std::uint8_t width = value.width;
    const std::uint64_t mask_bits = static_cast<std::uint64_t>(width) * 8U - 1U;
    const auto emit = [&](IrOp op, const IrOperand& dest, const IrOperand& a, const IrOperand& b,
                          IrCondition condition) {
      IrStatement statement;
      statement.op = op;
      statement.dest = dest;
      statement.a = a;
      statement.b = b;
      statement.condition = condition;
      statement.width = width;
      statement.source_address = instruction.address;
      push(block, std::move(statement));
    };
    IrOperand index = IrOperand::constant_value(0, width);
    if (operands[1].kind == OperandKind::Immediate) {
      index = IrOperand::constant_value(
          static_cast<std::uint64_t>(operands[1].immediate) & mask_bits, width);
    } else {
      // A register index is taken modulo the operand width.
      const IrOperand selector = to_ir_operand(operands[1], instruction, pointer_width);
      if (selector.width != width) {
        unsupported(block, instruction);
        return;
      }
      const IrOperand masked = temp_operand(temporary_id(), width);
      emit(IrOp::And, masked, selector, IrOperand::constant_value(mask_bits, width),
           IrCondition::None);
      index = masked;
    }
    const IrOperand shifted = temp_operand(temporary_id(), width);
    emit(IrOp::Shr, shifted, value, index, IrCondition::None);
    const IrOperand bit = temp_operand(temporary_id(), width);
    emit(IrOp::And, bit, shifted, IrOperand::constant_value(1, width), IrCondition::None);
    // CF = bit, which is `0 <u bit`.
    emit(IrOp::Compare, IrOperand::none(), IrOperand::constant_value(0, width), bit,
         IrCondition::UnsignedLess);
    flags_state = FlagsState::CarryOnly;
    if (instruction.mnemonic == "bt") {
      return;
    }
    // bts sets the selected bit, btr clears it and btc flips it. CF was read into
    // `bit` above, so the write does not change it.
    const IrOperand mask = temp_operand(temporary_id(), width);
    emit(IrOp::Shl, mask, IrOperand::constant_value(1, width), index, IrCondition::None);
    if (instruction.mnemonic == "bts") {
      emit(IrOp::Or, value, value, mask, IrCondition::None);
    } else if (instruction.mnemonic == "btc") {
      emit(IrOp::Xor, value, value, mask, IrCondition::None);
    } else {
      // btr: AND with the complement of the mask.
      const std::uint64_t all_ones = width == 8 ? ~0ULL : 0xFFFF'FFFFULL;
      const IrOperand clear = temp_operand(temporary_id(), width);
      emit(IrOp::Xor, clear, mask, IrOperand::constant_value(all_ones, width), IrCondition::None);
      emit(IrOp::And, value, value, clear, IrCondition::None);
    }
  }

  /// movbe with a register and a memory operand: a load of the memory operand
  /// with its bytes reversed (`movbe reg, mem`), or the reverse, a store
  /// (`movbe mem, reg`). Only 32- and 64-bit forms are lifted; movbe leaves the
  /// flags alone.
  void lift_movbe(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 2 ||
        !((operands[0].kind == OperandKind::Register && operands[1].kind == OperandKind::Memory) ||
          (operands[0].kind == OperandKind::Memory && operands[1].kind == OperandKind::Register))) {
      unsupported(block, instruction);
      return;
    }
    const bool load = operands[0].kind == OperandKind::Register;
    const IrOperand register_operand =
        to_ir_operand(operands[load ? 0 : 1], instruction, pointer_width);
    const IrOperand memory_operand =
        to_ir_operand(operands[load ? 1 : 0], instruction, pointer_width);
    const std::uint8_t width = register_operand.width;
    if (width != 4 && width != 8) {
      unsupported(block, instruction);
      return;
    }
    if (load) {
      // reg = bswap(load(mem)).
      const IrOperand value = temp_operand(temporary_id(), width);
      IrStatement fetch;
      fetch.op = IrOp::Load;
      fetch.dest = value;
      fetch.a = memory_operand;
      fetch.width = width;
      fetch.source_address = instruction.address;
      push(block, std::move(fetch));
      IrStatement swap;
      swap.op = IrOp::ByteSwap;
      swap.dest = register_operand;
      swap.a = value;
      swap.width = width;
      swap.source_address = instruction.address;
      push(block, std::move(swap));
      return;
    }
    // store(mem, bswap(reg)).
    const IrOperand value = temp_operand(temporary_id(), width);
    IrStatement swap;
    swap.op = IrOp::ByteSwap;
    swap.dest = value;
    swap.a = register_operand;
    swap.width = width;
    swap.source_address = instruction.address;
    push(block, std::move(swap));
    IrStatement store;
    store.op = IrOp::Store;
    store.a = memory_operand;
    store.b = value;
    store.width = width;
    store.source_address = instruction.address;
    push(block, std::move(store));
  }

  /// mul / imul with one operand, and div / idiv, which use the implicit rax and
  /// rdx operands: rdx:rax = rax * source, or rax = rdx:rax / source and
  /// rdx = rdx:rax % source. The 8- and 16-bit forms use other registers and are
  /// Unsupported. The flags after these are not modelled.
  void lift_multiply_divide(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    const std::string& mnemonic = instruction.mnemonic;
    flags_state = FlagsState::Unknown;
    if (operands.size() != 1 ||
        (operands[0].kind != OperandKind::Register && operands[0].kind != OperandKind::Memory)) {
      unsupported(block, instruction);
      return;
    }
    IrOperand source = to_ir_operand(operands[0], instruction, pointer_width);
    const std::uint8_t width = source.width;
    if (width != 4 && width != 8) {
      unsupported(block, instruction);
      return;
    }
    if (source.kind == IrOperandKind::Memory) {
      // The memory operand is read first, into a temporary of the operation's width.
      const IrOperand value = temp_operand(temporary_id(), width);
      IrStatement load;
      load.op = IrOp::Load;
      load.dest = value;
      load.a = source;
      load.width = width;
      load.source_address = instruction.address;
      push(block, std::move(load));
      source = value;
    }
    const IrOperand accumulator = IrOperand::register_ref(width == 8 ? "rax" : "eax", width);
    const IrOperand high = IrOperand::register_ref(width == 8 ? "rdx" : "edx", width);
    const auto emit = [&](IrOp op, const IrOperand& dest, const IrOperand& a, const IrOperand& b,
                          const IrOperand& c) {
      IrStatement statement;
      statement.op = op;
      statement.dest = dest;
      statement.a = a;
      statement.b = b;
      statement.c = c;
      statement.width = width;
      statement.source_address = instruction.address;
      push(block, std::move(statement));
    };
    if (mnemonic == "mul" || mnemonic == "imul") {
      // Both halves are computed before either register is written.
      const bool is_signed = mnemonic == "imul";
      const IrOperand high_part = temp_operand(temporary_id(), width);
      const IrOperand low_part = temp_operand(temporary_id(), width);
      emit(is_signed ? IrOp::MulHighSigned : IrOp::MulHighUnsigned, high_part, accumulator, source,
           IrOperand::none());
      emit(IrOp::Mul, low_part, accumulator, source, IrOperand::none());
      emit(IrOp::Assign, high, high_part, IrOperand::none(), IrOperand::none());
      emit(IrOp::Assign, accumulator, low_part, IrOperand::none(), IrOperand::none());
      return;
    }
    const bool is_signed = mnemonic == "idiv";
    const IrOperand quotient = temp_operand(temporary_id(), width);
    const IrOperand remainder = temp_operand(temporary_id(), width);
    emit(is_signed ? IrOp::DivSigned : IrOp::DivUnsigned, quotient, high, accumulator, source);
    emit(is_signed ? IrOp::RemSigned : IrOp::RemUnsigned, remainder, high, accumulator, source);
    emit(IrOp::Assign, accumulator, quotient, IrOperand::none(), IrOperand::none());
    emit(IrOp::Assign, high, remainder, IrOperand::none(), IrOperand::none());
  }

  /// xchg reg, reg: a swap through a temporary. An exchange leaves the flags alone.
  /// Returns false when the exchange is Unsupported, which invalidates the flags.
  bool lift_exchange(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (!is_register_exchange(instruction)) {
      unsupported(block, instruction);  // with memory it needs a load and a store
      return false;
    }
    const IrOperand first = to_ir_operand(operands[0], instruction, pointer_width);
    const IrOperand second = to_ir_operand(operands[1], instruction, pointer_width);
    if (first.width != second.width) {
      unsupported(block, instruction);
      return false;
    }
    const IrOperand saved = temp_operand(temporary_id(), first.width);
    const auto assign = [&](const IrOperand& dest, const IrOperand& source) {
      IrStatement statement;
      statement.op = IrOp::Assign;
      statement.dest = dest;
      statement.a = source;
      statement.width = dest.width;
      statement.source_address = instruction.address;
      push(block, std::move(statement));
    };
    assign(saved, first);
    assign(first, second);
    assign(second, saved);
    return true;
  }

  /// adc / sbb with a register destination: dest = dest +/- source +/- CF. The
  /// carry is read through the flag model, so it must be exact there: the last
  /// flag writer must have set CF (a compare, a test, or an add whose consumer
  /// reads CF). Otherwise the instruction is Unsupported, which makes the
  /// function Partial.
  void lift_add_with_carry(IrBlock& block, const Instruction& instruction,
                           std::optional<IrCondition> consumer) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    const bool subtract = instruction.mnemonic == "sbb";
    if (operands.size() != 2 || operands[0].kind != OperandKind::Register ||
        (operands[1].kind != OperandKind::Register && operands[1].kind != OperandKind::Immediate &&
         operands[1].kind != OperandKind::Memory) ||
        !flags_readable(IrCondition::Carry)) {
      flags_state = FlagsState::Unknown;
      unsupported(block, instruction);
      return;
    }
    const IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);
    IrStatement statement;
    statement.op = subtract ? IrOp::SubBorrow : IrOp::AddCarry;
    statement.dest = destination;
    statement.a = destination;
    if (operands[1].kind == OperandKind::Memory) {
      // The memory operand is loaded first. A load leaves the flags alone.
      const IrOperand value = temp_operand(temporary_id(), destination.width);
      IrStatement load;
      load.op = IrOp::Load;
      load.dest = value;
      load.a = memory_operand(operands[1], instruction);
      load.width = destination.width;
      load.source_address = instruction.address;
      push(block, std::move(load));
      statement.b = value;
    } else {
      statement.b = to_ir_operand(operands[1], instruction, pointer_width);
    }
    statement.width = destination.width;
    statement.source_address = instruction.address;
    push(block, std::move(statement));
    flags_state = FlagsState::Unknown;  // the carry out is not modelled
    if (consumer) {
      push(block, flags_test_of(destination, instruction.address));
      flags_state = FlagsState::ZeroSign;
    }
  }

  /// neg / not.
  void lift_unary(IrBlock& block, const Instruction& instruction,
                  std::optional<IrCondition> consumer) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    const bool negate = instruction.mnemonic == "neg";
    if (operands.size() != 1 || operands[0].kind != OperandKind::Register) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);
    IrStatement statement;
    statement.op = negate ? IrOp::Sub : IrOp::Xor;
    statement.dest = destination;
    statement.a = negate ? IrOperand::constant_value(0, destination.width) : destination;
    statement.b = negate ? destination : IrOperand::constant_value(~0ULL, destination.width);
    statement.width = destination.width;
    statement.source_address = instruction.address;
    if (negate) {
      // 0 - x: operand `a` must have the destination's width.
      statement.a.width = destination.width;
    }
    push(block, std::move(statement));
    if (negate) {  // not leaves the flags alone
      flags_state = FlagsState::Unknown;
      if (consumer) {
        push(block, flags_test_of(destination, instruction.address));
        flags_state = FlagsState::ZeroSign;
      }
    }
  }

  /// cdqe / cwde / cbw (sign-extend in place) and cdq / cqo / cwd (fill the
  /// high register with the sign of the low one).
  void lift_sign_widen(IrBlock& block, const Instruction& instruction) {
    struct Form {
      const char* mnemonic;
      const char* dest;
      std::uint8_t dest_width;
      const char* source;
      std::uint8_t source_width;
      bool fill;
    };
    static const Form kForms[] = {
        {"cdqe", "rax", 8, "eax", 4, false}, {"cwde", "eax", 4, "ax", 2, false},
        {"cbw", "ax", 2, "al", 1, false},    {"cqo", "rdx", 8, "rax", 8, true},
        {"cdq", "edx", 4, "eax", 4, true},   {"cwd", "dx", 2, "ax", 2, true},
    };
    for (const Form& form : kForms) {
      if (instruction.mnemonic != form.mnemonic) {
        continue;
      }
      IrStatement statement;
      statement.dest = IrOperand::register_ref(form.dest, form.dest_width);
      statement.width = form.dest_width;
      statement.source_address = instruction.address;
      if (form.fill) {
        statement.op = IrOp::Sar;
        statement.a = IrOperand::register_ref(form.source, form.source_width);
        statement.b = IrOperand::constant_value(form.source_width * 8U - 1U, 1);
      } else {
        statement.op = IrOp::SignExtend;
        statement.a = IrOperand::register_ref(form.source, form.source_width);
      }
      push(block, std::move(statement));
      return;
    }
    unsupported(block, instruction);
  }

  /// rol / ror by an immediate: two shifts and an or through temporaries.
  void lift_rotate(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 2 || operands[0].kind != OperandKind::Register ||
        operands[1].kind != OperandKind::Immediate) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand value = to_ir_operand(operands[0], instruction, pointer_width);
    if (value.width == 0) {
      // No modelled width: a zero width must not reach the modulo below.
      unsupported(block, instruction);
      return;
    }
    const unsigned bits = value.width * 8U;
    const unsigned count = static_cast<unsigned>(operands[1].immediate) % bits;
    flags_state = FlagsState::Unknown;  // CF/OF change, ZF does not: not modelled
    if (count == 0) {
      return;
    }
    const bool left = instruction.mnemonic == "rol";
    const IrOperand high = temp_operand(temporary_id(), value.width);
    const IrOperand low = temp_operand(temporary_id(), value.width);
    IrStatement first;
    first.op = left ? IrOp::Shl : IrOp::Shr;
    first.dest = high;
    first.a = value;
    first.b = IrOperand::constant_value(count, 1);
    first.width = value.width;
    first.source_address = instruction.address;
    push(block, std::move(first));
    IrStatement second;
    second.op = left ? IrOp::Shr : IrOp::Shl;
    second.dest = low;
    second.a = value;
    second.b = IrOperand::constant_value(bits - count, 1);
    second.width = value.width;
    second.source_address = instruction.address;
    push(block, std::move(second));
    IrStatement combine;
    combine.op = IrOp::Or;
    combine.dest = value;
    combine.a = high;
    combine.b = low;
    combine.width = value.width;
    combine.source_address = instruction.address;
    push(block, std::move(combine));
  }

  /// cmovcc (dest = src if cond) and setcc (dest = cond ? 1 : 0).
  void lift_conditional(IrBlock& block, const Instruction& instruction, bool set) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    const IrCondition condition = suffix_condition(instruction.mnemonic, set ? 3U : 4U);
    if (!flags_readable(condition)) {
      mark_partial("'" + instruction.mnemonic + "' reads flags this lifter does not model",
                   "flags_unmodelled", instruction.address);
    }
    if ((set && operands.size() != 1) || (!set && operands.size() != 2) ||
        operands[0].kind != OperandKind::Register) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);
    if (set) {
      IrStatement clear;
      clear.op = IrOp::Assign;
      clear.dest = destination;
      clear.a = IrOperand::constant_value(0, destination.width);
      clear.width = destination.width;
      clear.source_address = instruction.address;
      push(block, std::move(clear));
    } else if (destination.width == 4) {
      // A 32-bit cmov zero-extends its destination even when it does not
      // move: model that before the conditional part.
      IrStatement widen;
      widen.op = IrOp::Assign;
      widen.dest = destination;
      widen.a = destination;
      widen.width = destination.width;
      widen.source_address = instruction.address;
      push(block, std::move(widen));
    }
    IrStatement statement;
    statement.op = IrOp::CondAssign;
    statement.condition = condition;
    statement.dest = destination;
    statement.a = set ? IrOperand::constant_value(1, destination.width)
                      : to_ir_operand(operands[1], instruction, pointer_width);
    statement.width = destination.width;
    statement.source_address = instruction.address;
    push(block, std::move(statement));
  }

  static bool is_xmm(const Operand& operand) {
    return operand.kind == OperandKind::Register && operand.reg.rfind("xmm", 0) == 0;
  }

  static bool is_ymm(const Operand& operand) {
    return operand.kind == OperandKind::Register && operand.reg.rfind("ymm", 0) == 0;
  }

  /// An XMM or YMM register (the VEX forms name their width that way).
  static bool is_vector_register(const Operand& operand) {
    return is_xmm(operand) || is_ymm(operand);
  }

  /// The whole width of a vector register operand: 32 for YMM, 16 for XMM.
  static std::uint8_t vector_width(const Operand& operand) { return is_ymm(operand) ? 32 : 16; }

  IrStatement statement_of(IrOp op, IrOperand dest, IrOperand a, IrOperand b, std::uint8_t width,
                           const Instruction& instruction) const {
    IrStatement statement;
    statement.op = op;
    statement.dest = std::move(dest);
    statement.a = std::move(a);
    statement.b = std::move(b);
    statement.width = width;
    statement.source_address = instruction.address;
    return statement;
  }

  /// A source operand of `width` bytes: a vector register, or a memory operand loaded
  /// into a temporary. When `as_float` is true for a 4- or 8-byte scalar operand, the
  /// load is marked `"float"` so printed C loads `*(float *)` / `*(double *)` rather
  /// than an integer bit pattern. Returns nullopt for anything else.
  std::optional<IrOperand> sse_source(IrBlock& block, const Instruction& instruction,
                                      const Operand& operand, std::uint8_t width,
                                      bool as_float = false) {
    if (is_vector_register(operand)) {
      return IrOperand::register_ref(operand.reg, width);
    }
    if (operand.kind != OperandKind::Memory) {
      return std::nullopt;
    }
    const std::uint32_t id = temporary_id();
    IrOperand address = memory_operand(operand, instruction);
    address.width = width;
    IrStatement load = statement_of(IrOp::Load, temp_operand(id, width), address, IrOperand::none(),
                                    width, instruction);
    if (as_float && (width == 4 || width == 8)) {
      load.text = "float";
    }
    push(block, std::move(load));
    return temp_operand(id, width);
  }

  /// Writes a 4-byte value held in temporary `value` into bits 0 to 31 of `destination`.
  /// Bits 32 to 63 keep their old value, as the scalar single forms require.
  void merge_low_single(IrBlock& block, const Instruction& instruction, std::uint32_t value,
                        const std::string& destination) {
    const std::uint32_t widened = temporary_id();
    push(block, statement_of(IrOp::ZeroExtend, temp_operand(widened, 8), temp_operand(value, 4),
                             IrOperand::none(), 8, instruction));
    const std::uint32_t kept = temporary_id();
    push(block,
         statement_of(IrOp::And, temp_operand(kept, 8), IrOperand::register_ref(destination, 8),
                      IrOperand::constant_value(0xffffffff00000000ULL, 8), 8, instruction));
    IrStatement merge =
        statement_of(IrOp::Or, IrOperand::register_ref(destination, 8), temp_operand(kept, 8),
                     temp_operand(widened, 8), 8, instruction);
    merge.merged_width = 4;
    push(block, std::move(merge));
  }

  /// The two 64-bit halves of a 128-bit packed source (G08-T1): an XMM register gives
  /// its low and high lane registers, and a memory operand gives two 8-byte loads
  /// (the second at the address plus 8), each into a temporary. The loads are
  /// emitted before the destination is written, as the instruction reads its
  /// source first. Returns nullopt for anything else. The legacy SSE2 pshufd
  /// and punpckl*/punpckh* forms read the whole 16 bytes via sse_source; the
  /// remaining unmodelled shuffles stay Unsupported. An alignment or
  /// page-crossing fault of a 16-byte access is not modelled, as no load's
  /// fault is.
  std::optional<std::pair<IrOperand, IrOperand>> packed_halves(IrBlock& block,
                                                               const Instruction& instruction,
                                                               const Operand& operand) {
    if (is_xmm(operand)) {
      return std::pair{IrOperand::register_ref(operand.reg, 8),
                       IrOperand::register_ref(high_lane(operand.reg), 8)};
    }
    if (operand.kind != OperandKind::Memory) {
      return std::nullopt;
    }
    const std::uint32_t low_id = temporary_id();
    const std::uint32_t high_id = temporary_id();
    IrOperand address = memory_operand(operand, instruction);
    address.width = 8;
    push(block, statement_of(IrOp::Load, temp_operand(low_id, 8), address, IrOperand::none(), 8,
                             instruction));
    IrOperand high_address = address;
    high_address.constant += 8;
    push(block, statement_of(IrOp::Load, temp_operand(high_id, 8), high_address, IrOperand::none(),
                             8, instruction));
    return std::pair{temp_operand(low_id, 8), temp_operand(high_id, 8)};
  }

  /// One integer lane of `lane_width` bytes (1, 2 or 4) from an 8-byte value, at
  /// lane index `lane` within the half (G08-T2): the lane's bits in a temporary
  /// read at the lane width. Lane 0 is masked, the others are shifted down.
  IrOperand integer_lane(IrBlock& block, const Instruction& instruction, const IrOperand& source,
                         std::uint8_t lane_width, unsigned lane) {
    const std::uint32_t id = temporary_id();
    const unsigned offset = lane * static_cast<unsigned>(lane_width) * 8U;
    if (offset == 0) {
      const std::uint64_t lane_mask = lane_width >= 8 ? ~0ULL : ((1ULL << (lane_width * 8U)) - 1U);
      push(block, statement_of(IrOp::And, temp_operand(id, 8), source,
                               IrOperand::constant_value(lane_mask, 8), 8, instruction));
    } else {
      push(block, statement_of(IrOp::Shr, temp_operand(id, 8), source,
                               IrOperand::constant_value(offset, 8), 8, instruction));
    }
    return temp_operand(id, lane_width);
  }

  /// Writes the temporary `value` (of `lane_width` bytes) into lane `lane` of the
  /// 8-byte register `destination`, keeping every other lane (G08-T2). The merge
  /// into the top lane of a half is a full 8-byte value, so its merged width is 8.
  void insert_integer_lane(IrBlock& block, const Instruction& instruction,
                           const std::string& destination, std::uint32_t value,
                           std::uint8_t lane_width, unsigned lane) {
    const unsigned offset = lane * static_cast<unsigned>(lane_width) * 8U;
    const std::uint64_t lane_mask = lane_width >= 8 ? ~0ULL : ((1ULL << (lane_width * 8U)) - 1U);
    const std::uint32_t widened = temporary_id();
    push(block, statement_of(IrOp::ZeroExtend, temp_operand(widened, 8),
                             temp_operand(value, lane_width), IrOperand::none(), 8, instruction));
    IrOperand shifted = temp_operand(widened, 8);
    if (offset != 0) {
      const std::uint32_t shifted_id = temporary_id();
      push(block, statement_of(IrOp::Shl, temp_operand(shifted_id, 8), temp_operand(widened, 8),
                               IrOperand::constant_value(offset, 8), 8, instruction));
      shifted = temp_operand(shifted_id, 8);
    }
    const std::uint32_t kept = temporary_id();
    push(block,
         statement_of(IrOp::And, temp_operand(kept, 8), IrOperand::register_ref(destination, 8),
                      IrOperand::constant_value(~(lane_mask << offset), 8), 8, instruction));
    IrStatement merge = statement_of(IrOp::Or, IrOperand::register_ref(destination, 8),
                                     temp_operand(kept, 8), shifted, 8, instruction);
    merge.merged_width = offset + static_cast<unsigned>(lane_width) * 8U == 64U ? 8 : lane_width;
    push(block, std::move(merge));
  }

  /// True when register `name` is written by a statement already lifted into an
  /// earlier block or into `block` before the current instruction.
  bool written_before(const IrBlock& block, const std::string& name) const {
    // A width-16 write names the whole cell, so it writes each 8-byte view of
    // it (G08-T3 stage 3): `xmm0` at width 16 writes `xmm0_hi` too.
    const auto cell_of = [](const std::string& view) {
      std::string base = view.size() > 3 && view.compare(view.size() - 3, 3, "_hi") == 0
                             ? view.substr(0, view.size() - 3)
                             : view;
      if (base.size() > 3 && base.rfind("ymm", 0) == 0) {
        base = "xmm" + base.substr(3);  // one cell: ymmN and xmmN (stage 4)
      }
      return base;
    };
    const auto written_in = [&name, &cell_of](const IrBlock& candidate) {
      for (const IrStatement& statement : candidate.statements) {
        if (statement.dest.kind != IrOperandKind::Register) {
          continue;
        }
        if (statement.dest.reg == name ||
            (statement.dest.width >= 16 && cell_of(statement.dest.reg) == cell_of(name))) {
          return true;
        }
      }
      return false;
    };
    if (written_in(block)) {
      return true;
    }
    return std::any_of(out.blocks.begin(), out.blocks.end(),
                       [&written_in](const IrBlock& candidate) { return written_in(candidate); });
  }

  /// A packed store writes both 64-bit halves of an XMM source to memory. The
  /// evaluator seeds only the low lane of an XMM parameter (one 64-bit argument
  /// value), so a high lane stored before any write in this function would be
  /// stored as zero there: a vector argument by value is not modelled (G08-T3),
  /// and the function is Partial with that reason instead of claiming the
  /// stored bytes. (A high lane that only moves between registers or is
  /// operated on is not noted: under the inferred scalar signature the low
  /// result is unaffected, as the movaps tests pin.)
  void note_high_lane_read(const IrBlock& block, const std::string& xmm) {
    if (!written_before(block, high_lane(xmm))) {
      mark_partial_once("the high 64-bit lane of " + xmm +
                        " is read before it is written; a vector argument by value has no "
                        "high lane in the evaluator, which seeds only the low lane of an "
                        "XMM parameter");
    }
  }

  /// Writes a result of `width` bytes into the XMM register `destination`: a double
  /// replaces the low lane, and a single goes through the merge above.
  void write_xmm_scalar(IrBlock& block, const Instruction& instruction, IrStatement statement,
                        std::uint8_t width, const std::string& destination) {
    if (width == 8) {
      statement.dest = IrOperand::register_ref(destination, 8);
      push(block, std::move(statement));
      return;
    }
    const std::uint32_t id = temporary_id();
    statement.dest = temp_operand(id, 4);
    push(block, std::move(statement));
    merge_low_single(block, instruction, id, destination);
  }

  /// Lowers one of the scalar SSE instructions in is_scalar_sse. Returns false if
  /// the operands are not a form it models; the caller then marks the instruction
  /// Unsupported.
  bool lift_scalar_sse(IrBlock& block, const Instruction& instruction) {
    const std::string& m = instruction.mnemonic;
    const std::vector<Operand>& ops = instruction.structured_operands;
    // The VEX packed forms take a third operand (the first source), pshufd
    // takes a third operand (its 8-bit lane order immediate), and vzeroupper
    // takes none.
    const bool vex = !m.empty() && m.front() == 'v';
    const bool legacy_three_op =
        m == "pshufd" || m == "pshuflw" || m == "pshufhw" || m == "shufps" || m == "shufpd";
    const bool vex_four_op = vex && (m == "vshufps" || m == "vshufpd");
    if (ops.size() != 2 && !(m == "vzeroupper" && ops.empty()) && !(vex && ops.size() == 3) &&
        !(legacy_three_op && ops.size() == 3) && !(vex_four_op && ops.size() == 4)) {
      return false;
    }

    // VEX-encoded forms (G08-T3 stage 4), three operands: dest, src1, src2.
    // A YMM operand makes the whole statement width 32 (two 128-bit lanes,
    // each lane the stage 3 operation); an XMM operand makes it width 16,
    // and the interpreter's width-16 write zeroes bits 255:128, as VEX.128
    // requires. A memory source is loaded whole before the write. Every
    // other VEX form stays Unsupported.
    if (vex) {
      // Reject EVEX-encoded instructions (prefix 0x62 after any legacy prefixes): the VEX
      // branches below assume full-width memory loads and do not model EVEX broadcast/masking.
      const std::size_t encoded_len =
          std::min<std::size_t>(instruction.length, instruction.bytes.size());
      for (std::size_t i = 0; i < encoded_len; ++i) {
        const std::uint8_t byte = instruction.bytes[i];
        if (byte == 0x66 || byte == 0xf2 || byte == 0xf3 || byte == 0x67 || byte == 0x26 ||
            byte == 0x2e || byte == 0x36 || byte == 0x3e || byte == 0x64 || byte == 0x65 ||
            byte == 0xf0) {
          continue;
        }
        if (byte == 0x62) {
          return false;
        }
        break;
      }
      if (m == "vzeroupper") {
        // Modelled as a no-op on values (the stage 4 definition): compiled
        // code emits it after the last 256-bit use, where the upper bits
        // it zeroes are dead, and the 128-bit values are untouched. A
        // 256-bit read after a vzeroupper without a rewrite is not
        // modelled.
        IrStatement statement;
        statement.op = IrOp::Nop;
        statement.source_address = instruction.address;
        push(block, std::move(statement));
        return true;
      }
      static const char* const kVexPackedFp[] = {"vaddps", "vaddpd", "vsubps", "vsubpd",
                                                 "vmulps", "vmulpd", "vdivps", "vdivpd"};
      if (std::find(std::begin(kVexPackedFp), std::end(kVexPackedFp), m) !=
          std::end(kVexPackedFp)) {
        if (ops.size() != 3 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
            vector_width(ops[1]) != vector_width(ops[0])) {
          return false;
        }
        const std::uint8_t width = vector_width(ops[0]);
        const auto source = sse_source(block, instruction, ops[2], width);
        if (!source) {
          return false;
        }
        IrOp op = IrOp::FAdd;
        if (m.rfind("vsub", 0) == 0) op = IrOp::FSub;
        if (m.rfind("vmul", 0) == 0) op = IrOp::FMul;
        if (m.rfind("vdiv", 0) == 0) op = IrOp::FDiv;
        mark_rounding_dependent();
        IrStatement statement =
            statement_of(op, IrOperand::register_ref(ops[0].reg, width),
                         IrOperand::register_ref(ops[1].reg, width), *source, width, instruction);
        statement.lane_width = m.compare(m.size() - 2, 2, "ps") == 0 ? 4 : 8;
        statement.float_model = IrFloatModel::X86;
        push(block, std::move(statement));
        return true;
      }
      static const char* const kVexPackedInt[] = {"vpaddb", "vpaddw", "vpaddd", "vpaddq",
                                                  "vpsubb", "vpsubw", "vpsubd", "vpsubq"};
      if (std::find(std::begin(kVexPackedInt), std::end(kVexPackedInt), m) !=
          std::end(kVexPackedInt)) {
        if (ops.size() != 3 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
            vector_width(ops[1]) != vector_width(ops[0])) {
          return false;
        }
        const std::uint8_t width = vector_width(ops[0]);
        const auto source = sse_source(block, instruction, ops[2], width);
        if (!source) {
          return false;
        }
        const IrOp op = m[2] == 'a' ? IrOp::Add : IrOp::Sub;
        const std::uint8_t lane_width = m.back() == 'b'   ? 1
                                        : m.back() == 'w' ? 2
                                        : m.back() == 'd' ? 4
                                                          : 8;
        IrStatement statement =
            statement_of(op, IrOperand::register_ref(ops[0].reg, width),
                         IrOperand::register_ref(ops[1].reg, width), *source, width, instruction);
        statement.lane_width = lane_width;
        push(block, std::move(statement));
        return true;
      }
      if (m == "vmovaps" || m == "vmovapd" || m == "vmovups" || m == "vmovupd" || m == "vmovdqa" ||
          m == "vmovdqu") {
        if (is_vector_register(ops[0]) && is_vector_register(ops[1]) &&
            vector_width(ops[1]) == vector_width(ops[0])) {
          const std::uint8_t width = vector_width(ops[0]);
          push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, width),
                                   IrOperand::register_ref(ops[1].reg, width), IrOperand::none(),
                                   width, instruction));
          return true;
        }
        if (is_vector_register(ops[0]) && ops[1].kind == OperandKind::Memory) {
          const std::uint8_t width = vector_width(ops[0]);
          IrOperand address = memory_operand(ops[1], instruction);
          address.width = width;
          push(block, statement_of(IrOp::Load, IrOperand::register_ref(ops[0].reg, width), address,
                                   IrOperand::none(), width, instruction));
          return true;
        }
        if (ops[0].kind == OperandKind::Memory && is_vector_register(ops[1])) {
          const std::uint8_t width = vector_width(ops[1]);
          IrOperand address = memory_operand(ops[0], instruction);
          address.width = width;
          push(block, statement_of(IrOp::Store, IrOperand::none(), address,
                                   IrOperand::register_ref(ops[1].reg, width), width, instruction));
          return true;
        }
        return false;
      }
      // VEX packed shifts and byte shuffle (G08-T2 shifts slice): the
      // three-operand forms of the legacy shifts above, at width 32 for
      // YMM operands (the byte shifts and the shuffle stay inside each
      // 128-bit lane) and width 16 for XMM operands (the write zeroes
      // bits 255:128, as VEX.128 requires). A variable count operand is
      // a 128-bit XMM register or memory operand at either width, loaded
      // at 16 bytes (its low 64 bits are the count); the byte shifts
      // take an immediate byte count only.
      {
        struct VexShiftForm {
          const char* mnemonic;
          IrOp op;
          std::uint8_t lane_width;
          bool byte_shift;
        };
        static const VexShiftForm kVexShifts[] = {
            {"vpsrlw", IrOp::PackedShiftRightLogical, 2, false},
            {"vpsraw", IrOp::PackedShiftRightArithmetic, 2, false},
            {"vpsllw", IrOp::PackedShiftLeft, 2, false},
            {"vpsrld", IrOp::PackedShiftRightLogical, 4, false},
            {"vpsrad", IrOp::PackedShiftRightArithmetic, 4, false},
            {"vpslld", IrOp::PackedShiftLeft, 4, false},
            {"vpsrlq", IrOp::PackedShiftRightLogical, 8, false},
            {"vpsllq", IrOp::PackedShiftLeft, 8, false},
            {"vpsrldq", IrOp::PackedByteShiftRightLogical, 16, true},
            {"vpslldq", IrOp::PackedByteShiftLeft, 16, true},
        };
        const VexShiftForm* vex_shift = nullptr;
        for (const VexShiftForm& form : kVexShifts) {
          if (m == form.mnemonic) {
            vex_shift = &form;
            break;
          }
        }
        if (vex_shift != nullptr) {
          if (ops.size() != 3 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
              vector_width(ops[1]) != vector_width(ops[0])) {
            return false;
          }
          const std::uint8_t width = vector_width(ops[0]);
          IrOperand count;
          if (ops[2].kind == OperandKind::Immediate) {
            count =
                IrOperand::constant_value(static_cast<std::uint64_t>(ops[2].immediate) & 0xffU, 1);
          } else {
            if (vex_shift->byte_shift || (is_vector_register(ops[2]) && !is_xmm(ops[2]))) {
              return false;
            }
            const auto source = sse_source(block, instruction, ops[2], 16);
            if (!source) {
              return false;
            }
            count = *source;
          }
          IrStatement statement =
              statement_of(vex_shift->op, IrOperand::register_ref(ops[0].reg, width),
                           IrOperand::register_ref(ops[1].reg, width), count, width, instruction);
          statement.lane_width = vex_shift->lane_width;
          push(block, std::move(statement));
          return true;
        }
        if (m == "vpshufb") {
          if (ops.size() != 3 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
              vector_width(ops[1]) != vector_width(ops[0])) {
            return false;
          }
          const std::uint8_t width = vector_width(ops[0]);
          const auto source = sse_source(block, instruction, ops[2], width);
          if (!source) {
            return false;
          }
          IrStatement statement =
              statement_of(IrOp::PackedShuffleBytes, IrOperand::register_ref(ops[0].reg, width),
                           IrOperand::register_ref(ops[1].reg, width), *source, width, instruction);
          statement.lane_width = 1;
          push(block, std::move(statement));
          return true;
        }
        // VEX dword shuffle (vpshufd) and low/high interleaves (vpunpckl*/vpunpckh*):
        // width 16 (XMM, zeroes bits 255:128) or width 32 (YMM, per 128-bit lane).
        if (m == "vpshufd") {
          if (ops.size() != 3 || !is_vector_register(ops[0]) ||
              (!is_vector_register(ops[1]) && ops[1].kind != OperandKind::Memory) ||
              ops[2].kind != OperandKind::Immediate) {
            return false;
          }
          const std::uint8_t width = vector_width(ops[0]);
          if (is_vector_register(ops[1]) && vector_width(ops[1]) != width) {
            return false;
          }
          const auto source = sse_source(block, instruction, ops[1], width);
          if (!source) {
            return false;
          }
          const IrOperand order =
              IrOperand::constant_value(static_cast<std::uint64_t>(ops[2].immediate) & 0xffU, 1);
          IrStatement statement =
              statement_of(IrOp::PackedShuffleDwords, IrOperand::register_ref(ops[0].reg, width),
                           *source, order, width, instruction);
          statement.lane_width = 4;
          push(block, std::move(statement));
          return true;
        }
        struct VexUnpackForm {
          const char* mnemonic;
          IrOp op;
          std::uint8_t lane_width;
        };
        static const VexUnpackForm kVexUnpack[] = {
            {"vpunpcklbw", IrOp::PackedUnpackLow, 1},  {"vpunpcklwd", IrOp::PackedUnpackLow, 2},
            {"vpunpckldq", IrOp::PackedUnpackLow, 4},  {"vpunpcklqdq", IrOp::PackedUnpackLow, 8},
            {"vpunpckhbw", IrOp::PackedUnpackHigh, 1}, {"vpunpckhwd", IrOp::PackedUnpackHigh, 2},
            {"vpunpckhdq", IrOp::PackedUnpackHigh, 4}, {"vpunpckhqdq", IrOp::PackedUnpackHigh, 8},
            {"vunpcklps", IrOp::PackedUnpackLow, 4},   {"vunpckhps", IrOp::PackedUnpackHigh, 4},
            {"vunpcklpd", IrOp::PackedUnpackLow, 8},   {"vunpckhpd", IrOp::PackedUnpackHigh, 8},
        };
        for (const VexUnpackForm& form : kVexUnpack) {
          if (m == form.mnemonic) {
            if (ops.size() != 3 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
                vector_width(ops[1]) != vector_width(ops[0]) ||
                (!is_vector_register(ops[2]) && ops[2].kind != OperandKind::Memory)) {
              return false;
            }
            const std::uint8_t width = vector_width(ops[0]);
            if (is_vector_register(ops[2]) && vector_width(ops[2]) != width) {
              return false;
            }
            const auto source = sse_source(block, instruction, ops[2], width);
            if (!source) {
              return false;
            }
            IrStatement statement = statement_of(
                form.op, IrOperand::register_ref(ops[0].reg, width),
                IrOperand::register_ref(ops[1].reg, width), *source, width, instruction);
            statement.lane_width = form.lane_width;
            push(block, std::move(statement));
            return true;
          }
        }
      }
      // The VEX forms of the G08-T2 remainder slice: the three-operand
      // saturating add/subtract, the low multiplies (pmullw, pmulld), the
      // widening unsigned dword multiply and the compare-to-mask forms,
      // modelled by the same wide statement as their legacy forms, at
      // width 16 (XMM) or 32 (YMM): a YMM destination covers both 128-bit
      // lanes, an XMM one the low lane, whose write zeroes bits 255:128 as
      // VEX.128 requires. The per-lane rules are the legacy ones, widened
      // over the whole value by the interpreter (the packed_*_wide helpers
      // take the total byte count).
      {
        struct VexRemainderForm {
          const char* mnemonic;
          IrOp op;
          std::uint8_t lane_width;
        };
        static const VexRemainderForm kVexRemainder[] = {
            {"vpaddsb", IrOp::SaturatingAddSigned, 1},
            {"vpaddsw", IrOp::SaturatingAddSigned, 2},
            {"vpaddusb", IrOp::SaturatingAddUnsigned, 1},
            {"vpaddusw", IrOp::SaturatingAddUnsigned, 2},
            {"vpsubsb", IrOp::SaturatingSubSigned, 1},
            {"vpsubsw", IrOp::SaturatingSubSigned, 2},
            {"vpsubusb", IrOp::SaturatingSubUnsigned, 1},
            {"vpsubusw", IrOp::SaturatingSubUnsigned, 2},
            {"vpmullw", IrOp::Mul, 2},
            {"vpmulld", IrOp::Mul, 4},
            {"vpmuludq", IrOp::MultiplyUnsignedDwords, 4},
            {"vpcmpeqb", IrOp::CompareEqualMask, 1},
            {"vpcmpeqw", IrOp::CompareEqualMask, 2},
            {"vpcmpeqd", IrOp::CompareEqualMask, 4},
            {"vpcmpeqq", IrOp::CompareEqualMask, 8},
            {"vpmulhw", IrOp::MultiplyHighSigned, 2},
            {"vpmulhuw", IrOp::MultiplyHighUnsigned, 2},
            {"vpmaddwd", IrOp::MultiplyAddAdjacent, 2},
            {"vphaddw", IrOp::PackedHorizontalAdd, 2},
            {"vphaddd", IrOp::PackedHorizontalAdd, 4},
            {"vphsubw", IrOp::PackedHorizontalSub, 2},
            {"vphsubd", IrOp::PackedHorizontalSub, 4},
        };
        const VexRemainderForm* vex_remainder = nullptr;
        for (const VexRemainderForm& form : kVexRemainder) {
          if (m == form.mnemonic) {
            vex_remainder = &form;
            break;
          }
        }
        if (vex_remainder != nullptr) {
          if (ops.size() != 3 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
              vector_width(ops[1]) != vector_width(ops[0])) {
            return false;
          }
          const std::uint8_t width = vector_width(ops[0]);
          const auto source = sse_source(block, instruction, ops[2], width);
          if (!source) {
            return false;
          }
          IrStatement statement =
              statement_of(vex_remainder->op, IrOperand::register_ref(ops[0].reg, width),
                           IrOperand::register_ref(ops[1].reg, width), *source, width, instruction);
          statement.lane_width = vex_remainder->lane_width;
          push(block, std::move(statement));
          return true;
        }
      }
      // VEX word shuffles (vpshuflw/vpshufhw), two-operand FP shuffles
      // (vshufps/vshufpd) and scalar broadcasts (vpbroadcast*, vbroadcastss/sd).
      if (m == "vpshuflw" || m == "vpshufhw") {
        if (ops.size() != 3 || !is_vector_register(ops[0]) ||
            (!is_vector_register(ops[1]) && ops[1].kind != OperandKind::Memory) ||
            ops[2].kind != OperandKind::Immediate) {
          return false;
        }
        const std::uint8_t width = vector_width(ops[0]);
        if (is_vector_register(ops[1]) && vector_width(ops[1]) != width) {
          return false;
        }
        const auto source = sse_source(block, instruction, ops[1], width);
        if (!source) {
          return false;
        }
        const IrOperand order =
            IrOperand::constant_value(static_cast<std::uint64_t>(ops[2].immediate) & 0xffU, 1);
        const IrOp op =
            m == "vpshuflw" ? IrOp::PackedShuffleLowWords : IrOp::PackedShuffleHighWords;
        IrStatement statement = statement_of(op, IrOperand::register_ref(ops[0].reg, width),
                                             *source, order, width, instruction);
        statement.lane_width = 2;
        push(block, std::move(statement));
        return true;
      }
      if (m == "vshufps" || m == "vshufpd") {
        if (ops.size() != 4 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
            vector_width(ops[1]) != vector_width(ops[0]) ||
            (!is_vector_register(ops[2]) && ops[2].kind != OperandKind::Memory) ||
            ops[3].kind != OperandKind::Immediate) {
          return false;
        }
        const std::uint8_t width = vector_width(ops[0]);
        if (is_vector_register(ops[2]) && vector_width(ops[2]) != width) {
          return false;
        }
        const auto source = sse_source(block, instruction, ops[2], width);
        if (!source) {
          return false;
        }
        IrStatement statement =
            statement_of(IrOp::PackedShuffleTwo, IrOperand::register_ref(ops[0].reg, width),
                         IrOperand::register_ref(ops[1].reg, width), *source, width, instruction);
        statement.c =
            IrOperand::constant_value(static_cast<std::uint64_t>(ops[3].immediate) & 0xffU, 1);
        statement.lane_width = m == "vshufps" ? 4 : 8;
        push(block, std::move(statement));
        return true;
      }
      {
        struct VexBroadcastForm {
          const char* mnemonic;
          std::uint8_t lane_width;
          bool ymm_only;
        };
        static const VexBroadcastForm kVexBroadcast[] = {
            {"vpbroadcastb", 1, false}, {"vpbroadcastw", 2, false}, {"vpbroadcastd", 4, false},
            {"vpbroadcastq", 8, false}, {"vbroadcastss", 4, false}, {"vbroadcastsd", 8, true},
        };
        for (const VexBroadcastForm& form : kVexBroadcast) {
          if (m == form.mnemonic) {
            if (ops.size() != 2 || !is_vector_register(ops[0]) ||
                (!is_xmm(ops[1]) && ops[1].kind != OperandKind::Memory)) {
              return false;
            }
            const std::uint8_t width = vector_width(ops[0]);
            if (form.ymm_only && width != 32) {
              return false;
            }
            const auto source = sse_source(block, instruction, ops[1], form.lane_width);
            if (!source) {
              return false;
            }
            IrStatement statement =
                statement_of(IrOp::PackedBroadcast, IrOperand::register_ref(ops[0].reg, width),
                             *source, IrOperand::none(), width, instruction);
            statement.lane_width = form.lane_width;
            push(block, std::move(statement));
            return true;
          }
        }
      }
      // The VEX integer and FP bitwise logicals: dest = src1 OP src2 on the
      // whole value, one wide statement at width 16 or 32. The bitwise rule
      // is its own per-bit rule at every width; the wide And/Or/Xor/AndNot
      // cases of the interpreter apply it quarter by quarter.
      if (m == "vpand" || m == "vpor" || m == "vpxor" || m == "vpandn" || m == "vandps" ||
          m == "vandpd" || m == "vorps" || m == "vorpd" || m == "vxorps" || m == "vxorpd" ||
          m == "vandnps" || m == "vandnpd") {
        if (ops.size() != 3 || !is_vector_register(ops[0]) || !is_vector_register(ops[1]) ||
            vector_width(ops[1]) != vector_width(ops[0])) {
          return false;
        }
        const std::uint8_t width = vector_width(ops[0]);
        if (is_vector_register(ops[2]) && vector_width(ops[2]) != width) {
          return false;
        }
        const auto source = sse_source(block, instruction, ops[2], width);
        if (!source) {
          return false;
        }
        const IrOp op = (m == "vpand" || m == "vandps" || m == "vandpd")   ? IrOp::And
                        : (m == "vpor" || m == "vorps" || m == "vorpd")    ? IrOp::Or
                        : (m == "vpxor" || m == "vxorps" || m == "vxorpd") ? IrOp::Xor
                                                                           : IrOp::AndNot;
        push(block,
             statement_of(op, IrOperand::register_ref(ops[0].reg, width),
                          IrOperand::register_ref(ops[1].reg, width), *source, width, instruction));
        return true;
      }
      return false;  // every other VEX form stays Unsupported
    }
    const bool single = m.size() >= 2 && m.compare(m.size() - 2, 2, "ss") == 0;

    // Arithmetic and square root: dest = dest OP source (sqrt: dest = sqrt(source)).
    static const char* const kBinary[] = {"addss", "addsd", "subss", "subsd",
                                          "mulss", "mulsd", "divss", "divsd"};
    const bool binary = std::find(std::begin(kBinary), std::end(kBinary), m) != std::end(kBinary);
    if (binary || m == "sqrtss" || m == "sqrtsd") {
      const std::uint8_t width = single ? 4 : 8;
      if (!is_xmm(ops[0])) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], width, /*as_float=*/true);
      if (!source) {
        return false;
      }
      IrOp op = IrOp::FSqrt;
      if (m.rfind("add", 0) == 0) op = IrOp::FAdd;
      if (m.rfind("sub", 0) == 0) op = IrOp::FSub;
      if (m.rfind("mul", 0) == 0) op = IrOp::FMul;
      if (m.rfind("div", 0) == 0) op = IrOp::FDiv;
      IrStatement statement =
          statement_of(op, IrOperand::none(), IrOperand::register_ref(ops[0].reg, width),
                       binary ? *source : IrOperand::none(), width, instruction);
      if (op == IrOp::FSqrt) {
        statement.a = *source;
      }
      statement.float_model = IrFloatModel::X86;
      mark_rounding_dependent();
      write_xmm_scalar(block, instruction, std::move(statement), width, ops[0].reg);
      return true;
    }

    // Packed single and double arithmetic (G08-T1; whole 16-byte values since
    // G08-T3 stage 3): addps/addpd and their sub, mul and div forms lift to one
    // width-16 statement whose lane width is 4 for the single forms (four
    // float lanes) and 8 for the double forms (two double lanes). The
    // interpreter applies the scalar operation per lane with its exact
    // per-lane NaN and rounding rules (fp_binary in eval.cpp, checked against
    // native scalar SSE in G01), which is the G08-T1 lane decomposition
    // evaluated inside one statement, and the MXCSR rounding assumption is
    // the scalar forms' (mark_rounding_dependent). A memory source is loaded
    // whole (one 16-byte load into a temporary) before the destination is
    // written, and a register source that is the destination itself is read
    // whole before it is overwritten.
    static const char* const kPackedBinary[] = {"addps", "addpd", "subps", "subpd",
                                                "mulps", "mulpd", "divps", "divpd"};
    if (std::find(std::begin(kPackedBinary), std::end(kPackedBinary), m) !=
        std::end(kPackedBinary)) {
      if (!is_xmm(ops[0])) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], 16);
      if (!source) {
        return false;
      }
      IrOp op = IrOp::FAdd;
      if (m.rfind("sub", 0) == 0) op = IrOp::FSub;
      if (m.rfind("mul", 0) == 0) op = IrOp::FMul;
      if (m.rfind("div", 0) == 0) op = IrOp::FDiv;
      mark_rounding_dependent();
      const bool packed_single = m.size() >= 2 && m.compare(m.size() - 2, 2, "ps") == 0;
      const IrOperand destination = IrOperand::register_ref(ops[0].reg, 16);
      IrStatement statement = statement_of(op, destination, destination, *source, 16, instruction);
      statement.lane_width = packed_single ? 4 : 8;
      statement.float_model = IrFloatModel::X86;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }

    // Packed integer wrap-around add and subtract (G08-T2; whole 16-byte
    // values since G08-T3 stage 3): paddb/paddw/paddd/paddq and the psub forms
    // lift to one width-16 statement at the lane width. Each lane is the
    // scalar integer operation of the lane width, whose wrap-around modulo
    // 2^(8*width) is exactly the packed lane's wrap (no carry crosses a lane
    // in either), so the lowering is exact with no rounding assumption and,
    // unlike the FP forms above, the function can be Complete. A memory
    // source is loaded whole (one 16-byte load into a temporary) before the
    // destination is written, and a register source that is the destination
    // itself is read whole before it is overwritten. The saturating,
    // multiply and compare-to-mask forms are not this lowering: they lift
    // to their own wide operations in the next block. pshufd and punpck*
    // lower to whole 16-byte statements below.
    static const char* const kPackedIntBinary[] = {"paddb", "paddw", "paddd", "paddq",
                                                   "psubb", "psubw", "psubd", "psubq"};
    if (std::find(std::begin(kPackedIntBinary), std::end(kPackedIntBinary), m) !=
        std::end(kPackedIntBinary)) {
      if (!is_xmm(ops[0])) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], 16);
      if (!source) {
        return false;
      }
      const IrOp op = m[1] == 'a' ? IrOp::Add : IrOp::Sub;
      const std::uint8_t lane_width = m.back() == 'b'   ? 1
                                      : m.back() == 'w' ? 2
                                      : m.back() == 'd' ? 4
                                                        : 8;
      const IrOperand destination = IrOperand::register_ref(ops[0].reg, 16);
      IrStatement statement = statement_of(op, destination, destination, *source, 16, instruction);
      statement.lane_width = lane_width;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }

    // Packed saturating arithmetic, multiplies and compare-to-mask
    // (G08-T2 remainder slice): legacy SSE2 forms (pmulld and pcmpeqq are
    // SSE4.1, the horizontal forms SSSE3) lift
    // to one width-16 statement at the lane width their own semantics
    // state, like the wrap-around forms above but with their own IR
    // operations where the lane operation is not the scalar one:
    // paddsb/paddsw and psubsb/psubsw clamp each signed lane, the
    // paddusb/paddusw and psubusb/psubusw forms clamp unsigned; pmullw
    // and pmulld keep the low bits of each lane product (the scalar `Mul`
    // of the lane width, masked per lane, is exactly that, signedness
    // aside); pmuludq widens the even 32-bit lanes' unsigned products to
    // 64 bits; pcmpeqb/pcmpeqw/pcmpeqd/pcmpeqq write an all-ones mask lane
    // per equal lane; pmulhw/pmulhuw keep the signed or unsigned high half
    // of each 16-bit product; pmaddwd sums adjacent signed 16-bit products
    // into 32-bit lanes (wrapping); phaddw/phaddd and phsubw/phsubd pair
    // adjacent lanes within each 128-bit lane of each operand; pandn is
    // ~destination & source. None of these is the wrap-around lowering,
    // and none needs a rounding assumption, so the functions can be
    // Complete. A
    // memory source is loaded whole (one 16-byte load into a temporary)
    // before the destination is written, and a register source that is
    // the destination itself is read whole before it is overwritten.
    struct PackedRemainderForm {
      const char* mnemonic;
      IrOp op;
      std::uint8_t lane_width;
    };
    static const PackedRemainderForm kPackedRemainder[] = {
        {"paddsb", IrOp::SaturatingAddSigned, 1},
        {"paddsw", IrOp::SaturatingAddSigned, 2},
        {"paddusb", IrOp::SaturatingAddUnsigned, 1},
        {"paddusw", IrOp::SaturatingAddUnsigned, 2},
        {"psubsb", IrOp::SaturatingSubSigned, 1},
        {"psubsw", IrOp::SaturatingSubSigned, 2},
        {"psubusb", IrOp::SaturatingSubUnsigned, 1},
        {"psubusw", IrOp::SaturatingSubUnsigned, 2},
        {"pmullw", IrOp::Mul, 2},
        {"pmulld", IrOp::Mul, 4},
        {"pmuludq", IrOp::MultiplyUnsignedDwords, 4},
        {"pcmpeqb", IrOp::CompareEqualMask, 1},
        {"pcmpeqw", IrOp::CompareEqualMask, 2},
        {"pcmpeqd", IrOp::CompareEqualMask, 4},
        {"pcmpeqq", IrOp::CompareEqualMask, 8},
        {"pmulhw", IrOp::MultiplyHighSigned, 2},
        {"pmulhuw", IrOp::MultiplyHighUnsigned, 2},
        {"pmaddwd", IrOp::MultiplyAddAdjacent, 2},
        {"phaddw", IrOp::PackedHorizontalAdd, 2},
        {"phaddd", IrOp::PackedHorizontalAdd, 4},
        {"phsubw", IrOp::PackedHorizontalSub, 2},
        {"phsubd", IrOp::PackedHorizontalSub, 4},
        {"pandn", IrOp::AndNot, 0},
    };
    const PackedRemainderForm* remainder_form = nullptr;
    for (const PackedRemainderForm& form : kPackedRemainder) {
      if (m == form.mnemonic) {
        remainder_form = &form;
        break;
      }
    }
    if (remainder_form != nullptr) {
      if (!is_xmm(ops[0])) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], 16);
      if (!source) {
        return false;
      }
      const IrOperand destination = IrOperand::register_ref(ops[0].reg, 16);
      IrStatement statement =
          statement_of(remainder_form->op, destination, destination, *source, 16, instruction);
      statement.lane_width = remainder_form->lane_width;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }
    // Packed shifts and the pshufb byte shuffle (G08-T2 shifts slice):
    // legacy SSE2/SSSE3 forms lift to one width-16 statement. The per-lane
    // shifts take their count from an immediate operand or from the low
    // 64 bits of a 128-bit XMM register or memory source operand (there
    // is no GP-register count encoding for these forms); the interpreter
    // applies the unmasked count per lane (zero or sign fill past the
    // lane width). The byte shifts psrldq/pslldq take an immediate byte
    // count only, at lane width 16. pshufb takes a register or memory
    // index operand. There is no psraq encoding, so none is modelled;
    // the MMX register forms (no 66 prefix) stay Unsupported, as every
    // other MMX form does, because the destination is not an XMM register.
    struct PackedShiftForm {
      const char* mnemonic;
      IrOp op;
      std::uint8_t lane_width;
      bool byte_shift;
    };
    static const PackedShiftForm kPackedShifts[] = {
        {"psrlw", IrOp::PackedShiftRightLogical, 2, false},
        {"psraw", IrOp::PackedShiftRightArithmetic, 2, false},
        {"psllw", IrOp::PackedShiftLeft, 2, false},
        {"psrld", IrOp::PackedShiftRightLogical, 4, false},
        {"psrad", IrOp::PackedShiftRightArithmetic, 4, false},
        {"pslld", IrOp::PackedShiftLeft, 4, false},
        {"psrlq", IrOp::PackedShiftRightLogical, 8, false},
        {"psllq", IrOp::PackedShiftLeft, 8, false},
        {"psrldq", IrOp::PackedByteShiftRightLogical, 16, true},
        {"pslldq", IrOp::PackedByteShiftLeft, 16, true},
    };
    const PackedShiftForm* shift_form = nullptr;
    for (const PackedShiftForm& form : kPackedShifts) {
      if (m == form.mnemonic) {
        shift_form = &form;
        break;
      }
    }
    if (shift_form != nullptr) {
      if (!is_xmm(ops[0])) {
        return false;
      }
      IrOperand count;
      if (ops[1].kind == OperandKind::Immediate) {
        count = IrOperand::constant_value(static_cast<std::uint64_t>(ops[1].immediate) & 0xffU, 1);
      } else {
        if (shift_form->byte_shift) {
          return false;
        }
        if (is_vector_register(ops[1]) && !is_xmm(ops[1])) {
          return false;
        }
        const auto source = sse_source(block, instruction, ops[1], 16);
        if (!source) {
          return false;
        }
        count = *source;
      }
      const IrOperand destination = IrOperand::register_ref(ops[0].reg, 16);
      IrStatement statement =
          statement_of(shift_form->op, destination, destination, count, 16, instruction);
      statement.lane_width = shift_form->lane_width;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }
    if (m == "pshufb") {
      if (!is_xmm(ops[0]) || (is_vector_register(ops[1]) && !is_xmm(ops[1]))) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], 16);
      if (!source) {
        return false;
      }
      const IrOperand destination = IrOperand::register_ref(ops[0].reg, 16);
      IrStatement statement = statement_of(IrOp::PackedShuffleBytes, destination, destination,
                                           *source, 16, instruction);
      statement.lane_width = 1;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }
    // Legacy SSE2 dword shuffle (pshufd) and low/high interleaves
    // (punpcklbw/wd/dq/qdq, punpckhbw/wd/dq/qdq): whole 16-byte statements
    // that preserve bits 255:128 of the destination register. pshufd ignores
    // the prior low 128 bits of its destination and reads `ops[1]` (register
    // or 16-byte memory operand) whole before writing `ops[0]`. MMX forms
    // (non-XMM operands) stay Unsupported.
    if (m == "pshufd") {
      if (ops.size() != 3 || !is_xmm(ops[0]) ||
          (!is_xmm(ops[1]) && ops[1].kind != OperandKind::Memory) ||
          ops[2].kind != OperandKind::Immediate) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], 16);
      if (!source) {
        return false;
      }
      const IrOperand order =
          IrOperand::constant_value(static_cast<std::uint64_t>(ops[2].immediate) & 0xffU, 1);
      IrStatement statement =
          statement_of(IrOp::PackedShuffleDwords, IrOperand::register_ref(ops[0].reg, 16), *source,
                       order, 16, instruction);
      statement.lane_width = 4;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }
    if (m == "pshuflw" || m == "pshufhw") {
      if (ops.size() != 3 || !is_xmm(ops[0]) ||
          (!is_xmm(ops[1]) && ops[1].kind != OperandKind::Memory) ||
          ops[2].kind != OperandKind::Immediate) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], 16);
      if (!source) {
        return false;
      }
      const IrOperand order =
          IrOperand::constant_value(static_cast<std::uint64_t>(ops[2].immediate) & 0xffU, 1);
      const IrOp op = m == "pshuflw" ? IrOp::PackedShuffleLowWords : IrOp::PackedShuffleHighWords;
      IrStatement statement = statement_of(op, IrOperand::register_ref(ops[0].reg, 16), *source,
                                           order, 16, instruction);
      statement.lane_width = 2;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }
    if (m == "shufps" || m == "shufpd") {
      if (ops.size() != 3 || !is_xmm(ops[0]) ||
          (!is_xmm(ops[1]) && ops[1].kind != OperandKind::Memory) ||
          ops[2].kind != OperandKind::Immediate) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], 16);
      if (!source) {
        return false;
      }
      const IrOperand destination = IrOperand::register_ref(ops[0].reg, 16);
      IrStatement statement =
          statement_of(IrOp::PackedShuffleTwo, destination, destination, *source, 16, instruction);
      statement.c =
          IrOperand::constant_value(static_cast<std::uint64_t>(ops[2].immediate) & 0xffU, 1);
      statement.lane_width = m == "shufps" ? 4 : 8;
      statement.preserve_upper_lane = true;
      push(block, std::move(statement));
      return true;
    }
    struct PackedUnpackForm {
      const char* mnemonic;
      IrOp op;
      std::uint8_t lane_width;
    };
    static const PackedUnpackForm kPackedUnpack[] = {
        {"punpcklbw", IrOp::PackedUnpackLow, 1},  {"punpcklwd", IrOp::PackedUnpackLow, 2},
        {"punpckldq", IrOp::PackedUnpackLow, 4},  {"punpcklqdq", IrOp::PackedUnpackLow, 8},
        {"punpckhbw", IrOp::PackedUnpackHigh, 1}, {"punpckhwd", IrOp::PackedUnpackHigh, 2},
        {"punpckhdq", IrOp::PackedUnpackHigh, 4}, {"punpckhqdq", IrOp::PackedUnpackHigh, 8},
        {"unpcklps", IrOp::PackedUnpackLow, 4},   {"unpckhps", IrOp::PackedUnpackHigh, 4},
        {"unpcklpd", IrOp::PackedUnpackLow, 8},   {"unpckhpd", IrOp::PackedUnpackHigh, 8},
    };
    for (const PackedUnpackForm& form : kPackedUnpack) {
      if (m == form.mnemonic) {
        if (!is_xmm(ops[0]) || (!is_xmm(ops[1]) && ops[1].kind != OperandKind::Memory)) {
          return false;
        }
        const auto source = sse_source(block, instruction, ops[1], 16);
        if (!source) {
          return false;
        }
        const IrOperand destination = IrOperand::register_ref(ops[0].reg, 16);
        IrStatement statement =
            statement_of(form.op, destination, destination, *source, 16, instruction);
        statement.lane_width = form.lane_width;
        statement.preserve_upper_lane = true;
        push(block, std::move(statement));
        return true;
      }
    }
    // Scalar moves. The register form keeps the bits the instruction does not write.
    if (m == "movss" || m == "movsd") {
      const std::uint8_t width = single ? 4 : 8;
      if (is_xmm(ops[0]) && is_xmm(ops[1])) {
        if (width == 8) {
          push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, 8),
                                   IrOperand::register_ref(ops[1].reg, 8), IrOperand::none(), 8,
                                   instruction));
        } else {
          const std::uint32_t id = temporary_id();
          push(block, statement_of(IrOp::Assign, temp_operand(id, 4),
                                   IrOperand::register_ref(ops[1].reg, 4), IrOperand::none(), 4,
                                   instruction));
          merge_low_single(block, instruction, id, ops[0].reg);
        }
        return true;
      }
      if (is_xmm(ops[0]) && ops[1].kind == OperandKind::Memory) {
        // A load zeroes the rest of the register, as the architecture does: the low lane
        // gets the loaded value (a single zero-extends within the low lane) and the high
        // lane becomes zero.
        IrOperand address = memory_operand(ops[1], instruction);
        address.width = width;
        push(block, statement_of(IrOp::Load, IrOperand::register_ref(ops[0].reg, width), address,
                                 IrOperand::none(), width, instruction));
        push(block,
             statement_of(IrOp::Assign, IrOperand::register_ref(high_lane(ops[0].reg), 8),
                          IrOperand::constant_value(0, 8), IrOperand::none(), 8, instruction));
        return true;
      }
      if (ops[0].kind == OperandKind::Memory && is_xmm(ops[1])) {
        IrOperand address = memory_operand(ops[0], instruction);
        address.width = width;
        push(block, statement_of(IrOp::Store, IrOperand::none(), address,
                                 IrOperand::register_ref(ops[1].reg, width), width, instruction));
        return true;
      }
      return false;
    }
    // Packed moves (G08-T1, integer forms G08-T2; whole 16-byte values since
    // G08-T3 stage 3): movaps/movapd/movups/movupd and movdqa/movdqu copy all
    // 128 bits as one width-16 assign, load or store (one 16-byte memory
    // access, as modelled since stage 1). Only the forms the instruction
    // encodes (XMM register and 128-bit memory) are modelled. The
    // A whole-width store of an unwritten vector argument is sound since
    // G08-T3 stage 4: the evaluator seeds vector arguments whole.
    if (m == "movaps" || m == "movapd" || m == "movups" || m == "movupd" || m == "movdqa" ||
        m == "movdqu") {
      if (is_xmm(ops[0]) && is_xmm(ops[1])) {
        IrStatement statement = statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, 16),
                                             IrOperand::register_ref(ops[1].reg, 16),
                                             IrOperand::none(), 16, instruction);
        statement.preserve_upper_lane = true;
        push(block, std::move(statement));
        return true;
      }
      if (is_xmm(ops[0]) && ops[1].kind == OperandKind::Memory) {
        IrOperand address = memory_operand(ops[1], instruction);
        address.width = 16;
        IrStatement statement = statement_of(IrOp::Load, IrOperand::register_ref(ops[0].reg, 16),
                                             address, IrOperand::none(), 16, instruction);
        statement.preserve_upper_lane = true;
        push(block, std::move(statement));
        return true;
      }
      if (ops[0].kind == OperandKind::Memory && is_xmm(ops[1])) {
        IrOperand address = memory_operand(ops[0], instruction);
        address.width = 16;
        push(block, statement_of(IrOp::Store, IrOperand::none(), address,
                                 IrOperand::register_ref(ops[1].reg, 16), 16, instruction));
        return true;
      }
      return false;
    }

    // Lane moves (the MSVC CI fix): movq and movd between an XMM register and a
    // 64/32-bit memory operand or GP register, the movlps/movhps and
    // movlpd/movhpd memory forms, and the movlhps/movhlps register forms.
    // MSVC lowers a 128-bit intrinsics copy at /Od to movq loads and
    // stores of each half, which GCC/Clang instead emit as movups/movdqu.
    // Semantics per lane: a movq load (xmm <- m64/r64) sets the low lane and
    // zeroes the high lane; a movd load (xmm <- m32/r32) sets the low 32 bits
    // and zeroes bits 127:32; movlps/movlpd load the low 64 bits keeping the
    // high lane, movhps/movhpd load into the high lane keeping the low.
    // Stores write the named lane only (movq/movd the low 64/32 bits,
    // movlps/movlpd the low lane, movhps/movhpd the high lane). A
    // movhps/movhpd store reads the high lane, so the packed-store guard
    // (note_high_lane_read) applies to it, as for the packed moves above;
    // the low-lane stores read no high lane.
    if (m == "movq" || m == "movd" || m == "movlps" || m == "movhps" || m == "movlpd" ||
        m == "movhpd" || m == "movlhps" || m == "movhlps") {
      const bool low_half = m == "movlps" || m == "movlpd";
      const bool high_half = m == "movhps" || m == "movhpd";
      if (m == "movlhps" || m == "movhlps") {
        // Register-only half exchanges: movlhps moves the source's low lane
        // into the destination's high lane, movhlps its high lane into the
        // destination's low lane, the other lane kept.
        if (!is_xmm(ops[0]) || !is_xmm(ops[1])) {
          return false;
        }
        push(block,
             statement_of(
                 IrOp::Assign,
                 IrOperand::register_ref(m == "movlhps" ? high_lane(ops[0].reg) : ops[0].reg, 8),
                 IrOperand::register_ref(m == "movlhps" ? ops[1].reg : high_lane(ops[1].reg), 8),
                 IrOperand::none(), 8, instruction));
        return true;
      }
      const bool quad = m == "movq";
      const std::uint8_t width = m == "movd" ? 4 : 8;
      if (is_xmm(ops[0])) {
        std::optional<IrOperand> source;
        if (ops[1].kind == OperandKind::Memory) {
          source = sse_source(block, instruction, ops[1], width);
        } else if (ops[1].kind == OperandKind::Register && !is_xmm(ops[1]) &&
                   (quad || m == "movd") && register_width(ops[1].reg) == width) {
          source = IrOperand::register_ref(ops[1].reg, width);
        }
        if (!source) {
          return false;
        }
        if (low_half) {
          push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, 8), *source,
                                   IrOperand::none(), 8, instruction));
          return true;
        }
        if (high_half) {
          push(block, statement_of(IrOp::Assign, IrOperand::register_ref(high_lane(ops[0].reg), 8),
                                   *source, IrOperand::none(), 8, instruction));
          return true;
        }
        if (width == 8) {
          push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, 8), *source,
                                   IrOperand::none(), 8, instruction));
        } else {
          const std::uint32_t widened = temporary_id();
          push(block, statement_of(IrOp::ZeroExtend, temp_operand(widened, 8), *source,
                                   IrOperand::none(), 8, instruction));
          push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, 8),
                                   temp_operand(widened, 8), IrOperand::none(), 8, instruction));
        }
        push(block,
             statement_of(IrOp::Assign, IrOperand::register_ref(high_lane(ops[0].reg), 8),
                          IrOperand::constant_value(0, 8), IrOperand::none(), 8, instruction));
        return true;
      }
      if (is_xmm(ops[1])) {
        IrOperand value = IrOperand::register_ref(ops[1].reg, width);
        if (high_half) {
          note_high_lane_read(block, ops[1].reg);
          value = IrOperand::register_ref(high_lane(ops[1].reg), 8);
        }
        if (ops[0].kind == OperandKind::Memory) {
          IrOperand address = memory_operand(ops[0], instruction);
          address.width = width;
          push(block,
               statement_of(IrOp::Store, IrOperand::none(), address, value, width, instruction));
          return true;
        }
        if (ops[0].kind == OperandKind::Register && !is_xmm(ops[0]) && (quad || m == "movd") &&
            register_width(ops[0].reg) == width) {
          push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, width), value,
                                   IrOperand::none(), width, instruction));
          return true;
        }
      }
      return false;
    }

    // Conversions between integers and floats.
    if (m == "cvtsi2ss" || m == "cvtsi2sd") {
      mark_rounding_dependent();
      if (!is_xmm(ops[0])) {
        return false;
      }
      const std::uint8_t width = single ? 4 : 8;
      std::uint8_t integer_width = 0;
      std::optional<IrOperand> source;
      if (ops[1].kind == OperandKind::Register) {
        integer_width = register_width(ops[1].reg);
        source = IrOperand::register_ref(ops[1].reg, integer_width);
      } else if (ops[1].kind == OperandKind::Memory) {
        integer_width = ops[1].size;
        if (integer_width == 4 || integer_width == 8) {
          source = sse_source(block, instruction, ops[1], integer_width);
        }
      }
      if (!source || (integer_width != 4 && integer_width != 8)) {
        return false;
      }
      write_xmm_scalar(block, instruction,
                       statement_of(IrOp::IntToFloat, IrOperand::none(), *source, IrOperand::none(),
                                    width, instruction),
                       width, ops[0].reg);
      return true;
    }
    if (m == "cvttss2si" || m == "cvttsd2si") {
      if (ops[0].kind != OperandKind::Register) {
        return false;
      }
      const std::uint8_t integer_width = register_width(ops[0].reg);
      const std::uint8_t width = m == "cvttss2si" ? 4 : 8;
      if (integer_width != 4 && integer_width != 8) {
        return false;
      }
      const auto source = sse_source(block, instruction, ops[1], width, /*as_float=*/true);
      if (!source) {
        return false;
      }
      IrStatement statement =
          statement_of(IrOp::FloatToInt, IrOperand::register_ref(ops[0].reg, integer_width),
                       *source, IrOperand::none(), integer_width, instruction);
      statement.float_model = IrFloatModel::X86;
      push(block, std::move(statement));
      return true;
    }
    if (m == "cvtss2sd" || m == "cvtsd2ss") {
      if (!is_xmm(ops[0])) {
        return false;
      }
      const bool widen = m == "cvtss2sd";
      const auto source = sse_source(block, instruction, ops[1], widen ? 4 : 8, /*as_float=*/true);
      if (!source) {
        return false;
      }
      write_xmm_scalar(
          block, instruction,
          statement_of(widen ? IrOp::FloatExtend : IrOp::FloatTruncate, IrOperand::none(), *source,
                       IrOperand::none(), widen ? 8 : 4, instruction),
          widen ? 8 : 4, ops[0].reg);
      return true;
    }

    // Comparisons set the flags as ucomis* and comis* do.
    if (is_sse_compare(m)) {
      if (!is_xmm(ops[0])) {
        return false;
      }
      const std::uint8_t width = single ? 4 : 8;
      const auto source = sse_source(block, instruction, ops[1], width, /*as_float=*/true);
      if (!source) {
        return false;
      }
      IrStatement statement =
          statement_of(IrOp::FCompare, IrOperand::none(),
                       IrOperand::register_ref(ops[0].reg, width), *source, width, instruction);
      statement.float_model = IrFloatModel::X86;
      push(block, std::move(statement));
      return true;
    }

    // Zeroing idioms: xorps x, x and pxor x, x set both lanes to zero.
    if ((m == "xorps" || m == "xorpd" || m == "pxor") && is_xmm(ops[0]) && is_xmm(ops[1]) &&
        ops[0].reg == ops[1].reg) {
      push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, 8),
                               IrOperand::constant_value(0, 8), IrOperand::none(), 8, instruction));
      push(block, statement_of(IrOp::Assign, IrOperand::register_ref(high_lane(ops[0].reg), 8),
                               IrOperand::constant_value(0, 8), IrOperand::none(), 8, instruction));
      return true;
    }

    // cmpltsd x, y: the low lane of x becomes all ones when x < y and zero otherwise, and an
    // unordered comparison is false. The flags of ucomisd y, x say y > x, which is false when the
    // operands are unordered, so the mask is the "above" condition over them. The high lane is
    // kept. cmpltsd does not change the flags, but the flags of the compare above replace them in
    // the IR, so they are not kept (see preserves_flags).
    if (m == "cmpltsd" && is_xmm(ops[0]) && is_xmm(ops[1])) {
      IrStatement compare =
          statement_of(IrOp::FCompare, IrOperand::none(), IrOperand::register_ref(ops[1].reg, 8),
                       IrOperand::register_ref(ops[0].reg, 8), 8, instruction);
      compare.float_model = IrFloatModel::X86;
      push(block, std::move(compare));
      const std::uint32_t mask = temporary_id();
      push(block, statement_of(IrOp::Assign, temp_operand(mask, 8), IrOperand::constant_value(0, 8),
                               IrOperand::none(), 8, instruction));
      IrStatement select;
      select.op = IrOp::CondAssign;
      select.condition = IrCondition::UnsignedGreater;
      select.dest = temp_operand(mask, 8);
      select.a = IrOperand::constant_value(~0ULL, 8);
      select.width = 8;
      select.source_address = instruction.address;
      push(block, std::move(select));
      push(block, statement_of(IrOp::Assign, IrOperand::register_ref(ops[0].reg, 8),
                               temp_operand(mask, 8), IrOperand::none(), 8, instruction));
      return true;
    }

    // Packed logical operations. Each 64-bit half is combined with the
    // same half of the source, so both halves are modelled (the bitwise
    // operation is its own per-lane rule at any width). andn is
    // ~dest & source. The FP forms keep their register-only modelling;
    // the integer forms pand/por/pxor also take a 128-bit memory source
    // (G08-T2 remainder), read by packed_halves into temporaries before
    // either destination half is written, exactly as the packed
    // arithmetic above reads a memory source whole.
    const bool logical = m == "andps" || m == "andpd" || m == "andnps" || m == "andnpd" ||
                         m == "orps" || m == "orpd" || m == "xorps" || m == "xorpd" ||
                         m == "pxor" || m == "pand" || m == "por";
    const bool integer_logical = m == "pand" || m == "por" || m == "pxor";
    if (logical && is_xmm(ops[0]) &&
        (is_xmm(ops[1]) || (integer_logical && ops[1].kind == OperandKind::Memory))) {
      const auto halves = packed_halves(block, instruction, ops[1]);
      if (!halves) {
        return false;
      }
      const bool negate = m == "andnps" || m == "andnpd";
      // pand/por start with 'p', so the first letter alone does not name
      // the operation (pxor is the fallthrough xor).
      const IrOp op = (m.rfind("and", 0) == 0 || m == "pand")
                          ? IrOp::And
                          : ((m.rfind("or", 0) == 0 || m == "por") ? IrOp::Or : IrOp::Xor);
      for (const bool high : {false, true}) {
        const std::string destination = high ? high_lane(ops[0].reg) : ops[0].reg;
        IrOperand left = IrOperand::register_ref(destination, 8);
        if (negate) {
          const std::uint32_t id = temporary_id();
          push(block, statement_of(IrOp::Xor, temp_operand(id, 8), left,
                                   IrOperand::constant_value(~0ULL, 8), 8, instruction));
          left = temp_operand(id, 8);
        }
        push(block, statement_of(op, IrOperand::register_ref(destination, 8), left,
                                 high ? halves->second : halves->first, 8, instruction));
      }
      return true;
    }
    return false;
  }

  void lift_compare(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 2) {
      unsupported(block, instruction);
      return;
    }
    IrStatement statement;
    statement.op = IrOp::Compare;
    statement.a = to_ir_operand(operands[0], instruction, pointer_width);
    statement.b = to_ir_operand(operands[1], instruction, pointer_width);
    statement.condition = IrCondition::Equal;
    statement.width = statement.a.width;
    statement.source_address = instruction.address;
    push(block, std::move(statement));
  }

  void lift_test(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 2) {
      unsupported(block, instruction);
      return;
    }
    IrStatement statement;
    statement.op = IrOp::Test;
    statement.a = to_ir_operand(operands[0], instruction, pointer_width);
    statement.b = to_ir_operand(operands[1], instruction, pointer_width);
    statement.width = statement.a.width;
    statement.source_address = instruction.address;
    push(block, std::move(statement));
  }

  void lift_push(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 1) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand source = to_ir_operand(operands[0], instruction, pointer_width);
    if (source.kind == IrOperandKind::None) {
      // An operand this lifter cannot model would produce malformed IR.
      unsupported(block, instruction);
      return;
    }
    // The source is read before the push changes the stack pointer. A memory source addressed
    // through it would be read at the decremented value if it were stored after the decrement:
    // read it into a temporary first, in the state the instruction reads it in.
    IrOperand stored = source;
    const std::string stack_family = internal::register_family(stack_pointer);
    if (source.kind == IrOperandKind::Memory &&
        ((!source.reg.empty() && internal::register_family(source.reg) == stack_family) ||
         (!source.index.empty() && internal::register_family(source.index) == stack_family))) {
      const std::uint32_t id = temporary_id();
      IrStatement read;
      read.op = IrOp::Assign;
      read.dest = temp_operand(id, pointer_width);
      read.a = source;
      read.width = pointer_width;
      read.source_address = instruction.address;
      push(block, std::move(read));
      stored = temp_operand(id, pointer_width);
    }
    IrStatement decrement;
    decrement.op = IrOp::Sub;
    decrement.dest = IrOperand::register_ref(stack_pointer, pointer_width);
    decrement.a = IrOperand::register_ref(stack_pointer, pointer_width);
    decrement.b = IrOperand::constant_value(pointer_width, pointer_width);
    decrement.width = pointer_width;
    decrement.source_address = instruction.address;
    push(block, std::move(decrement));

    IrOperand slot;
    slot.kind = IrOperandKind::Memory;
    slot.reg = stack_pointer;
    slot.width = pointer_width;
    IrStatement store;
    store.op = IrOp::Store;
    store.a = slot;
    store.b = stored;
    store.width = pointer_width;
    store.source_address = instruction.address;
    push(block, std::move(store));
  }

  void lift_pop(IrBlock& block, const Instruction& instruction) {
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.size() != 1) {
      unsupported(block, instruction);
      return;
    }
    const IrOperand destination = to_ir_operand(operands[0], instruction, pointer_width);
    if (destination.kind != IrOperandKind::Register) {
      // pop with a memory destination would need a load/store pair; model it
      // as unsupported rather than emitting a Load with no register result.
      unsupported(block, instruction);
      return;
    }
    IrOperand slot;
    slot.kind = IrOperandKind::Memory;
    slot.reg = stack_pointer;
    slot.width = pointer_width;
    IrStatement load;
    load.op = IrOp::Load;
    load.dest = destination;
    load.a = slot;
    load.width = pointer_width;
    load.source_address = instruction.address;
    push(block, std::move(load));

    IrStatement increment;
    increment.op = IrOp::Add;
    increment.dest = IrOperand::register_ref(stack_pointer, pointer_width);
    increment.a = IrOperand::register_ref(stack_pointer, pointer_width);
    increment.b = IrOperand::constant_value(pointer_width, pointer_width);
    increment.width = pointer_width;
    increment.source_address = instruction.address;
    push(block, std::move(increment));
  }

  void lift_leave(IrBlock& block, const Instruction& instruction) {
    IrStatement restore_stack;
    restore_stack.op = IrOp::Assign;
    restore_stack.dest = IrOperand::register_ref(stack_pointer, pointer_width);
    restore_stack.a = IrOperand::register_ref(frame_pointer, pointer_width);
    restore_stack.width = pointer_width;
    restore_stack.source_address = instruction.address;
    push(block, std::move(restore_stack));

    IrOperand slot;
    slot.kind = IrOperandKind::Memory;
    slot.reg = stack_pointer;
    slot.width = pointer_width;
    IrStatement load;
    load.op = IrOp::Load;
    load.dest = IrOperand::register_ref(frame_pointer, pointer_width);
    load.a = slot;
    load.width = pointer_width;
    load.source_address = instruction.address;
    push(block, std::move(load));

    IrStatement increment;
    increment.op = IrOp::Add;
    increment.dest = IrOperand::register_ref(stack_pointer, pointer_width);
    increment.a = IrOperand::register_ref(stack_pointer, pointer_width);
    increment.b = IrOperand::constant_value(pointer_width, pointer_width);
    increment.width = pointer_width;
    increment.source_address = instruction.address;
    push(block, std::move(increment));
  }

  /// The summary of the callee of a direct call (G21-T2), when the call resolves (known_callee_of).
  std::optional<KnownCallee> known_callee(const Instruction& instruction) const {
    return known_callee_of(image, analysis, options, instruction);
  }

  void resolve_call_statement(IrStatement& statement, const KnownCallee& callee,
                              std::uint8_t return_address_size) const {
    apply_known_callee(statement, callee, return_register, stack_pointer, return_address_size);
  }

  /// The agreed summary of an indirect call whose targets the analysis proved (G21-T6-S3), if
  /// any. Records why a complete target set gave no signature, as a note.
  std::optional<IndirectCallee> known_indirect(const Instruction& instruction) {
    IndirectCallResolution resolution =
        known_indirect_callee(image, analysis, options, instruction);
    if (!resolution.failure.empty()) {
      note(resolution.failure, "indirect_call_unresolved", instruction.address);
    }
    return std::move(resolution.callee);
  }

  void resolve_indirect_statement(IrStatement& statement, const IndirectCallee& callee,
                                  std::uint8_t return_address_size) const {
    apply_known_callee(statement, callee.summary, return_register, stack_pointer,
                       return_address_size, &callee.targets);
  }

  /// The model of the C function a call target runs (G21-T7); see internal::modelled_libc_call.
  [[nodiscard]] const LibcModel* modelled_call(const IrOperand& target) const {
    return internal::modelled_libc_call(image, analysis, target);
  }

  /// Gives a call statement the C prototype of `model`; see internal::apply_libc_model.
  void resolve_model_call(IrStatement& statement, const LibcModel& model) const {
    internal::apply_libc_model(image, statement, model);
  }

  /// The library prototype of a direct call's target (G22-T4): x86-64 System V only (ELF and
  /// Mach-O; a Windows x64 call passes its arguments in other registers).
  const CallPrototype* library_prototype(const Instruction& instruction) const {
    if (image.architecture != Architecture::X86_64 || image.format == BinaryFormat::Pe ||
        !instruction.direct_target.has_value() || !options.call_prototypes ||
        options.call_prototypes->empty()) {
      return nullptr;
    }
    const auto found = options.call_prototypes->find(instruction.direct_target.value());
    // A prototype names the library it came from: the verifier accepts arguments only from a
    // signature it can name, so one without a source is not used.
    if (found == options.call_prototypes->end() || found->second.source.empty() ||
        found->second.parameter_widths.size() > kSystemVArguments.size()) {
      return nullptr;
    }
    for (const std::uint8_t width : found->second.parameter_widths) {
      if (width == 0 || width > 8) {
        return nullptr;
      }
    }
    return found->second.return_width > 8 ? nullptr : &found->second;
  }

  static constexpr std::array<const char*, 6> kSystemVArguments = {"rdi", "rsi", "rdx",
                                                                   "rcx", "r8",  "r9"};

  /// Gives a call the arguments and result of a library prototype: the System V argument
  /// registers in order, each as wide as its parameter, and rax for a result. An argument register
  /// past the prototype's parameters that this block writes and does not read before the call is
  /// reported as a possible mismatch: the write may be dead code, so it is not taken as an
  /// argument, and the prototype is applied as written.
  void apply_library_prototype(const IrBlock& block, IrStatement& statement,
                               const CallPrototype& prototype) {
    for (std::size_t index = 0; index < prototype.parameter_widths.size(); ++index) {
      statement.call_arguments.push_back(
          IrOperand::register_ref(kSystemVArguments[index], prototype.parameter_widths[index]));
    }
    if (prototype.return_width > 0) {
      statement.dest = IrOperand::register_ref("rax", 8);
    }
    statement.signature_source = prototype.source;
    std::set<std::string> extra;
    for (std::size_t index = prototype.parameter_widths.size(); index < kSystemVArguments.size();
         ++index) {
      extra.insert(kSystemVArguments[index]);
    }
    if (prototype.variadic) {
      add_variadic_arguments(block, statement, prototype);
      return;  // a variadic callee may read any of the argument registers
    }
    std::set<std::string> read_later;
    std::set<std::string> written_later;
    for (std::size_t at = block.statements.size(); at-- > 0;) {
      const IrStatement& earlier = block.statements[at];
      if (earlier.op == IrOp::Call) {
        break;  // a value set before an earlier call is that call's business
      }
      if (earlier.dest.kind == IrOperandKind::Register && !earlier.dest.reg.empty()) {
        const std::string family = internal::register_family(earlier.dest.reg);
        if (extra.contains(family) && !read_later.contains(family) &&
            !written_later.contains(family)) {
          note("possible argument mismatch: " + family + " is written at " +
                   hex_address(earlier.source_address) + " and not read before the call at " +
                   hex_address(statement.source_address) + ", whose prototype has " +
                   std::to_string(prototype.parameter_widths.size()) + " parameter(s)",
               "call_arg_mismatch", statement.source_address);
        }
        written_later.insert(family);
      }
      const auto add_read = [&](const IrOperand& operand) {
        if (operand.kind == IrOperandKind::Register && !operand.reg.empty()) {
          read_later.insert(internal::register_family(operand.reg));
        } else if (operand.kind == IrOperandKind::Memory) {
          if (!operand.reg.empty()) read_later.insert(internal::register_family(operand.reg));
          if (!operand.index.empty()) read_later.insert(internal::register_family(operand.index));
        }
      };
      if (earlier.dest.kind == IrOperandKind::Memory) {
        add_read(earlier.dest);
      }
      add_read(earlier.a);
      add_read(earlier.b);
      add_read(earlier.c);
    }
  }

  /// The arguments of a variadic call, counted from a constant format string (G21-T4). The
  /// prototype gives the fixed parameters; the format, its last fixed parameter, says how many
  /// arguments follow and what they are. Only integer-class arguments are passed: a double
  /// goes in an SSE register (G01), and an argument past the sixth integer register is on the
  /// stack (G21-T3). Whenever the list is not complete, the call keeps what it has and says why.
  void add_variadic_arguments(const IrBlock& block, IrStatement& statement,
                              const CallPrototype& prototype) {
    constexpr std::size_t kMaxFormatBytes = 256;
    const std::string import = import_name_at(analysis, statement.a.constant);
    const bool printf_family = is_printf_family(import);
    const bool scanf_family = is_scanf_family(import);
    if (!printf_family && !scanf_family) {
      mark_partial_once("a variadic call shows its fixed arguments only", "variadic_call",
                        statement.source_address);
      return;
    }
    if (prototype.parameter_widths.empty() || prototype.parameter_widths.back() != 8) {
      mark_partial_once(
          "a variadic call whose last fixed parameter is not a pointer shows its fixed "
          "arguments only",
          "variadic_call", statement.source_address);
      return;
    }
    const std::size_t format_index = prototype.parameter_widths.size() - 1;
    const std::optional<std::uint64_t> address =
        constant_register_value(block, internal::register_family(kSystemVArguments[format_index]));
    if (!address.has_value()) {
      mark_partial_once(
          "a variadic call whose format string is not a constant shows its fixed arguments only",
          "variadic_call", statement.source_address);
      return;
    }
    std::optional<std::string> format;
    if (!options.file_bytes.empty()) {
      format = c_string_at(image, options.file_bytes, *address, kMaxFormatBytes);
    }
    if (!format.has_value()) {
      mark_partial_once(
          "a variadic call whose format string is not readable in the image shows its fixed "
          "arguments only",
          "variadic_call", statement.source_address);
      return;
    }
    const internal::FormatAnalysis parsed = scanf_family ? internal::analyze_scanf_format(*format)
                                                         : internal::analyze_printf_format(*format);
    std::size_t next = prototype.parameter_widths.size();
    for (const internal::FormatArgument& argument : parsed.arguments) {
      if (argument.cls != internal::FormatArgumentClass::Integer) {
        mark_partial_once(
            "a variadic call with a floating-point argument shows its integer arguments only",
            "variadic_call", statement.source_address);
        return;
      }
      if (next >= kSystemVArguments.size()) {
        mark_partial_once("a variadic call with a stack argument shows its register arguments only",
                          "variadic_call", statement.source_address);
        return;
      }
      statement.call_arguments.push_back(
          IrOperand::register_ref(kSystemVArguments[next], argument.width));
      ++next;
    }
    if (!parsed.known) {
      mark_partial_once(
          "a variadic call shows the arguments of its format string up to the first not "
          "modelled: " +
              parsed.reason,
          "variadic_call", statement.source_address);
    }
  }

  void lift_call(IrBlock& block, const Instruction& instruction) {
    IrStatement statement;
    statement.op = IrOp::Call;
    statement.width = pointer_width;
    statement.source_address = instruction.address;
    if (instruction.direct_target.has_value()) {
      statement.a = IrOperand::constant_value(instruction.direct_target.value(), pointer_width);
    } else if (!instruction.structured_operands.empty()) {
      statement.a =
          to_ir_operand(instruction.structured_operands.front(), instruction, pointer_width);
    } else {
      statement.a = IrOperand::constant_value(0, pointer_width);
    }
    if (const LibcModel* model = modelled_call(statement.a)) {
      resolve_model_call(statement, *model);
      push(block, std::move(statement));
      return;
    }
    // A call of a bound no-return import with a fixed prototype (G21-T5): its arguments, no
    // result, and nothing after it; the block ends at it.
    if (const auto* prototype = internal::no_return_prototype(image, analysis, statement.a)) {
      internal::apply_no_return_prototype(image, statement, *prototype);
      push(block, std::move(statement));
      return;
    }
    if (const auto callee = known_callee(instruction)) {
      resolve_call_statement(statement, *callee, pointer_width);
      push(block, std::move(statement));
      return;
    }
    // An indirect call whose whole target set the analysis proved (G21-T6-S3): when every target
    // has an agreeing summary, the call carries it and still keeps its indirect operand.
    if (const auto callee = known_indirect(instruction)) {
      resolve_indirect_statement(statement, *callee, pointer_width);
      push(block, std::move(statement));
      return;
    }
    if (const CallPrototype* prototype = library_prototype(instruction)) {
      apply_library_prototype(block, statement, *prototype);
      push(block, std::move(statement));
      // The callee is an import, with no body to run: the oracle cannot execute the call, so the
      // caller is not Complete (G22-T4). The arguments and the result are the prototype's.
      mark_partial_once(
          "a call to an imported function is not executed, so its caller is not verified",
          "import_call_unverified", instruction.address);
      return;
    }
    out.unresolved_calls.push_back(classify_unresolved_call(instruction, statement.a));
    push(block, std::move(statement));
    // The callee's effects on registers and memory are not modelled, so the
    // function cannot be Complete. The call itself stays in the IR.
    mark_partial("outgoing call arguments and return values follow no modelled ABI",
                 "call_args_unknown", instruction.address);
  }

  /// What kind of target a call has that stays without arguments and a result (G21 call census).
  [[nodiscard]] IrUnresolvedCall classify_unresolved_call(const Instruction& instruction,
                                                          const IrOperand& target) {
    return internal::classify_unresolved_call(analysis, instruction, target,
                                              proven_indirect_targets(instruction.address));
  }

  /// The targets the CFG proved for an indirect call at `site` (G24-T7), from its Call edges.
  /// Built once per function, and only when it makes an indirect call.
  const std::vector<std::uint64_t>& proven_indirect_targets(std::uint64_t site) {
    if (!proven_targets_built_) {
      proven_targets_built_ = true;
      std::set<std::uint64_t> sites;
      for (const BasicBlock* block : blocks) {
        for (std::uint32_t i = 0; i < block->instruction_count; ++i) {
          const std::size_t index = static_cast<std::size_t>(block->first_instruction) + i;
          if (index >= analysis.instructions.size()) {
            break;
          }
          const Instruction& instruction = analysis.instructions[index];
          if (instruction.classification == InstructionClass::Call &&
              !instruction.direct_target.has_value()) {
            sites.insert(instruction.address);
          }
        }
      }
      for (const CfgEdge& edge : analysis.cfg.edges) {
        if (edge.kind == CfgEdgeKind::Call && sites.count(edge.from) != 0) {
          proven_targets_[edge.from].push_back(edge.to);
        }
      }
      for (auto& [address, targets] : proven_targets_) {
        std::sort(targets.begin(), targets.end());
        targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
      }
    }
    static const std::vector<std::uint64_t> kNone;
    const auto found = proven_targets_.find(site);
    return found == proven_targets_.end() ? kNone : found->second;
  }

  bool proven_targets_built_ = false;
  std::map<std::uint64_t, std::vector<std::uint64_t>> proven_targets_;
};

/// What a returned value is, as the last definition before a return says.
struct ReturnDefinition {
  bool found = false;    // some path defined the return value
  bool unknown = false;  // a path reaches a call, an unmodelled write or the entry
  bool float_value = false;
  std::uint8_t width = 0;
};

ReturnDefinition join(const ReturnDefinition& a, const ReturnDefinition& b) {
  if (!a.found) {
    return b;
  }
  if (!b.found) {
    return a;
  }
  ReturnDefinition out = a;
  if (a.unknown || b.unknown || a.float_value != b.float_value) {
    out.unknown = true;
  } else if (a.width != b.width) {
    // A 4-byte integer write zero-extends into the whole register on x86-64 and AArch64, so it
    // defines the return value as an 8-byte write does: `mov eax, 0` on one path and `mov rax,
    // rdx` on the other return the full register. A narrower write keeps the other bytes, and a
    // floating-point width is part of the value's type, so those widths must match.
    if (a.float_value || a.width < 4 || b.width < 4) {
      out.unknown = true;
    } else {
      out.width = a.width > b.width ? a.width : b.width;
    }
  }
  return out;
}

/// The registers a function returns values in: the integer register and the
/// floating-point register, as register families (rax and xmm0, or x0 and v0).
struct ReturnRegisters {
  std::string integer_family;
  std::string float_family;
  bool aarch64 = false;
};

/// The name the IR uses for the floating-point return register at `width` bytes.
std::string float_return_name(const ReturnRegisters& regs, std::uint8_t width) {
  if (!regs.aarch64) {
    return width == 32 ? "ymm0" : "xmm0";  // a 256-bit result (G08-T3 stage 4)
  }
  if (width == 16) {
    return "v0";
  }
  return width == 4 ? "s0" : "d0";
}

ReturnDefinition unknown_definition() {
  ReturnDefinition out;
  out.found = true;
  out.unknown = true;
  return out;
}

/// Successor blocks of block `index`, from its terminator and fall-through.
std::vector<std::size_t> successors_of(const IrFunction& function, std::size_t index) {
  std::vector<std::size_t> out;
  const IrBlock& block = function.blocks[index];
  bool falls_through = true;
  if (!block.statements.empty()) {
    const IrStatement& last = block.statements.back();
    if (last.op == IrOp::Branch) {
      out.push_back(last.a.block);
      falls_through = false;
    } else if (last.op == IrOp::CondBranch) {
      out.push_back(last.b.block);
    } else if (last.op == IrOp::Switch) {
      out.push_back(last.a.block);
      for (const IrSwitchCase& switch_case : last.switch_cases) {
        out.push_back(switch_case.target_block);
      }
      falls_through = false;
    } else if (last.op == IrOp::Return) {
      falls_through = false;
    }
  }
  if (falls_through && index + 1 < function.blocks.size()) {
    out.push_back(index + 1);
  }
  return out;
}

/// The last definition of rax (any width) or xmm0 among statements [0, end) of
/// `block`. A call or an unmodelled statement may define either, so it is unknown.
std::optional<ReturnDefinition> definition_in_block(const IrBlock& block, std::size_t end,
                                                    const ReturnRegisters& regs) {
  for (std::size_t s = end; s-- > 0;) {
    const IrStatement& statement = block.statements[s];
    // A resolved call (G21) that returns a value defines the integer return register: its result.
    // Any other call, and an unsupported statement, may define either register: unknown.
    if (statement.op == IrOp::Call &&
        (statement.signature_inferred || !statement.call_model.empty() ||
         !statement.signature_source.empty()) &&
        statement.dest.kind == IrOperandKind::Register &&
        internal::register_family(statement.dest.reg) == regs.integer_family) {
      ReturnDefinition out;
      out.found = true;
      out.width = statement.dest.width;
      return out;
    }
    if (statement.op == IrOp::Call || statement.op == IrOp::Unsupported) {
      return unknown_definition();
    }
    if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
      continue;
    }
    const std::string family = internal::register_family(statement.dest.reg);
    const bool integer = family == regs.integer_family;
    if (!integer && family != regs.float_family) {
      continue;
    }
    ReturnDefinition out;
    out.found = true;
    out.float_value = !integer;
    out.width = statement.dest.width != 0 ? statement.dest.width : statement.width;
    return out;
  }
  return std::nullopt;
}

/// The definition that reaches the start of block `index`, over every path back
/// through its predecessors. A path that reaches the function entry without a
/// definition carries an incoming value, which is unknown here. `visited` stops a
/// loop: a block searched already adds nothing, because the search that began there
/// covers its paths.
ReturnDefinition reaching_block_start(const IrFunction& function, std::size_t index,
                                      std::vector<bool>& visited, const ReturnRegisters& regs) {
  if (visited[index]) {
    return {};
  }
  visited[index] = true;
  ReturnDefinition joined;
  if (index == 0) {
    joined = join(joined, unknown_definition());  // the entry itself
  }
  bool has_predecessor = false;
  for (std::size_t p = 0; p < function.blocks.size(); ++p) {
    const auto successors = successors_of(function, p);
    if (std::find(successors.begin(), successors.end(), index) == successors.end()) {
      continue;
    }
    has_predecessor = true;
    const IrBlock& pred = function.blocks[p];
    if (const auto defined = definition_in_block(pred, pred.statements.size(), regs)) {
      joined = join(joined, *defined);
    } else {
      joined = join(joined, reaching_block_start(function, p, visited, regs));
    }
  }
  if (!has_predecessor && index != 0) {
    joined = join(joined, unknown_definition());  // unreachable from the entry
  }
  return joined;
}

/// Which return registers are written along some path to a return. A write is not killed
/// by a later one, so a write to rax and a write to xmm0 on one path make the return
/// channel ambiguous, whichever was written last. Walks back from statement `end` of block
/// `start` over every predecessor, once per block.
struct ReturnClasses {
  bool integer = false;
  bool floating = false;
};

ReturnClasses classes_reaching_return(const IrFunction& function, std::size_t start,
                                      std::size_t end, const ReturnRegisters& regs) {
  ReturnClasses out;
  std::vector<bool> visited(function.blocks.size(), false);
  std::vector<std::pair<std::size_t, std::size_t>> pending{{start, end}};
  while (!pending.empty()) {
    const auto [index, limit] = pending.back();
    pending.pop_back();
    const IrBlock& block = function.blocks[index];
    for (std::size_t s = 0; s < limit && s < block.statements.size(); ++s) {
      const IrStatement& statement = block.statements[s];
      if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
        continue;
      }
      const std::string family = internal::register_family(statement.dest.reg);
      if (family == regs.integer_family) {
        out.integer = true;
      } else if (family == regs.float_family) {
        out.floating = true;
      }
    }
    for (std::size_t p = 0; p < function.blocks.size(); ++p) {
      if (visited[p]) {
        continue;
      }
      const auto successors = successors_of(function, p);
      if (std::find(successors.begin(), successors.end(), index) == successors.end()) {
        continue;
      }
      visited[p] = true;
      pending.emplace_back(p, function.blocks[p].statements.size());
    }
  }
  return out;
}

/// Returns that carry a floating-point value leave it in xmm0, not rax. The lifter
/// emits rax for every return, so each return is resolved from the definitions that
/// reach it. When they disagree, or a path has no definition, the return stays rax
/// and the function is marked Partial.
void resolve_return_registers(IrFunction& function, const ReturnRegisters& regs) {
  for (std::size_t b = 0; b < function.blocks.size(); ++b) {
    IrBlock& block = function.blocks[b];
    for (std::size_t s = 0; s < block.statements.size(); ++s) {
      IrStatement& statement = block.statements[s];
      if (statement.op != IrOp::Return || statement.a.kind != IrOperandKind::Register ||
          internal::register_family(statement.a.reg) != regs.integer_family) {
        continue;
      }
      const ReturnClasses classes = classes_reaching_return(function, b, s, regs);
      if (classes.integer && classes.floating) {
        function.partial = true;
        function.add_note("return_reg_ambiguous",
                          "both " + regs.integer_family + " and " + regs.float_family +
                              " are written on a path to this return; which one carries the "
                              "return value is not determined, so " +
                              regs.integer_family + " is assumed",
                          statement.source_address);
        continue;
      }
      ReturnDefinition found;
      if (const auto defined = definition_in_block(block, s, regs)) {
        found = *defined;
      } else {
        std::vector<bool> visited(function.blocks.size(), false);
        found = reaching_block_start(function, b, visited, regs);
      }
      if (!found.found || found.unknown) {
        function.partial = true;
        // Name the architecture's integer return register (rax, or x0 on AArch64).
        function.add_note(
            "return_reg_unknown",
            "the returned register is not determined by the definitions that reach the return; " +
                regs.integer_family + " is assumed",
            statement.source_address);
      } else if (found.float_value) {
        // A definition at a vector register's whole width (a packed move
        // or packed arithmetic, G08-T3 stages 3 and 4) makes a vector
        // return operand of that width, read back whole; any other wide
        // definition spells the low half at width 8, as the width-8 half
        // writes did.
        std::uint8_t width = found.width;
        const bool vector_width = regs.aarch64 ? width == 16 : (width == 16 || width == 32);
        if (width > 8 && !vector_width) {
          width = 8;
        }
        statement.a = IrOperand::register_ref(float_return_name(regs, width), width);
      }
    }
  }
}

/// The RTTI pass names a vtable slot after the lift (G10-T3), as a display name on the call
/// statement. The census entry of that site says so (G21-T6-S1): the slot is named, and the call
/// stays indirect with no target. A site the CFG proved through a bounded table keeps that
/// stronger evidence.
void mark_named_vtable_calls(IrFunction& function) {
  if (function.unresolved_calls.empty()) {
    return;
  }
  std::map<std::uint64_t, IrUnresolvedCall*> by_site;
  for (IrUnresolvedCall& call : function.unresolved_calls) {
    by_site.emplace(call.address, &call);
  }
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op != IrOp::Call || statement.virtual_call_name.empty()) {
        continue;
      }
      const auto found = by_site.find(statement.source_address);
      if (found == by_site.end() ||
          found->second->operand_class == IrUnresolvedCall::OperandClass::BoundedTable) {
        continue;
      }
      found->second->operand_class = IrUnresolvedCall::OperandClass::VtableSlot;
    }
  }
}

}  // namespace

namespace internal {

/// Integer and floating-point parameters are placed by their own registers, so the order
/// the source gives them is not recoverable from the registers they arrive in. The
/// evaluator places parameters in the order it has, so a function with both kinds is
/// Partial rather than Complete with an order that may be wrong.
void mark_mixed_parameters(IrFunction& function) {
  bool integer = false;
  bool floating = false;
  for (const IrParameter& parameter : function.parameters) {
    (parameter.floating_point ? floating : integer) = true;
  }
  if (integer && floating) {
    function.partial = true;
    function.add_note(
        "signature_mixed_params",
        "integer and floating-point parameters are both present; their order in the source is "
        "not recoverable from the registers, so the signature is Partial");
  }
}

namespace {

constexpr std::size_t kNoStatement = static_cast<std::size_t>(-1);

bool consumes_flags(const IrStatement& statement) {
  return (statement.op == IrOp::CondBranch || statement.op == IrOp::CondAssign) &&
         statement.condition != IrCondition::None;
}

/// Sets the flags, or changes them in a way that hides an earlier compare.
bool replaces_flags(const IrStatement& statement) {
  switch (statement.op) {
    case IrOp::Compare:
    case IrOp::Test:
    case IrOp::CondCompare:
    case IrOp::CondCompareAdd:
    case IrOp::AddCarryFlags:
    case IrOp::FCompare:
    case IrOp::Call:
    case IrOp::Unsupported:
      return true;
    case IrOp::AddCarry:
    case IrOp::SubBorrow:
      return statement.writes_flags;
    default:
      return false;
  }
}

std::size_t last_flags_writer(const IrBlock& block, std::size_t end) {
  for (std::size_t i = end; i-- > 0;) {
    if (replaces_flags(block.statements[i])) {
      return i;
    }
  }
  return kNoStatement;
}

bool consumes_flags_for_carry(const IrStatement& statement) {
  return consumes_flags(statement) || statement.op == IrOp::AddCarryFlags ||
         ((statement.op == IrOp::CondCompare || statement.op == IrOp::CondCompareAdd) &&
          statement.condition != IrCondition::None);
}

bool is_printable_unconditional_flags_writer(const IrStatement& statement) {
  return statement.op == IrOp::Compare || statement.op == IrOp::Test ||
         statement.op == IrOp::FCompare ||
         ((statement.op == IrOp::CondCompare || statement.op == IrOp::CondCompareAdd) &&
          statement.condition == IrCondition::None);
}

bool is_printable_flags_writer(const IrStatement& statement) {
  return is_printable_unconditional_flags_writer(statement) || statement.op == IrOp::CondCompare ||
         statement.op == IrOp::CondCompareAdd || statement.op == IrOp::AddCarryFlags;
}

/// Whether `later` may change the value `operand` had.
bool may_change(const IrStatement& later, const IrOperand& operand) {
  if (operand.kind != IrOperandKind::Register && operand.kind != IrOperandKind::Memory) {
    return false;
  }
  if (operand.kind == IrOperandKind::Memory && later.op == IrOp::Store) {
    return true;
  }
  std::vector<std::string> written = later.call_writes;
  if (later.op != IrOp::Switch && later.dest.kind == IrOperandKind::Register) {
    written.push_back(later.dest.reg);
  }
  for (const std::string& name : written) {
    const std::string family = register_family(name);
    if ((!operand.reg.empty() && register_family(operand.reg) == family) ||
        (!operand.index.empty() && register_family(operand.index) == family)) {
      return true;
    }
  }
  return false;
}

bool changed_between(const IrBlock& block, std::size_t first, std::size_t end,
                     const IrOperand& operand) {
  for (std::size_t i = first; i < end; ++i) {
    if (may_change(block.statements[i], operand)) {
      return true;
    }
  }
  return false;
}

/// A branch or conditional write prints the operands of the compare before it (#400). This
/// makes that hold: a compare is repeated in a block whose only predecessor set the flags, an
/// operand that changes before it is read is first saved in a temporary, and a condition that
/// still has no C form makes the function Partial.
void keep_condition_operands(IrFunction& function, Architecture architecture) {
  const std::size_t count = function.blocks.size();
  std::vector<std::vector<std::size_t>> predecessors(count);
  for (std::size_t b = 0; b < count; ++b) {
    const IrBlock& block = function.blocks[b];
    bool falls_through = true;
    for (const IrStatement& statement : block.statements) {
      const auto edge = [&](std::size_t to) {
        if (to < count) {
          predecessors[to].push_back(b);
        }
      };
      if (statement.op == IrOp::CondBranch && statement.b.kind == IrOperandKind::Block) {
        edge(statement.b.block);
      } else if (statement.op == IrOp::Branch && statement.a.kind == IrOperandKind::Block) {
        edge(statement.a.block);
        falls_through = false;
      } else if (statement.op == IrOp::Switch) {
        if (statement.a.kind == IrOperandKind::Block) {
          edge(statement.a.block);
        }
        for (const IrSwitchCase& c : statement.switch_cases) {
          edge(c.target_block);
        }
        falls_through = false;
      } else if (statement.op == IrOp::Return) {
        falls_through = false;
      }
    }
    if (falls_through && b + 1 < count) {
      predecessors[b + 1].push_back(b);
    }
  }

  // Carry compares into successors. Each pass extends a chain by one block.
  for (bool changed = true; changed;) {
    changed = false;
    for (std::size_t b = 1; b < count; ++b) {
      IrBlock& block = function.blocks[b];
      std::vector<std::size_t> from = predecessors[b];
      std::sort(from.begin(), from.end());
      from.erase(std::unique(from.begin(), from.end()), from.end());
      if (from.size() != 1 || from.front() == b) {
        continue;
      }
      const auto consumer =
          std::find_if(block.statements.begin(), block.statements.end(), consumes_flags_for_carry);
      if (consumer == block.statements.end() ||
          last_flags_writer(block, static_cast<std::size_t>(consumer - block.statements.begin())) !=
              kNoStatement) {
        continue;
      }
      const IrBlock& pred = function.blocks[from.front()];
      const std::size_t at = last_flags_writer(pred, pred.statements.size());
      if (at == kNoStatement || !is_printable_unconditional_flags_writer(pred.statements[at]) ||
          changed_between(pred, at + 1, pred.statements.size(), pred.statements[at].a) ||
          changed_between(pred, at + 1, pred.statements.size(), pred.statements[at].b)) {
        continue;
      }
      IrStatement copy = pred.statements[at];
      copy.text = "carried";    // the printer shows the compare once, where the code has it
      copy.source_address = 0;  // synthesized: no instruction of this block
      block.statements.insert(block.statements.begin(), std::move(copy));
      changed = true;
    }
  }

  std::uint32_t next_temporary = 0;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.dest.kind == IrOperandKind::Register &&
          statement.dest.reg.rfind("var_", 0) == 0) {
        next_temporary = std::max(
            next_temporary, static_cast<std::uint32_t>(
                                std::strtoul(statement.dest.reg.c_str() + 4, nullptr, 10) + 1));
      }
    }
  }

  bool unprintable = false;
  std::optional<std::uint64_t> unprintable_address = std::nullopt;
  for (IrBlock& block : function.blocks) {
    for (std::size_t i = 0; i < block.statements.size(); ++i) {
      if (!consumes_flags(block.statements[i])) {
        continue;
      }
      // Walk the full chain of flag writers feeding statement `i` (length 1 for Compare/Test/
      // FCompare/unconditional CondCompare*, longer for chained conditional ccmp/ccmn).
      std::vector<std::pair<std::size_t, IrCondition>> chain;
      std::size_t cursor = i;
      IrCondition tested = block.statements[i].condition;
      bool chain_ok = true;
      while (chain.size() <= 8) {
        const std::size_t at = last_flags_writer(block, cursor);
        if (at == kNoStatement || !is_printable_flags_writer(block.statements[at])) {
          chain_ok = false;
          break;
        }
        const IrStatement& writer = block.statements[at];
        if ((tested == IrCondition::Parity || tested == IrCondition::NoParity) &&
            !(writer.op == IrOp::FCompare && writer.float_model == IrFloatModel::X86)) {
          chain_ok = false;
          break;
        }
        chain.push_back({at, tested});
        if ((writer.op == IrOp::CondCompare || writer.op == IrOp::CondCompareAdd) &&
            writer.condition != IrCondition::None) {
          cursor = at;
          tested = writer.condition;
          continue;
        }
        if (writer.op == IrOp::AddCarryFlags) {
          cursor = at;
          tested = IrCondition::Carry;
          continue;
        }
        break;
      }
      if (!chain_ok || chain.size() > 8) {
        unprintable = true;
        if (!unprintable_address.has_value() &&
            (block.statements[i].source_address != 0 || block.address == 0)) {
          unprintable_address = block.statements[i].source_address;
        }
        continue;
      }

      const std::size_t nearest = chain.front().first;
      IrCondition condition = block.statements[i].condition;
      const bool aarch64 = architecture == Architecture::AArch64;
      if (block.statements[nearest].op == IrOp::Test) {
        // A logical test clears carry and overflow, so some conditions are constants that the
        // printed `(a & b) op 0` cannot say.
        std::optional<bool> value;
        if (condition == IrCondition::Carry || condition == IrCondition::Overflow) {
          value = false;
        } else if (condition == IrCondition::NoCarry || condition == IrCondition::NoOverflow) {
          value = true;
        } else if (aarch64 && (condition == IrCondition::UnsignedLess ||
                               condition == IrCondition::UnsignedLessEqual)) {
          value = true;
        } else if (aarch64 && (condition == IrCondition::UnsignedGreater ||
                               condition == IrCondition::UnsignedGreaterEqual)) {
          value = false;
        }
        if (value.has_value()) {
          block.statements[i].text = *value ? "always" : "never";
          continue;
        }
      } else if (block.statements[nearest].op == IrOp::Compare &&
                 (condition == IrCondition::Carry || condition == IrCondition::NoCarry)) {
        // The carry of a subtraction is x86's borrow and AArch64's not-borrow.
        const bool below = (condition == IrCondition::Carry) != aarch64;
        block.statements[i].condition =
            below ? IrCondition::UnsignedLess : IrCondition::UnsignedGreaterEqual;
      }

      // Save any operand of any writer in the chain that is overwritten before statement `i`,
      // working from oldest writer to newest so earlier insertions adjust later indices cleanly.
      for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
        std::size_t compare = it->first;
        // Account for saves inserted before earlier writers in this pass.
        // We track `compare` by scanning forward from its previous position: simpler — adjust
        // all remaining indices in `chain` when inserting a save!
        std::string saved_register;
        IrOperand saved;
        for (const bool first : {true, false}) {
          const IrOperand operand =
              first ? block.statements[compare].a : block.statements[compare].b;
          const std::size_t check_from =
              block.statements[compare].op == IrOp::AddCarryFlags ? compare : compare + 1;
          if (!changed_between(block, check_from, i, operand)) {
            continue;
          }
          if (!first && operand.kind == IrOperandKind::Register && operand.reg == saved_register &&
              operand.width == saved.width) {
            block.statements[compare].b = saved;  // `test eax, eax` saves one value
            continue;
          }
          IrStatement save;
          save.op = operand.kind == IrOperandKind::Memory ? IrOp::Load : IrOp::Assign;
          save.width = operand.width;
          save.a = operand;
          save.dest =
              IrOperand::register_ref("var_" + std::to_string(next_temporary++), operand.width);
          save.source_address = block.statements[compare].source_address;
          if (block.statements[compare].op == IrOp::FCompare) {
            save.text = "float";
          }
          (first ? block.statements[compare].a : block.statements[compare].b) = save.dest;
          if (first && operand.kind == IrOperandKind::Register) {
            saved_register = operand.reg;
            saved = save.dest;
          }
          block.statements.insert(block.statements.begin() + static_cast<std::ptrdiff_t>(compare),
                                  std::move(save));
          ++compare;
          ++i;
          for (auto& entry : chain) {
            if (entry.first >= compare - 1) {
              ++entry.first;
            }
          }
        }
      }
    }
  }
  if (unprintable) {
    function.partial = true;
    function.add_note("flags_unprintable",
                      "a condition reads flags that have no C form; it prints as flags",
                      unprintable_address);
  }
}

}  // namespace

void finish_lifted_function(IrFunction& function, Architecture architecture, BinaryFormat format) {
  mark_mixed_parameters(function);
  if (architecture == Architecture::X86_64 || architecture == Architecture::AArch64) {
    check_call_clobbers(function, architecture, format);
  }
  if (architecture == Architecture::X86_64) {
    check_sign_only_results(function);
  }
  keep_condition_operands(function, architecture);
}

}  // namespace internal

namespace {

/// Keeps only the blocks reachable from the function's entry by the modelled control flow, puts
/// the entry first, and states what was left out (G-audit Goal 4).
///
/// Two things made some functions fail the verifier with ir.unreachable_block. The CFG assigns a
/// function every block it reaches by a direct jump that stays inside it, and the lifter emits
/// them in address order. First, a jump that leaves the function is lifted as a tail call (a call
/// and a return, with no edge), so the code it reaches is not connected to the entry; those blocks
/// are removed here and the function is Partial, with their address ranges in a note. Second, the
/// verifier starts at block 0, but the entry is not always the lowest block: a block below it can
/// be reached from the entry (a PLT stub the CFG counts as part of the function). Then the entry
/// is placed behind a trampoline, a block at address 0 whose only statement branches to the entry.
/// The trampoline changes no state, so it does not make the function Partial.
///
/// Removing unreachable blocks keeps the fall-through of a conditional branch intact: a reachable
/// block's fall-through block is reachable, so it is never removed, and the two stay adjacent.
Result<bool> keep_blocks_reachable_from_entry(IrFunction& function, const AnalysisResult& analysis,
                                              FunctionId function_id, std::uint8_t pointer_width) {
  const std::size_t count = function.blocks.size();
  std::size_t entry = count;
  for (std::size_t i = 0; i < count; ++i) {
    if (function.blocks[i].address == function.address) {
      entry = i;
      break;
    }
  }
  if (entry == count) {
    return false;  // nothing to do: the verifier reports a missing entry
  }
  std::vector<bool> reachable(count, false);
  std::vector<std::size_t> work = {entry};
  reachable[entry] = true;
  const auto visit = [&](std::size_t target) {
    if (target < count && !reachable[target]) {
      reachable[target] = true;
      work.push_back(target);
    }
  };
  while (!work.empty()) {
    const std::size_t index = work.back();
    work.pop_back();
    const auto& statements = function.blocks[index].statements;
    if (statements.empty()) {
      continue;
    }
    const IrStatement& terminator = statements.back();
    switch (terminator.op) {
      case IrOp::Branch:
        if (terminator.a.kind == IrOperandKind::Block) {
          visit(terminator.a.block);
        }
        break;
      case IrOp::CondBranch:
        if (terminator.b.kind == IrOperandKind::Block) {
          visit(terminator.b.block);
        }
        visit(index + 1);  // the fall-through is the next block
        break;
      case IrOp::Switch:
        if (terminator.a.kind == IrOperandKind::Block) {
          visit(terminator.a.block);
        }
        for (const IrSwitchCase& sc : terminator.switch_cases) {
          visit(sc.target_block);
        }
        break;
      default:
        break;
    }
  }

  std::size_t removed = 0;
  for (std::size_t i = 0; i < count; ++i) {
    removed += reachable[i] ? 0 : 1;
  }
  // The printer and the evaluator start at block 0, so an entry that is not block 0 needs the
  // trampoline; a function whose entry is block 0 and has nothing unreachable is unchanged.
  if (removed == 0 && entry == 0) {
    return false;
  }

  // Ranges of the blocks left out, from the CFG's block ends.
  const auto hex_text = [](std::uint64_t value) {
    char buffer[24];
    std::snprintf(buffer, sizeof(buffer), "%llx", static_cast<unsigned long long>(value));
    return std::string(buffer);
  };
  std::map<std::uint64_t, std::uint64_t> ends;
  for (const BasicBlock& block : analysis.cfg.blocks) {
    if (block.function == function_id) {
      ends[block.address] = block.end_address;
    }
  }
  std::vector<std::string> left_out;
  constexpr std::size_t kNamedRanges = 8;
  for (std::size_t i = 0; i < count && removed > 0; ++i) {
    if (reachable[i]) {
      continue;
    }
    const std::uint64_t start = function.blocks[i].address;
    const auto end = ends.find(start);
    if (left_out.size() < kNamedRanges) {
      left_out.push_back(end != ends.end() && end->second > start
                             ? "0x" + hex_text(start) + "..0x" + hex_text(end->second)
                             : "0x" + hex_text(start));
    }
  }

  // New indices: the trampoline (when there is one) is block 0, and the reachable blocks follow
  // in their original order.
  const std::uint32_t offset = entry == 0 ? 0 : 1;
  std::vector<std::uint32_t> new_index(count, 0);
  std::uint32_t next = offset;
  for (std::size_t i = 0; i < count; ++i) {
    if (reachable[i]) {
      new_index[i] = next++;
    }
  }
  std::vector<IrBlock> kept;
  if (offset == 1) {
    IrBlock trampoline;
    trampoline.address = 0;  // no code lives at 0, so its label is unique
    IrStatement branch;
    branch.op = IrOp::Branch;
    branch.a = IrOperand::block_ref(new_index[entry]);
    branch.width = pointer_width;
    branch.source_address = function.address;
    trampoline.statements.push_back(std::move(branch));
    kept.push_back(std::move(trampoline));
  }
  for (std::size_t i = 0; i < count; ++i) {
    if (!reachable[i]) {
      continue;
    }
    IrBlock block = std::move(function.blocks[i]);
    for (IrStatement& statement : block.statements) {
      // An out-of-range reference is left as it is; the verifier reports it.
      for (IrOperand* operand : {&statement.a, &statement.b, &statement.c}) {
        if (operand->kind == IrOperandKind::Block && operand->block < count) {
          operand->block = new_index[operand->block];
        }
      }
      for (IrSwitchCase& sc : statement.switch_cases) {
        if (sc.target_block < count) {
          sc.target_block = new_index[sc.target_block];
        }
      }
    }
    kept.push_back(std::move(block));
  }
  function.blocks = std::move(kept);
  if (removed > 0) {
    function.partial = true;
    std::string list;
    for (const std::string& range : left_out) {
      list += (list.empty() ? "" : ", ") + range;
    }
    if (removed > left_out.size()) {
      list += ", and " + std::to_string(removed - left_out.size()) + " more";
    }
    function.add_note(
        "unreachable_blocks",
        std::to_string(removed) +
            " block(s) are not reached by modelled control flow from the entry and are not shown "
            "(a jump out of the function is a tail call, so the code it reaches is not "
            "included): " +
            list);
  }
  return true;
}

}  // namespace

namespace {

/// The register families a statement reads: its register operands, the base and index of its
/// memory operands, and its call arguments.
void collect_reads(const IrStatement& statement, std::vector<std::string>& out) {
  const auto add = [&](const IrOperand& operand) {
    if (operand.kind == IrOperandKind::Register && !operand.reg.empty()) {
      out.push_back(internal::register_family(operand.reg));
    } else if (operand.kind == IrOperandKind::Memory) {
      if (!operand.reg.empty()) out.push_back(internal::register_family(operand.reg));
      if (!operand.index.empty()) out.push_back(internal::register_family(operand.index));
    }
  };
  if (statement.dest.kind == IrOperandKind::Memory) {
    add(statement.dest);  // a store's address is read; a register destination is only written
  }
  if (is_zeroing_idiom(statement)) {
    return;  // `xor ecx, ecx` reads no value of rcx: its operands are registers, nothing else
  }
  add(statement.a);
  add(statement.b);
  add(statement.c);
  for (const IrOperand& argument : statement.call_arguments) {
    add(argument);
  }
}

/// Checks that no caller-saved register is read after a call without a definition since that call
/// (G21-T1), with the caller-saved set of the architecture and calling convention (System V, Win64
/// for PE x86-64, or AAPCS64, where a `bl` also writes x30). A call clobbers them; the one register
/// a call defines is its result. The check is a forward dataflow over the blocks (a register is
/// clobbered on a path if some path reaches the read clobbered). A read of a clobbered register
/// makes the function partial, with a note naming the register. A function without calls is
/// unchanged.
void check_call_clobbers_impl(IrFunction& function, Architecture architecture,
                              BinaryFormat format) {
  const std::size_t count = function.blocks.size();
  bool has_call = false;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      has_call = has_call || statement.op == IrOp::Call;
    }
  }
  if (!has_call || count == 0) {
    return;
  }
  using State = std::set<std::string>;
  // Successor blocks of each block, as the verifier's graph has them.
  std::vector<std::vector<std::size_t>> successors(count);
  for (std::size_t b = 0; b < count; ++b) {
    const auto& statements = function.blocks[b].statements;
    if (statements.empty()) {
      continue;
    }
    const IrStatement& terminator = statements.back();
    // A target outside the function is not a successor here (the verifier rejects it; this check
    // must not index past `in` either way).
    const auto add = [&](std::size_t target) {
      if (target < count) {
        successors[b].push_back(target);
      }
    };
    if (terminator.op == IrOp::Branch && terminator.a.kind == IrOperandKind::Block) {
      add(terminator.a.block);
    } else if (terminator.op == IrOp::CondBranch) {
      if (terminator.b.kind == IrOperandKind::Block) add(terminator.b.block);
      add(b + 1);
    } else if (terminator.op == IrOp::Switch) {
      if (terminator.a.kind == IrOperandKind::Block) add(terminator.a.block);
      for (const IrSwitchCase& sc : terminator.switch_cases) add(sc.target_block);
    }
  }
  // Simulates one block from `state`; with `report`, the first read of a clobbered register is
  // returned alongside the reading statement's source address (#402).
  struct ClobberReport {
    std::string family;
    std::uint64_t address = 0;
  };
  const auto simulate = [&](const IrBlock& block, State& state,
                            std::optional<ClobberReport>* report) {
    for (const IrStatement& statement : block.statements) {
      std::vector<std::string> reads;
      collect_reads(statement, reads);
      if (report != nullptr && !report->has_value()) {
        for (const std::string& family : reads) {
          if (state.count(family) != 0) {
            *report = ClobberReport{family, statement.source_address};
            break;
          }
        }
      }
      if (statement.op == IrOp::Call) {
        // A call clobbers the caller-saved families. A resolved call (its callee's IR is known and
        // complete) clobbers only the caller-saved families that callee writes; an unknown call
        // clobbers all of them. Then the call defines its result.
        const bool aarch64 = architecture == Architecture::AArch64;
        const bool win64 = architecture == Architecture::X86_64 && format == BinaryFormat::Pe;
        const std::set<std::string>& kCallerSaved = aarch64 ? aapcs64_caller_saved()
                                                    : win64 ? win64_caller_saved()
                                                            : caller_saved_families();
        if (statement.signature_inferred) {
          for (const std::string& family : statement.call_writes) {
            if (kCallerSaved.count(family) != 0) {
              state.insert(family);
            }
          }
        } else {
          state.insert(kCallerSaved.begin(), kCallerSaved.end());
        }
        if (aarch64) {
          state.insert("x30");  // bl writes the return address, whatever the callee does
        }
        if (statement.dest.kind == IrOperandKind::Register) {
          state.erase(internal::register_family(statement.dest.reg));
        }
      } else if (statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty() &&
                 statement.op != IrOp::CondAssign &&
                 (statement.dest.width == 0 || statement.dest.width >= 4)) {
        // Only a write of the whole register defines it: a conditional assignment keeps the old
        // value when its condition is false, and an 8- or 16-bit write keeps the rest of the
        // register, so a clobber stays on those paths.
        state.erase(internal::register_family(statement.dest.reg));
      }
    }
  };
  std::vector<State> in(count);
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t b = 0; b < count; ++b) {
      State out = in[b];
      simulate(function.blocks[b], out, nullptr);
      for (const std::size_t successor : successors[b]) {
        const std::size_t before = in[successor].size();
        in[successor].insert(out.begin(), out.end());
        changed = changed || in[successor].size() != before;
      }
    }
  }
  for (std::size_t b = 0; b < count; ++b) {
    State state = in[b];
    std::optional<ClobberReport> report;
    simulate(function.blocks[b], state, &report);
    if (report.has_value()) {
      function.partial = true;
      function.add_note("post_call_read",
                        "register " + report->family +
                            " is read after a call that does not define it; the value is not "
                            "the caller's, so the function is not Complete",
                        report->address);
      return;
    }
  }
}

}  // namespace

namespace {

/// Checks that the result of a sign-only model call (strcmp, strncmp, memcmp; G21-T7) is used in
/// nothing but a 32-bit test against zero. The model returns -1, 0 or 1, and a C library any
/// int with the same sign, so the interpreter's run and the compiled code's agree only where the
/// result is never read as a value. A forward dataflow over the blocks: the call makes rax hold
/// the result; a read of rax while it holds one is allowed only as `test eax, eax` or
/// `cmp eax, 0`; a write of the whole register, or any other call, ends it. A return, a read of
/// another kind (a copy, arithmetic, a store, a switch) leaves the function Partial. x86-64 only.
void check_sign_only_results_impl(IrFunction& function) {
  const std::size_t count = function.blocks.size();
  bool has_model = false;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == IrOp::Call && !statement.call_model.empty()) {
        const LibcModel* model = find_libc_model(statement.call_model);
        has_model = has_model || (model != nullptr && model->sign_only);
      }
    }
  }
  if (!has_model) {
    return;
  }
  std::vector<std::vector<std::size_t>> successors(count);
  for (std::size_t b = 0; b < count; ++b) {
    const auto& statements = function.blocks[b].statements;
    if (statements.empty()) {
      continue;
    }
    const IrStatement& terminator = statements.back();
    const auto add = [&](std::size_t target) {
      if (target < count) {
        successors[b].push_back(target);
      }
    };
    if (terminator.op == IrOp::Branch && terminator.a.kind == IrOperandKind::Block) {
      add(terminator.a.block);
    } else if (terminator.op == IrOp::CondBranch) {
      if (terminator.b.kind == IrOperandKind::Block) add(terminator.b.block);
      add(b + 1);
    } else if (terminator.op == IrOp::Switch) {
      if (terminator.a.kind == IrOperandKind::Block) add(terminator.a.block);
      for (const IrSwitchCase& sc : terminator.switch_cases) add(sc.target_block);
    }
  }
  // Taint by bit. `Junk` maps a register to the bits whose value depends on a sign-only result:
  // the library's int and the model's -1 or 1 differ there, and agree everywhere else. A result is
  // used soundly if no tainted bit reaches anything but a test of eax against zero (the sign and
  // zero flags are the same for both). Partial writes (`sete al`, which the lifter writes as a mask
  // and an or into rax) and moves are followed; any other read of a tainted bit is a use.
  using Junk = std::map<std::string, std::uint64_t>;
  const auto width_mask = [](std::uint8_t width) {
    return width == 0 || width >= 8 ? ~std::uint64_t{0} : (std::uint64_t{1} << (8U * width)) - 1;
  };
  const auto is_high_byte = [](const IrOperand& operand) {
    return operand.reg.size() == 2 && operand.reg[1] == 'h';
  };
  const auto read_junk = [&](const Junk& state, const IrOperand& operand) -> std::uint64_t {
    if (operand.kind != IrOperandKind::Register || operand.reg.empty()) {
      return 0;
    }
    const auto found = state.find(internal::register_family(operand.reg));
    if (found == state.end()) {
      return 0;
    }
    if (is_high_byte(operand)) {
      return (found->second & 0xff00U) != 0 ? 0xffU : 0;
    }
    return found->second & width_mask(operand.width);
  };
  const auto address_junk = [&](const Junk& state, const IrOperand& operand) {
    if (operand.kind != IrOperandKind::Memory) {
      return false;
    }
    for (const std::string* reg : {&operand.reg, &operand.index}) {
      if (!reg->empty()) {
        const auto found = state.find(internal::register_family(*reg));
        if (found != state.end() && found->second != 0) {
          return true;
        }
      }
    }
    return false;
  };
  const auto write_junk = [&](Junk& state, const IrOperand& dest, std::uint64_t value, bool merge) {
    const std::string family = internal::register_family(dest.reg);
    const std::uint64_t old = state.contains(family) ? state[family] : 0;
    std::uint64_t result = 0;
    if (is_high_byte(dest)) {
      result = old | (value != 0 ? 0xff00U : 0);
    } else {
      const std::uint64_t m = width_mask(dest.width);
      const std::uint64_t v = value & m;
      result = dest.width == 4 ? v : (old & ~m) | v;
      if (merge) {
        result |= old;
      }
    }
    if (result == 0) {
      state.erase(family);
    } else {
      state[family] = result;
    }
  };
  // The key "=" + register in `state` marks a register that holds the whole result, copied: a test
  // of its low 32 bits against zero gives the same flags for the library's int and the model's.
  const auto holds_whole = [&](const Junk& state, const IrOperand& operand) {
    if (operand.kind != IrOperandKind::Register || operand.reg.empty() || is_high_byte(operand)) {
      return false;
    }
    const std::string family = internal::register_family(operand.reg);
    const auto junk = state.find(family);
    return state.contains("=" + family) && junk != state.end() && junk->second == 0xffff'ffffU;
  };
  const auto is_whole = [&](const Junk& state, const IrOperand& operand) {
    return operand.width == 4 && holds_whole(state, operand);
  };
  // Runs one block from `state`. Returns true when a tainted bit is used, recording the
  // offending statement's address when `offending_address` is non-null.
  const auto simulate = [&](const IrBlock& block, Junk& state,
                            std::uint64_t* offending_address = nullptr) {
    const auto fail_at = [&](const IrStatement& statement) {
      if (offending_address != nullptr) {
        *offending_address = statement.source_address;
      }
      return true;
    };
    // The flags come from an accepted zero test of the whole result. Zero, sign and the conditions
    // built on them agree for the model's -1, 0 or 1 and the library's int; parity does not (it
    // depends on the low byte), so a condition on it reads the value.
    bool zero_flags = false;
    for (const IrStatement& statement : block.statements) {
      if (zero_flags && (statement.op == IrOp::CondBranch || statement.op == IrOp::CondAssign) &&
          (statement.condition == IrCondition::Parity ||
           statement.condition == IrCondition::NoParity)) {
        return fail_at(statement);
      }
      if (statement.op == IrOp::Call || statement.op == IrOp::Test ||
          statement.op == IrOp::Compare || statement.op == IrOp::CondCompare ||
          statement.op == IrOp::CondCompareAdd || statement.op == IrOp::FCompare) {
        zero_flags = false;  // another writer of the flags; a zero test sets it again below
      }
      if (statement.op == IrOp::Call) {
        const LibcModel* model =
            statement.call_model.empty() ? nullptr : find_libc_model(statement.call_model);
        for (const IrOperand& argument : statement.call_arguments) {
          if (read_junk(state, argument) != 0) {
            return fail_at(statement);
          }
        }
        if (address_junk(state, statement.a)) {
          return fail_at(statement);
        }
        if (model != nullptr && model->sign_only) {
          state["rax"] = 0xffff'ffffU;
          state["=rax"] = 1;
        } else {
          state.erase("rax");
          state.erase("=rax");  // any other call defines rax or leaves nothing to read
        }
        continue;
      }
      if (state.empty()) {
        continue;
      }
      if (address_junk(state, statement.a) || address_junk(state, statement.b) ||
          address_junk(state, statement.c) || address_junk(state, statement.dest)) {
        return fail_at(statement);
      }
      const std::uint64_t ja = read_junk(state, statement.a);
      const std::uint64_t jb = read_junk(state, statement.b);
      const std::uint64_t jc = read_junk(state, statement.c);
      const bool any = (ja | jb | jc) != 0;
      if (statement.op == IrOp::Test || statement.op == IrOp::Compare) {
        const bool zero_test =
            (statement.op == IrOp::Test && is_whole(state, statement.a) &&
             statement.b.kind == IrOperandKind::Register && statement.a.reg == statement.b.reg &&
             statement.a.width == statement.b.width) ||
            (statement.op == IrOp::Compare && is_whole(state, statement.a) &&
             statement.b.kind == IrOperandKind::Constant && statement.b.constant == 0);
        if (any && !zero_test) {
          return fail_at(statement);
        }
        zero_flags = any && zero_test;
        continue;
      }
      if (statement.op == IrOp::Return || statement.op == IrOp::Switch) {
        const auto rax = state.find("rax");
        if (any || (rax != state.end() && rax->second != 0)) {
          return fail_at(statement);
        }
        continue;
      }
      if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
        if (any) {
          return fail_at(statement);  // a store, or an operation with no register result
        }
        continue;
      }
      std::uint64_t value = 0;
      bool merge = false;
      switch (statement.op) {
        case IrOp::Assign:
          value = ja;
          break;
        case IrOp::And:
          value = statement.b.kind == IrOperandKind::Constant   ? ja & statement.b.constant
                  : statement.a.kind == IrOperandKind::Constant ? jb & statement.a.constant
                                                                : ja | jb;
          break;
        case IrOp::Or:
          value = ja | jb;
          break;
        case IrOp::Xor:
          value = statement.a.kind == IrOperandKind::Register &&
                          statement.b.kind == IrOperandKind::Register &&
                          statement.a.reg == statement.b.reg
                      ? 0
                      : (ja | jb);
          break;
        case IrOp::ZeroExtend:
          value = ja;
          break;
        case IrOp::Shl:
        case IrOp::Shr:
          if (jb != 0 || statement.b.kind != IrOperandKind::Constant) {
            value = any ? ~std::uint64_t{0} : 0;
          } else if (statement.b.constant >= 64) {
            value = 0;
          } else {
            value =
                statement.op == IrOp::Shl ? ja << statement.b.constant : ja >> statement.b.constant;
          }
          break;
        case IrOp::CondAssign:
          value = ja;
          merge = true;
          break;
        case IrOp::Add:
        case IrOp::Sub:
        case IrOp::Mul:
        case IrOp::SignExtend:
        case IrOp::Sar:
          value = any ? ~std::uint64_t{0} : 0;
          break;
        default:
          if (any) {
            return fail_at(
                statement);  // an operation the check does not follow reads a tainted bit
          }
          break;
      }
      const bool copy = (statement.op == IrOp::Assign || statement.op == IrOp::ZeroExtend) &&
                        statement.a.kind == IrOperandKind::Register && statement.a.width >= 4 &&
                        statement.dest.width >= 4 && holds_whole(state, statement.a);
      write_junk(state, statement.dest, value, merge);
      const std::string family = internal::register_family(statement.dest.reg);
      const auto written = state.find(family);
      if (copy && !is_high_byte(statement.dest) && written != state.end() &&
          written->second == 0xffff'ffffU) {
        state["=" + family] = 1;
      } else {
        state.erase("=" + family);
      }
    }
    return false;
  };
  std::vector<Junk> in(count);
  std::vector<bool> reached(count, false);
  if (count > 0) {
    reached[0] = true;  // the entry block starts with no tainted bits
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t b = 0; b < count; ++b) {
      if (!reached[b]) {
        continue;  // no path has reached this block yet; its empty state must not join in
      }
      Junk state = in[b];
      simulate(function.blocks[b], state);
      for (const std::size_t successor : successors[b]) {
        Junk& target = in[successor];
        if (!reached[successor]) {
          reached[successor] = true;
          target = state;
          changed = true;
          continue;
        }
        // Tainted bits join by union; a register holds the whole result only on every path.
        for (const auto& [reg, bits] : state) {
          if (reg[0] == '=') {
            continue;
          }
          std::uint64_t& slot = target[reg];
          if ((slot | bits) != slot) {
            slot |= bits;
            changed = true;
          }
        }
        for (auto it = target.begin(); it != target.end();) {
          if (it->first[0] == '=' && !state.contains(it->first)) {
            it = target.erase(it);
            changed = true;
          } else {
            ++it;
          }
        }
      }
    }
  }
  for (std::size_t b = 0; b < count; ++b) {
    Junk state = in[b];
    std::uint64_t bad_addr = 0;
    if (simulate(function.blocks[b], state, &bad_addr)) {
      function.partial = true;
      function.add_note(
          "sign_only_result_used",
          "the result of strcmp, strncmp or memcmp is used other than in a test against zero; the "
          "model gives its sign only, so the function is not Complete",
          bad_addr);
      return;
    }
  }
}
}  // namespace

namespace internal {

bool end_block_at_no_return_call(const AnalysisResult& analysis, IrBlock& block,
                                 std::uint8_t pointer_width) {
  if (block.statements.empty() || analysis.no_return.empty()) {
    return false;
  }
  IrStatement& call = block.statements.back();
  if (call.op != IrOp::Call) {
    return false;
  }
  const bool direct = call.a.kind == IrOperandKind::Constant && call.a.constant != 0;
  const bool slot =
      call.a.kind == IrOperandKind::Memory && call.a.reg.empty() && call.a.index.empty();
  if ((!direct && !slot) || !analysis.no_return.contains(call.a.constant)) {
    return false;
  }
  call.no_return = true;
  IrStatement end;
  end.op = IrOp::Return;
  end.unreachable = true;
  end.width = pointer_width;
  end.source_address = call.source_address;
  block.statements.push_back(std::move(end));
  return true;
}

void check_call_clobbers(IrFunction& function, Architecture architecture, BinaryFormat format) {
  check_call_clobbers_impl(function, architecture, format);
}
void check_sign_only_results(IrFunction& function) {
  check_sign_only_results_impl(function);
}

const LibcModel* modelled_libc_call(const BinaryImage& image, const AnalysisResult& analysis,
                                    const IrOperand& target) {
  const bool x86_64 = image.architecture == Architecture::X86_64;
  if (!x86_64 && image.architecture != Architecture::AArch64) {
    return nullptr;
  }
  const bool direct = target.kind == IrOperandKind::Constant && target.constant != 0;
  // x86-64 also calls through a GOT or IAT slot (`call *slot`); AArch64 has no such call.
  const bool slot = x86_64 && target.kind == IrOperandKind::Memory && target.reg.empty() &&
                    target.index.empty() && target.width == 8;
  if (!direct && !slot) {
    return nullptr;
  }
  const auto bound = analysis.c_library_imports.find(target.constant);
  const LibcModel* model =
      bound == analysis.c_library_imports.end() ? nullptr : find_libc_model(bound->second.name);
  // A sign-only model (strcmp, strncmp, memcmp) is sound only where the result is used in a test
  // against zero, which check_sign_only_results shows on x86-64 only.
  return model != nullptr && model->sign_only && !x86_64 ? nullptr : model;
}

namespace {

/// The register that passes argument `index` (0-3) of a C prototype in the image's calling
/// convention: System V rdi, rsi, rdx, rcx; Win64 rcx, rdx, r8, r9; AAPCS64 x0-x3. An `int` is
/// the register's low 32 bits.
IrOperand c_argument_register(const BinaryImage& image, std::size_t index, bool narrow) {
  static constexpr std::array<const char*, 4> kSysV64{"rdi", "rsi", "rdx", "rcx"};
  static constexpr std::array<const char*, 4> kSysV32{"edi", "esi", "edx", "ecx"};
  static constexpr std::array<const char*, 4> kWin64{"rcx", "rdx", "r8", "r9"};
  static constexpr std::array<const char*, 4> kWin32{"ecx", "edx", "r8d", "r9d"};
  static constexpr std::array<const char*, 4> kAapcs64{"x0", "x1", "x2", "x3"};
  static constexpr std::array<const char*, 4> kAapcs32{"w0", "w1", "w2", "w3"};
  const bool aarch64 = image.architecture == Architecture::AArch64;
  const bool win64 = !aarch64 && image.format == BinaryFormat::Pe;
  const char* name = aarch64 ? (narrow ? kAapcs32[index] : kAapcs64[index])
                     : win64 ? (narrow ? kWin32[index] : kWin64[index])
                             : (narrow ? kSysV32[index] : kSysV64[index]);
  return IrOperand::register_ref(name, narrow ? 4 : 8);
}

/// The no-return functions of the C library and the C++ runtime whose C prototype is fixed
/// (G21-T5), by import name. Variadic ones (err, errx) and ones whose argument is no integer or
/// pointer (longjmp's jmp_buf is a pointer, but its effect is a return elsewhere) are left out.
constexpr std::array<NoReturnPrototype, 13> kNoReturnPrototypes{{
    {"abort", {}, 0},
    {"__stack_chk_fail", {}, 0},
    {"__chk_fail", {}, 0},
    {"__cxa_rethrow", {}, 0},
    {"__cxa_bad_cast", {}, 0},
    {"__cxa_bad_typeid", {}, 0},
    {"_ZSt9terminatev", {}, 0},  // std::terminate()
    {"exit", {LibcArgument::Int}, 1},
    {"_exit", {LibcArgument::Int}, 1},
    {"_Exit", {LibcArgument::Int}, 1},
    {"quick_exit", {LibcArgument::Int}, 1},
    {"__fortify_fail", {LibcArgument::Pointer}, 1},
    // __assert_fail(const char *assertion, const char *file, unsigned int line,
    //               const char *function)
    {"__assert_fail",
     {LibcArgument::Pointer, LibcArgument::Pointer, LibcArgument::Int, LibcArgument::Pointer},
     4},
}};

/// The direct target of a call or tail call, or its x86-64 GOT or IAT slot (`call *slot`).
bool is_import_call_target(const BinaryImage& image, const IrOperand& target) {
  const bool direct = target.kind == IrOperandKind::Constant && target.constant != 0;
  const bool slot = image.architecture == Architecture::X86_64 &&
                    target.kind == IrOperandKind::Memory && target.reg.empty() &&
                    target.index.empty() && target.width == 8;
  return direct || slot;
}

}  // namespace

void apply_libc_model(const BinaryImage& image, IrStatement& statement, const LibcModel& model) {
  for (std::size_t i = 0; i < model.arguments.size() && i < 3; ++i) {
    statement.call_arguments.push_back(
        c_argument_register(image, i, model.arguments[i] == LibcArgument::Int));
  }
  statement.dest =
      IrOperand::register_ref(image.architecture == Architecture::AArch64 ? "x0" : "rax", 8);
  statement.call_model = std::string(model.name);
}

const NoReturnPrototype* no_return_prototype(const BinaryImage& image,
                                             const AnalysisResult& analysis,
                                             const IrOperand& target) {
  if ((image.architecture != Architecture::X86_64 && image.architecture != Architecture::AArch64) ||
      !is_import_call_target(image, target)) {
    return nullptr;
  }
  // Only an import that G24-T3 bound to its runtime library in the load scope: its evidence
  // starts with the import's name. A function of the image propagated from one, or a target the
  // caller of the analysis gave, has no prototype here.
  const auto mark = analysis.no_return.find(target.constant);
  constexpr std::string_view kBound = "known-name:";
  if (mark == analysis.no_return.end() || mark->second.rfind(kBound, 0) != 0) {
    return nullptr;
  }
  const std::string_view evidence = std::string_view(mark->second).substr(kBound.size());
  const std::string_view name = evidence.substr(0, evidence.find(' '));
  for (const NoReturnPrototype& prototype : kNoReturnPrototypes) {
    if (prototype.name == name) {
      return &prototype;
    }
  }
  return nullptr;
}

void apply_no_return_prototype(const BinaryImage& image, IrStatement& statement,
                               const NoReturnPrototype& prototype) {
  for (std::size_t i = 0; i < prototype.count; ++i) {
    statement.call_arguments.push_back(
        c_argument_register(image, i, prototype.arguments[i] == LibcArgument::Int));
  }
  statement.dest = IrOperand{};
  statement.signature_source = std::string(kNoReturnPrototypeSource);
}

IrUnresolvedCall classify_unresolved_call(const AnalysisResult& analysis,
                                          const Instruction& instruction, const IrOperand& target,
                                          const std::vector<std::uint64_t>& proven_targets) {
  IrUnresolvedCall call;
  call.address = instruction.address;
  if (instruction.direct_target.has_value()) {
    call.target = instruction.direct_target.value();
    call.kind = IrUnresolvedCall::Kind::UnknownTarget;
    for (const Function& candidate : analysis.functions) {
      if (candidate.address != call.target) {
        continue;
      }
      // Only an import name is evidence of an import: a PLT stub of a function the image defines
      // itself (libc's `free@plt`) names that function in `stub_target`, and a call through it
      // runs the image's own code.
      if (!candidate.import_name.empty()) {
        call.kind = IrUnresolvedCall::Kind::Import;
        call.name = candidate.import_name;
      } else {
        call.kind = IrUnresolvedCall::Kind::SameImage;
      }
      break;
    }
    return call;
  }
  if (target.kind == IrOperandKind::Memory && target.reg.empty() && target.index.empty() &&
      target.constant != 0) {
    if (const auto slot = analysis.import_slots.find(target.constant);
        slot != analysis.import_slots.end()) {
      call.kind = IrUnresolvedCall::Kind::ImportSlot;
      call.operand_class = IrUnresolvedCall::OperandClass::ImportSlot;
      call.target = target.constant;
      call.name = slot->second;
      return call;
    }
  }
  call.kind = IrUnresolvedCall::Kind::Indirect;
  if (!proven_targets.empty()) {
    // The CFG proved a bounded table's targets (G24-T7). A target that is not a function start
    // would make the record T6-S2 defines incomplete: it is counted, not listed.
    call.operand_class = IrUnresolvedCall::OperandClass::BoundedTable;
    for (const std::uint64_t candidate : proven_targets) {
      const auto found = std::find_if(
          analysis.functions.begin(), analysis.functions.end(),
          [candidate](const Function& function) { return function.address == candidate; });
      if (found == analysis.functions.end()) {
        ++call.dropped_targets;
      } else {
        call.targets.push_back(candidate);
      }
    }
    return call;
  }
  if (target.kind == IrOperandKind::Register) {
    call.operand_class = IrUnresolvedCall::OperandClass::Register;
  } else if (target.kind == IrOperandKind::Memory && target.reg.empty() && target.index.empty()) {
    call.operand_class = IrUnresolvedCall::OperandClass::DataSlot;
  } else {
    call.operand_class = IrUnresolvedCall::OperandClass::Other;
  }
  return call;
}

bool resolve_known_call(const BinaryImage& image, const AnalysisResult& analysis,
                        const LiftOptions& options, const Instruction& instruction,
                        IrStatement& statement, IrFunction* lifted) {
  const char* result_register = image.architecture == Architecture::AArch64 ? "x0" : "rax";
  const char* stack_pointer = image.architecture == Architecture::AArch64 ? "sp" : "rsp";
  const std::uint8_t return_address_size = image.architecture == Architecture::AArch64 ? 0 : 8;
  if (const auto callee = known_callee_of(image, analysis, options, instruction)) {
    apply_known_callee(statement, *callee, result_register, stack_pointer, return_address_size);
    return true;
  }
  // An indirect call or tail call whose whole target set the analysis proved (G21-T6-S3): the
  // signature is the targets' agreement and the operand stays indirect.
  IndirectCallResolution indirect = known_indirect_callee(image, analysis, options, instruction);
  if (indirect.callee.has_value()) {
    apply_known_callee(statement, indirect.callee->summary, result_register, stack_pointer,
                       return_address_size, &indirect.callee->targets);
    return true;
  }
  if (lifted != nullptr && !indirect.failure.empty()) {
    lifted->add_note("indirect_call_unresolved", indirect.failure, statement.source_address);
  }
  return false;
}

Result<bool> keep_reachable_blocks(IrFunction& function, const AnalysisResult& analysis,
                                   FunctionId function_id, std::uint8_t pointer_width) {
  return keep_blocks_reachable_from_entry(function, analysis, function_id, pointer_width);
}

}  // namespace internal

namespace {

Result<IrFunction> lift_body(const BinaryImage& image, const AnalysisResult& analysis,
                             const Function& function, const LiftOptions& options) {
  if (image.architecture == Architecture::AArch64) {
    auto lifted = internal::lift_aarch64(image, analysis, function, options);
    if (lifted) {
      if (auto kept = keep_blocks_reachable_from_entry(lifted.value(), analysis, function.id, 8);
          !kept) {
        return make_error<IrFunction>(kept.diagnostic().status, kept.diagnostic().code,
                                      kept.diagnostic().message, function.address);
      }
      resolve_return_registers(lifted.value(), ReturnRegisters{"x0", "v0", true});
      internal::canonicalise_registers(lifted.value(), image.architecture);
      // `ret` jumps to x30: a return that may see another value does not return to the caller,
      // which the IR's Return assumes (a function that calls must restore the x30 its bl wrote).
      if (const auto broken = internal::check_frame(lifted.value(), image.architecture,
                                                    internal::FrameContract::Own)) {
        lifted.value().partial = true;
        lifted.value().add_note("frame_contract_broken", *broken);
      }
      if (options.run_passes) {
        run_ir_passes(lifted.value(), PassOptions{image.architecture, image.format, {}});
        // After the passes, as on x86-64: copy propagation changes which registers are read.
        // The corpus test's replayed pipeline calls the same helper.
        internal::finish_lifted_function(lifted.value(), image.architecture, image.format);
      }
    }
    return lifted;
  }
  if (image.architecture != Architecture::X86_64 && image.architecture != Architecture::X86) {
    return make_error<IrFunction>(
        Status::Unsupported, "lift.unsupported_architecture",
        "the lifter models x86, x86-64 and AArch64 only; no pseudocode is produced for other "
        "architectures",
        function.address);
  }

  Lifter lifter(image, analysis, function, options);

  for (const BasicBlock& block : analysis.cfg.blocks) {
    if (block.function == function.id) {
      lifter.blocks.push_back(&block);
    }
  }
  std::sort(lifter.blocks.begin(), lifter.blocks.end(),
            [](const BasicBlock* a, const BasicBlock* b) { return a->address < b->address; });

  if (lifter.blocks.size() > options.max_blocks) {
    return make_error<IrFunction>(Status::ResourceLimit, "lift.block_limit",
                                  "function exceeds the configured block limit", function.address);
  }
  if (lifter.blocks.empty()) {
    return make_error<IrFunction>(Status::Unsupported, "lift.no_blocks",
                                  "function has no decoded basic blocks", function.address);
  }

  for (std::size_t index = 0; index < lifter.blocks.size(); ++index) {
    lifter.block_by_address.emplace(lifter.blocks[index]->address,
                                    static_cast<std::uint32_t>(index));
  }

  lifter.out.address = function.address;
  lifter.out.name = function.name.empty() ? "sub" : function.name;
  lifter.out.partial = function.estimated;
  lifter.out.add_note(
      "lifter_subset",
      image.architecture == Architecture::X86
          ? "x86-32 subset; register aliases are not canonicalised, cdecl stack arguments are "
            "not recovered and locals are not recovered"
          : "x86-64 subset; locals are not recovered");

  // Conditional branches whose target is outside this function (a conditional tail call): each
  // branches to an exit block, appended after the function's own blocks, that calls the target and
  // returns its result. They are patched once every block is lifted.
  struct ConditionalTailCall {
    std::size_t block = 0;
    std::size_t statement = 0;
    const Instruction* instruction = nullptr;
  };
  std::vector<ConditionalTailCall> conditional_tail_calls;

  for (const BasicBlock* block : lifter.blocks) {
    IrBlock out_block;
    out_block.address = block->address;
    // Flags carry from the previous block into this one when this block has no
    // other predecessor: the compare that set them is repeated here, from the
    // same operands, before anything else in the block.
    const Lifter::FlagsState entering = lifter.flags_state;
    lifter.flags_state = Lifter::FlagsState::Unknown;
    const std::uint32_t block_index = lifter.block_by_address.at(block->address);
    if (block_index > 0 && entering != Lifter::FlagsState::Unknown &&
        lifter.out.blocks.size() == block_index) {
      const BasicBlock& previous = *lifter.blocks[block_index - 1];
      if (previous.end_address == block->address) {
        const auto writer = lifter.carried_flag_writer(previous);
        if (writer && lifter.single_fallthrough_predecessor(previous, *block)) {
          const Instruction& compare = analysis.instructions[*writer];
          if (compare.mnemonic == "cmp") {
            lifter.lift_compare(out_block, compare);
          } else if (is_sse_compare(compare.mnemonic)) {
            if (!lifter.lift_scalar_sse(out_block, compare)) {
              lifter.unsupported(out_block, compare);
            }
          } else {
            lifter.lift_test(out_block, compare);
          }
          lifter.flags_state = entering;
        }
      }
    }

    // The condition the next flag reader in this block uses, if one reads the
    // flags written by instruction `i` before anything else writes them.
    auto next_consumer = [&](std::uint32_t i) -> std::optional<IrCondition> {
      for (std::uint32_t j = i + 1; j < block->instruction_count; ++j) {
        const std::size_t at = static_cast<std::size_t>(block->first_instruction) + j;
        if (at >= analysis.instructions.size()) {
          break;
        }
        const Instruction& next = analysis.instructions[at];
        if (next.mnemonic == "adc" || next.mnemonic == "sbb") {
          return IrCondition::Carry;  // reads CF only
        }
        if (is_register_exchange(next)) {
          continue;  // swaps two registers; the flags pass through
        }
        if (next.classification == InstructionClass::ConditionalJump) {
          return branch_condition(next.mnemonic);
        }
        if (is_cmov(next.mnemonic)) {
          return suffix_condition(next.mnemonic, 4);
        }
        if (is_setcc(next.mnemonic)) {
          return suffix_condition(next.mnemonic, 3);
        }
        if (!preserves_flags(next.mnemonic) || next.classification != InstructionClass::Other) {
          break;  // overwritten, or control leaves the block
        }
      }
      return std::nullopt;
    };

    for (std::uint32_t i = 0; i < block->instruction_count; ++i) {
      const std::size_t index = static_cast<std::size_t>(block->first_instruction) + i;
      if (index >= analysis.instructions.size()) {
        lifter.out.partial = true;
        break;
      }
      const Instruction* source_instruction = &analysis.instructions[index];
      Instruction canary_form;
      if (is_canary_read(*source_instruction, image)) {
        canary_form = with_canary_register(*source_instruction);
        source_instruction = &canary_form;
        lifter.uses_canary = true;
      }
      const Instruction& instruction = *source_instruction;
      const std::string& mnemonic = instruction.mnemonic;

      // An fs- or gs-relative operand addresses the thread block, not the address its displacement
      // names. lea ignores the segment, so it keeps its meaning and is lifted as before.
      if (mnemonic != "lea" && has_segment_memory_operand(instruction)) {
        lifter.unsupported(out_block, instruction);
        lifter.mark_partial(kSegmentRelativeNote, "segment_relative", instruction.address);
        lifter.flags_state = Lifter::FlagsState::Unknown;
        continue;
      }

      if (instruction.classification == InstructionClass::ConditionalJump) {
        IrCondition condition = branch_condition(mnemonic);
        IrStatement statement;
        statement.op = IrOp::CondBranch;
        statement.source_address = instruction.address;
        statement.width = lifter.pointer_width;
        statement.condition = condition;
        statement.a = IrOperand::register_ref("flags", lifter.pointer_width);
        if (!lifter.flags_readable(condition)) {
          lifter.mark_partial("conditional branch depends on flags this lifter does not model",
                              "branch_flags_unmodelled", instruction.address);
        }
        if (condition == IrCondition::None) {
          lifter.mark_partial("unsupported condition code '" + mnemonic + "'",
                              "branch_condition_unsupported", instruction.address);
          condition = IrCondition::NonZero;
          statement.condition = condition;
        }
        const auto target = instruction.direct_target.has_value()
                                ? lifter.block_by_address.find(instruction.direct_target.value())
                                : lifter.block_by_address.end();
        if (target == lifter.block_by_address.end() && instruction.direct_target.has_value()) {
          // The target is another function's code: a conditional tail call. The branch goes to an
          // exit block that calls it; the block is made after the loop.
          statement.b = IrOperand::block_ref(0);
          lifter.push(out_block, std::move(statement));
          conditional_tail_calls.push_back(ConditionalTailCall{
              lifter.out.blocks.size(), out_block.statements.size() - 1, &instruction});
          continue;
        }
        if (target == lifter.block_by_address.end()) {
          lifter.mark_partial("conditional branch target is outside this function",
                              "branch_outside_function", instruction.address);
          statement.b = IrOperand::block_ref(0);
        } else {
          statement.b = IrOperand::block_ref(target->second);
        }
        lifter.push(out_block, std::move(statement));
        continue;
      }

      if (instruction.classification == InstructionClass::Jump) {
        IrStatement statement;
        statement.op = IrOp::Branch;
        statement.source_address = instruction.address;
        statement.width = lifter.pointer_width;
        const auto target = instruction.direct_target.has_value()
                                ? lifter.block_by_address.find(instruction.direct_target.value())
                                : lifter.block_by_address.end();
        const JumpTable* table = nullptr;
        if (!instruction.direct_target.has_value()) {
          for (const JumpTable& candidate : analysis.cfg.jump_tables) {
            if (candidate.jump_address == instruction.address) {
              table = &candidate;
            }
          }
        }
        if (table != nullptr) {
          // A jump table the analysis recovered from the bounds check and the
          // table bytes: a switch over the compared operand.
          const auto check =
              std::find_if(analysis.instructions.begin(), analysis.instructions.end(),
                           [&](const Instruction& candidate_instruction) {
                             return candidate_instruction.address == table->check_address;
                           });
          bool cases_in_function = check != analysis.instructions.end();
          IrStatement sw;
          sw.op = IrOp::Switch;
          sw.source_address = instruction.address;
          sw.width = lifter.pointer_width;
          if (cases_in_function) {
            sw.dest = to_ir_operand(table->selector, *check, lifter.pointer_width);
          }
          for (std::size_t value = 0; value < table->targets.size() && cases_in_function; ++value) {
            const auto block_it = lifter.block_by_address.find(table->targets[value]);
            if (block_it == lifter.block_by_address.end()) {
              cases_in_function = false;
              break;
            }
            sw.switch_cases.push_back(IrSwitchCase{value, block_it->second});
          }
          const auto fallback = lifter.block_by_address.find(table->default_target);
          if (cases_in_function && sw.dest.kind != IrOperandKind::None) {
            if (fallback != lifter.block_by_address.end()) {
              sw.a = IrOperand::block_ref(fallback->second);
            } else {
              // Out-of-range selectors were sent elsewhere by the bounds check
              // before this jump, so the default is unreachable here.
              sw.a = IrOperand::block_ref(sw.switch_cases.front().target_block);
            }
            lifter.push(out_block, std::move(sw));
            continue;
          }
          lifter.mark_partial("jump table cases lie outside this function",
                              "jump_table_outside_function", instruction.address);
        }
        if (target == lifter.block_by_address.end()) {
          // Tail call or an unmodelled target: stop here instead of inventing
          // a block. Calling the target is the honest reading.
          IrStatement call;
          call.op = IrOp::Call;
          call.source_address = instruction.address;
          call.width = lifter.pointer_width;
          if (instruction.direct_target.has_value()) {
            call.a =
                IrOperand::constant_value(instruction.direct_target.value(), lifter.pointer_width);
          } else if (!instruction.structured_operands.empty()) {
            // An indirect jump (jmp rax, jmp [rip+x]) is called through its own operand, as an
            // indirect call is.
            call.a = to_ir_operand(instruction.structured_operands.front(), instruction,
                                   lifter.pointer_width);
          } else {
            call.a = IrOperand::constant_value(0, lifter.pointer_width);
          }
          // A tail call to a modelled C library import (G21-T7). Not in an import stub: its own
          // jump through its slot is the import itself, not a call of it.
          const LibcModel* model =
              lifter.function.import_name.empty() ? lifter.modelled_call(call.a) : nullptr;
          if (model != nullptr) {
            lifter.resolve_model_call(call, *model);
            lifter.push(out_block, std::move(call));
            lifter.out.add_note(
                "tail_call_model",
                "a jump to a C library function is lifted as a call of its model, followed by a "
                "return",
                instruction.address);
          } else if (const auto* prototype =
                         lifter.function.import_name.empty()
                             ? internal::no_return_prototype(image, analysis, call.a)
                             : nullptr) {
            // A tail call of a bound no-return import with a fixed prototype (G21-T5).
            internal::apply_no_return_prototype(image, call, *prototype);
            lifter.push(out_block, std::move(call));
          } else if (const auto callee = lifter.known_callee(instruction)) {
            // A tail call to a function of the image with a known signature: the callee runs with
            // the caller's argument registers, and its result is what this function returns. A
            // jump pushes no return address, so the callee's entry stack pointer is this
            // function's (0), and its stack arguments are at [rsp + offset] (G21-T3).
            lifter.resolve_call_statement(call, *callee, 0);
            lifter.push(out_block, std::move(call));
            lifter.out.add_note(
                "tail_call_known",
                "a jump to a known function is lifted as a call with its inferred arguments and "
                "result, followed by a return",
                instruction.address);
          } else if (const auto indirect = lifter.known_indirect(instruction)) {
            // An indirect tail call whose whole target set the analysis proved and whose
            // summaries agree (G21-T6-S3): the operand stays indirect.
            lifter.resolve_indirect_statement(call, *indirect, 0);
            lifter.push(out_block, std::move(call));
            lifter.out.add_note(
                "tail_call_known",
                "a jump to a known function is lifted as a call with its inferred arguments and "
                "result, followed by a return",
                instruction.address);
          } else {
            // An import stub's own jump through its slot is the import, not a call of the program.
            if (lifter.function.import_name.empty() && lifter.function.stub_target.empty()) {
              lifter.out.unresolved_calls.push_back(
                  lifter.classify_unresolved_call(instruction, call.a));
            }
            lifter.push(out_block, std::move(call));
            lifter.mark_partial("jump leaves the function; treated as a tail call", "tail_call",
                                instruction.address);
          }
          // A tail call to a function that does not return (G24-T3): nothing comes back to return.
          if (internal::end_block_at_no_return_call(analysis, out_block, lifter.pointer_width)) {
            continue;
          }
          IrStatement tail;
          tail.op = IrOp::Return;
          tail.source_address = instruction.address;
          tail.width = lifter.pointer_width;
          tail.a = IrOperand::register_ref(lifter.return_register, lifter.pointer_width);
          lifter.push(out_block, std::move(tail));
        } else {
          statement.a = IrOperand::block_ref(target->second);
          lifter.push(out_block, std::move(statement));
        }
        continue;
      }

      if (instruction.classification == InstructionClass::Return) {
        IrStatement statement;
        statement.op = IrOp::Return;
        statement.source_address = instruction.address;
        statement.width = lifter.pointer_width;
        statement.a = IrOperand::register_ref(lifter.return_register, lifter.pointer_width);
        lifter.push(out_block, std::move(statement));
        continue;
      }

      if (instruction.classification == InstructionClass::Interrupt) {
        lifter.unsupported(out_block, instruction);
        IrStatement statement;
        statement.op = IrOp::Return;
        statement.source_address = instruction.address;
        statement.width = lifter.pointer_width;
        lifter.push(out_block, std::move(statement));
        continue;
      }

      const auto flags_before = lifter.flags_state;
      const std::size_t statements_before = out_block.statements.size();
      bool keeps_flags = preserves_flags(mnemonic);
      if (is_scalar_sse(mnemonic)) {
        if (!lifter.lift_scalar_sse(out_block, instruction)) {
          lifter.unsupported(out_block, instruction);
        }
        if (is_sse_compare(mnemonic)) {
          lifter.flags_state = Lifter::FlagsState::Exact;
          keeps_flags = true;  // the comparison sets the flags it reads
        }
      } else if (mnemonic == "mov" || mnemonic == "movabs") {
        lifter.lift_mov(out_block, instruction);
      } else if (mnemonic == "movzx" || mnemonic == "movsx" || mnemonic == "movsxd") {
        lifter.lift_extend(out_block, instruction);
      } else if (mnemonic == "lea") {
        lifter.lift_lea(out_block, instruction);
      } else if (mnemonic == "cmp") {
        lifter.lift_compare(out_block, instruction);
        lifter.flags_state = Lifter::FlagsState::Exact;
        keeps_flags = true;  // state set above
      } else if (mnemonic == "test") {
        lifter.lift_test(out_block, instruction);
        lifter.flags_state = Lifter::FlagsState::Exact;
        keeps_flags = true;
      } else if (mnemonic == "popcnt" || mnemonic == "tzcnt" || mnemonic == "lzcnt" ||
                 mnemonic == "bsf" || mnemonic == "bsr" || mnemonic == "bswap" ||
                 mnemonic == "bt" || mnemonic == "bts" || mnemonic == "btr" || mnemonic == "btc") {
        lifter.lift_bit_operation(out_block, instruction);
        // bswap leaves the flags alone; the bit tests set CF, so their state is kept.
        keeps_flags = mnemonic == "bswap" || mnemonic == "bt" || mnemonic == "bts" ||
                      mnemonic == "btr" || mnemonic == "btc";
      } else if (mnemonic == "movbe") {
        lifter.lift_movbe(out_block, instruction);
        keeps_flags = true;  // movbe leaves the flags alone
      } else if (mnemonic == "mul" || mnemonic == "div" || mnemonic == "idiv" ||
                 (mnemonic == "imul" && instruction.structured_operands.size() == 1)) {
        lifter.lift_multiply_divide(out_block, instruction);
      } else if (is_bitwise_or_arithmetic(mnemonic) || mnemonic == "inc" || mnemonic == "dec") {
        lifter.lift_arithmetic(out_block, instruction, next_consumer(i));
        keeps_flags = true;  // lift_arithmetic set the state
      } else if (mnemonic == "xchg") {
        // A register exchange does not write the flags; an unsupported one may
        // have, so the flag state is dropped.
        keeps_flags = lifter.lift_exchange(out_block, instruction);
      } else if (mnemonic == "adc" || mnemonic == "sbb") {
        lifter.lift_add_with_carry(out_block, instruction, next_consumer(i));
        keeps_flags = true;  // lift_add_with_carry set the state
      } else if (mnemonic == "neg" || mnemonic == "not") {
        lifter.lift_unary(out_block, instruction, next_consumer(i));
        keeps_flags = true;  // lift_unary set the state
      } else if (mnemonic == "rol" || mnemonic == "ror") {
        lifter.lift_rotate(out_block, instruction);
        keeps_flags = true;
      } else if (is_cmov(mnemonic)) {
        lifter.lift_conditional(out_block, instruction, false);
      } else if (is_setcc(mnemonic)) {
        lifter.lift_conditional(out_block, instruction, true);
      } else if (mnemonic == "push") {
        lifter.lift_push(out_block, instruction);
      } else if (mnemonic == "pop") {
        lifter.lift_pop(out_block, instruction);
      } else if (mnemonic == "leave") {
        lifter.lift_leave(out_block, instruction);
      } else if (instruction.classification == InstructionClass::Call) {
        lifter.lift_call(out_block, instruction);
      } else if (mnemonic == "nop" || mnemonic == "endbr64" || mnemonic == "endbr32") {
        // No semantic effect in the IR.
      } else if (mnemonic == "cdqe" || mnemonic == "cqo" || mnemonic == "cdq" ||
                 mnemonic == "cwd" || mnemonic == "cwde" || mnemonic == "cbw") {
        lifter.lift_sign_widen(out_block, instruction);
      } else {
        lifter.unsupported(out_block, instruction);
        keeps_flags = false;
      }
      // An instruction that emitted Unsupported may have written the flags, whatever its mnemonic
      // says, so their state is unknown after it. A later carry is then not read across it.
      bool emitted_unsupported = false;
      for (std::size_t s = statements_before; s < out_block.statements.size(); ++s) {
        emitted_unsupported =
            emitted_unsupported || out_block.statements[s].op == IrOp::Unsupported;
      }
      if (!keeps_flags || emitted_unsupported) {
        lifter.flags_state = Lifter::FlagsState::Unknown;
      } else if (preserves_flags(mnemonic)) {
        lifter.flags_state = flags_before;
      }
      if (lifter.limit_reached()) {
        lifter.mark_partial("statement limit reached", "statement_limit", instruction.address);
        break;
      }
    }

    if (!out_block.statements.empty() &&
        internal::end_block_at_no_return_call(analysis, out_block, lifter.pointer_width)) {
      // The block ends at a call that does not return (G24-T3): no fall-through, no return.
    } else if (out_block.statements.empty() ||
               (out_block.statements.back().op != IrOp::Branch &&
                out_block.statements.back().op != IrOp::CondBranch &&
                out_block.statements.back().op != IrOp::Switch &&
                out_block.statements.back().op != IrOp::Return)) {
      const auto next = lifter.block_by_address.find(block->end_address);
      if (next != lifter.block_by_address.end()) {
        IrStatement statement;
        statement.op = IrOp::Branch;
        statement.a = IrOperand::block_ref(next->second);
        statement.width = lifter.pointer_width;
        statement.source_address = block->end_address;
        lifter.push(out_block, std::move(statement));
      } else {
        IrStatement statement;
        statement.op = IrOp::Return;
        statement.width = lifter.pointer_width;
        statement.source_address = block->end_address;
        statement.a = IrOperand::register_ref(lifter.return_register, lifter.pointer_width);
        lifter.push(out_block, std::move(statement));
        lifter.out.partial = true;
      }
    }

    lifter.out.blocks.push_back(std::move(out_block));
    if (lifter.limit_reached()) {
      lifter.out.partial = true;
      break;
    }
  }

  if (lifter.out.blocks.empty()) {
    return make_error<IrFunction>(Status::Unsupported, "lift.empty",
                                  "nothing was lifted for this function", function.address);
  }

  // A conditional branch falls through to the next block. When the branch is in
  // the last block there is no fallthrough block, so add an explicit exit block
  // for the unknown path instead of emitting IR that cannot be rendered.
  if (lifter.out.blocks.back().statements.back().op == IrOp::CondBranch) {
    const std::uint64_t branch_addr = lifter.out.blocks.back().statements.back().source_address;
    IrBlock exit_block;
    exit_block.address = lifter.blocks.back()->end_address;
    IrStatement statement;
    statement.op = IrOp::Return;
    statement.width = lifter.pointer_width;
    statement.source_address = exit_block.address;
    statement.a = IrOperand::register_ref(lifter.return_register, lifter.pointer_width);
    exit_block.statements.push_back(std::move(statement));
    lifter.out.blocks.push_back(std::move(exit_block));
    lifter.out.partial = true;
    lifter.note("conditional fallthrough leaves the function; exit path is unmodelled",
                "fallthrough_exit", branch_addr);
  }
  // The exit blocks of conditional tail calls, one per target: a call of the target, with its
  // inferred signature when it is a known function of the image, and a return of its result.
  enum class TailExitKind : std::uint8_t { Modelled, NoReturn, Known, Unresolved };
  struct TailExitInfo {
    std::uint32_t block = 0;
    TailExitKind kind = TailExitKind::Unresolved;
  };
  std::map<std::uint64_t, TailExitInfo> tail_exit_by_target;
  for (const ConditionalTailCall& pending : conditional_tail_calls) {
    if (pending.block >= lifter.out.blocks.size() ||
        pending.statement >= lifter.out.blocks[pending.block].statements.size()) {
      continue;  // the block was not kept (the statement limit stopped the lift)
    }
    const Instruction& instruction = *pending.instruction;
    const std::uint64_t target = instruction.direct_target.value();
    auto exit = tail_exit_by_target.find(target);
    if (exit == tail_exit_by_target.end()) {
      IrBlock exit_block;
      exit_block.address = target;
      IrStatement call;
      call.op = IrOp::Call;
      call.source_address = instruction.address;
      call.width = lifter.pointer_width;
      call.a = IrOperand::constant_value(target, lifter.pointer_width);
      TailExitKind kind = TailExitKind::Unresolved;
      if (const LibcModel* model = lifter.modelled_call(call.a); model != nullptr) {
        lifter.resolve_model_call(call, *model);
        kind = TailExitKind::Modelled;
      } else if (const auto* prototype = internal::no_return_prototype(image, analysis, call.a)) {
        // A conditional tail call of a bound no-return import with a fixed prototype (G21-T5).
        internal::apply_no_return_prototype(image, call, *prototype);
        kind = TailExitKind::NoReturn;
      } else if (const auto callee = lifter.known_callee(instruction)) {
        // A conditional tail call: the branch pushes no return address either (G21-T3).
        lifter.resolve_call_statement(call, *callee, 0);
        kind = TailExitKind::Known;
      } else {
        lifter.out.partial = true;
        kind = TailExitKind::Unresolved;
      }
      exit_block.statements.push_back(std::move(call));
      // A conditional tail call to a function that does not return (G24-T3): nothing comes back.
      if (!internal::end_block_at_no_return_call(analysis, exit_block, lifter.pointer_width)) {
        IrStatement tail;
        tail.op = IrOp::Return;
        tail.source_address = instruction.address;
        tail.width = lifter.pointer_width;
        tail.a = IrOperand::register_ref(lifter.return_register, lifter.pointer_width);
        exit_block.statements.push_back(std::move(tail));
      }
      exit = tail_exit_by_target
                 .emplace(target,
                          TailExitInfo{static_cast<std::uint32_t>(lifter.out.blocks.size()), kind})
                 .first;
      lifter.out.blocks.push_back(std::move(exit_block));
    }
    // Record each conditional branch site's own structured note even when multiple branches share
    // the same deduplicated external exit block (#402).
    switch (exit->second.kind) {
      case TailExitKind::Modelled:
        lifter.add_note_once(
            "conditional_tail_call_model",
            "a conditional jump to a C library function is lifted as a branch to a call of its "
            "model, followed by a return",
            instruction.address);
        break;
      case TailExitKind::Known:
        lifter.add_note_once(
            "conditional_tail_call_known",
            "a conditional jump to a known function is lifted as a branch to a call with its "
            "inferred arguments and result, followed by a return",
            instruction.address);
        break;
      case TailExitKind::Unresolved:
        lifter.add_note_once("conditional_tail_call",
                             "conditional jump leaves the function; treated as a tail call",
                             instruction.address);
        lifter.out.unresolved_calls.push_back(lifter.classify_unresolved_call(
            instruction, IrOperand::constant_value(target, lifter.pointer_width)));
        break;
      case TailExitKind::NoReturn:
        break;
    }
    lifter.out.blocks[pending.block].statements[pending.statement].b =
        IrOperand::block_ref(exit->second.block);
  }
  const ReturnRegisters return_registers = image.architecture == Architecture::AArch64
                                               ? ReturnRegisters{"x0", "v0", true}
                                               : ReturnRegisters{"rax", "xmm0", false};
  if (auto kept =
          keep_blocks_reachable_from_entry(lifter.out, analysis, function.id, lifter.pointer_width);
      !kept) {
    return make_error<IrFunction>(kept.diagnostic().status, kept.diagnostic().code,
                                  kept.diagnostic().message, function.address);
  }
  if (lifter.uses_canary) {
    note_canary_assumptions(lifter.out);
  }
  resolve_return_registers(lifter.out, return_registers);
  internal::canonicalise_registers(lifter.out, image.architecture);
  if (options.run_passes) {
    run_ir_passes(lifter.out, PassOptions{image.architecture, image.format, {}});
    // After the passes: copy propagation changes which registers a statement
    // reads, so the checks are only sound on the final IR. The corpus test's
    // replayed pipeline calls the same helper, so it sees exactly this IR.
    internal::finish_lifted_function(lifter.out, image.architecture, image.format);
  } else if (image.architecture == Architecture::X86_64) {
    // With the passes or without them: the model's result must not be read as
    // a value in either form.
    internal::check_sign_only_results(lifter.out);
  }
  return lifter.out;
}

}  // namespace

namespace {

/// Fills `call_names` (G24-T4): the name of each direct call target that has one, and the import
/// of each GOT slot an indirect call reads (`call *slot(%rip)`, a `-fno-plt` call).
void name_call_targets(const AnalysisResult& analysis, const Function& lifted_function,
                       IrFunction& function) {
  std::set<std::uint64_t> direct_targets;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op != IrOp::Call) {
        continue;
      }
      // A proven indirect target (G21-T6-S3) is named like a direct one: the printer's bounded
      // target comment shows it.
      direct_targets.insert(statement.indirect_targets.begin(), statement.indirect_targets.end());
      const IrOperand& target = statement.a;
      if (target.kind == IrOperandKind::Constant && target.constant != 0) {
        direct_targets.insert(target.constant);
      } else if (target.kind == IrOperandKind::Memory && target.reg.empty() &&
                 target.index.empty() && lifted_function.import_name.empty()) {
        // An import stub's own jump through its slot keeps its slot form: printed by name, it
        // would read as a call of the stub to itself.
        if (const auto slot = analysis.import_slots.find(target.constant);
            slot != analysis.import_slots.end() && is_c_identifier(slot->second)) {
          function.call_names.emplace(target.constant, slot->second);
          function.import_call_targets.insert(target.constant);
        }
      }
    }
  }
  if (direct_targets.empty()) {
    return;
  }
  // One pass over the functions, which are not assumed to be in address order.
  for (const Function& callee : analysis.functions) {
    if (direct_targets.contains(callee.address)) {
      if (std::string name = function_call_name(callee); !name.empty()) {
        function.call_names.emplace(callee.address, std::move(name));
        if (!callee.import_name.empty()) {
          function.import_call_targets.insert(callee.address);
        }
      }
    }
  }
}

}  // namespace

Result<IrFunction> lift_function(const BinaryImage& image, const AnalysisResult& analysis,
                                 const Function& function, const LiftOptions& options) {
  LiftOptions shared = options;
  if (shared.call_summaries == nullptr) {
    shared.call_summaries = std::make_shared<CallSummaryCache>();
  }
  // The lifted function is on the path, asked with the budget its callees get: a call back into it
  // is a cycle, and its direct callees may be as tall as kMaxCallHeight.
  PathFrame frame(CallSummaryAccess::impl(*shared.call_summaries), function.address,
                  kMaxCallHeight + 1);
  auto lifted = lift_body(image, analysis, function, shared);
  if (lifted) {
    // Owner decision 3 (G24-T3): Complete needs at least one returning path. A function whose
    // every path ends in a call that does not return has nothing the oracle could compare.
    bool returns = false;
    bool ends_unreachable = false;
    for (const IrBlock& block : lifted.value().blocks) {
      for (const IrStatement& statement : block.statements) {
        if (statement.op == IrOp::Return) {
          (statement.unreachable ? ends_unreachable : returns) = true;
        }
      }
    }
    if (ends_unreachable && !returns) {
      lifted.value().partial = true;
      lifted.value().add_note(
          "no_returning_path",
          "no path returns: every path ends in a call that does not return, so nothing is "
          "compared");
    }
    // Itanium LSDA (G23-T4): a call inside a protected range is marked with the landing pad it
    // may unwind to. Exception handling is not modelled (the handler is not reached from the
    // call in the IR), so a function with a protected range is never Complete: the owner
    // decision on whether one can ever be is open, and this is its conservative default.
    if (!function.exception_ranges.empty()) {
      lifted.value().partial = true;
      std::size_t named = 0;
      for (const ExceptionRange& range : function.exception_ranges) {
        if (named == 4) {
          break;
        }
        char text[192];
        std::snprintf(text, sizeof(text),
                      "exception handling is not modelled: protected range "
                      "0x%llx..0x%llx may unwind to landing pad 0x%llx",
                      static_cast<unsigned long long>(range.start),
                      static_cast<unsigned long long>(range.end),
                      static_cast<unsigned long long>(range.landing_pad));
        lifted.value().add_note("exception_handling", text);
        ++named;
      }
      if (function.exception_ranges.size() > named) {
        lifted.value().add_note("exception_handling",
                                std::to_string(function.exception_ranges.size() - named) +
                                    " more protected range(s) not listed");
      }
      for (IrBlock& block : lifted.value().blocks) {
        for (IrStatement& statement : block.statements) {
          if (statement.op != IrOp::Call) {
            continue;
          }
          for (const ExceptionRange& range : function.exception_ranges) {
            if (statement.source_address >= range.start && statement.source_address < range.end) {
              statement.exception_handler = range.landing_pad;
              break;
            }
          }
        }
      }
    }
    if (function.from_exception_handler) {
      lifted.value().partial = true;
      lifted.value().add_note(
          "exception_landing_pad",
          "entered as an exception landing pad; exception handling is not modelled");
    }
    name_call_targets(analysis, function, lifted.value());
    if (options.rtti && (image.architecture == Architecture::X86_64 ||
                         image.architecture == Architecture::AArch64)) {
      name_vtable_calls(lifted.value(), *options.rtti, image.architecture, image.format);
      mark_named_vtable_calls(lifted.value());
    }
    // An import stub prints under its import's own name (`abort`, not `abort@plt`), so the
    // pseudocode stays C; the note says what the function is.
    if (!function.import_name.empty() && is_c_identifier(function.import_name)) {
      lifted.value().name = function.import_name;
      lifted.value().add_note("import_stub", "import stub: jumps to the imported function " +
                                                 function.import_name + " through its GOT slot");
    } else if (!function.stub_target.empty() && is_c_identifier(function.stub_target)) {
      // A stub of a function the image defines itself (`own_fn@plt`) prints under that name too,
      // as its callers print it; it is not an import, so it gets no import note.
      lifted.value().name = function.stub_target;
      lifted.value().add_note(
          "plt_stub", "PLT stub: jumps to " + function.stub_target + " through its GOT slot");
    }
  }
  return lifted;
}

}  // namespace donkey
