#include "donkey/analysis/cfg.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/plt.h"

namespace donkey {
namespace {

// The block bound is one block per decoded instruction, with this floor. A block holds at least one
// instruction, and a function's blocks are built from its own walk, so the bound is linear in the
// code that was decoded (which the file size limits): a large image is not cut at a fixed size.
constexpr std::size_t kMinBlockBound = 200'000;
// The traversal work bound: visits of instructions by all functions' walks, repeats included, at
// most kVisitsPerInstruction per decoded instruction and never fewer than kMinVisitBudget. A real
// binary visits each instruction about once (shared code is rare), so the bound is far above it.
constexpr std::size_t kMinVisitBudget = 4'000'000;
constexpr std::size_t kVisitsPerInstruction = 16;

std::string fallback_name(std::uint64_t address) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "sub_%llx", static_cast<unsigned long long>(address));
  return buffer;
}

bool terminates_flow(InstructionClass classification) {
  return classification == InstructionClass::Jump ||
         classification == InstructionClass::ConditionalJump ||
         classification == InstructionClass::Return ||
         classification == InstructionClass::Interrupt;
}

/// Whether a MIPS branch, call or return runs its delay slot (the instruction after it) first. The
/// slot is part of the same block as the transfer. Other architectures have no delay slots.
bool has_delay_slot(Architecture architecture, const Instruction& instruction) {
  return (architecture == Architecture::Mips32 || architecture == Architecture::Mips64) &&
         (instruction.classification == InstructionClass::Call ||
          instruction.classification == InstructionClass::Jump ||
          instruction.classification == InstructionClass::ConditionalJump ||
          instruction.classification == InstructionClass::Return);
}

/// The MIPS branch-likely forms (`beql`, `bnel`, `bc1tl`, `bltzall`). Their slot runs only when the
/// branch is taken, which the traversal does not model, so such a branch makes the graph partial.
/// `bal`, `bltzal` and `bgezal` link but are not likely forms.
bool is_branch_likely(const std::string& mnemonic) {
  return mnemonic.size() > 2 && mnemonic.front() == 'b' && mnemonic.back() == 'l' &&
         mnemonic != "bal" && mnemonic != "bltzal" && mnemonic != "bgezal";
}

/// Records a partial reason once per code, however many places hit it.
void note_once(ControlFlowGraph& graph, const char* code, const std::string& message,
               std::uint64_t address) {
  graph.partial = true;
  for (const Diagnostic& diagnostic : graph.diagnostics) {
    if (diagnostic.code == code) {
      return;
    }
  }
  graph.diagnostics.push_back(Diagnostic::make(Status::Partial, code, message, address));
}

// ---- jump tables -----------------------------------------------------------

constexpr std::uint64_t kMaxJumpTableEntries = 4096;

std::string x86_family(const std::string& name) {
  static const char* const kRows[][5] = {
      {"rax", "eax", "ax", "al", "ah"}, {"rbx", "ebx", "bx", "bl", "bh"},
      {"rcx", "ecx", "cx", "cl", "ch"}, {"rdx", "edx", "dx", "dl", "dh"},
      {"rsi", "esi", "si", "sil", ""},  {"rdi", "edi", "di", "dil", ""},
      {"rbp", "ebp", "bp", "bpl", ""},  {"rsp", "esp", "sp", "spl", ""},
  };
  for (const auto& row : kRows) {
    for (const char* alias : row) {
      if (alias[0] != '\0' && name == alias) {
        return row[0];
      }
    }
  }
  if (name.size() >= 2 && name[0] == 'r' && name[1] >= '0' && name[1] <= '9') {
    std::size_t digits = 1;
    while (digits < name.size() && name[digits] >= '0' && name[digits] <= '9') {
      ++digits;
    }
    return name.substr(0, digits);
  }
  return name;
}

std::uint64_t width_mask(std::uint8_t width) {
  return width >= 8 ? ~0ULL : ((1ULL << (width * 8U)) - 1U);
}

/// Reads `size` bytes at `address` from a file-backed section that is not writable. Table
/// bytes are trusted only from there: a writable table could change at run time, and memory
/// the file does not hold cannot be read. PT_GNU_RELRO (`read_only_after_relocation`) is not
/// an exception: the reader returns the original file bytes, but the loader applies
/// relocations only to relocatable objects, so a relocated RELRO slot's file value is the
/// pre-relocation addend, not the runtime pointer. A RELRO table therefore stays unresolved
/// unless a future reader resolves its relocations.
std::optional<std::uint64_t> read_table_entry(const BinaryImage& image,
                                              std::span<const std::byte> file,
                                              std::uint64_t address, std::size_t size) {
  for (const Section& section : image.sections) {
    if (!section.has_file_data || section.writable || address < section.address ||
        address - section.address >= section.file_size ||
        section.file_size - (address - section.address) < size) {
      continue;
    }
    const std::uint64_t offset = section.file_offset + (address - section.address);
    if (offset > file.size() || file.size() - offset < size) {
      return std::nullopt;
    }
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < size; ++i) {
      const auto byte = static_cast<std::uint64_t>(file[static_cast<std::size_t>(offset + i)]);
      // Entries use the image's byte order, as the load that reads them does: the
      // lowest address holds the most significant byte when the image is big-endian.
      const std::size_t significance = image.endian == Endian::Big ? size - 1 - i : i;
      value |= byte << (8U * significance);
    }
    return value;
  }
  return std::nullopt;
}

/// Sign-extends the low `bytes` bytes of `value` to 64 bits.
std::uint64_t sign_extend_bytes(std::uint64_t value, std::size_t bytes) {
  if (bytes == 0 || bytes >= 8) {
    return value;
  }
  const std::uint64_t sign = 1ULL << (bytes * 8U - 1U);
  value &= width_mask(static_cast<std::uint8_t>(bytes));
  return (value ^ sign) - sign;
}

bool same_memory(const MemoryOperand& a, const MemoryOperand& b) {
  return a.segment == b.segment && x86_family(a.base) == x86_family(b.base) &&
         x86_family(a.index) == x86_family(b.index) && a.scale == b.scale &&
         a.displacement == b.displacement;
}

/// Instructions whose only register result is their first operand. Only these
/// may leave that operand unknown: `xchg` or `cmpxchg` also write another
/// register, so with an unknown input they must stop the slice.
bool writes_only_first_operand(const std::string& m) {
  return m == "mov" || m == "movabs" || m == "movzx" || m == "movsx" || m == "movsxd" ||
         m == "lea" || m == "add" || m == "sub" || m == "and" || m == "or" || m == "xor" ||
         m == "shl" || m == "sal" || m == "shr" || m == "sar" || m == "imul";
}

/// Concrete evaluation of the straight-line code between a jump table's
/// bounds check and its jump, for one selector value. Only the instructions
/// table dispatch uses are understood; anything else stops the evaluation.
class TableSlice {
 public:
  /// `guard_selector`: the compared register must keep the index until the
  /// jump (false when the index is kept in a stack slot instead).
  TableSlice(const BinaryImage& image, std::span<const std::byte> file, const Operand& selector,
             std::uint64_t value, bool x86_64, bool guard_selector = true)
      : image_(image),
        file_(file),
        selector_(selector),
        value_(value),
        x86_64_(x86_64),
        guard_selector_(guard_selector) {
    if (selector.kind == OperandKind::Register) {
      registers_[x86_family(selector.reg)] = value & width_mask(selector.size);
    }
  }

  bool step(const Instruction& instruction) {
    const std::string& m = instruction.mnemonic;
    const auto& ops = instruction.structured_operands;
    if (m == "nop" || m == "endbr64" || m == "endbr32") {
      return true;
    }
    if (m == "cdqe") {
      auto eax = read_register("eax", 4);
      if (!eax) {
        return false;
      }
      return write_register(
          "rax", 8,
          static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(*eax))));
    }
    if (ops.size() == 2 && ops[0].kind == OperandKind::Memory && m == "mov" &&
        is_stack_slot(ops[0].memory)) {
      // A spill to the stack (clang -O0 keeps the index in a slot).
      auto value = value_of(ops[1], instruction);
      if (!value) {
        return false;
      }
      slots_[slot_key(ops[0].memory)] = *value & width_mask(ops[0].size == 0 ? 8 : ops[0].size);
      return true;
    }
    if (ops.size() != 2 || ops[0].kind != OperandKind::Register) {
      return false;
    }
    const Operand& dest = ops[0];
    const bool writes_selector = guard_selector_ && selector_.kind == OperandKind::Register &&
                                 x86_family(dest.reg) == x86_family(selector_.reg);
    // A destination written from a value the slice does not know (an unrelated
    // register, or memory it cannot read) is unknown from here on. Only a jump
    // that needs it fails; the selector itself must never change.
    if (m == "lea") {
      if (writes_selector) {
        return false;
      }
      auto address = address_of(ops[1], instruction, /*effective_address=*/true);
      return address ? write_register(dest.reg, dest.size, *address) : forget_register(dest.reg);
    }
    auto source = value_of(ops[1], instruction);
    if (!source) {
      return !writes_selector && writes_only_first_operand(m) && forget_register(dest.reg);
    }
    std::uint64_t result = 0;
    if (m == "mov" || m == "movabs") {
      result = *source;
    } else if (m == "movsxd" || m == "movsx") {
      result = static_cast<std::uint64_t>(sign_extend(*source, ops[1].size));
    } else if (m == "movzx") {
      result = *source & width_mask(ops[1].size);
    } else {
      auto current = read_register(dest.reg, dest.size);
      if (!current) {
        return !writes_selector && writes_only_first_operand(m) && forget_register(dest.reg);
      }
      const unsigned shift_mask = (dest.size >= 8 || dest.size == 0) ? 63U : 31U;
      if (m == "add") {
        result = *current + *source;
      } else if (m == "sub") {
        result = *current - *source;
      } else if (m == "shl" || m == "sal") {
        result = *current << (*source & shift_mask);
      } else if (m == "shr") {
        result = (*current & width_mask(dest.size)) >> (*source & shift_mask);
      } else if (m == "and") {
        result = *current & *source;
      } else if (m == "or") {
        result = *current | *source;
      } else {
        return false;
      }
    }
    if (writes_selector &&
        (result & width_mask(selector_.size)) != (value_ & width_mask(selector_.size))) {
      return false;  // the selector is changed, not just zero-extended (mov edi, edi)
    }
    return write_register(dest.reg, dest.size, result);
  }

  std::optional<std::uint64_t> jump_target(const Instruction& jump) {
    if (jump.structured_operands.size() != 1) {
      return std::nullopt;
    }
    return value_of(jump.structured_operands[0], jump);
  }

  /// The memory reads the slice made for table entries: address and byte size (G24-T5).
  const std::vector<std::pair<std::uint64_t, std::uint8_t>>& table_reads() const {
    return table_reads_;
  }

 private:
  static std::int64_t sign_extend(std::uint64_t value, std::uint8_t width) {
    if (width == 0 || width >= 8) {
      return static_cast<std::int64_t>(value);
    }
    const unsigned bits = width * 8U;
    const std::uint64_t sign = 1ULL << (bits - 1U);
    value &= width_mask(width);
    return static_cast<std::int64_t>((value ^ sign) - sign);
  }

  std::optional<std::uint64_t> read_register(const std::string& name, std::uint8_t width) {
    if (name == "rip" || name.empty()) {
      return std::nullopt;
    }
    const auto it = registers_.find(x86_family(name));
    if (it == registers_.end()) {
      return std::nullopt;
    }
    const unsigned shift = (name.size() == 2 && name[1] == 'h') ? 8U : 0U;
    return (it->second >> shift) & width_mask(width == 0 ? 8 : width);
  }

  /// The register now holds a value the slice does not know.
  bool forget_register(const std::string& name) {
    registers_.erase(x86_family(name));
    return true;
  }

  bool write_register(const std::string& name, std::uint8_t width, std::uint64_t value) {
    const std::string family = x86_family(name);
    if (width >= 8 || width == 0) {
      registers_[family] = value;
    } else if (width == 4) {
      registers_[family] = value & 0xffffffffULL;  // 32-bit writes zero-extend
    } else {
      return false;  // partial-register merges are not needed for dispatch
    }
    return true;
  }

  /// `effective_address`: the operand is `lea`'s, which ignores a segment override. Any other
  /// fs- or gs-relative operand is an offset into the thread block, not an address.
  std::optional<std::uint64_t> address_of(const Operand& operand, const Instruction& at,
                                          bool effective_address = false) {
    if (operand.kind != OperandKind::Memory) {
      return std::nullopt;
    }
    const MemoryOperand& mem = operand.memory;
    if (!mem.segment.empty() && !effective_address) {
      return std::nullopt;
    }
    std::uint64_t address = static_cast<std::uint64_t>(mem.displacement);
    if (mem.base == "rip") {
      address += at.address + at.length;
    } else if (!mem.base.empty()) {
      auto base = read_register(mem.base, 8);
      if (!base) {
        return std::nullopt;
      }
      address += *base;
    }
    if (!mem.index.empty()) {
      auto index = read_register(mem.index, 8);
      if (!index) {
        return std::nullopt;
      }
      address += *index * static_cast<std::uint64_t>(mem.scale == 0 ? 1 : mem.scale);
    }
    return x86_64_ ? address : (address & 0xffffffffULL);
  }

  std::optional<std::uint64_t> value_of(const Operand& operand, const Instruction& at) {
    switch (operand.kind) {
      case OperandKind::Immediate:
        return static_cast<std::uint64_t>(operand.immediate);
      case OperandKind::Register:
        return read_register(operand.reg, operand.size);
      case OperandKind::Memory: {
        if (!operand.memory.segment.empty()) {
          return std::nullopt;  // thread-block memory: neither the selector nor a stack slot
        }
        if (selector_.kind == OperandKind::Memory &&
            same_memory(operand.memory, selector_.memory)) {
          return value_ & width_mask(operand.size);
        }
        if (is_stack_slot(operand.memory)) {
          const auto slot = slots_.find(slot_key(operand.memory));
          if (slot == slots_.end()) {
            return std::nullopt;  // a stack value from before the slice
          }
          return slot->second & width_mask(operand.size == 0 ? 8 : operand.size);
        }
        auto address = address_of(operand, at);
        if (!address) {
          return std::nullopt;
        }
        const std::size_t size = operand.size == 0 ? (x86_64_ ? 8 : 4) : operand.size;
        auto value = read_image(*address, size);
        if (value.has_value()) {
          table_reads_.emplace_back(*address, static_cast<std::uint8_t>(size));
        }
        return value;
      }
      case OperandKind::Unknown:
        break;
    }
    return std::nullopt;
  }

  std::optional<std::uint64_t> read_image(std::uint64_t address, std::size_t size) const {
    return read_table_entry(image_, file_, address, size);
  }

  const BinaryImage& image_;
  std::span<const std::byte> file_;
  const Operand& selector_;
  std::uint64_t value_;
  bool x86_64_;
  bool guard_selector_ = true;
  std::unordered_map<std::string, std::uint64_t> registers_;
  std::map<std::pair<std::string, std::int64_t>, std::uint64_t> slots_;
  std::vector<std::pair<std::uint64_t, std::uint8_t>> table_reads_;

 public:
  static bool is_stack_slot(const MemoryOperand& memory) {
    const std::string base = x86_family(memory.base);
    return memory.segment.empty() && memory.index.empty() && (base == "rbp" || base == "rsp");
  }
  static std::pair<std::string, std::int64_t> slot_key(const MemoryOperand& memory) {
    return {memory.segment + x86_family(memory.base), memory.displacement};
  }
};

bool flags_writer(const std::string& m) {
  return m == "cmp" || m == "test" || m == "add" || m == "sub" || m == "and" || m == "or" ||
         m == "xor" || m == "inc" || m == "dec" || m == "neg" || m == "shl" || m == "shr" ||
         m == "sar" || m == "imul" || m == "sal";
}

/// The registers a call may change (x86-64 System V and the x86-32 cdecl registers, the union):
/// a value read across a call is unknown unless the register is callee-saved.
bool call_clobbers(const std::string& family) {
  return family != "rbx" && family != "rbp" && family != "rsp" && family != "r12" &&
         family != "r13" && family != "r14" && family != "r15";
}

/// Whether `instruction` may write the register family, explicitly or implicitly (a call's
/// clobber, a multiply's rdx:rax, a string instruction's rsi/rdi/rcx). A scan for the nearest
/// write must stop at it: a constant found past it is not the register's value.
bool writes_register(const Instruction& instruction, const std::string& family) {
  if (instruction.mnemonic == "cmp" || instruction.mnemonic == "test") {
    return false;  // flags only
  }
  const auto& operands = instruction.structured_operands;
  if (!operands.empty() && operands[0].kind == OperandKind::Register &&
      x86_family(operands[0].reg) == family) {
    return true;
  }
  // `xadd rbx, rax` also writes its second operand (rax receives the old rbx), so a scan
  // for rax must stop there instead of looking past it for an older definition.
  if (instruction.mnemonic == "xadd" && operands.size() >= 2 &&
      operands[1].kind == OperandKind::Register && x86_family(operands[1].reg) == family) {
    return true;
  }
  if (instruction.classification == InstructionClass::Call && call_clobbers(family)) {
    return true;
  }
  static const char* const kImplicit[] = {
      "mul",        "div",    "idiv",    "cpuid",    "rdtsc", "rdtscp", "rdpmc",   "rdmsr",
      "rdrand",     "xgetbv", "syscall", "sysenter", "leave", "xchg",   "cmpxchg", "cmpxchg8b",
      "cmpxchg16b", "mulx",   "cdq",     "cqo",      "cwd",   "cdqe",   "cwde",    "cbw",
      "xlat",       "xlatb",  "lahf",    "movsb",    "movsd", "movsq",  "stosb",   "stosd",
      "stosq",      "lodsb",  "lodsd",   "lodsq",    "scasb", "scasd",  "scasq",   "cmpsb",
      "cmpsd",      "cmpsq",  "popf",    "popfq",    "iret",  "iretq"};
  for (const char* name : kImplicit) {
    if (instruction.mnemonic == name) {
      return true;
    }
  }
  return false;
}

// ---- AArch64 jump tables ---------------------------------------------------

struct Aarch64Register {
  int index = -1;  ///< 0..30, or -1 for the zero register
  std::uint8_t width = 8;
};

std::optional<Aarch64Register> parse_aarch64_register(const std::string& name) {
  if (name == "xzr") {
    return Aarch64Register{-1, 8};
  }
  if (name == "wzr") {
    return Aarch64Register{-1, 4};
  }
  if (name.size() < 2 || (name[0] != 'x' && name[0] != 'w')) {
    return std::nullopt;
  }
  int number = 0;
  for (std::size_t i = 1; i < name.size(); ++i) {
    if (name[i] < '0' || name[i] > '9') {
      return std::nullopt;
    }
    number = number * 10 + (name[i] - '0');
    if (number > 30) {
      return std::nullopt;
    }
  }
  return Aarch64Register{number, static_cast<std::uint8_t>(name[0] == 'x' ? 8 : 4)};
}

/// A register operand with no shift or extension applied to it.
bool is_plain_register(const Operand& operand) {
  return operand.kind == OperandKind::Register && operand.shift == ShiftKind::None &&
         operand.extend == ExtendKind::None;
}

/// Concrete evaluation of the AArch64 straight-line code between a jump
/// table's bounds check and its `br`, for one selector value. Only what GCC
/// and Clang emit for table dispatch is understood: `mov`, `adr`, `adrp`, `add`
/// with an immediate or an extended and shifted register, and loads from a
/// register offset. `nop` is understood too: a linker that relaxes the
/// `adrp`/`add` pair that forms a table address (LLD does) writes a `nop` for
/// the `adrp` and an `adr` for the `add`. Anything else stops the evaluation.
class Aarch64TableSlice {
 public:
  Aarch64TableSlice(const BinaryImage& image, std::span<const std::byte> file, unsigned selector,
                    std::uint64_t value)
      : image_(image), file_(file) {
    registers_[selector] = value;
  }

  bool step(const Instruction& instruction) {
    const std::string& m = instruction.mnemonic;
    const auto& ops = instruction.structured_operands;
    if (m == "nop" && ops.empty()) {
      return true;  // changes no register
    }
    if (m == "mov" && ops.size() == 2 && is_plain_register(ops[0]) &&
        (is_plain_register(ops[1]) ||
         (ops[1].kind == OperandKind::Immediate && ops[1].shift == ShiftKind::None))) {
      auto value = value_of(ops[1]);
      return value.has_value() ? write(ops[0].reg, *value) : forget(ops[0].reg);
    }
    if ((m == "adr" || m == "adrp") && ops.size() == 2 && is_plain_register(ops[0]) &&
        ops[1].kind == OperandKind::Immediate && ops[1].shift == ShiftKind::None) {
      const auto dest = parse_aarch64_register(ops[0].reg);
      return dest.has_value() && dest->width == 8 &&
             write(ops[0].reg, static_cast<std::uint64_t>(ops[1].immediate));
    }
    if (m == "add" && ops.size() == 3 && is_plain_register(ops[0]) &&
        ops[1].kind == OperandKind::Register) {
      const auto base = read(ops[1].reg);
      std::optional<std::uint64_t> addend;
      if (ops[2].kind == OperandKind::Immediate && ops[2].shift == ShiftKind::None &&
          ops[2].extend == ExtendKind::None) {
        addend = static_cast<std::uint64_t>(ops[2].immediate);
      } else if (ops[2].kind == OperandKind::Register) {
        addend = apply_extend(read(ops[2].reg), ops[2]);
      }
      return base.has_value() && addend.has_value() ? write(ops[0].reg, *base + *addend)
                                                    : forget(ops[0].reg);
    }
    if (ops.size() == 2 && is_plain_register(ops[0]) && ops[1].kind == OperandKind::Memory) {
      return load(m, ops[0], ops[1]);
    }
    return false;
  }

  /// The address the jump goes to: the value of its register.
  std::optional<std::uint64_t> jump_target(const Instruction& jump) const {
    const auto& ops = jump.structured_operands;
    if (ops.size() != 1 || ops[0].kind != OperandKind::Register) {
      return std::nullopt;
    }
    return read(ops[0].reg);
  }

  /// The memory reads the slice made for table entries: address and byte size (G24-T5).
  const std::vector<std::pair<std::uint64_t, std::uint8_t>>& table_reads() const {
    return table_reads_;
  }

 private:
  /// The register operand's value after its AArch64 extension and then its
  /// shift. The extension and shift amount are read from the operand, which
  /// is where the decoder reports them.
  static std::optional<std::uint64_t> apply_extend(std::optional<std::uint64_t> value,
                                                   const Operand& operand) {
    if (!value.has_value()) {
      return std::nullopt;
    }
    std::uint64_t v = *value;
    switch (operand.extend) {
      case ExtendKind::None:
      case ExtendKind::Uxtx:
      case ExtendKind::Sxtx:
        break;
      case ExtendKind::Uxtb:
        v &= 0xffULL;
        break;
      case ExtendKind::Uxth:
        v &= 0xffffULL;
        break;
      case ExtendKind::Uxtw:
        v &= 0xffffffffULL;
        break;
      case ExtendKind::Sxtb:
        v = sign_extend_bytes(v, 1);
        break;
      case ExtendKind::Sxth:
        v = sign_extend_bytes(v, 2);
        break;
      case ExtendKind::Sxtw:
        v = sign_extend_bytes(v, 4);
        break;
    }
    unsigned amount = 0;
    if (operand.extend != ExtendKind::None || operand.shift == ShiftKind::Lsl) {
      amount = operand.shift_amount;
    } else if (operand.shift != ShiftKind::None) {
      return std::nullopt;  // lsr, asr or ror of a table offset is not dispatch code
    }
    if (amount > 63) {
      return std::nullopt;
    }
    return v << amount;
  }

  std::optional<std::uint64_t> value_of(const Operand& operand) const {
    if (operand.kind == OperandKind::Register) {
      return read(operand.reg);
    }
    if (operand.kind == OperandKind::Immediate) {
      return static_cast<std::uint64_t>(operand.immediate);
    }
    return std::nullopt;
  }

  std::optional<std::uint64_t> read(const std::string& name) const {
    const auto reg = parse_aarch64_register(name);
    if (!reg.has_value()) {
      return std::nullopt;
    }
    if (reg->index < 0) {
      return 0;
    }
    const auto& value = registers_[static_cast<std::size_t>(reg->index)];
    if (!value.has_value()) {
      return std::nullopt;  // a value from before the slice
    }
    return reg->width == 4 ? (*value & 0xffffffffULL) : *value;
  }

  /// The register now holds a value the slice does not know.
  bool forget(const std::string& name) {
    const auto reg = parse_aarch64_register(name);
    if (!reg.has_value()) {
      return false;
    }
    if (reg->index >= 0) {
      registers_[static_cast<std::size_t>(reg->index)].reset();
    }
    return true;
  }

  bool write(const std::string& name, std::uint64_t value) {
    const auto reg = parse_aarch64_register(name);
    if (!reg.has_value()) {
      return false;
    }
    if (reg->index < 0) {
      return true;  // a discarded result
    }
    // A 32-bit write zeroes the upper half, as the architecture does.
    registers_[static_cast<std::size_t>(reg->index)] =
        reg->width == 4 ? (value & 0xffffffffULL) : value;
    return true;
  }

  /// The address a load reads: `[xN, #imm]`, or `[xN, wM, uxtw #s]` and the
  /// like. Empty when the base or the index is not known.
  std::optional<std::uint64_t> load_address(const MemoryOperand& mem, const Operand& source) const {
    const auto base = read(mem.base);
    if (!base.has_value()) {
      return std::nullopt;
    }
    if (mem.index.empty()) {
      return *base + static_cast<std::uint64_t>(mem.displacement);
    }
    const auto index_reg = parse_aarch64_register(mem.index);
    // A 32-bit index register needs an extension, as the architecture requires.
    if (!index_reg.has_value() || (index_reg->width == 4 && source.extend == ExtendKind::None) ||
        mem.displacement != 0) {
      return std::nullopt;
    }
    const auto offset = apply_extend(read(mem.index), source);
    if (!offset.has_value()) {
      return std::nullopt;
    }
    return *base + *offset;
  }

  /// `ldrb`, `ldrh`, `ldr`, and the signed `ldrsb`, `ldrsh`, `ldrsw`, from
  /// `[xN, offset]` or `[xN, wM, uxtw #s]` and the like.
  bool load(const std::string& m, const Operand& dest, const Operand& source) {
    const MemoryOperand& mem = source.memory;
    const auto dest_reg = parse_aarch64_register(dest.reg);
    if (!dest_reg.has_value() || mem.writeback || mem.base.empty()) {
      return false;
    }
    const auto base_reg = parse_aarch64_register(mem.base);
    if (!base_reg.has_value() || base_reg->width != 8) {
      return false;
    }
    std::size_t bytes = 0;
    bool is_signed = false;
    if (m == "ldrb") {
      bytes = 1;
    } else if (m == "ldrh") {
      bytes = 2;
    } else if (m == "ldrsb") {
      bytes = 1;
      is_signed = true;
    } else if (m == "ldrsh") {
      bytes = 2;
      is_signed = true;
    } else if (m == "ldrsw") {
      bytes = 4;
      is_signed = true;
      if (dest_reg->width != 8) {
        return false;
      }
    } else if (m == "ldr") {
      bytes = dest_reg->width;
    } else {
      return false;
    }
    const auto address = load_address(mem, source);
    const auto raw =
        address.has_value() ? read_table_entry(image_, file_, *address, bytes) : std::nullopt;
    if (!raw.has_value()) {
      return forget(dest.reg);  // an address or contents the slice does not know
    }
    table_reads_.emplace_back(*address, static_cast<std::uint8_t>(bytes));
    const std::uint64_t value = is_signed ? sign_extend_bytes(*raw, bytes) : *raw;
    return write(dest.reg, value);
  }

  const BinaryImage& image_;
  std::span<const std::byte> file_;
  std::array<std::optional<std::uint64_t>, 31> registers_{};
  std::vector<std::pair<std::uint64_t, std::uint8_t>> table_reads_;
};

/// Record the table's byte range from the entries the slices read (G24-T5). The reads must be
/// exactly one per entry, of one size, at base + i * size: then the table is one contiguous
/// block of data. Any other set (an unrelated memory read in the dispatch code) leaves the
/// range unknown, and its bytes are not treated as data.
void record_table_bytes(JumpTable& table,
                        std::vector<std::pair<std::uint64_t, std::uint8_t>> reads) {
  if (reads.empty() || table.targets.empty()) {
    return;
  }
  std::sort(reads.begin(), reads.end());
  reads.erase(std::unique(reads.begin(), reads.end()), reads.end());
  const std::uint64_t base = reads.front().first;
  const std::uint8_t size = reads.front().second;
  if (size == 0 || reads.size() != table.targets.size()) {
    return;
  }
  for (std::size_t i = 0; i < reads.size(); ++i) {
    if (reads[i].second != size || reads[i].first != base + i * size) {
      return;
    }
  }
  const std::uint64_t end = base + size * reads.size();
  for (const std::uint64_t target : table.targets) {
    if (target >= base && target < end) {
      return;  // a target inside the bytes: they are code, not a table
    }
  }
  table.table_address = base;
  table.entry_size = size;
}

/// Recover the jump table behind the AArch64 `br` at `run.back()`. The bounds
/// check is the conditional branch nearest before it on the path, and the
/// `cmp` must be the instruction immediately before that branch. The path
/// either falls through the branch into the table (Clang: `b.hi default`) or
/// takes the branch into it (GCC: `b.ls table`); in both cases the path must
/// follow the in-range side. Any other shape is left unresolved.
std::optional<JumpTable> resolve_aarch64_jump_table(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, const std::vector<std::uint32_t>& run,
    const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address) {
  if (run.size() < 2) {
    return std::nullopt;
  }
  const Instruction& jump = instructions[run.back()];
  if (jump.mnemonic != "br" || jump.structured_operands.size() != 1 ||
      jump.structured_operands[0].kind != OperandKind::Register) {
    return std::nullopt;
  }
  std::size_t check = run.size();
  for (std::size_t i = run.size() - 1; i-- > 0;) {
    const Instruction& candidate = instructions[run[i]];
    if (candidate.classification == InstructionClass::ConditionalJump) {
      check = i;
      break;
    }
    if (candidate.classification != InstructionClass::Other) {
      return std::nullopt;
    }
  }
  if (check == run.size() || check == 0) {
    return std::nullopt;
  }
  const Instruction& branch = instructions[run[check]];
  const Instruction& cmp = instructions[run[check - 1]];
  if (cmp.mnemonic != "cmp" || cmp.address + cmp.length != branch.address ||
      cmp.structured_operands.size() != 2 || !is_plain_register(cmp.structured_operands[0]) ||
      cmp.structured_operands[1].kind != OperandKind::Immediate ||
      cmp.structured_operands[1].shift != ShiftKind::None ||
      cmp.structured_operands[1].extend != ExtendKind::None) {
    return std::nullopt;
  }
  const auto selector = parse_aarch64_register(cmp.structured_operands[0].reg);
  const std::int64_t bound = cmp.structured_operands[1].immediate;
  if (!selector.has_value() || selector->index < 0 || !branch.direct_target.has_value() ||
      bound < 0 || bound > 4095) {
    return std::nullopt;
  }
  const std::uint64_t fallthrough = branch.address + branch.length;
  const std::uint64_t taken = *branch.direct_target;
  if (taken == fallthrough) {
    return std::nullopt;
  }
  const Instruction& next = instructions[run[check + 1]];
  bool followed_taken = false;
  if (next.address == taken) {
    followed_taken = true;
  } else if (next.address != fallthrough) {
    return std::nullopt;
  }
  // The compare is unsigned. `hi` and `ls` are in range for selector <= bound;
  // `hs` and `lo` for selector < bound. Table code must follow that side.
  const auto k = static_cast<std::uint64_t>(bound);
  bool in_range_taken = false;
  std::uint64_t count = 0;
  if (branch.mnemonic == "b.hi") {
    count = k + 1;
  } else if (branch.mnemonic == "b.hs" || branch.mnemonic == "b.cs") {
    count = k;
  } else if (branch.mnemonic == "b.ls") {
    in_range_taken = true;
    count = k + 1;
  } else if (branch.mnemonic == "b.lo" || branch.mnemonic == "b.cc") {
    in_range_taken = true;
    count = k;
  } else {
    return std::nullopt;
  }
  if (followed_taken != in_range_taken || count == 0 || count > kMaxJumpTableEntries) {
    return std::nullopt;
  }

  JumpTable table;
  table.jump_address = jump.address;
  table.check_address = cmp.address;
  table.default_target = followed_taken ? fallthrough : taken;
  table.selector = cmp.structured_operands[0];
  std::vector<std::pair<std::uint64_t, std::uint8_t>> reads;
  for (std::uint64_t value = 0; value < count; ++value) {
    Aarch64TableSlice slice(image, file, static_cast<unsigned>(selector->index), value);
    for (std::size_t i = check + 1; i + 1 < run.size(); ++i) {
      const Instruction& step = instructions[run[i]];
      if (step.classification != InstructionClass::Other || !slice.step(step)) {
        return std::nullopt;
      }
    }
    const auto target = slice.jump_target(jump);
    if (!target.has_value()) {
      return std::nullopt;
    }
    const Section* section = image.section_for_va(*target);
    if (section == nullptr || !section->executable || !index_by_address.contains(*target)) {
      return std::nullopt;  // one bad entry: the whole table is unproven
    }
    reads.insert(reads.end(), slice.table_reads().begin(), slice.table_reads().end());
    table.targets.push_back(*target);
  }
  record_table_bytes(table, std::move(reads));
  return table;
}

/// The targets of the indirect call `run.back()` (G24-T7): a call through a table whose index
/// the nearest preceding `cmp`/`ja` pair bounds (the same shape the jump-table resolver
/// recognises), and whose base register the same straight-line run sets to a constant address: a
/// `lea` of a rip-relative table, an immediate, or a load from a rip-relative GOT slot. Each
/// entry is read from the file and kept only when it lands on a decoded instruction. One path's
/// result; the join over paths is IndirectCallTargets (G21-T6-S2).
struct PathTargetSet {
  std::vector<std::uint64_t> targets;
  /// An entry was unreadable or was not code: the path is resolved only in part.
  bool partial = false;
};

/// The targets of the AArch64 indirect call `run.back()` (G24-T7): a `blr` of a register that a
/// preceding `ldr`/`ldrsw` loads from a table, whose index the nearest `cmp`/`b.cond` pair bounds
/// (the shape and in-range side rule of the jump-table resolver), and whose base the same
/// straight-line run forms with `adrp`/`add`, `adr` or `mov`. Each bounded entry is evaluated for
/// its index, read from the file, and kept only when it lands on a decoded instruction; one that
/// does not is dropped.
std::optional<PathTargetSet> resolve_aarch64_indirect_call_targets(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, const std::vector<std::uint32_t>& run,
    const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address) {
  if (run.size() < 3) {
    return std::nullopt;
  }
  const Instruction& call = instructions[run.back()];
  if (call.classification != InstructionClass::Call || call.direct_target.has_value() ||
      call.mnemonic != "blr" || call.structured_operands.size() != 1 ||
      call.structured_operands[0].kind != OperandKind::Register) {
    return std::nullopt;
  }
  const auto call_register = parse_aarch64_register(call.structured_operands[0].reg);
  if (!call_register.has_value() || call_register->index < 0 || call_register->width != 8) {
    return std::nullopt;
  }
  // The bounds check: the nearest conditional branch before the call, and the `cmp` right
  // before it, as for a jump table.
  std::size_t check = run.size();
  for (std::size_t i = run.size() - 1; i-- > 0;) {
    const Instruction& candidate = instructions[run[i]];
    if (candidate.classification == InstructionClass::ConditionalJump) {
      check = i;
      break;
    }
    if (candidate.classification != InstructionClass::Other) {
      return std::nullopt;
    }
  }
  if (check == run.size() || check == 0 || check + 1 >= run.size()) {
    return std::nullopt;
  }
  const Instruction& branch = instructions[run[check]];
  const Instruction& cmp = instructions[run[check - 1]];
  if (cmp.mnemonic != "cmp" || cmp.address + cmp.length != branch.address ||
      cmp.structured_operands.size() != 2 || !is_plain_register(cmp.structured_operands[0]) ||
      cmp.structured_operands[1].kind != OperandKind::Immediate ||
      cmp.structured_operands[1].shift != ShiftKind::None ||
      cmp.structured_operands[1].extend != ExtendKind::None) {
    return std::nullopt;
  }
  const auto selector = parse_aarch64_register(cmp.structured_operands[0].reg);
  const std::int64_t bound = cmp.structured_operands[1].immediate;
  if (!selector.has_value() || selector->index < 0 || !branch.direct_target.has_value() ||
      bound < 0 || bound > 4095) {
    return std::nullopt;
  }
  // The dispatch must be on the in-range side, whichever side the branch puts it on.
  const std::uint64_t fallthrough = branch.address + branch.length;
  const std::uint64_t taken = *branch.direct_target;
  if (taken == fallthrough) {
    return std::nullopt;
  }
  const Instruction& next = instructions[run[check + 1]];
  bool followed_taken = false;
  if (next.address == taken) {
    followed_taken = true;
  } else if (next.address != fallthrough) {
    return std::nullopt;
  }
  const std::uint64_t k = static_cast<std::uint64_t>(bound);
  bool in_range_taken = false;
  std::uint64_t count = 0;
  if (branch.mnemonic == "b.hi") {
    count = k + 1;
  } else if (branch.mnemonic == "b.hs" || branch.mnemonic == "b.cs") {
    count = k;
  } else if (branch.mnemonic == "b.ls") {
    in_range_taken = true;
    count = k + 1;
  } else if (branch.mnemonic == "b.lo" || branch.mnemonic == "b.cc") {
    in_range_taken = true;
    count = k;
  } else {
    return std::nullopt;
  }
  if (followed_taken != in_range_taken || count == 0 || count > kMaxJumpTableEntries) {
    return std::nullopt;
  }
  // The call's register must come from the table: its nearest write is a load indexed by the
  // bounded register, or an add of such a load's offset to the table base.
  const auto nearest_write = [&](std::size_t before, int reg) -> std::optional<std::size_t> {
    for (std::size_t i = before; i-- > 0;) {
      const auto& operands = instructions[run[i]].structured_operands;
      if (operands.empty() || operands[0].kind != OperandKind::Register) {
        continue;
      }
      const auto written = parse_aarch64_register(operands[0].reg);
      if (written.has_value() && written->index == reg) {
        return i;
      }
    }
    return std::nullopt;
  };
  const auto is_indexed_load = [&](std::size_t at) {
    const Instruction& load = instructions[run[at]];
    if ((load.mnemonic != "ldr" && load.mnemonic != "ldrsw") ||
        load.structured_operands.size() != 2 ||
        load.structured_operands[1].kind != OperandKind::Memory) {
      return false;
    }
    const auto index = parse_aarch64_register(load.structured_operands[1].memory.index);
    // The compare bounds the selector's low bits only: an index wider than it is not bounded.
    return index.has_value() && index->index == selector->index && index->width <= selector->width;
  };
  // Nothing between the compare and the call may write the index behind the bound's back: an
  // indexed load consumes it for its address (the register may then be the load's own
  // destination, a common GCC shape), anything else clobbers it.
  for (std::size_t i = check + 1; i + 1 < run.size(); ++i) {
    const Instruction& step = instructions[run[i]];
    if (step.structured_operands.empty() ||
        step.structured_operands[0].kind != OperandKind::Register) {
      continue;
    }
    const auto written = parse_aarch64_register(step.structured_operands[0].reg);
    if (written.has_value() && written->index == selector->index && !is_indexed_load(i)) {
      return std::nullopt;
    }
  }
  const auto call_write = nearest_write(run.size() - 1, call_register->index);
  if (!call_write.has_value()) {
    return std::nullopt;
  }
  bool from_table = is_indexed_load(*call_write);
  if (!from_table && instructions[run[*call_write]].mnemonic == "add") {
    const auto& operands = instructions[run[*call_write]].structured_operands;
    if (operands.size() == 3 && operands[2].kind == OperandKind::Register) {
      const auto offset = parse_aarch64_register(operands[2].reg);
      if (offset.has_value() && offset->index >= 0) {
        const auto offset_write = nearest_write(*call_write, offset->index);
        from_table = offset_write.has_value() && is_indexed_load(*offset_write);
      }
    }
  }
  if (!from_table) {
    return std::nullopt;
  }
  PathTargetSet out;
  for (std::uint64_t value = 0; value < count; ++value) {
    Aarch64TableSlice slice(image, file, static_cast<unsigned>(selector->index), value);
    bool stepped = true;
    for (std::size_t i = check + 1; i + 1 < run.size(); ++i) {
      const Instruction& step = instructions[run[i]];
      if (step.classification != InstructionClass::Other || !slice.step(step)) {
        stepped = false;
        break;
      }
    }
    if (!stepped) {
      if (value == 0) {
        return std::nullopt;  // the dispatch code is not understood
      }
      out.partial = true;
      continue;
    }
    const auto target = slice.jump_target(call);
    if (!target.has_value() || !index_by_address.contains(*target)) {
      out.partial = true;
      continue;
    }
    if (std::find(out.targets.begin(), out.targets.end(), *target) == out.targets.end()) {
      out.targets.push_back(*target);
    }
  }
  if (out.targets.empty()) {
    return std::nullopt;
  }
  return out;
}

/// Whether `candidate`'s first operand defines the whole register: a pointer-width write,
/// or on x86-64 a 32-bit write (which zero-extends). A 16/8-bit write preserves the unknown
/// upper bits, so its immediate is not the register's value (`mov ax, 0x1040; call rax`).
bool defines_full_register(const Instruction& candidate, bool x86_64) {
  if (candidate.structured_operands.empty()) {
    return false;
  }
  const Operand& dest = candidate.structured_operands[0];
  if (dest.kind != OperandKind::Register) {
    return false;
  }
  return dest.size == (x86_64 ? 8 : 4) || (x86_64 && dest.size == 4);
}

/// The value a full-width definition writes, narrowed to its destination width (a 32-bit
/// definition's value is zero-extended, never sign-extended past its width).
std::uint64_t defined_value(const Instruction& candidate, std::uint64_t value) {
  const Operand& dest = candidate.structured_operands[0];
  return dest.size == 4 ? (value & 0xffffffffULL) : value;
}

constexpr std::size_t kMaxCmovValueSet = 16;
constexpr std::size_t kMaxValueResolveSteps = 128;

/// Exact match against the x86 `CMOVcc` mnemonics (all 30 condition-code spellings).
bool is_x86_cmov(const std::string& m) {
  static const char* const kNames[] = {"cmova",  "cmovae",  "cmovb",  "cmovbe", "cmovc",  "cmove",
                                       "cmovg",  "cmovge",  "cmovl",  "cmovle", "cmovna", "cmovnae",
                                       "cmovnb", "cmovnbe", "cmovnc", "cmovne", "cmovng", "cmovnge",
                                       "cmovnl", "cmovnle", "cmovno", "cmovnp", "cmovns", "cmovnz",
                                       "cmovo",  "cmovp",   "cmovpe", "cmovpo", "cmovs",  "cmovz"};
  for (const char* name : kNames) {
    if (m == name) {
      return true;
    }
  }
  return false;
}

/// Whether `table` at `run[load_index]` is a read from a bounded read-only table: the nearest
/// preceding conditional branch is `ja`/`jae`, fed by a `cmp` against the index, nothing between
/// the compare and `load_index` writes the index, and the base comes from a `lea`, immediate or
/// read-only RIP-relative slot. `load_size` is the width read from each entry (4 or 8 bytes).
std::optional<PathTargetSet> resolve_x86_bounded_table_load(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, const std::vector<std::uint32_t>& run,
    std::size_t load_index, const Operand& mem_operand, std::size_t load_size,
    const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address, bool x86_64) {
  if (file.empty() || mem_operand.kind != OperandKind::Memory ||
      (mem_operand.size != 0 && mem_operand.size != load_size) ||
      (load_size != 4 && load_size != 8)) {
    return std::nullopt;
  }
  const MemoryOperand& table = mem_operand.memory;
  if (!table.segment.empty() || table.base.empty() || table.index.empty() ||
      table.displacement != 0 ||
      (table.scale != 1 && table.scale != 2 && table.scale != 4 && table.scale != 8)) {
    return std::nullopt;
  }
  // The bounds check: the nearest conditional branch before the load, and its compare.
  std::size_t check = load_index;
  for (std::size_t i = load_index; i-- > 0;) {
    const Instruction& candidate = instructions[run[i]];
    if (candidate.classification == InstructionClass::ConditionalJump) {
      if (candidate.mnemonic == "ja" || candidate.mnemonic == "jae") {
        check = i;
      }
      break;
    }
    if (candidate.classification != InstructionClass::Other) {
      return std::nullopt;
    }
  }
  if (check == load_index || check == 0) {
    return std::nullopt;
  }
  const Instruction& branch = instructions[run[check]];
  // The in-range side is the fall-through of `ja`/`jae`, and the path must be on it. When
  // the taken target is also the fall-through address, both outcomes reach the dispatch
  // and the address alone cannot say which side the path took: no bound is proven.
  if (!branch.direct_target.has_value() ||
      *branch.direct_target == branch.address + branch.length || check + 1 >= run.size() ||
      instructions[run[check + 1]].address != branch.address + branch.length) {
    return std::nullopt;
  }
  std::size_t compare = check;
  for (std::size_t i = check; i-- > 0;) {
    const Instruction& candidate = instructions[run[i]];
    if (candidate.mnemonic == "cmp") {
      compare = i;
      break;
    }
    if (flags_writer(candidate.mnemonic) || candidate.classification != InstructionClass::Other) {
      return std::nullopt;
    }
  }
  if (compare == check) {
    return std::nullopt;
  }
  const Instruction& cmp = instructions[run[compare]];
  if (cmp.structured_operands.size() != 2 ||
      cmp.structured_operands[0].kind != OperandKind::Register ||
      cmp.structured_operands[1].kind != OperandKind::Immediate ||
      x86_family(cmp.structured_operands[0].reg) != x86_family(table.index)) {
    return std::nullopt;
  }
  const Operand& selector = cmp.structured_operands[0];
  const std::uint64_t bound = static_cast<std::uint64_t>(cmp.structured_operands[1].immediate) &
                              width_mask(selector.size == 0 ? 4 : selector.size);
  // `cmp r, -1; ja`: bound+1 wraps past the selector's width. The wrapped count (zero for
  // a 64-bit selector) would masquerade as a proved empty set, so check before adding.
  if (branch.mnemonic == "ja" && bound == width_mask(selector.size == 0 ? 4 : selector.size)) {
    return std::nullopt;
  }
  const std::uint64_t count = branch.mnemonic == "ja" ? bound + 1 : bound;
  if (count > kMaxJumpTableEntries) {
    return std::nullopt;  // more entries than a table may have: no bound is proven
  }
  if (count == 0) {
    // The in-range side holds no selector value (cmp r, 0; jae): the load has no target here.
    return PathTargetSet{};
  }
  // Nothing between the compare and the load may write the index: the bound is its value.
  for (std::size_t i = compare + 1; i < load_index; ++i) {
    const Instruction& step = instructions[run[i]];
    if (writes_register(step, x86_family(table.index))) {
      return std::nullopt;
    }
  }
  // The nearest write of the table's base register decides its value.
  std::optional<std::uint64_t> base;
  for (std::size_t i = load_index; i-- > 0;) {
    const Instruction& candidate = instructions[run[i]];
    if (!writes_register(candidate, x86_family(table.base))) {
      continue;
    }
    const auto& operands = candidate.structured_operands;
    if (!defines_full_register(candidate, x86_64)) {
      break;  // a partial write leaves the base's upper bits unknown
    }
    if (candidate.mnemonic == "lea" && operands.size() == 2 &&
        operands[1].kind == OperandKind::Memory && operands[1].memory.base == "rip" &&
        operands[1].memory.index.empty()) {
      base =
          defined_value(candidate, candidate.address + candidate.length +
                                       static_cast<std::uint64_t>(operands[1].memory.displacement));
    } else if ((candidate.mnemonic == "mov" || candidate.mnemonic == "movabs") &&
               operands.size() == 2 && operands[1].kind == OperandKind::Immediate) {
      base = defined_value(candidate, static_cast<std::uint64_t>(operands[1].immediate));
    } else if (candidate.mnemonic == "mov" && operands.size() == 2 &&
               operands[1].kind == OperandKind::Memory && operands[1].memory.base == "rip" &&
               operands[1].memory.index.empty() && operands[1].memory.segment.empty()) {
      // A GOT slot: the pointer the loader writes there is in the file when it is not relocated.
      // read_table_entry refuses writable sections, so a relocated GOT slot stays unknown.
      const std::uint64_t slot = candidate.address + candidate.length +
                                 static_cast<std::uint64_t>(operands[1].memory.displacement);
      const auto loaded = read_table_entry(image, file, slot, x86_64 ? 8 : 4);
      base = loaded.has_value() ? std::optional<std::uint64_t>(defined_value(candidate, *loaded))
                                : std::nullopt;
    }
    break;  // the nearest write decides, whatever it is
  }
  if (!base.has_value()) {
    return std::nullopt;
  }
  PathTargetSet out;
  for (std::uint64_t value = 0; value < count; ++value) {
    const std::uint64_t step = value * static_cast<std::uint64_t>(table.scale);
    if (*base > std::numeric_limits<std::uint64_t>::max() - step) {
      out.partial = true;
      break;
    }
    const auto entry = read_table_entry(image, file, *base + step, load_size);
    if (!entry.has_value()) {
      out.partial = true;
      continue;
    }
    const std::uint64_t target = *entry & (load_size == 4 ? 0xffffffffULL : ~0ULL);
    if (!index_by_address.contains(target)) {
      out.partial = true;
      continue;
    }
    if (std::find(out.targets.begin(), out.targets.end(), target) == out.targets.end()) {
      out.targets.push_back(target);
    }
  }
  if (out.targets.empty()) {
    return std::nullopt;
  }
  return out;
}

/// Bounded, memoized backward value-set resolver for x86 `call r` on one straight-line path
/// (G21-T6-S2). Follows `mov`/`movabs` (immediate, register, read-only RIP-relative load, bounded
/// read-only table load), RIP-relative `lea`, and `cmovcc` (unioning both arms without assuming
/// the condition). Any unknown, partial-width, unreadable, writable, or capped arm keeps the set
/// partial so callers never claim a complete set from a lower bound.
class X86ValueResolver {
 public:
  X86ValueResolver(const BinaryImage& image, std::span<const std::byte> file,
                   std::span<const Instruction> instructions, const std::vector<std::uint32_t>& run,
                   const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address,
                   bool x86_64)
      : image_(image),
        file_(file),
        instructions_(instructions),
        run_(run),
        index_by_address_(index_by_address),
        x86_64_(x86_64) {}

  std::optional<PathTargetSet> resolve_reg(std::size_t before, const std::string& family) {
    std::size_t def = before;
    for (std::size_t i = before; i-- > 0;) {
      if (writes_register(instructions_[run_[i]], family)) {
        def = i;
        break;
      }
    }
    if (def == before) {
      return std::nullopt;  // caller register or path entry: unknown
    }
    const auto key = std::make_pair(def, family);
    if (const auto cached = memo_.find(key); cached != memo_.end()) {
      return cached->second;
    }
    if (steps_ >= kMaxValueResolveSteps) {
      return std::nullopt;
    }
    ++steps_;
    std::optional<PathTargetSet> result = evaluate_def(def);
    memo_.emplace(key, result);
    return result;
  }

 private:
  static void normalize(PathTargetSet& set, const Instruction& candidate) {
    for (std::uint64_t& value : set.targets) {
      value = defined_value(candidate, value);
    }
    std::sort(set.targets.begin(), set.targets.end());
    set.targets.erase(std::unique(set.targets.begin(), set.targets.end()), set.targets.end());
  }

  std::optional<PathTargetSet> resolve_source(std::size_t def, const Operand& source,
                                              std::uint8_t dest_size) {
    if (source.kind == OperandKind::Register) {
      if (source.size != dest_size) {
        return std::nullopt;
      }
      return resolve_reg(def, x86_family(source.reg));
    }
    if (source.kind == OperandKind::Memory) {
      if (source.size != 0 && source.size != dest_size) {
        return std::nullopt;
      }
      const MemoryOperand& mem = source.memory;
      if (!mem.segment.empty()) {
        return std::nullopt;
      }
      if (mem.base == "rip" && mem.index.empty()) {
        const Instruction& candidate = instructions_[run_[def]];
        const std::uint64_t slot =
            candidate.address + candidate.length + static_cast<std::uint64_t>(mem.displacement);
        const auto loaded = read_table_entry(image_, file_, slot, dest_size);
        if (!loaded.has_value()) {
          return std::nullopt;
        }
        PathTargetSet out;
        out.targets.push_back(defined_value(candidate, *loaded));
        return out;
      }
      return resolve_x86_bounded_table_load(image_, file_, instructions_, run_, def, source,
                                            dest_size, index_by_address_, x86_64_);
    }
    return std::nullopt;
  }

  std::optional<PathTargetSet> evaluate_def(std::size_t def) {
    const Instruction& candidate = instructions_[run_[def]];
    const auto& operands = candidate.structured_operands;
    if (!defines_full_register(candidate, x86_64_) || operands.size() != 2) {
      return std::nullopt;  // partial-width write or unsupported shape
    }
    const Operand& dest = operands[0];
    if ((candidate.mnemonic == "mov" || candidate.mnemonic == "movabs") &&
        operands[1].kind == OperandKind::Immediate) {
      PathTargetSet out;
      out.targets.push_back(
          defined_value(candidate, static_cast<std::uint64_t>(operands[1].immediate)));
      return out;
    }
    if (candidate.mnemonic == "lea" && operands[1].kind == OperandKind::Memory &&
        operands[1].memory.base == "rip" && operands[1].memory.index.empty()) {
      PathTargetSet out;
      out.targets.push_back(defined_value(
          candidate, candidate.address + candidate.length +
                         static_cast<std::uint64_t>(operands[1].memory.displacement)));
      return out;
    }
    if (candidate.mnemonic == "mov") {
      auto source = resolve_source(def, operands[1], dest.size);
      if (!source.has_value() || source->targets.empty()) {
        return std::nullopt;
      }
      normalize(*source, candidate);
      return source;
    }
    if (is_x86_cmov(candidate.mnemonic)) {
      const auto dest_arm = resolve_reg(def, x86_family(dest.reg));
      const auto src_arm = resolve_source(def, operands[1], dest.size);
      PathTargetSet merged;
      const auto absorb = [&](const std::optional<PathTargetSet>& arm) {
        if (!arm.has_value() || arm->targets.empty()) {
          merged.partial = true;
          return;
        }
        if (arm->partial) {
          merged.partial = true;
        }
        for (const std::uint64_t value : arm->targets) {
          merged.targets.push_back(defined_value(candidate, value));
        }
      };
      absorb(dest_arm);
      absorb(src_arm);
      std::sort(merged.targets.begin(), merged.targets.end());
      merged.targets.erase(std::unique(merged.targets.begin(), merged.targets.end()),
                           merged.targets.end());
      if (merged.targets.size() > kMaxCmovValueSet) {
        merged.targets.resize(kMaxCmovValueSet);
        merged.partial = true;
      }
      if (merged.targets.empty()) {
        return std::nullopt;
      }
      return merged;
    }
    return std::nullopt;  // the nearest write decides, whatever it is
  }

  const BinaryImage& image_;
  std::span<const std::byte> file_;
  std::span<const Instruction> instructions_;
  const std::vector<std::uint32_t>& run_;
  const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address_;
  bool x86_64_;
  std::size_t steps_ = 0;
  std::map<std::pair<std::size_t, std::string>, std::optional<PathTargetSet>> memo_;
};

std::optional<PathTargetSet> resolve_indirect_call_targets(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, const std::vector<std::uint32_t>& run,
    const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address) {
  if (run.size() < 2) {
    return std::nullopt;
  }
  if (image.architecture == Architecture::AArch64) {
    return resolve_aarch64_indirect_call_targets(image, file, instructions, run, index_by_address);
  }
  if (image.architecture != Architecture::X86_64 && image.architecture != Architecture::X86) {
    return std::nullopt;
  }
  const bool x86_64 = image.architecture == Architecture::X86_64;
  const Instruction& call = instructions[run.back()];
  if (call.classification != InstructionClass::Call || call.direct_target.has_value() ||
      call.structured_operands.size() != 1) {
    return std::nullopt;
  }
  if (call.structured_operands[0].kind == OperandKind::Register) {
    // `call r`: follow the register back through constants, RIP-relative `lea`/loads, bounded
    // read-only table loads, register copies and `cmovcc` (unioning both arms).
    X86ValueResolver resolver(image, file, instructions, run, index_by_address, x86_64);
    return resolver.resolve_reg(run.size() - 1, x86_family(call.structured_operands[0].reg));
  }
  const unsigned pointer_size = x86_64 ? 8 : 4;
  return resolve_x86_bounded_table_load(image, file, instructions, run, run.size() - 1,
                                        call.structured_operands[0], pointer_size, index_by_address,
                                        x86_64);
}

// ---- indirect call target records (G21-T6-S2) -----------------------------

// Limits of one call site's path join. Exceeding one keeps the record incomplete: a lower
// bound is useful, a guessed complete set is not.
constexpr std::size_t kMaxJoinedPaths = 32;
constexpr std::size_t kMaxJoinedPathInstructions = 512;
constexpr std::size_t kMaxJoinedPathSteps = 8192;

/// One call site's paths, joined into an IndirectCallTargets record. A path that proves no
/// value, a path with a dropped entry, disagreeing paths, a loop or a limit all make the union
/// a lower bound: only paths that all agree on one exact set make it complete.
class TargetJoin {
 public:
  explicit TargetJoin(const std::unordered_set<std::uint64_t>& function_starts)
      : function_starts_(function_starts) {}

  void add(const std::optional<PathTargetSet>& resolved) {
    if (!resolved.has_value()) {
      missing_ = true;
      return;
    }
    if (resolved->partial) {
      capped_ = true;
    }
    std::vector<std::uint64_t> set;
    for (const std::uint64_t target : resolved->targets) {
      // A value that is not a function start is no target: the consumer needs a Function
      // with a summary (G21-T6-S3), and a name is never evidence.
      if (!function_starts_.contains(target)) {
        capped_ = true;
        continue;
      }
      set.push_back(target);
    }
    std::sort(set.begin(), set.end());
    set.erase(std::unique(set.begin(), set.end()), set.end());
    if (!known_) {
      known_ = true;
      first_ = set;
    } else if (set != first_) {
      disagree_ = true;
    }
    union_.insert(union_.end(), set.begin(), set.end());
  }

  /// A path was cut short: a loop, the path cap, or the run cap.
  void capped() { capped_ = true; }

  [[nodiscard]] IndirectCallTargets record(std::uint64_t site) const {
    IndirectCallTargets out;
    out.site = site;
    out.targets = union_;
    std::sort(out.targets.begin(), out.targets.end());
    out.targets.erase(std::unique(out.targets.begin(), out.targets.end()), out.targets.end());
    if (!known_) {
      out.state = IndirectCallTargets::State::NoInformation;
    } else if (missing_ || capped_ || disagree_) {
      out.state = IndirectCallTargets::State::Joined;
    } else if (out.targets.empty()) {
      out.state = IndirectCallTargets::State::Empty;
    } else if (out.targets.size() == 1) {
      out.state = IndirectCallTargets::State::Single;
    } else {
      out.state = IndirectCallTargets::State::Agreed;
    }
    return out;
  }

 private:
  const std::unordered_set<std::uint64_t>& function_starts_;
  bool known_ = false;
  bool missing_ = false;
  bool capped_ = false;
  bool disagree_ = false;
  std::vector<std::uint64_t> first_;
  std::vector<std::uint64_t> union_;
};

/// Fill ControlFlowGraph::indirect_calls (G21-T6-S2): for every indirect call, enumerate the
/// paths from its function's entry to it on the finished CFG (bounded), resolve each path with
/// resolve_indirect_call_targets (the G24-T7 value set, reused unchanged), and join the results.
/// Only a complete record adds Call edges; an incomplete one keeps its lower bound in the record
/// and nothing in the graph. The function is marked estimated when one of its records is
/// incomplete. Returns true when the cancellation token was observed cancelled (polled per
/// call site and per path visit), so the caller can report cancellation instead of a graph.
bool resolve_indirect_call_records(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, std::span<const Function> seeds,
    ControlFlowGraph& graph,
    const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address,
    const std::unordered_set<std::uint64_t>& function_starts,
    const CancellationToken& cancellation_token) {
  std::unordered_set<std::uint64_t> indirect_sites;
  for (const Instruction& instruction : instructions) {
    if (instruction.classification == InstructionClass::Call &&
        !instruction.direct_target.has_value()) {
      indirect_sites.insert(instruction.address);
    }
  }
  if (indirect_sites.empty()) {
    return false;
  }
  // The records are the only source of a Call edge at an indirect site: drop edges an earlier
  // build of this graph added, so the pass is idempotent.
  std::erase_if(graph.edges, [&](const CfgEdge& edge) {
    return edge.kind == CfgEdgeKind::Call && indirect_sites.contains(edge.from);
  });

  // Group blocks and edges by function once: scanning the whole graph for every function
  // would be quadratic on a large image.
  std::unordered_map<std::uint64_t, std::vector<std::size_t>> blocks_of_function;
  // Every block holding an instruction, in graph order: two functions' walks can both
  // contain one instruction (a shared tail), and an edge from it belongs to each walk,
  // so assigning it to the first block found would lose a path for the others.
  std::unordered_map<std::uint64_t, std::vector<std::size_t>> blocks_of_instruction_any;
  for (std::size_t i = 0; i < graph.blocks.size(); ++i) {
    const BasicBlock& block = graph.blocks[i];
    blocks_of_function[block.function.value()].push_back(i);
    for (std::uint32_t k = 0; k < block.instruction_count; ++k) {
      blocks_of_instruction_any[instructions[block.first_instruction + k].address].push_back(i);
    }
  }
  std::unordered_map<std::uint64_t, std::vector<const CfgEdge*>> edges_of_function;
  for (const CfgEdge& edge : graph.edges) {
    const auto blocks = blocks_of_instruction_any.find(edge.from);
    if (blocks == blocks_of_instruction_any.end()) {
      continue;
    }
    for (const std::size_t block_index : blocks->second) {
      edges_of_function[graph.blocks[block_index].function.value()].push_back(&edge);
    }
  }
  // The owning graph-function index of each site's per-function record, for the merged
  // estimated marking below.
  std::unordered_map<std::uint64_t, std::vector<std::size_t>> owners_of_site;

  for (std::size_t fi = 0; fi < graph.functions.size(); ++fi) {
    if (cancellation_token.is_cancelled()) {
      return true;
    }
    Function& function = graph.functions[fi];
    // The walk itself was incomplete (an unresolved indirect jump or branch, a truncated
    // function): a path to a call may be missing from the graph, so no record of this
    // function is complete.
    const bool walk_incomplete = function.estimated;
    const auto owned = blocks_of_function.find(function.id.value());
    if (owned == blocks_of_function.end()) {
      continue;
    }
    const std::vector<std::size_t>& own = owned->second;
    // This function's own view of its instruction addresses (blocks of two functions may hold
    // the same instruction).
    std::unordered_map<std::uint64_t, std::size_t> block_at;
    std::unordered_map<std::uint64_t, std::size_t> block_of_instruction;
    for (std::size_t at = 0; at < own.size(); ++at) {
      const BasicBlock& block = graph.blocks[own[at]];
      block_at.emplace(block.address, at);
      for (std::uint32_t k = 0; k < block.instruction_count; ++k) {
        block_of_instruction.emplace(instructions[block.first_instruction + k].address, at);
      }
    }
    // Successors inside the function: the edges of ordinary control flow, never a call's
    // target (a callee is another function) nor an exception edge.
    std::vector<std::vector<std::size_t>> successors(own.size());
    const auto function_edges = edges_of_function.find(function.id.value());
    if (function_edges != edges_of_function.end()) {
      for (const CfgEdge* edge : function_edges->second) {
        const auto from = block_of_instruction.find(edge->from);
        if (from == block_of_instruction.end()) {
          continue;
        }
        if (edge->kind != CfgEdgeKind::Jump && edge->kind != CfgEdgeKind::ConditionalTrue &&
            edge->kind != CfgEdgeKind::ConditionalFalse && edge->kind != CfgEdgeKind::JumpTable) {
          continue;
        }
        const auto to = block_at.find(edge->to);
        if (to != block_at.end()) {
          successors[from->second].push_back(to->second);
        }
      }
    }
    // A shared edge appears once per producing walk in graph.edges and is offered to
    // every owning function above, so dedupe each successor list.
    for (std::vector<std::size_t>& next : successors) {
      std::sort(next.begin(), next.end());
      next.erase(std::unique(next.begin(), next.end()), next.end());
    }
    // The seed this graph function was walked from: its id is the original seed index + 1,
    // which a restricted build (traverse_only) compacts away in graph order.
    std::size_t entry = 0;
    std::uint32_t entry_offset = 0;
    bool entry_missing = true;
    const std::uint64_t seed_id = function.id.value();
    if (seed_id >= 1 && seed_id - 1 < seeds.size()) {
      const Function& seed_record = seeds[static_cast<std::size_t>(seed_id - 1)];
      const auto found = block_of_instruction.find(seed_record.address);
      const auto at = index_by_address.find(seed_record.address);
      if (found != block_of_instruction.end() && at != index_by_address.end()) {
        entry = found->second;
        const BasicBlock& block = graph.blocks[own[entry]];
        entry_offset = static_cast<std::uint32_t>(at->second - block.first_instruction);
        entry_missing = false;
      }
    }
    // Reused across this function's call sites: `on_path` holds a 1 only on the current
    // path (entries a search touched are cleared after it), and `run` is emptied per site.
    std::vector<std::uint8_t> on_path(own.size(), 0);
    std::vector<std::size_t> touched;
    touched.reserve(own.size());
    std::vector<std::uint32_t> run;
    run.reserve(kMaxJoinedPathInstructions);

    for (const std::size_t block_index : own) {
      const BasicBlock& block = graph.blocks[block_index];
      for (std::uint32_t k = 0; k < block.instruction_count; ++k) {
        const std::uint32_t call_index = block.first_instruction + k;
        const Instruction& call = instructions[call_index];
        if (call.classification != InstructionClass::Call || call.direct_target.has_value()) {
          continue;
        }
        if (cancellation_token.is_cancelled()) {
          return true;
        }
        TargetJoin join(function_starts);
        run.clear();
        touched.clear();
        std::size_t paths = 0;
        std::size_t steps = 0;
        bool budget_exhausted = false;
        bool cancelled = false;
        std::function<void(std::size_t)> visit = [&](std::size_t at) {
          if (budget_exhausted || cancelled) {
            return;
          }
          if (cancellation_token.is_cancelled()) {
            cancelled = true;
            return;
          }
          if (++steps > kMaxJoinedPathSteps || paths >= kMaxJoinedPaths) {
            budget_exhausted = true;
            join.capped();
            return;
          }
          if (on_path[at] != 0) {
            join.capped();  // a loop: the value may change again on the next round
            return;
          }
          on_path[at] = 1;
          touched.push_back(at);
          const std::size_t before = run.size();
          const BasicBlock& current = graph.blocks[own[at]];
          const std::uint32_t begin = run.empty() && at == entry ? entry_offset : 0;
          bool reached_call = false;
          bool path_too_long = false;
          for (std::uint32_t i = begin; i < current.instruction_count && !reached_call; ++i) {
            // Stop extending the path at the cap, during the walk: appending every
            // instruction of a long block for every call in it is quadratic work the
            // step limit (block visits) does not bound.
            if (run.size() >= kMaxJoinedPathInstructions) {
              path_too_long = true;
              break;
            }
            const std::uint32_t index = current.first_instruction + i;
            run.push_back(index);
            if (index != call_index) {
              continue;
            }
            reached_call = true;
            join.add(
                resolve_indirect_call_targets(image, file, instructions, run, index_by_address));
            ++paths;
          }
          if (path_too_long) {
            join.capped();
          } else if (!reached_call) {
            for (const std::size_t next : successors[at]) {
              if (cancelled) {
                break;
              }
              visit(next);
            }
          }
          run.resize(before);
          on_path[at] = 0;
        };
        if (entry_missing) {
          // No entry block to start paths from: every record of this function is a lower
          // bound from an unknown start, never a join over the lowest block's paths.
          join.capped();
        } else {
          visit(entry);
        }
        for (const std::size_t at : touched) {
          on_path[at] = 0;
        }
        touched.clear();
        if (cancelled) {
          return true;
        }
        if (walk_incomplete) {
          join.capped();
        }

        IndirectCallTargets record = join.record(call.address);
        if (!record.complete()) {
          function.estimated = true;
        }
        owners_of_site[call.address].push_back(fi);
        graph.indirect_calls.push_back(std::move(record));
      }
    }
  }

  std::sort(
      graph.indirect_calls.begin(), graph.indirect_calls.end(),
      [](const IndirectCallTargets& a, const IndirectCallTargets& b) { return a.site < b.site; });
  // Shared code: the same call instruction can belong to two functions' walks. Two records of
  // one site are merged conservatively (only identical records stay complete), so a complete
  // one never hides an incomplete one.
  std::vector<IndirectCallTargets> merged;
  for (const IndirectCallTargets& record : graph.indirect_calls) {
    if (!merged.empty() && merged.back().site == record.site) {
      IndirectCallTargets& into = merged.back();
      if (into.state == record.state && into.targets == record.targets) {
        continue;
      }
      into.targets.insert(into.targets.end(), record.targets.begin(), record.targets.end());
      std::sort(into.targets.begin(), into.targets.end());
      into.targets.erase(std::unique(into.targets.begin(), into.targets.end()), into.targets.end());
      // Different records never prove a whole set: with targets the union is a lower bound,
      // without them nothing is known.
      into.state = into.targets.empty() ? IndirectCallTargets::State::NoInformation
                                        : IndirectCallTargets::State::Joined;
    } else {
      merged.push_back(record);
    }
  }
  graph.indirect_calls = std::move(merged);

  // A merged incomplete record estimates every function that owns its site, even when
  // each owner's own record was complete (two owners set different constants before a
  // shared call: both local records are Single, the merge is not).
  for (const IndirectCallTargets& record : graph.indirect_calls) {
    if (record.complete()) {
      continue;
    }
    const auto owners = owners_of_site.find(record.site);
    if (owners == owners_of_site.end()) {
      continue;
    }
    for (const std::size_t owner : owners->second) {
      graph.functions[owner].estimated = true;
    }
  }

  // Only a complete record resolves an edge, and only to a function start.
  for (const IndirectCallTargets& record : graph.indirect_calls) {
    if (!record.complete()) {
      continue;
    }
    for (const std::uint64_t target : record.targets) {
      if (function_starts.contains(target)) {
        graph.edges.push_back(CfgEdge{record.site, target, CfgEdgeKind::Call});
      }
    }
  }
  return false;
}

/// Recover the jump table behind the indirect jump `run.back()`, where `run`
/// is the straight-line path the traversal followed to reach it.
std::optional<JumpTable> resolve_jump_table(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, const std::vector<std::uint32_t>& run,
    const std::unordered_map<std::uint64_t, std::uint32_t>& index_by_address) {
  if (file.empty()) {
    return std::nullopt;
  }
  if (image.architecture == Architecture::AArch64) {
    return resolve_aarch64_jump_table(image, file, instructions, run, index_by_address);
  }
  if (run.size() < 3 ||
      (image.architecture != Architecture::X86_64 && image.architecture != Architecture::X86)) {
    return std::nullopt;
  }
  const bool x86_64 = image.architecture == Architecture::X86_64;
  const Instruction& jump = instructions[run.back()];
  // The bounds check: the nearest `ja`/`jae` on the path, fed by a `cmp`.
  std::size_t check = run.size();
  for (std::size_t i = run.size() - 1; i-- > 0;) {
    const Instruction& candidate = instructions[run[i]];
    if (candidate.classification == InstructionClass::ConditionalJump) {
      if (candidate.mnemonic == "ja" || candidate.mnemonic == "jae") {
        check = i;
      }
      break;  // any other branch on the path: not a simple dispatch
    }
    if (candidate.classification != InstructionClass::Other) {
      return std::nullopt;
    }
  }
  if (check == run.size() || check == 0) {
    return std::nullopt;
  }
  const Instruction& branch = instructions[run[check]];
  // The dispatch continues on the in-range side, which for `ja` is the fall-through.
  if (check + 1 >= run.size() ||
      instructions[run[check + 1]].address != branch.address + branch.length) {
    return std::nullopt;
  }
  std::size_t compare = check;
  for (std::size_t i = check; i-- > 0;) {
    const Instruction& candidate = instructions[run[i]];
    if (candidate.mnemonic == "cmp" || candidate.mnemonic == "sub") {
      compare = i;  // sub X, N sets the flags exactly as cmp X, N does
      break;
    }
    if (flags_writer(candidate.mnemonic) || candidate.classification != InstructionClass::Other) {
      return std::nullopt;
    }
  }
  if (compare == check) {
    return std::nullopt;
  }
  const Instruction& cmp = instructions[run[compare]];
  if (cmp.structured_operands.size() != 2 ||
      cmp.structured_operands[1].kind != OperandKind::Immediate ||
      (cmp.structured_operands[0].kind != OperandKind::Register &&
       cmp.structured_operands[0].kind != OperandKind::Memory) ||
      !branch.direct_target.has_value()) {
    return std::nullopt;
  }
  const bool subtracts = cmp.mnemonic == "sub";
  if (subtracts && cmp.structured_operands[0].kind != OperandKind::Register) {
    return std::nullopt;
  }
  const Operand& selector = cmp.structured_operands[0];
  if (selector.kind == OperandKind::Memory && !selector.memory.segment.empty()) {
    return std::nullopt;  // a thread-block selector: its value is not modelled
  }
  // Evaluation starts just after the compare or, when the check subtracts in
  // place, just after the selector register's last definition (so the slice
  // carries any spill of the original index).
  std::size_t first = check + 1;
  Operand switch_selector = selector;
  if (subtracts) {
    std::size_t definition = compare;
    for (std::size_t i = compare; i-- > 0;) {
      const auto& ops = instructions[run[i]].structured_operands;
      if (!ops.empty() && ops[0].kind == OperandKind::Register &&
          x86_family(ops[0].reg) == x86_family(selector.reg)) {
        definition = i;
        break;
      }
    }
    if (definition == compare) {
      return std::nullopt;
    }
    first = definition + 1;
    // The switch reads the index from the stack slot it was spilled to; the
    // register itself no longer holds it.
    bool found = false;
    for (std::size_t i = first; i < compare; ++i) {
      const Instruction& spill = instructions[run[i]];
      const auto& ops = spill.structured_operands;
      if (spill.mnemonic == "mov" && ops.size() == 2 && ops[0].kind == OperandKind::Memory &&
          TableSlice::is_stack_slot(ops[0].memory) && ops[1].kind == OperandKind::Register &&
          x86_family(ops[1].reg) == x86_family(selector.reg)) {
        switch_selector = ops[0];
        found = true;
      }
    }
    for (std::size_t i = compare + 1; found && i + 1 < run.size(); ++i) {
      const auto& ops = instructions[run[i]].structured_operands;
      if (!ops.empty() && ops[0].kind == OperandKind::Memory &&
          TableSlice::slot_key(ops[0].memory) == TableSlice::slot_key(switch_selector.memory)) {
        found = false;  // overwritten before the jump
      }
    }
    if (!found) {
      return std::nullopt;
    }
  }
  const std::uint64_t bound = static_cast<std::uint64_t>(cmp.structured_operands[1].immediate) &
                              width_mask(selector.size == 0 ? 4 : selector.size);
  const std::uint64_t count = branch.mnemonic == "ja" ? bound + 1 : bound;
  if (count == 0 || count > kMaxJumpTableEntries) {
    return std::nullopt;
  }
  JumpTable table;
  table.jump_address = jump.address;
  table.check_address = cmp.address;
  table.default_target = branch.direct_target.value();
  table.selector = switch_selector;
  std::vector<std::pair<std::uint64_t, std::uint8_t>> reads;
  for (std::uint64_t value = 0; value < count; ++value) {
    TableSlice slice(image, file, selector, value, x86_64, !subtracts);
    for (std::size_t i = first; i + 1 < run.size(); ++i) {
      if (i == check || (subtracts && i == compare)) {
        continue;  // the bounds check itself
      }
      if (!slice.step(instructions[run[i]])) {
        return std::nullopt;
      }
    }
    auto target = slice.jump_target(jump);
    if (!target) {
      return std::nullopt;
    }
    const std::uint64_t address = *target & (x86_64 ? ~0ULL : 0xffffffffULL);
    const Section* section = image.section_for_va(address);
    if (section == nullptr || !section->executable || !index_by_address.contains(address)) {
      return std::nullopt;  // one bad entry: the whole table is unproven
    }
    reads.insert(reads.end(), slice.table_reads().begin(), slice.table_reads().end());
    table.targets.push_back(address);
  }
  record_table_bytes(table, std::move(reads));
  return table;
}

// ---- literal pools in code -------------------------------------------------

constexpr int kPoolWindow = 64;  // instructions a tracked address survives

/// Width in bytes of an AArch64 register operand: x/d 8, w/s 4, q 16, h 2, b 1.
/// 0 for a name this does not know (vN with an arrangement, zN).
std::uint8_t aarch64_register_width(const std::string& name) {
  if (name.empty()) {
    return 0;
  }
  if (name == "sp" || name == "xzr") {
    return 8;
  }
  if (name == "wsp" || name == "wzr") {
    return 4;
  }
  switch (name[0]) {
    case 'x':
    case 'd':
      return 8;
    case 'w':
    case 's':
      return 4;
    case 'q':
      return 16;
    case 'h':
      return 2;
    case 'b':
      return 1;
    default:
      return 0;
  }
}

/// The key two register names share when one write changes the other: xN and wN are the
/// same register (a 32-bit write zeroes the upper half). Other names are their own key.
std::string aarch64_register_key(const std::string& name) {
  const auto reg = parse_aarch64_register(name);
  if (reg.has_value() && reg->index >= 0) {
    return "x" + std::to_string(reg->index);
  }
  return name;
}

/// Bytes an AArch64 load, store or literal load accesses, from its mnemonic and
/// registers: the exact width of a byte/half/word/doubleword/quad form, 0 when the form
/// is not one this bounds (prfm, SIMD structure accesses, writeback of an unknown size).
std::uint8_t aarch64_access_width(const Instruction& instruction) {
  const std::string& m = instruction.mnemonic;
  const auto& ops = instruction.structured_operands;
  if (m == "ldrb" || m == "ldurb" || m == "ldrsb" || m == "ldursb" || m == "strb" || m == "sturb") {
    return 1;
  }
  if (m == "ldrh" || m == "ldurh" || m == "ldrsh" || m == "ldursh" || m == "strh" || m == "sturh") {
    return 2;
  }
  if (m == "ldrsw" || m == "ldursw" || m == "ldpsw") {
    return m == "ldpsw" ? 8 : 4;
  }
  if (m == "ldr" || m == "ldur" || m == "str" || m == "stur") {
    return ops.empty() ? 0 : aarch64_register_width(ops[0].reg);
  }
  if (m == "ldp" || m == "ldnp" || m == "stp" || m == "stnp") {
    if (ops.size() < 2) {
      return 0;
    }
    const std::uint8_t first = aarch64_register_width(ops[0].reg);
    const std::uint8_t second = aarch64_register_width(ops[1].reg);
    return first != 0 && first == second ? static_cast<std::uint8_t>(first * 2) : 0;
  }
  return 0;
}

/// Whether an AArch64 instruction writes its first operand register (a load or an
/// arithmetic instruction), and its second too for a pair load. Stores, compares,
/// branches and prefetches write no register.
bool aarch64_writes_destination(const std::string& mnemonic) {
  if (mnemonic.rfind("st", 0) == 0 || mnemonic.rfind("prfm", 0) == 0) {
    return false;
  }
  return mnemonic != "cmp" && mnemonic != "cmn" && mnemonic != "tst" && mnemonic != "br" &&
         mnemonic != "blr" && mnemonic != "b" && mnemonic != "bl" && mnemonic != "ret" &&
         mnemonic != "nop" && mnemonic.rfind("b.", 0) != 0 && mnemonic.rfind("cb", 0) != 0 &&
         mnemonic.rfind("tb", 0) != 0;
}

/// Whether an instruction can be stepped over while a tracked address stays in a
/// register: an address setter, a compare, a `nop`, or a plain memory access that
/// updates no base. Everything else may write a register the scan does not model (an
/// implicit `mul`/`pop`/`rep` write, a second destination), so the scan forgets every
/// address after it.
bool keeps_tracked_registers(const Instruction& instruction) {
  const std::string& m = instruction.mnemonic;
  if (m == "nop" || m == "cmp" || m == "test" || m == "cmn" || m == "tst" || m == "lea" ||
      m == "adr" || m == "adrp" || m == "add" || m == "mov") {
    return true;
  }
  if (m.rfind("pop", 0) == 0 || m.rfind("push", 0) == 0 || m.rfind("movs", 0) == 0 ||
      m.rfind("stos", 0) == 0 || m.rfind("lods", 0) == 0 || m.rfind("scas", 0) == 0 ||
      m.rfind("cmps", 0) == 0 || m.rfind("rep", 0) == 0 || m.rfind("xlat", 0) == 0 || m == "xchg" ||
      m == "xadd" || m == "cmpxchg") {
    return false;
  }
  bool memory = false;
  for (const Operand& operand : instruction.structured_operands) {
    if (operand.kind != OperandKind::Memory) {
      continue;
    }
    if (operand.memory.writeback) {
      return false;
    }
    memory = true;
  }
  return memory;
}

/// One word read as constant data through an address the code computed.
struct PoolRead {
  std::uint64_t address = 0;         ///< first byte read
  std::uint8_t width = 0;            ///< bytes read, 1..64
  std::uint64_t from = 0;            ///< the reading instruction
  std::uint64_t function_start = 0;  ///< start of the function whose block holds it
};

std::vector<std::pair<std::uint64_t, std::uint64_t>> merged_reads(
    const std::vector<PoolRead>& reads) {
  std::vector<std::pair<std::uint64_t, std::uint64_t>> spans;
  spans.reserve(reads.size());
  for (const PoolRead& read : reads) {
    spans.emplace_back(read.address, read.address + read.width);
  }
  std::sort(spans.begin(), spans.end());
  std::vector<std::pair<std::uint64_t, std::uint64_t>> merged;
  for (const auto& [start, end] : spans) {
    if (!merged.empty() && start <= merged.back().second) {
      merged.back().second = std::max(merged.back().second, end);
    } else {
      merged.emplace_back(start, end);
    }
  }
  return merged;
}

bool range_holds(const std::vector<std::pair<std::uint64_t, std::uint64_t>>& ranges,
                 std::uint64_t address) {
  return std::any_of(ranges.begin(), ranges.end(), [&](const auto& range) {
    return range.first <= address && address < range.second;
  });
}

/// Finds literal pools in executable code (G24-T5), block by block of the graph's
/// reached functions. An address is tracked only across a straight-line run of one
/// block, at most `kPoolWindow` instructions, and only while it is held by a register a
/// `lea`/`adr`/`adrp`/`add`/`mov` set; any other write to the register forgets it. A read
/// counts only when it is fully inside the same executable section as the reading
/// instruction, does not overlap that instruction, and is not the only support of its own
/// range. Anything less keeps the bytes as code and makes the result Partial.
class LiteralPoolScan {
 public:
  LiteralPoolScan(const BinaryImage& image, std::span<const Instruction> instructions)
      : image_(image), instructions_(instructions) {}

  void scan_block(const BasicBlock& block, std::uint64_t function_start) {
    known_.clear();
    window_ = kPoolWindow;
    for (std::uint32_t i = 0; i < block.instruction_count; ++i) {
      const Instruction& instruction =
          instructions_[static_cast<std::size_t>(block.first_instruction) + i];
      if (image_.architecture == Architecture::X86_64) {
        step_x86(instruction, function_start);
      } else if (image_.architecture == Architecture::AArch64) {
        step_aarch64(instruction, function_start);
      }
    }
  }

  /// Merges the reads into ranges and appends them to `graph`. A read whose range holds
  /// the code that supports it - the reading instruction or its function's start - is
  /// dropped: a function seeded inside a pool cannot prove the pool that would delete it.
  /// Ranges only shrink as reads are dropped, and a chain of reads supporting each other
  /// could take one round per link, so the rounds are capped; an unconverged chain proves
  /// nothing and keeps all its bytes as code.
  void finish(ControlFlowGraph& graph) {
    std::vector<PoolRead> kept = std::move(reads_);
    bool changed = true;
    for (int round = 0; changed; ++round) {
      if (round == 8) {
        kept.clear();  // not converged: no read is trusted
        break;
      }
      const auto ranges = merged_reads(kept);
      changed = false;
      std::vector<PoolRead> next;
      next.reserve(kept.size());
      for (const PoolRead& read : kept) {
        if (range_holds(ranges, read.from) || range_holds(ranges, read.function_start)) {
          changed = true;
          continue;
        }
        next.push_back(read);
      }
      kept = std::move(next);
    }
    for (const auto& [start, end] : merged_reads(kept)) {
      graph.literal_pools.push_back(LiteralPool{start, end - start});
    }
    if (!ambiguous_.empty()) {
      graph.partial = true;
      graph.diagnostics.push_back(Diagnostic::make(
          Status::Partial, "analysis.literal_pool_ambiguous",
          "a constant reference in code could not be bounded by its width inside the "
          "section; its bytes stay code",
          ambiguous_.front()));
    }
  }

 private:
  /// A read of `width` bytes at `address`, by `instruction`. It counts only when the
  /// whole word is inside the instruction's own executable section, does not overlap
  /// the instruction, and the width is known; otherwise the bytes stay code, and a
  /// target inside that section makes the result Partial.
  void record(std::uint64_t address, std::uint8_t width, const Instruction& instruction,
              std::uint64_t function_start) {
    const Section* target = image_.section_for_va(address);
    if (target == nullptr || !target->executable) {
      return;  // ordinary data (a string, a global): nothing in code is excluded
    }
    const Section* source = image_.section_for_va(instruction.address);
    if (source == nullptr || target != source) {
      return;  // only a pool in the same section as the code that reads it
    }
    const std::uint64_t offset = address >= target->address ? address - target->address : 0;
    const bool bounded = address >= target->address && offset < target->file_size && width != 0 &&
                         width <= target->file_size - offset &&
                         (address >= instruction.address + instruction.length ||
                          instruction.address >= address + width);
    if (!bounded) {
      ambiguous_.push_back(address);
      return;
    }
    reads_.push_back(PoolRead{address, width, instruction.address, function_start});
  }

  /// x86-64: a rip-relative memory operand, or one based on a register a `lea` set.
  /// Only 64-bit registers are tracked: a 32-bit write truncates the address.
  void step_x86(const Instruction& instruction, std::uint64_t function_start) {
    const auto& ops = instruction.structured_operands;
    const std::string& m = instruction.mnemonic;
    const bool accesses = m != "lea" && m.rfind("nop", 0) != 0 && m.rfind("prefetch", 0) != 0;
    std::optional<std::uint64_t> lea_target;
    for (const Operand& operand : ops) {
      if (operand.kind != OperandKind::Memory) {
        continue;
      }
      const MemoryOperand& mem = operand.memory;
      if (!mem.segment.empty() || !mem.index.empty()) {
        continue;  // thread-block offset, or an address that is not one constant
      }
      std::optional<std::uint64_t> target;
      if (mem.base == "rip") {
        target =
            instruction.address + instruction.length + static_cast<std::uint64_t>(mem.displacement);
      } else if (!mem.base.empty()) {
        const auto known = known_.find(x86_family(mem.base));
        if (known != known_.end()) {
          target = known->second + static_cast<std::uint64_t>(mem.displacement);
        }
      }
      if (!target.has_value()) {
        continue;
      }
      if (m == "lea") {
        lea_target = target;
      } else if (accesses) {
        record(*target, operand.size, instruction, function_start);
      }
    }
    // Writes: a `lea` sets the address it computed (or forgets it), a `mov` copies a
    // tracked address, an `add` of an immediate advances it, and every other write,
    // a narrow one included, forgets the register.
    if (!ops.empty() && ops[0].kind == OperandKind::Register) {
      const std::string family = x86_family(ops[0].reg);
      const bool wide = ops[0].reg == family;
      if (m == "lea") {
        if (wide && lea_target.has_value()) {
          known_[family] = *lea_target;
        } else {
          known_.erase(family);
        }
      } else if (wide && m == "add" && ops.size() >= 2 && ops[1].kind == OperandKind::Immediate) {
        if (auto known = known_.find(family); known != known_.end()) {
          known->second += static_cast<std::uint64_t>(ops[1].immediate);
        }
      } else if (wide && m == "mov" && ops.size() == 2 && ops[1].kind == OperandKind::Register) {
        const auto source = known_.find(x86_family(ops[1].reg));
        if (source != known_.end()) {
          known_[family] = source->second;
        } else {
          known_.erase(family);
        }
      } else {
        known_.erase(family);
      }
    }
    if (instruction.classification != InstructionClass::Other || --window_ <= 0 ||
        !keeps_tracked_registers(instruction)) {
      known_.clear();  // a call, a branch, an unmodelled write, or the window's end
      window_ = kPoolWindow;
    }
  }

  /// AArch64: a literal load (`ldr xN, #pool`), or a load/store through a register set
  /// by `adr`, `adrp`, `add` or `mov`.
  void step_aarch64(const Instruction& instruction, std::uint64_t function_start) {
    const auto& ops = instruction.structured_operands;
    const std::string& m = instruction.mnemonic;
    // A literal load names its target as the immediate operand.
    if (ops.size() == 2 && ops[1].kind == OperandKind::Immediate && (m == "ldr" || m == "ldrsw")) {
      record(static_cast<std::uint64_t>(ops[1].immediate), aarch64_access_width(instruction),
             instruction, function_start);
    }
    for (const Operand& operand : ops) {
      if (operand.kind != OperandKind::Memory) {
        continue;
      }
      const MemoryOperand& mem = operand.memory;
      if (!mem.index.empty() || mem.base.empty()) {
        continue;  // register-indexed: the address is not one constant
      }
      const auto base = known_.find(aarch64_register_key(mem.base));
      if (base == known_.end()) {
        continue;
      }
      record(base->second + static_cast<std::uint64_t>(mem.displacement),
             aarch64_access_width(instruction), instruction, function_start);
      if (mem.writeback) {
        known_.erase(aarch64_register_key(mem.base));  // the base is updated after the access
      }
    }
    if ((m == "adr" || m == "adrp") && ops.size() == 2 && ops[0].kind == OperandKind::Register &&
        ops[1].kind == OperandKind::Immediate) {
      if (ops[0].reg.front() == 'x') {
        known_[aarch64_register_key(ops[0].reg)] = static_cast<std::uint64_t>(ops[1].immediate);
      } else {
        known_.erase(aarch64_register_key(ops[0].reg));
      }
    } else if (m == "add" && ops.size() == 3 && ops[0].kind == OperandKind::Register &&
               ops[1].kind == OperandKind::Register && ops[2].kind == OperandKind::Immediate &&
               ops[0].reg.front() == 'x') {
      const auto source = known_.find(aarch64_register_key(ops[1].reg));
      if (source != known_.end()) {
        known_[aarch64_register_key(ops[0].reg)] =
            source->second + static_cast<std::uint64_t>(ops[2].immediate);
      } else {
        known_.erase(aarch64_register_key(ops[0].reg));
      }
    } else if (m == "mov" && ops.size() == 2 && ops[0].kind == OperandKind::Register &&
               ops[0].reg.front() == 'x' && ops[1].kind == OperandKind::Register) {
      const auto source = known_.find(aarch64_register_key(ops[1].reg));
      if (source != known_.end()) {
        known_[aarch64_register_key(ops[0].reg)] = source->second;
      } else {
        known_.erase(aarch64_register_key(ops[0].reg));
      }
    } else if (aarch64_writes_destination(m) && !ops.empty() &&
               ops[0].kind == OperandKind::Register) {
      known_.erase(aarch64_register_key(ops[0].reg));
    }
    if (m.rfind("ld", 0) == 0) {
      // Every register before the memory operand is a destination (one, a pair, or the
      // exchange registers of an atomic load): none holds its old address afterwards.
      for (const Operand& operand : ops) {
        if (operand.kind == OperandKind::Memory) {
          break;
        }
        if (operand.kind == OperandKind::Register) {
          known_.erase(aarch64_register_key(operand.reg));
        }
      }
    }
    if (instruction.classification != InstructionClass::Other || --window_ <= 0 ||
        !keeps_tracked_registers(instruction)) {
      known_.clear();  // a call, a branch, an unmodelled write, or the window's end
      window_ = kPoolWindow;
    }
  }

  const BinaryImage& image_;
  std::span<const Instruction> instructions_;
  std::unordered_map<std::string, std::uint64_t> known_;
  std::vector<PoolRead> reads_;
  std::vector<std::uint64_t> ambiguous_;
  int window_ = kPoolWindow;
};

/// Records the literal pools of the graph's reached code (G24-T5).
void collect_literal_pools(const BinaryImage& image, std::span<const Instruction> instructions,
                           ControlFlowGraph& graph) {
  if (image.architecture != Architecture::X86_64 && image.architecture != Architecture::AArch64) {
    return;  // other instruction sets are not scanned: no read is proven
  }
  LiteralPoolScan scan(image, instructions);
  for (const BasicBlock& block : graph.blocks) {
    const std::uint64_t index = block.function.value();
    if (index == 0 || index > graph.functions.size()) {
      continue;
    }
    scan.scan_block(block, graph.functions[index - 1].address);
  }
  scan.finish(graph);
}

}  // namespace

const char* cfg_edge_kind_name(CfgEdgeKind kind) noexcept {
  switch (kind) {
    case CfgEdgeKind::Unknown:
      return "unknown";
    case CfgEdgeKind::Jump:
      return "jump";
    case CfgEdgeKind::ConditionalTrue:
      return "conditional_true";
    case CfgEdgeKind::ConditionalFalse:
      return "conditional_false";
    case CfgEdgeKind::Indirect:
      return "indirect";
    case CfgEdgeKind::Call:
      return "call";
    case CfgEdgeKind::JumpTable:
      return "jump_table";
    case CfgEdgeKind::TailCall:
      return "tail_call";
    case CfgEdgeKind::ExceptionHandler:
      return "exception_handler";
    case CfgEdgeKind::LandingPad:
      return "landing_pad";
  }
  return "unknown";
}

const char* indirect_call_targets_state_name(IndirectCallTargets::State state) noexcept {
  switch (state) {
    case IndirectCallTargets::State::NoInformation:
      return "none";
    case IndirectCallTargets::State::Empty:
      return "empty";
    case IndirectCallTargets::State::Single:
      return "single";
    case IndirectCallTargets::State::Agreed:
      return "agreed";
    case IndirectCallTargets::State::Joined:
      return "joined";
  }
  return "none";
}

const IndirectCallTargets* ControlFlowGraph::indirect_call_at(std::uint64_t site) const noexcept {
  for (const IndirectCallTargets& record : indirect_calls) {
    if (record.site == site) {
      return &record;
    }
  }
  return nullptr;
}

Result<ControlFlowGraph> build_control_flow_graph(
    const BinaryImage& image, std::span<const Instruction> instructions,
    std::span<const Function> seeds, const AnalysisOptions& options,
    std::span<const std::byte> file, const std::unordered_set<std::uint64_t>* traverse_only) {
  if (options.cancellation_token.is_cancelled()) {
    return make_error<ControlFlowGraph>(Status::Cancelled, "analysis.cancelled",
                                        "control-flow analysis was cancelled");
  }
  ControlFlowGraph graph;

  std::unordered_map<std::uint64_t, std::uint32_t> index_by_address;
  index_by_address.reserve(instructions.size() * 2);
  for (std::uint32_t i = 0; i < instructions.size(); ++i) {
    index_by_address.emplace(instructions[i].address, i);
  }

  const std::size_t block_bound = std::max(kMinBlockBound, instructions.size());
  std::size_t decoded_limit = options.max_instructions;
  // The budget counts distinct instructions reached by any function's walk. Every walk starts from
  // its own seed, so the same code can be reached from many seeds; counting each visit would let
  // many small functions exhaust the budget that a single large one could use (G24-T2 seeds made
  // this visible). Distinct instructions are bounded by the decoded instruction list.
  std::size_t decoded = 0;
  std::unordered_set<std::uint64_t> reached_anywhere;
  const auto count_distinct = [&](std::uint64_t address) {
    if (reached_anywhere.insert(address).second) {
      ++decoded;
    }
  };
  // Distinct instructions bound the decoded coverage, not the work: many seeds that all reach one
  // shared stretch of code would each walk it again. Every visit counts against this budget; when
  // it runs out the current walk stops and no further seed is traversed.
  const std::size_t visit_budget =
      std::max(kMinVisitBudget, instructions.size() * kVisitsPerInstruction);
  std::size_t visits = 0;
  bool visit_budget_reached = false;
  std::uint64_t work_limited_function = 0;
  // Set when a block would exceed the bound. Once it is set, no further seed is traversed, so
  // the graph never holds more blocks than the bound.
  bool block_bound_reached = false;
  // Functions whose traversal stopped at the instruction budget. One diagnostic reports them all,
  // so a large image does not produce one diagnostic per function.
  std::size_t truncated_functions = 0;
  std::uint64_t first_truncated = 0;

  // Every known function start. A direct unconditional jump to another function's start is a tail
  // call out of this function: its target's code is that function's, not this one's blocks.
  std::unordered_set<std::uint64_t> function_starts;
  function_starts.reserve(seeds.size() * 2);
  for (const Function& seed : seeds) {
    function_starts.insert(seed.address);
  }
  // Import stubs (PLT entries whose imported name is known) are functions of their own too.
  const std::map<std::uint64_t, std::string> import_stubs = plt_stub_imports(image, file);
  // A call that does not return (G24-T3): a direct call to a no-return target, or a call through
  // a slot (`call *slot(%rip)`) that a no-return import's relocation names. Seeds marked
  // no_return count as well.
  std::unordered_set<std::uint64_t> no_return_targets(options.no_return_targets.begin(),
                                                      options.no_return_targets.end());
  for (const Function& seed : seeds) {
    if (seed.no_return) {
      no_return_targets.insert(seed.address);
    }
  }
  const auto no_return_call = [&](const Instruction& instruction) {
    if (instruction.classification != InstructionClass::Call || no_return_targets.empty()) {
      return false;
    }
    if (instruction.direct_target.has_value()) {
      return no_return_targets.contains(*instruction.direct_target);
    }
    return instruction.data_references.size() == 1 &&
           no_return_targets.contains(instruction.data_references.front());
  };

  for (std::size_t seed_index = 0; seed_index < seeds.size(); ++seed_index) {
    // An incremental rebuild (G16-T2) walks only the seeds it names; the boundary set above
    // still holds every seed, so a walked function stops where the full walk would.
    if (traverse_only != nullptr && !traverse_only->contains(seeds[seed_index].address)) {
      continue;
    }
    if (block_bound_reached || visit_budget_reached) {
      break;
    }
    if (options.cancellation_token.is_cancelled()) {
      return make_error<ControlFlowGraph>(Status::Cancelled, "analysis.cancelled",
                                          "control-flow analysis was cancelled");
    }
    Function function = seeds[seed_index];
    function.id = FunctionId{static_cast<std::uint64_t>(seed_index + 1)};
    function.block_count = 0;
    function.has_extent = false;
    function.end_address = function.address;

    std::unordered_set<std::uint64_t> visited;
    std::vector<std::uint64_t> worklist;
    std::vector<std::uint64_t> reached;
    // For a block entered through a conditional branch's taken edge: the last
    // two instructions of the path that reached that branch (its predecessor
    // and the branch). The compare feeding a jump table's bounds check is that
    // predecessor, so a table entered this way can still be recognised.
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> entered_by;
    worklist.push_back(function.address);

    bool indirect = false;
    bool truncated = false;
    // Jump tables recovered in this function: jump address -> jump_tables index.
    std::unordered_map<std::uint64_t, std::size_t> tables_here;
    // Calls that already got their landing-pad edge (G23-T4): one per call, however many paths
    // reach it.
    std::unordered_set<std::uint64_t> landing_calls;

    while (!worklist.empty()) {
      if (options.cancellation_token.is_cancelled()) {
        return make_error<ControlFlowGraph>(Status::Cancelled, "analysis.cancelled",
                                            "control-flow analysis was cancelled");
      }
      std::uint64_t address = worklist.back();
      worklist.pop_back();
      std::vector<std::uint32_t> run;  // straight-line path, for jump tables
      if (const auto context = entered_by.find(address); context != entered_by.end()) {
        run = context->second;
      }
      while (true) {
        const auto found = index_by_address.find(address);
        if (found == index_by_address.end()) {
          break;
        }
        if (visited.contains(address)) {
          break;
        }
        // The budget counts distinct instructions: one that another walk already counted can be
        // visited after it is spent.
        if (decoded >= decoded_limit && !reached_anywhere.contains(address)) {
          truncated = true;
          break;
        }
        if (visits >= visit_budget) {
          truncated = true;
          visit_budget_reached = true;
          break;
        }
        ++visits;
        visited.insert(address);
        reached.push_back(address);
        count_distinct(address);
        run.push_back(found->second);
        if (run.size() > 64) {
          run.erase(run.begin());
        }

        const Instruction& instruction = instructions[found->second];
        std::uint64_t next = address + instruction.length;
        if (has_delay_slot(image.architecture, instruction)) {
          // The slot runs before the transfer, so it is part of this block, and the path after a
          // conditional branch or a call starts after it.
          const auto slot = index_by_address.find(next);
          if (slot == index_by_address.end() || visited.contains(next)) {
            indirect = true;  // the slot is not a decoded instruction of this path
            break;
          }
          if (decoded >= decoded_limit && !reached_anywhere.contains(next)) {
            truncated = true;
            break;
          }
          if (visits >= visit_budget) {
            truncated = true;
            visit_budget_reached = true;
            break;
          }
          ++visits;
          const Instruction& delay = instructions[slot->second];
          if (is_branch_likely(instruction.mnemonic)) {
            note_once(graph, "analysis.mips_branch_likely",
                      "a MIPS branch-likely form runs its delay slot only when taken; not modelled",
                      address);
          }
          if (has_delay_slot(image.architecture, delay)) {
            note_once(graph, "analysis.delay_slot_transfer",
                      "a control transfer sits in a delay slot; the path is not followed", next);
          }
          visited.insert(next);
          reached.push_back(next);
          count_distinct(next);
          run.push_back(slot->second);
          next += delay.length;
        }
        switch (instruction.classification) {
          case InstructionClass::Call: {
            if (instruction.direct_target.has_value()) {
              graph.edges.push_back(
                  CfgEdge{address, instruction.direct_target.value(), CfgEdgeKind::Call});
            }
            // An indirect call's edges come from its joined target record after the walk
            // (G21-T6-S2): a path-local set here could not see the join, and an incomplete
            // record resolves nothing.
            // An Itanium LSDA call-site range (G23-T4): the call may unwind to its landing pad.
            // The pad is recorded as an edge; it is followed only when it is not already another
            // function's start (a landing pad is seeded as a function of its own, so the handler
            // code is disassembled and lifted there). A function's ranges are sorted by start and
            // disjoint (they come from one call-site table per FDE), so the lookup is a binary
            // search: a hostile LSDA cannot make the walk quadratic.
            const std::vector<ExceptionRange>& ranges = function.exception_ranges;
            const auto after =
                std::upper_bound(ranges.begin(), ranges.end(), address,
                                 [](std::uint64_t value, const ExceptionRange& range) {
                                   return value < range.start;
                                 });
            if (after != ranges.begin()) {
              const ExceptionRange& range = *(after - 1);
              if (address < range.end && range.landing_pad != 0) {
                if (landing_calls.insert(address).second) {
                  graph.edges.push_back(
                      CfgEdge{address, range.landing_pad, CfgEdgeKind::LandingPad});
                }
                if (!function_starts.contains(range.landing_pad) &&
                    index_by_address.contains(range.landing_pad)) {
                  worklist.push_back(range.landing_pad);
                }
              }
            }
            // Falling through into another function's start ends this function (G24). A call to the
            // next instruction (the call-next idiom, which reads the program counter) is not a
            // boundary: its target is part of this function.
            const bool call_next =
                instruction.direct_target.has_value() && instruction.direct_target.value() == next;
            if (!call_next && next != function.address && function_starts.contains(next)) {
              break;
            }
            // A call that does not return ends the path: the bytes after it are this function's
            // only if another path reaches them (G24-T3).
            if (no_return_call(instruction)) {
              break;
            }
            address = next;
            continue;
          }
          case InstructionClass::Jump:
            if (instruction.direct_target.has_value()) {
              const std::uint64_t target = instruction.direct_target.value();
              // A jump to another function's start leaves this function (a tail call): the target
              // is not followed, so its blocks are not counted as this function's.
              if (target == function.address ||
                  (!function_starts.contains(target) && !import_stubs.contains(target))) {
                worklist.push_back(target);
              }
            } else if (auto table =
                           resolve_jump_table(image, file, instructions, run, index_by_address)) {
              for (const std::uint64_t target : table->targets) {
                worklist.push_back(target);
              }
              tables_here.emplace(address, graph.jump_tables.size());
              graph.jump_tables.push_back(std::move(*table));
            } else {
              indirect = true;
            }
            break;
          case InstructionClass::ConditionalJump:
            if (instruction.direct_target.has_value()) {
              const std::uint64_t target = instruction.direct_target.value();
              // A conditional jump to another function's start (or to an import stub) is a
              // conditional tail call, as an unconditional one is: the target's code is that
              // function's, so it is not followed. The edge is kept.
              if (target == function.address ||
                  (!function_starts.contains(target) && !import_stubs.contains(target))) {
                const std::size_t keep = std::min<std::size_t>(2, run.size());
                entered_by.emplace(target,
                                   std::vector<std::uint32_t>(
                                       run.end() - static_cast<std::ptrdiff_t>(keep), run.end()));
                worklist.push_back(target);
              }
            } else {
              indirect = true;
            }
            // Falling through into another function's start: this function ends here (G24).
            if (next != function.address && function_starts.contains(next)) {
              break;
            }
            address = next;
            continue;
          case InstructionClass::Return:
          case InstructionClass::Interrupt:
            break;
          case InstructionClass::Unknown:
          case InstructionClass::Other:
            // Falling through into another function's start: this function ends here (G24).
            if (next != function.address && function_starts.contains(next)) {
              break;
            }
            address = next;
            continue;
        }
        break;
      }
      if (truncated) {
        break;
      }
    }

    if (truncated) {
      graph.partial = true;
      if (visit_budget_reached) {
        work_limited_function = function.address;  // reported on its own, below
      } else {
        if (truncated_functions == 0) {
          first_truncated = function.address;
        }
        ++truncated_functions;
      }
    }

    if (reached.empty()) {
      function.estimated = true;
      graph.functions.push_back(std::move(function));
      continue;
    }

    std::sort(reached.begin(), reached.end());
    std::vector<std::uint64_t> leaders;
    leaders.push_back(function.address);
    for (const std::uint64_t address : reached) {
      const Instruction& instruction = instructions[index_by_address[address]];
      if (no_return_call(instruction)) {
        // The block ends at the call; code after it starts a block of its own when another path
        // reaches it.
        std::uint64_t after = address + instruction.length;
        // A MIPS call's delay slot runs with it and belongs to its block: the next block starts
        // after the slot.
        if (has_delay_slot(image.architecture, instruction)) {
          if (const auto slot = index_by_address.find(after); slot != index_by_address.end()) {
            after += instructions[slot->second].length;
          }
        }
        if (visited.contains(after)) {
          leaders.push_back(after);
        }
        continue;
      }
      if (!terminates_flow(instruction.classification)) {
        continue;
      }
      if (instruction.direct_target.has_value() &&
          visited.contains(instruction.direct_target.value())) {
        leaders.push_back(instruction.direct_target.value());
      }
      if (auto table = tables_here.find(address); table != tables_here.end()) {
        for (const std::uint64_t target : graph.jump_tables[table->second].targets) {
          if (visited.contains(target)) {
            leaders.push_back(target);
          }
        }
      }
      std::uint64_t after = address + instruction.length;
      if (has_delay_slot(image.architecture, instruction)) {
        if (const auto slot = index_by_address.find(after); slot != index_by_address.end()) {
          after += instructions[slot->second].length;
        }
      }
      if (instruction.classification != InstructionClass::Return &&
          instruction.classification != InstructionClass::Interrupt && visited.contains(after)) {
        leaders.push_back(after);
      }
    }
    std::sort(leaders.begin(), leaders.end());
    leaders.erase(std::unique(leaders.begin(), leaders.end()), leaders.end());
    // A delay slot must stay in its branch's block. A branch target that is a slot would split it,
    // so that layout is reported rather than modelled.
    for (const std::uint64_t address : reached) {
      const Instruction& instruction = instructions[index_by_address[address]];
      const std::uint64_t slot = address + instruction.length;
      if (has_delay_slot(image.architecture, instruction) &&
          std::binary_search(leaders.begin(), leaders.end(), slot)) {
        note_once(graph, "analysis.delay_slot_target",
                  "a branch target is a delay slot; the block layout is not modelled there", slot);
      }
    }

    std::unordered_map<std::uint64_t, std::size_t> block_by_address;
    std::uint64_t previous_end = 0;
    bool have_previous = false;
    for (const std::uint64_t address : reached) {
      const bool is_leader = std::binary_search(leaders.begin(), leaders.end(), address);
      const bool gap = have_previous && previous_end != address;
      if (is_leader || gap || !have_previous) {
        if (graph.blocks.size() >= block_bound) {
          // The bound is checked before the block is made, so the graph holds at most block_bound.
          // A partial result says why: the block bound is a resource limit, not a decoding failure.
          // The reason is recorded once.
          block_bound_reached = true;
          graph.partial = true;
          const bool reported = std::any_of(graph.diagnostics.begin(), graph.diagnostics.end(),
                                            [](const Diagnostic& diagnostic) {
                                              return diagnostic.code == "analysis.block_limit";
                                            });
          if (!reported) {
            graph.diagnostics.push_back(
                Diagnostic::make(Status::ResourceLimit, "analysis.block_limit",
                                 "control-flow graph stopped at the block limit; blocks beyond it "
                                 "are not reported"));
          }
          break;
        }
        BasicBlock block;
        block.id = BasicBlockId{static_cast<std::uint64_t>(graph.blocks.size() + 1)};
        block.function = function.id;
        block.address = address;
        block.end_address = address;
        block.first_instruction = index_by_address[address];
        block.instruction_count = 0;
        block_by_address.emplace(address, graph.blocks.size());
        graph.blocks.push_back(block);
      }
      BasicBlock& block = graph.blocks.back();
      block.instruction_count += 1;
      const Instruction& instruction = instructions[index_by_address[address]];
      block.end_address = address + instruction.length;
      previous_end = block.end_address;
      have_previous = true;
    }

    function.block_count = static_cast<std::uint32_t>(block_by_address.size());
    function.has_extent = !block_by_address.empty();
    function.estimated = indirect || truncated;
    if (function.has_extent) {
      std::uint64_t start = 0;
      std::uint64_t end = 0;
      bool first = true;
      for (const auto& [address, index] : block_by_address) {
        const BasicBlock& block = graph.blocks[index];
        if (first || address < start) {
          start = address;
        }
        if (first || block.end_address > end) {
          end = block.end_address;
        }
        first = false;
      }
      function.address = start;
      function.end_address = end;
    }
    if (function.name.empty()) {
      function.name = fallback_name(function.address);
    }
    graph.functions.push_back(std::move(function));

    // Block-level edges for the function we just emitted.
    const std::size_t begin = graph.blocks.size() - block_by_address.size();
    for (std::size_t index = begin; index < graph.blocks.size(); ++index) {
      const BasicBlock& block = graph.blocks[index];
      if (block.instruction_count == 0) {
        continue;
      }
      // A MIPS block ends with its branch's delay slot: the branch is then the terminator, and the
      // fall-through starts after the slot.
      const Instruction& last_instruction =
          instructions[block.first_instruction + block.instruction_count - 1];
      const Instruction* terminator = &last_instruction;
      if (block.instruction_count >= 2) {
        const Instruction& before =
            instructions[block.first_instruction + block.instruction_count - 2];
        if (has_delay_slot(image.architecture, before) &&
            before.address + before.length == last_instruction.address) {
          terminator = &before;
        }
      }
      const Instruction& last = *terminator;
      const std::uint64_t fallthrough = last_instruction.address + last_instruction.length;
      switch (last.classification) {
        case InstructionClass::Jump:
          if (last.direct_target.has_value()) {
            const std::uint64_t target = last.direct_target.value();
            // A jump to one of this function's own blocks (its seed entry included, which need
            // not be its lowest address) stays inside it; one to another start leaves it.
            const bool leaves = target != seeds[seed_index].address &&
                                !block_by_address.contains(target) &&
                                (function_starts.contains(target) || import_stubs.contains(target));
            graph.edges.push_back(
                CfgEdge{last.address, target, leaves ? CfgEdgeKind::TailCall : CfgEdgeKind::Jump});
          } else if (auto table = tables_here.find(last.address); table != tables_here.end()) {
            std::vector<std::uint64_t> distinct = graph.jump_tables[table->second].targets;
            std::sort(distinct.begin(), distinct.end());
            distinct.erase(std::unique(distinct.begin(), distinct.end()), distinct.end());
            for (const std::uint64_t target : distinct) {
              graph.edges.push_back(CfgEdge{last.address, target, CfgEdgeKind::JumpTable});
            }
          } else {
            graph.edges.push_back(CfgEdge{last.address, 0, CfgEdgeKind::Indirect});
          }
          break;
        case InstructionClass::ConditionalJump:
          if (last.direct_target.has_value()) {
            graph.edges.push_back(
                CfgEdge{last.address, last.direct_target.value(), CfgEdgeKind::ConditionalTrue});
          } else {
            graph.edges.push_back(CfgEdge{last.address, 0, CfgEdgeKind::Indirect});
          }
          if (block_by_address.contains(fallthrough) ||
              (fallthrough != function.address && function_starts.contains(fallthrough))) {
            // Also when the fall-through is another function's start: the walk stopped there
            // (G24), but control still goes on into that function.
            graph.edges.push_back(
                CfgEdge{last.address, fallthrough, CfgEdgeKind::ConditionalFalse});
          }
          break;
        case InstructionClass::Return:
        case InstructionClass::Interrupt:
          break;
        case InstructionClass::Unknown:
        case InstructionClass::Other:
        case InstructionClass::Call:
          if (no_return_call(last)) {
            break;  // a call that does not return has no fall-through edge (G24-T3)
          }
          // A block that ends without a branch is a fallthrough tail; the next
          // block only exists when it is contiguous, which the leader scan
          // already guarantees.
          if (index + 1 < graph.blocks.size() &&
              block.end_address == graph.blocks[index + 1].address) {
            // The edge's source is the block's last instruction, as for every other edge; the
            // block's end is the next block's first address.
            graph.edges.push_back(CfgEdge{last_instruction.address, graph.blocks[index + 1].address,
                                          CfgEdgeKind::ConditionalFalse});
          } else if (fallthrough != function.address && function_starts.contains(fallthrough)) {
            // The block falls through into another function's start, where the walk stopped
            // (G24): the edge leaves this function. Its source is the block's last instruction.
            graph.edges.push_back(
                CfgEdge{last_instruction.address, fallthrough, CfgEdgeKind::ConditionalFalse});
          }
          break;
      }
    }
  }

  if (truncated_functions > 0) {
    graph.diagnostics.push_back(Diagnostic::make(
        Status::Partial, "analysis.instruction_limit",
        "control-flow traversal hit the instruction limit in " +
            std::to_string(truncated_functions) + " function(s); their extents are lower bounds",
        first_truncated));
  }
  if (visit_budget_reached) {
    graph.diagnostics.push_back(Diagnostic::make(
        Status::ResourceLimit, "analysis.traversal_limit",
        "control-flow traversal stopped after " + std::to_string(visits) +
            " instruction visits (its work limit); the function it was walking is a lower bound "
            "and the seeds after it are not traversed",
        work_limited_function));
  }
  // Constant data embedded in code (G24-T5): only code the graph reached can prove it.
  collect_literal_pools(image, instructions, graph);
  // The joined target record of every indirect call (G21-T6-S2): after every block and edge
  // of every function exists, so a join sees all paths.
  if (resolve_indirect_call_records(image, file, instructions, seeds, graph, index_by_address,
                                    function_starts, options.cancellation_token)) {
    return make_error<ControlFlowGraph>(Status::Cancelled, "analysis.cancelled",
                                        "control-flow analysis was cancelled");
  }
  return graph;
}

}  // namespace donkey
