#include "donkey/analysis/analysis.h"

#include "donkey/analysis/no_return.h"
#include "donkey/binary/code_pointers.h"
#include "donkey/binary/eh_frame.h"
#include "donkey/binary/function_starts.h"
#include "donkey/binary/gopclntab.h"
#include "donkey/binary/init_fini.h"
#include "donkey/binary/lsda.h"
#include "donkey/binary/objc.h"
#include "donkey/binary/pdata.h"
#include "donkey/binary/plt.h"
#include "donkey/binary/unwind_info.h"
#include "donkey/binary/xdata.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <limits>
#include <optional>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

bool printable(std::byte value) {
  const auto byte = static_cast<unsigned char>(value);
  return byte >= 0x20U && byte <= 0x7EU;
}

bool executable_contains(const BinaryImage& image, std::uint64_t address) {
  return image.is_executable_address(address);
}

std::string synthetic_function_name(std::uint64_t address) {
  constexpr char kHex[] = "0123456789abcdef";
  std::string out = "sub_";
  bool started = false;
  for (int shift = 60; shift >= 0; shift -= 4) {
    const auto digit = static_cast<unsigned>((address >> static_cast<unsigned>(shift)) & 0xFU);
    if (digit != 0 || started || shift == 0) {
      out.push_back(kHex[digit]);
      started = true;
    }
  }
  return out;
}

/// Filler instructions (G24): `xchg ax, ax` is the two-byte nop, and any other xchg writes a
/// register or memory.
bool is_padding_instruction(const Instruction& instruction) {
  const std::string& m = instruction.mnemonic;
  return m.rfind("nop", 0) == 0 || m == "int3" || m == "data16" || m == "cs" ||
         (m == "xchg" && instruction.operands == "ax, ax") || m == "fnop";
}

/// The instructions that end a path for good. Other Interrupt-class instructions (`int 0x80`,
/// `syscall`-like) resume after the call, so code after them is the same function.
bool is_trap_instruction(const Instruction& instruction) {
  const std::string& m = instruction.mnemonic;
  return m == "int3" || m == "ud2" || m == "hlt" || m == "ud1" || m == "ud0";
}

/// Gap function starts (G24): addresses of code that no function of `cfg` reaches and that begin
/// a function by layout. A candidate follows a return, a trap (`ud2`, `int3`, `hlt`) or, when it
/// is 16-aligned, an unconditional jump, with only padding between; no direct jump or
/// conditional jump anywhere in the image targets it (that would make it a block of a function);
/// and a straight run of valid instructions from it reaches a terminator within 4096 bytes. x86
/// only, and only in `.text` (`__text`): other instruction sets have no such layout rule here.
///
/// One more candidate kind is an uncalled import thunk: a lone indirect jump through an import's
/// slot (`jmp *slot(%rip)`, six bytes on x86-64), as MinGW lays out in runs for every imported
/// symbol whether or not the program calls it. Such a stub opens with neither a frame nor an
/// `endbr64` and need not be 16-aligned, so it has its own rule: it follows a return, a trap or
/// another unconditional jump (the previous stub of the run), and its slot is in `import_slots`.
/// A reader of the listing sees an import stub there, not unreachable bytes.
std::vector<std::uint64_t> gap_function_starts(
    const BinaryImage& image, std::span<const Instruction> instructions,
    const ControlFlowGraph& cfg, const std::set<std::uint64_t>& known,
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges,
    const std::map<std::uint64_t, std::string>& import_slots) {
  // A candidate inside a range an unwind table gave is part of that function (a case block or a
  // cold part laid out after a return), not a start.
  std::sort(ranges.begin(), ranges.end());
  // max_end[i] is the largest end among ranges[0..i]: ranges nest and overlap (cold parts), so
  // the candidate is inside one when the largest end of every range that starts before it is
  // beyond it, however many ranges lie between.
  std::vector<std::uint64_t> max_end;
  max_end.reserve(ranges.size());
  for (const auto& range : ranges) {
    max_end.push_back(max_end.empty() ? range.second : std::max(max_end.back(), range.second));
  }
  const auto in_unwind_range = [&](std::uint64_t address) {
    // Ranges that start below `address` (a range starting at it is that function's own start).
    const auto it = std::lower_bound(
        ranges.begin(), ranges.end(), address,
        [](const auto& range, std::uint64_t value) { return range.first < value; });
    if (it == ranges.begin()) {
      return false;
    }
    return address < max_end[static_cast<std::size_t>(it - ranges.begin()) - 1];
  };
  std::vector<std::pair<std::uint64_t, std::uint64_t>> covered;
  covered.reserve(cfg.blocks.size());
  for (const BasicBlock& block : cfg.blocks) {
    covered.emplace_back(block.address, block.end_address);
  }
  std::sort(covered.begin(), covered.end());
  const auto is_covered = [&](std::uint64_t address) {
    auto it = std::upper_bound(
        covered.begin(), covered.end(), address,
        [](std::uint64_t value, const auto& range) { return value < range.first; });
    if (it == covered.begin()) {
      return false;
    }
    --it;
    return address < it->second;
  };
  std::unordered_set<std::uint64_t> jumped_to;
  for (const Instruction& instruction : instructions) {
    if ((instruction.classification == InstructionClass::Jump ||
         instruction.classification == InstructionClass::ConditionalJump) &&
        instruction.direct_target.has_value()) {
      jumped_to.insert(*instruction.direct_target);
    }
  }
  const auto is_padding = is_padding_instruction;
  const auto is_trap = is_trap_instruction;
  std::vector<std::uint64_t> found;
  const std::span<const Instruction> all = instructions;
  // The kind of the last non-padding instruction before the current one, when the instructions
  // between are contiguous: 0 none, 1 return or trap, 2 unconditional jump.
  int before = 0;
  std::uint64_t expected = 0;
  for (std::size_t index = 0; index < all.size(); ++index) {
    const Instruction& instruction = all[index];
    if (instruction.address != expected) {
      before = 0;  // a gap in the decoded bytes (invalid bytes, a section boundary)
    }
    expected = instruction.address + instruction.length;
    if (instruction.classification == InstructionClass::Unknown) {
      before = 0;
      continue;
    }
    if (is_trap(instruction)) {
      before = 1;  // `int3` is both padding and the trap a function can end in
      continue;
    }
    if (is_padding(instruction)) {
      continue;
    }
    const bool start_candidate = before == 1 || (before == 2 && instruction.address % 16 == 0);
    const bool import_thunk_candidate =
        (before == 1 || before == 2) && instruction.classification == InstructionClass::Jump &&
        !instruction.direct_target.has_value() && instruction.data_references.size() == 1 &&
        import_slots.contains(instruction.data_references.front());
    // Only the program's own code sections: lazy PLT entries, `.init` and linker stubs are
    // not functions a layout rule can tell from their neighbours.
    const Section* section = image.section_for_va(instruction.address);
    const bool in_text =
        section != nullptr && (section->name == ".text" || section->name.rfind(".text.", 0) == 0);
    // The first instruction of a function opens a frame or lands an indirect branch; a case block
    // of a jump table (which the first graph may not have reached) rarely does.
    const bool opens_function =
        instruction.mnemonic == "endbr64" || instruction.mnemonic == "endbr32" ||
        instruction.mnemonic == "push" ||
        (instruction.mnemonic == "sub" && (instruction.operands.rfind("rsp,", 0) == 0 ||
                                           instruction.operands.rfind("esp,", 0) == 0));
    if (import_thunk_candidate && in_text && !in_unwind_range(instruction.address) &&
        !known.contains(instruction.address) && !is_covered(instruction.address) &&
        !jumped_to.contains(instruction.address)) {
      found.push_back(instruction.address);
    } else if (start_candidate && in_text && opens_function &&
               !in_unwind_range(instruction.address) && !known.contains(instruction.address) &&
               !is_covered(instruction.address) && !jumped_to.contains(instruction.address)) {
      // A straight run of valid instructions to a terminator.
      bool terminated = false;
      std::uint64_t at = instruction.address;
      for (std::size_t look = index; look < all.size() && at - instruction.address < 4096; ++look) {
        const Instruction& step = all[look];
        if (step.address != at || step.classification == InstructionClass::Unknown) {
          break;
        }
        at += step.length;
        if (step.classification == InstructionClass::Return ||
            step.classification == InstructionClass::Jump) {
          terminated = true;
          break;
        }
        if (is_trap(step)) {
          break;
        }
      }
      if (terminated) {
        found.push_back(instruction.address);
      }
    }
    if (instruction.classification == InstructionClass::Return) {
      before = 1;
    } else if (instruction.classification == InstructionClass::Jump) {
      before = 2;
    } else {
      before = 0;
    }
  }
  return found;
}

/// Thunks (G24-T4): a function whose one block is an unconditional direct jump to another
/// function's start, after an optional `endbr64`. The jump is a tail call, so the function only
/// forwards to its target: it is marked `thunk` and, unless a symbol names it, named `j_` and the
/// target's name (`j_abort` for a jump to `abort@plt`). A chain of thunks takes the name of the
/// function at its end, followed for at most 8 links. A function that is one indirect jump through
/// an import's slot is an import stub instead, named by the import.
void name_thunks(AnalysisResult& result) {
  std::unordered_map<std::uint64_t, std::size_t> function_at;
  for (std::size_t index = 0; index < result.functions.size(); ++index) {
    function_at.emplace(result.functions[index].address, index);
  }
  std::unordered_map<std::uint64_t, std::size_t> instruction_at;
  instruction_at.reserve(result.instructions.size());
  for (std::size_t index = 0; index < result.instructions.size(); ++index) {
    instruction_at.emplace(result.instructions[index].address, index);
  }
  // The jump target of each one-block function that is only a jump.
  std::unordered_map<std::uint64_t, std::uint64_t> forwards;
  for (const Function& function : result.functions) {
    if (function.block_count != 1 || !function.import_name.empty() ||
        !function.stub_target.empty()) {
      continue;
    }
    auto at = instruction_at.find(function.address);
    if (at == instruction_at.end()) {
      continue;
    }
    std::size_t index = at->second;
    if (result.instructions[index].mnemonic == "endbr64" ||
        result.instructions[index].mnemonic == "endbr32") {
      // The jump must follow the ENDBR directly: the next decoded instruction can belong to
      // another code range.
      const std::uint64_t after =
          result.instructions[index].address + result.instructions[index].length;
      ++index;
      if (index >= result.instructions.size() || result.instructions[index].address != after) {
        continue;
      }
    }
    if (index >= result.instructions.size()) {
      continue;
    }
    const Instruction& jump = result.instructions[index];
    if (jump.classification != InstructionClass::Jump || !jump.direct_target.has_value() ||
        *jump.direct_target == function.address || !function_at.contains(*jump.direct_target) ||
        jump.address + jump.length != function.end_address) {
      continue;
    }
    forwards.emplace(function.address, *jump.direct_target);
  }
  for (const auto& [address, first_target] : forwards) {
    Function& thunk = result.functions[function_at.at(address)];
    thunk.thunk = true;
    thunk.thunk_target = first_target;
    if (thunk.from_symbol || thunk.name != synthetic_function_name(address)) {
      continue;
    }
    std::uint64_t target = first_target;
    for (int link = 0; link < 8; ++link) {
      const auto next = forwards.find(target);
      if (next == forwards.end() || next->second == address) {
        break;
      }
      target = next->second;
    }
    const Function& end = result.functions[function_at.at(target)];
    if (forwards.contains(target) || end.name == synthetic_function_name(target)) {
      continue;  // a cycle, or a target with no name of its own: the thunk keeps sub_<hex>
    }
    thunk.name = "j_" + (!end.import_name.empty()   ? end.import_name
                         : !end.stub_target.empty() ? end.stub_target
                                                    : end.name);
  }
}

/// Import thunks (G24-T4): a function whose first instruction (after an optional `endbr64`) is
/// an indirect jump through an import's slot (`jmp *slot(%rip)`), as MinGW emits for msvcrt
/// imports. It is an import stub, named by the import: `puts` on PE, `puts@plt` on ELF, the form
/// its PLT stubs take. Found from the decoded instructions, before the control-flow graph, so the
/// no-return marks (G24-T3) can use it.
void name_import_thunks(std::vector<Function>& functions, std::span<const Instruction> instructions,
                        const std::map<std::uint64_t, std::string>& import_slots,
                        BinaryFormat format) {
  if (import_slots.empty()) {
    return;
  }
  std::unordered_map<std::uint64_t, std::size_t> instruction_at;
  instruction_at.reserve(instructions.size());
  for (std::size_t index = 0; index < instructions.size(); ++index) {
    instruction_at.emplace(instructions[index].address, index);
  }
  for (Function& function : functions) {
    if (!function.import_name.empty() || !function.stub_target.empty()) {
      continue;
    }
    const auto at = instruction_at.find(function.address);
    if (at == instruction_at.end()) {
      continue;
    }
    std::size_t index = at->second;
    if (instructions[index].mnemonic == "endbr64" || instructions[index].mnemonic == "endbr32") {
      const Instruction& endbr = instructions[index];
      ++index;
      // Decoded instructions from separate pieces sit next to each other in the vector, so the
      // jump must start where the ENDBR ends.
      if (index >= instructions.size() ||
          instructions[index].address != endbr.address + endbr.length) {
        continue;
      }
    }
    if (index >= instructions.size()) {
      continue;
    }
    const Instruction& jump = instructions[index];
    if (jump.classification != InstructionClass::Jump || jump.direct_target.has_value() ||
        jump.data_references.size() != 1) {
      continue;
    }
    const auto slot = import_slots.find(jump.data_references.front());
    if (slot == import_slots.end()) {
      continue;
    }
    function.import_name = slot->second;
    function.stub_target = slot->second;
    function.import_slot = slot->first;
    if (!function.from_symbol && function.name == synthetic_function_name(function.address)) {
      function.name = format == BinaryFormat::Elf ? slot->second + "@plt" : slot->second;
    }
  }
}

/// Functions of the image that do not return (G24-T3, propagation): every block of the function
/// ends in a call that does not return, in `ud2` or `hlt`, or goes on to another block of the
/// function. A return, a tail call or fall-through into a function that may return, an indirect
/// jump that is not a recovered table, or a walk that stopped (a block with no known end) is a way
/// out, and the function is not marked. Only functions with a known extent are considered.
std::vector<std::uint64_t> propagate_no_return(std::span<const Function> functions,
                                               const ControlFlowGraph& cfg,
                                               std::span<const Instruction> instructions,
                                               const std::set<std::uint64_t>& targets) {
  std::unordered_map<std::uint64_t, std::vector<const BasicBlock*>> blocks_of;
  for (const BasicBlock& block : cfg.blocks) {
    blocks_of[block.function.value()].push_back(&block);
  }
  std::unordered_map<std::uint64_t, std::vector<const CfgEdge*>> edges_from;
  for (const CfgEdge& edge : cfg.edges) {
    edges_from[edge.from].push_back(&edge);
  }
  std::vector<std::uint64_t> found;
  for (const Function& function : functions) {
    if (function.no_return || !function.has_extent || !function.import_name.empty() ||
        !function.stub_target.empty()) {
      continue;
    }
    const auto blocks = blocks_of.find(function.id.value());
    if (blocks == blocks_of.end() || blocks->second.empty()) {
      continue;
    }
    std::unordered_set<std::uint64_t> starts;
    for (const BasicBlock* block : blocks->second) {
      starts.insert(block->address);
    }
    const auto inside = [&](std::uint64_t address) { return starts.contains(address); };
    bool returns = false;
    for (const BasicBlock* block : blocks->second) {
      if (block->instruction_count == 0) {
        returns = true;
        break;
      }
      const Instruction& last =
          instructions[block->first_instruction + block->instruction_count - 1];
      switch (last.classification) {
        case InstructionClass::Return:
          returns = true;
          break;
        case InstructionClass::Interrupt:
          returns = last.mnemonic != "ud2" && last.mnemonic != "hlt";
          break;
        case InstructionClass::Call: {
          const bool no_return =
              last.direct_target.has_value()
                  ? targets.contains(*last.direct_target)
                  : last.data_references.size() == 1 && targets.contains(last.data_references[0]);
          returns = !no_return && !inside(block->end_address);
          break;
        }
        case InstructionClass::Jump:
        case InstructionClass::ConditionalJump: {
          // Every edge must stay inside, or go to a function that does not return. A conditional
          // jump also falls through.
          bool any = false;
          for (const CfgEdge* edge : edges_from[last.address]) {
            if (edge->kind == CfgEdgeKind::Call) {
              continue;
            }
            any = true;
            if (edge->to == 0 || (!inside(edge->to) && !targets.contains(edge->to))) {
              returns = true;
            }
          }
          if (!any) {
            returns = true;  // an unresolved or unrecorded way out
          }
          if (last.classification == InstructionClass::ConditionalJump &&
              !inside(block->end_address) && !targets.contains(block->end_address)) {
            returns = true;
          }
          break;
        }
        case InstructionClass::Unknown:
        case InstructionClass::Other:
          returns = !inside(block->end_address) && !targets.contains(block->end_address);
          break;
      }
      if (returns) {
        break;
      }
    }
    if (!returns) {
      found.push_back(function.address);
    }
  }
  return found;
}

/// Disjoint, sorted [start, end) byte ranges covering every user data range (G12-T1). Ranges
/// that overlap or touch are merged, and a range whose end would pass the top of the address
/// space is ignored.
using ByteRanges = std::vector<std::pair<std::uint64_t, std::uint64_t>>;

ByteRanges merged_user_data(const std::vector<UserDataRange>& ranges) {
  ByteRanges spans;
  for (const UserDataRange& range : ranges) {
    const std::uint64_t length = range.byte_length();
    if (length == 0 || range.address > std::numeric_limits<std::uint64_t>::max() - length) {
      continue;
    }
    spans.emplace_back(range.address, range.address + length);
  }
  std::sort(spans.begin(), spans.end());
  ByteRanges merged;
  for (const auto& [start, end] : spans) {
    if (!merged.empty() && start <= merged.back().second) {
      merged.back().second = std::max(merged.back().second, end);
    } else {
      merged.emplace_back(start, end);
    }
  }
  return merged;
}

/// The union of two merged range lists, merged again (G24-T5).
ByteRanges merged_ranges(ByteRanges first, const ByteRanges& second) {
  first.insert(first.end(), second.begin(), second.end());
  std::sort(first.begin(), first.end());
  ByteRanges merged;
  for (const auto& [start, end] : first) {
    if (!merged.empty() && start <= merged.back().second) {
      merged.back().second = std::max(merged.back().second, end);
    } else {
      merged.emplace_back(start, end);
    }
  }
  return merged;
}

bool in_user_data(const ByteRanges& user_data, std::uint64_t address) {
  const auto after = std::upper_bound(
      user_data.begin(), user_data.end(), address,
      [](std::uint64_t value, const std::pair<std::uint64_t, std::uint64_t>& span) {
        return value < span.first;
      });
  if (after == user_data.begin()) {
    return false;
  }
  return address < std::prev(after)->second;
}

/// True when the whole of [start, end) lies inside one of the merged ranges.
bool range_inside(const ByteRanges& ranges, std::uint64_t start, std::uint64_t end) {
  return std::any_of(ranges.begin(), ranges.end(), [&](const auto& range) {
    return range.first <= start && end <= range.second;
  });
}

std::string hex_address(std::uint64_t address) {
  char text[19];
  std::snprintf(text, sizeof text, "0x%llx", static_cast<unsigned long long>(address));
  return text;
}

/// Starts one data pointer scan may add (G24-T2). A binary with more than this many code
/// addresses in data is not followed further: the analysis is Partial and says so.
constexpr std::size_t kMaxDataPointerStarts = 4096;

struct DataPointerStart {
  std::uint64_t address = 0;
  std::uint64_t place = 0;
  CodePointerSource source = CodePointerSource::Word;
};

struct DataPointerScan {
  std::vector<DataPointerStart> starts;
  /// The start cap was reached: starts may be missing.
  bool capped = false;
  /// A relocation table could not be read in full, or the pointer list hit its own cap: starts
  /// may be missing.
  bool incomplete = false;
};

/// Function starts from code addresses stored in data (G24-T2). A value seeds only with proof:
/// it lies in executable code, it is a decoded instruction boundary, and it is not inside a
/// function already known (a block's covered range) or a range an unwind table gives: a data
/// pointer into a function does not split it. A relocation that names the address is still held
/// to the boundary rule, because a value that lands inside an instruction cannot be the start of
/// a function the decoder agrees with. Values in user data and starts the user removed are
/// skipped like every other seed source's.
DataPointerScan data_pointer_function_starts(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, const ControlFlowGraph& cfg,
    const std::set<std::uint64_t>& known, const ByteRanges& unwind_ranges,
    const ByteRanges& user_data, const std::vector<std::uint64_t>& removed) {
  DataPointerScan out;
  const CodePointerScan pointers = read_code_pointers(image, file);
  out.incomplete = pointers.capped || pointers.unreadable;
  if (pointers.pointers.empty()) {
    return out;
  }
  std::unordered_set<std::uint64_t> instruction_starts;
  instruction_starts.reserve(instructions.size() * 2);
  for (const Instruction& instruction : instructions) {
    instruction_starts.insert(instruction.address);
  }
  std::vector<std::pair<std::uint64_t, std::uint64_t>> covered;
  covered.reserve(cfg.blocks.size());
  for (const BasicBlock& block : cfg.blocks) {
    covered.emplace_back(block.address, block.end_address);
  }
  std::sort(covered.begin(), covered.end());
  const auto is_covered = [&](std::uint64_t address) {
    auto it = std::upper_bound(
        covered.begin(), covered.end(), address,
        [](std::uint64_t value, const auto& range) { return value < range.first; });
    if (it == covered.begin()) {
      return false;
    }
    --it;
    return address < it->second;
  };
  // Ranges may nest and overlap (cold parts): merged, a binary search decides.
  const ByteRanges merged_unwind = merged_ranges({}, unwind_ranges);
  const auto in_unwind_range = [&](std::uint64_t address) {
    const auto after = std::upper_bound(
        merged_unwind.begin(), merged_unwind.end(), address,
        [](std::uint64_t value, const auto& range) { return value < range.first; });
    if (after == merged_unwind.begin()) {
      return false;
    }
    return address < std::prev(after)->second;  // a range starting at address is not inside it
  };
  const std::set<std::uint64_t> removed_starts(removed.begin(), removed.end());
  // One start per address; a relocation is stronger evidence than a word.
  std::map<std::uint64_t, DataPointerStart> best;
  for (const CodePointer& pointer : pointers.pointers) {
    if (known.contains(pointer.address) || removed_starts.contains(pointer.address) ||
        in_user_data(user_data, pointer.address) || !instruction_starts.contains(pointer.address) ||
        is_covered(pointer.address) || in_unwind_range(pointer.address)) {
      continue;
    }
    auto [it, inserted] = best.try_emplace(
        pointer.address, DataPointerStart{pointer.address, pointer.place, pointer.source});
    if (!inserted && pointer.source == CodePointerSource::Relocation &&
        it->second.source == CodePointerSource::Word) {
      it->second = DataPointerStart{pointer.address, pointer.place, pointer.source};
    }
  }
  for (const auto& [address, start] : best) {
    if (out.starts.size() >= kMaxDataPointerStarts) {
      out.capped = true;
      break;
    }
    out.starts.push_back(start);
  }
  return out;
}

Function data_pointer_seed(const DataPointerStart& start) {
  Function seed;
  seed.address = start.address;
  seed.from_data_pointer = true;
  seed.data_pointer_evidence =
      std::string(code_pointer_source_name(start.source)) + " at " + hex_address(start.place);
  seed.name = synthetic_function_name(start.address);
  return seed;
}

/// Starts one tail-call scan may add (G24-T2). A binary with more tail-call targets than this is
/// not followed further: the analysis is Partial and says so.
constexpr std::size_t kMaxTailCallStarts = 1024;

/// Instructions one candidate's own-frame walk may visit (G24-T2). A larger walk is not followed,
/// and its candidate is not a start.
constexpr std::size_t kMaxTailCallFrameWalk = 4096;

/// Blocks a target's region may have before the scan stops attributing it (G24-T2): a tail
/// callee is a function's worth of code, and a larger region cannot be told apart from the
/// jumping function's own body.
constexpr std::size_t kMaxTailCallRegionBlocks = 4096;

struct TailCallStart {
  std::uint64_t address = 0;
  std::uint64_t site = 0;  ///< the jumping instruction
};

struct TailCallScan {
  std::vector<TailCallStart> starts;
  /// The start cap was reached: starts may be missing.
  bool capped = false;
  /// The analysis was cancelled during the scan: starts are incomplete and must not be used.
  bool cancelled = false;
};

/// Whether `address` begins something new by layout (G24-T2): no decoded instruction runs into
/// it, or the last non-padding one is a return, a trap, or an unconditional jump (then it must
/// be 16-aligned, as the gap heuristic requires). The same layout rule the gap start uses.
bool laid_out_like_a_start(std::span<const Instruction> instructions,
                           const std::unordered_map<std::uint64_t, std::size_t>& ends_at,
                           std::uint64_t address) {
  const auto ends = ends_at.find(address);
  if (ends == ends_at.end()) {
    return true;  // a section boundary, or bytes the decoder skipped
  }
  std::size_t index = ends->second;
  for (;;) {
    const Instruction& instruction = instructions[index];
    if (is_padding_instruction(instruction)) {
      if (index == 0 ||
          instructions[index - 1].address + instructions[index - 1].length != instruction.address) {
        return true;  // padding after a gap: nothing decoded runs into it
      }
      --index;
      continue;
    }
    if (instruction.classification == InstructionClass::Return ||
        is_trap_instruction(instruction)) {
      return true;
    }
    if (instruction.classification == InstructionClass::Jump) {
      return address % 16 == 0;
    }
    return false;
  }
}

/// Function starts from tail-call targets (G24-T2). A direct unconditional jump, or a
/// conditional jump whose fall-through leaves its function too, is a tail call when its target
/// lies outside every known function: the target is executable decoded code that is not a known
/// start, not covered by another function's blocks (a jump into a known function never splits
/// it), not in an unwind range, user data or a removed start; only direct jumps enter it (no
/// fall-through, conditional or call edge, but the jump itself); it is laid out like a start;
/// and it lies outside the rest of the jumping function's span (its region, followed inside the
/// function, does not run back over the function's entry), and its own code keeps the stack
/// balanced (the frame walk: no pop above its entry, rsp written only by a constant add or sub,
/// return at zero), so a shared epilogue that pops the jumper's frame is no start. The target of a
/// followed jump is by construction inside the jumping function's own blocks, so "outside every
/// known function" is checked against every function but that one, and "leaves" is the span and
/// region test.
TailCallScan tail_call_function_starts(const BinaryImage& image,
                                       std::span<const Instruction> instructions,
                                       const ControlFlowGraph& cfg,
                                       const std::vector<Function>& seeds,
                                       const std::set<std::uint64_t>& known,
                                       const ByteRanges& unwind_ranges, const ByteRanges& user_data,
                                       const std::vector<std::uint64_t>& removed,
                                       const CancellationToken& cancellation) {
  TailCallScan out;
  // The layout rule reads x86-style terminator and padding runs; delay-slot instruction sets
  // have no such notion here.
  if (image.architecture != Architecture::X86 && image.architecture != Architecture::X86_64 &&
      image.architecture != Architecture::AArch64) {
    return out;
  }
  if (cfg.functions.size() != seeds.size()) {
    return out;  // not the graph this scan was built for: no start rather than a wrong one
  }
  std::unordered_set<std::uint64_t> instruction_starts;
  instruction_starts.reserve(instructions.size() * 2);
  std::unordered_map<std::uint64_t, std::size_t> ends_at;
  ends_at.reserve(instructions.size() * 2);
  for (std::size_t index = 0; index < instructions.size(); ++index) {
    instruction_starts.insert(instructions[index].address);
    ends_at.emplace(instructions[index].address + instructions[index].length, index);
  }
  std::vector<std::vector<const BasicBlock*>> blocks_by_function(cfg.functions.size());
  for (const BasicBlock& block : cfg.blocks) {
    if (block.function.value() == 0 || block.function.value() > seeds.size()) {
      return out;
    }
    blocks_by_function[block.function.value() - 1].push_back(&block);
  }
  for (auto& blocks : blocks_by_function) {
    std::sort(blocks.begin(), blocks.end(),
              [](const BasicBlock* a, const BasicBlock* b) { return a->address < b->address; });
  }
  // The same blocks, latest end first: the rest test reads the blocks that end after a target.
  std::vector<std::vector<const BasicBlock*>> blocks_by_end = blocks_by_function;
  for (auto& blocks : blocks_by_end) {
    std::sort(blocks.begin(), blocks.end(), [](const BasicBlock* a, const BasicBlock* b) {
      return a->end_address > b->end_address;
    });
  }
  const auto block_containing = [](const std::vector<const BasicBlock*>& blocks,
                                   std::uint64_t address) -> const BasicBlock* {
    const auto after = std::upper_bound(
        blocks.begin(), blocks.end(), address,
        [](std::uint64_t value, const BasicBlock* block) { return value < block->address; });
    if (after == blocks.begin()) {
      return nullptr;
    }
    const BasicBlock* block = *std::prev(after);
    return address < block->end_address ? block : nullptr;
  };
  const auto block_starting = [](const std::vector<const BasicBlock*>& blocks,
                                 std::uint64_t address) -> const BasicBlock* {
    const auto found = std::lower_bound(
        blocks.begin(), blocks.end(), address,
        [](const BasicBlock* block, std::uint64_t value) { return block->address < value; });
    return found != blocks.end() && (*found)->address == address ? *found : nullptr;
  };
  // How many functions' block ranges cover each address: a sweep over every block's ends.
  std::vector<std::pair<std::uint64_t, int>> events;
  events.reserve(cfg.blocks.size() * 2);
  std::unordered_map<std::uint64_t, std::vector<std::pair<std::uint64_t, std::uint64_t>>>
      covered_by_seed;
  for (const BasicBlock& block : cfg.blocks) {
    events.emplace_back(block.address, 1);
    events.emplace_back(block.end_address, -1);
    covered_by_seed[seeds[block.function.value() - 1].address].emplace_back(block.address,
                                                                            block.end_address);
  }
  for (auto& [seed, ranges] : covered_by_seed) {
    std::sort(ranges.begin(), ranges.end());
  }
  std::sort(events.begin(), events.end());
  std::vector<std::tuple<std::uint64_t, std::uint64_t, int>> coverage;
  {
    int count = 0;
    std::uint64_t start = 0;
    std::size_t index = 0;
    while (index < events.size()) {
      const std::uint64_t address = events[index].first;
      if (count > 0 && start < address) {
        coverage.emplace_back(start, address, count);
      }
      while (index < events.size() && events[index].first == address) {
        count += events[index].second;
        ++index;
      }
      start = address;
    }
  }
  const auto coverage_at = [&](std::uint64_t address) {
    const auto after = std::upper_bound(
        coverage.begin(), coverage.end(), address,
        [](std::uint64_t value, const auto& range) { return value < std::get<0>(range); });
    if (after == coverage.begin()) {
      return 0;
    }
    const auto& range = *std::prev(after);
    return address < std::get<1>(range) ? std::get<2>(range) : 0;
  };
  const auto covers = [&](std::uint64_t seed, std::uint64_t address) {
    const auto ranges = covered_by_seed.find(seed);
    if (ranges == covered_by_seed.end()) {
      return false;
    }
    const auto& spans = ranges->second;
    const auto after =
        std::upper_bound(spans.begin(), spans.end(), address,
                         [](std::uint64_t value, const auto& span) { return value < span.first; });
    return after != spans.begin() && address < std::prev(after)->second;
  };
  std::unordered_map<std::uint64_t, std::vector<const CfgEdge*>> edges_at;
  edges_at.reserve(cfg.edges.size());
  std::unordered_map<std::uint64_t, std::vector<const CfgEdge*>> edges_from;
  edges_from.reserve(cfg.edges.size());
  for (const CfgEdge& edge : cfg.edges) {
    edges_at[edge.to].push_back(&edge);
    edges_from[edge.from].push_back(&edge);
  }
  // The blocks a block of a function reaches, followed only inside that function. Built on the
  // first candidate of the function and kept: every candidate of it reuses it.
  std::vector<std::optional<std::unordered_map<std::uint64_t, std::vector<std::uint64_t>>>>
      successors(cfg.functions.size());
  const auto successors_of = [&](std::size_t function_index)
      -> const std::unordered_map<std::uint64_t, std::vector<std::uint64_t>>& {
    if (successors[function_index].has_value()) {
      return *successors[function_index];
    }
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> map;
    const std::vector<const BasicBlock*>& blocks = blocks_by_function[function_index];
    for (const BasicBlock* block : blocks) {
      for (std::uint32_t i = 0; i < block->instruction_count; ++i) {
        const std::size_t at = static_cast<std::size_t>(block->first_instruction) + i;
        if (at >= instructions.size()) {
          continue;
        }
        const auto edges = edges_from.find(instructions[at].address);
        if (edges == edges_from.end()) {
          continue;
        }
        for (const CfgEdge* edge : edges->second) {
          if (block_starting(blocks, edge->to) != nullptr) {
            map[block->address].push_back(edge->to);
          }
        }
      }
    }
    successors[function_index] = std::move(map);
    return *successors[function_index];
  };
  // Whether the target's region leaves the rest of the function on one side: followed from the
  // target inside the function, it neither reaches the function's entry (a loop) nor shares the
  // function's span with the rest (a target in the middle of the body is a branch).
  const auto leaves_the_rest = [&](std::size_t function_index, const BasicBlock* start,
                                   std::uint64_t seed_address, std::uint64_t jumper,
                                   std::uint64_t target) {
    const std::vector<const BasicBlock*>& blocks = blocks_by_function[function_index];
    if (blocks.empty()) {
      return false;
    }
    if (start == nullptr) {
      // Not a block of the function (a previous graph's tail start): outside their span.
      return target < blocks.front()->address ||
             target >= blocks_by_end[function_index].front()->end_address;
    }
    std::unordered_set<std::uint64_t> region;
    std::vector<std::uint64_t> worklist{start->address};
    region.insert(start->address);
    while (!worklist.empty()) {
      const std::uint64_t at = worklist.back();
      worklist.pop_back();
      if (region.size() > kMaxTailCallRegionBlocks) {
        return false;  // too large to attribute: do not guess
      }
      const auto& map = successors_of(function_index);
      const auto next = map.find(at);
      if (next == map.end()) {
        continue;
      }
      for (const std::uint64_t to : next->second) {
        if (region.insert(to).second) {
          worklist.push_back(to);
        }
      }
    }
    // The target's region runs back over the function's entry (a loop), or into the jumping block
    // (a loop through the jump under test): not a tail call.
    if (region.contains(seed_address) || region.contains(jumper)) {
      return false;
    }
    // The rest is the blocks outside the region. Its blocks are read from the sorted lists,
    // stopping at the first one that is rest, so a candidate costs its region, not the function.
    const auto is_rest = [&](const BasicBlock* block) { return !region.contains(block->address); };
    if (std::find_if(blocks.begin(), blocks.end(), is_rest) == blocks.end()) {
      return false;  // the region is the whole function
    }
    // Leaves on the low side when no rest block starts at or before the target (min_rest > target).
    const auto after = std::upper_bound(
        blocks.begin(), blocks.end(), target,
        [](std::uint64_t value, const BasicBlock* block) { return value < block->address; });
    const bool rest_starts_at_or_before = std::any_of(
        std::make_reverse_iterator(after), std::make_reverse_iterator(blocks.begin()), is_rest);
    // Leaves on the high side when no rest block ends after the target (max_rest <= target).
    bool rest_ends_after = false;
    for (const BasicBlock* block : blocks_by_end[function_index]) {
      if (block->end_address <= target) {
        break;
      }
      if (is_rest(block)) {
        rest_ends_after = true;
        break;
      }
    }
    return !rest_starts_at_or_before || !rest_ends_after;
  };
  // Whether the code at `target` runs on a frame of its own (G24-T2). Followed from its entry with
  // the stack height known, every path it reaches (fall-through and direct jumps, wherever the
  // code lies) never pops above its entry, writes rsp in no way but a constant sub or add, returns
  // with the height at zero, and leaves by an indirect jump only at zero. Such a target never reads
  // the frame of the code that jumps to it. A shared epilogue (`pop rbx; ret` entered with the
  // jumper's `push rbx` still on the stack) is not a function: its summary can never resolve (the
  // frame check), and seeding it would split the jumper's own body out. A call's fall-through is
  // followed too, so a path past a call that never returns can refuse a real start (conservative,
  // never a wrong one). AArch64 keeps no stack height here: its candidates are unchanged.
  std::unordered_map<std::uint64_t, std::size_t> starts_at;
  starts_at.reserve(instructions.size() * 2);
  for (std::size_t index = 0; index < instructions.size(); ++index) {
    starts_at.emplace(instructions[index].address, index);
  }
  const auto own_frame_is_balanced = [&](std::uint64_t target) -> bool {
    // The height, in bytes, of rsp above the entry rsp at each instruction reached (0 is the
    // entry).
    std::unordered_map<std::size_t, std::int64_t> seen;
    std::vector<std::pair<std::size_t, std::int64_t>> work{{starts_at.at(target), 0}};
    // Enters `address` at `height`. Decoded code is walked whatever covers it: the walk checks the
    // heights of the instructions it reaches, so it needs no notion of which function they belong
    // to. Code the decoder does not show is left by a jump only, and only at height zero: a tail
    // call the callee runs on this entry stack.
    const auto enter = [&](std::uint64_t address, std::int64_t height, bool jump) -> bool {
      const auto next = starts_at.find(address);
      if (next == starts_at.end()) {
        return jump && height == 0;
      }
      work.emplace_back(next->second, height);
      return true;
    };
    while (!work.empty()) {
      const auto [index, height] = work.back();
      work.pop_back();
      const auto [visited, fresh] = seen.emplace(index, height);
      if (!fresh) {
        if (visited->second != height) {
          return false;  // two paths reach an instruction at different heights
        }
        continue;
      }
      if (seen.size() > kMaxTailCallFrameWalk) {
        return false;
      }
      const Instruction& instruction = instructions[index];
      const std::string& m = instruction.mnemonic;
      if (is_trap_instruction(instruction)) {
        continue;  // the path ends for good
      }
      if (instruction.classification == InstructionClass::Return) {
        if (height != 0) {
          return false;
        }
        continue;
      }
      if (instruction.classification == InstructionClass::Unknown) {
        return false;
      }
      // Whether the instruction sets the stack pointer: its first (destination) operand is it, or
      // an exchange names it in either place. A read of it (`mov rdi, rsp`) does not.
      const auto is_stack_register = [](const Operand& operand) {
        return operand.kind == OperandKind::Register &&
               (operand.reg == "rsp" || operand.reg == "esp" || operand.reg == "sp");
      };
      bool writes_rsp = !instruction.structured_operands.empty() &&
                        is_stack_register(instruction.structured_operands.front()) && m != "cmp" &&
                        m != "test";
      if (m == "xchg" || m == "xadd") {
        writes_rsp =
            writes_rsp || std::any_of(instruction.structured_operands.begin(),
                                      instruction.structured_operands.end(), is_stack_register);
      }
      std::int64_t next_height = height;
      if (image.architecture == Architecture::AArch64) {
        // AArch64 moves sp in two ways: an sp-based access with writeback (`stp x29, x30,
        // [sp, #-16]!`, `ldp x29, x30, [sp], #16`) by its displacement, and `sub`/`add sp, sp,
        // #n` by the immediate. Any other write to sp is not modelled. Like x86, sp above the
        // entry is a pop of the code that jumped here.
        const bool writes_sp = !instruction.structured_operands.empty() &&
                               is_stack_register(instruction.structured_operands.front()) &&
                               m != "cmp" && m != "tst";
        bool memory_writeback = false;
        for (const Operand& operand : instruction.structured_operands) {
          if (operand.kind == OperandKind::Memory && operand.memory.writeback &&
              operand.memory.base == "sp") {
            // A post-index offset is the instruction's last immediate (`ldp x29, x30, [sp], #16`);
            // a pre-index one is the displacement (`[sp, #-16]!`).
            std::int64_t offset = operand.memory.displacement;
            if (operand.memory.post_index) {
              offset = 0;
              for (const Operand& other : instruction.structured_operands) {
                if (other.kind == OperandKind::Immediate) {
                  offset = other.immediate;
                }
              }
            }
            next_height += offset;
            memory_writeback = true;
          }
        }
        if (writes_sp) {
          const auto& ops = instruction.structured_operands;
          const bool plain = ops.size() == 3 && is_stack_register(ops[1]) &&
                             ops[2].kind == OperandKind::Immediate && (m == "sub" || m == "add");
          if (!plain || memory_writeback) {
            return false;
          }
          next_height = m == "sub" ? height - ops[2].immediate : height + ops[2].immediate;
        }
        if (next_height > 0) {
          return false;
        }
      } else {
        // Stack pushes and pops by name; popcnt is a bit count.
        if (m.rfind("push", 0) == 0) {
          next_height -= 8;
        } else if (m.rfind("pop", 0) == 0 && m != "popcnt") {
          if (height + 8 > 0) {
            return false;  // pops the frame of the code that jumped here
          }
          next_height += 8;
        } else if (m == "leave" || m == "enter") {
          return false;
        } else if (writes_rsp) {
          const bool constant = instruction.structured_operands.size() == 2 &&
                                instruction.structured_operands[1].kind == OperandKind::Immediate;
          if (!constant || (m != "sub" && m != "add")) {
            return false;  // rsp is set in a way this walk does not model
          }
          const std::int64_t amount = instruction.structured_operands[1].immediate;
          next_height = m == "sub" ? height - amount : height + amount;
          if (next_height > 0) {
            return false;
          }
        }
      }
      const std::uint64_t after = instruction.address + instruction.length;
      if (instruction.classification == InstructionClass::Jump) {
        if (!instruction.direct_target.has_value()) {
          // An indirect tail jump: its target is not known, and runs on this entry stack, so it
          // is balanced only at height zero.
          if (next_height != 0) {
            return false;
          }
          continue;
        }
        if (!enter(*instruction.direct_target, next_height, true)) {
          return false;
        }
        continue;
      }
      if (instruction.classification == InstructionClass::ConditionalJump) {
        if (!instruction.direct_target.has_value() ||
            !enter(*instruction.direct_target, next_height, true) ||
            !enter(after, next_height, false)) {
          return false;
        }
        continue;
      }
      if (!enter(after, next_height, false)) {
        return false;
      }
    }
    return true;
  };
  const std::set<std::uint64_t> removed_starts(removed.begin(), removed.end());
  const ByteRanges merged_unwind = merged_ranges({}, unwind_ranges);
  const auto in_unwind_range = [&](std::uint64_t address) {
    const auto after = std::upper_bound(
        merged_unwind.begin(), merged_unwind.end(), address,
        [](std::uint64_t value, const auto& range) { return value < range.first; });
    if (after == merged_unwind.begin()) {
      return false;
    }
    return address < std::prev(after)->second;  // a range starting at address is not inside it
  };
  std::map<std::uint64_t, std::uint64_t> candidates;  // target -> first jumping site
  for (std::size_t function_index = 0; function_index < cfg.functions.size(); ++function_index) {
    const std::uint64_t seed_address = seeds[function_index].address;
    const std::vector<const BasicBlock*>& blocks = blocks_by_function[function_index];
    for (const BasicBlock* block : blocks) {
      if (cancellation.is_cancelled()) {
        out.cancelled = true;
        return out;
      }
      if (block->instruction_count == 0) {
        continue;
      }
      const Instruction& last = instructions[static_cast<std::size_t>(block->first_instruction) +
                                             block->instruction_count - 1];
      if (!last.direct_target.has_value()) {
        continue;
      }
      const bool conditional = last.classification == InstructionClass::ConditionalJump;
      if (!conditional && last.classification != InstructionClass::Jump) {
        continue;
      }
      if (conditional && block_containing(blocks, last.address + last.length) != nullptr) {
        continue;  // the fall-through stays: not both edges leave
      }
      const std::uint64_t target = *last.direct_target;
      if (target == last.address + last.length) {
        continue;  // a jump to the next instruction stays in the function
      }
      if (target == seed_address || known.contains(target) || removed_starts.contains(target) ||
          in_user_data(user_data, target) || !instruction_starts.contains(target) ||
          !executable_contains(image, target) || in_unwind_range(target)) {
        continue;
      }
      if (coverage_at(target) - (covers(seed_address, target) ? 1 : 0) > 0) {
        continue;  // inside another known function: it never splits it
      }
      bool enters_only_by_direct_jumps = true;
      if (const auto edges = edges_at.find(target); edges != edges_at.end()) {
        for (const CfgEdge* edge : edges->second) {
          if (edge->kind == CfgEdgeKind::Jump || edge->kind == CfgEdgeKind::TailCall) {
            continue;
          }
          if (conditional && edge->kind == CfgEdgeKind::ConditionalTrue &&
              edge->from == last.address) {
            continue;  // the taken edge of the jump under test
          }
          enters_only_by_direct_jumps = false;
          break;
        }
      }
      if (!enters_only_by_direct_jumps) {
        continue;
      }
      if (!laid_out_like_a_start(instructions, ends_at, target)) {
        continue;
      }
      if (!leaves_the_rest(function_index, block_starting(blocks, target), seed_address,
                           block->address, target)) {
        continue;
      }
      if (!own_frame_is_balanced(target)) {
        continue;
      }
      candidates.try_emplace(target, last.address);
    }
  }
  for (const auto& [address, site] : candidates) {
    if (out.starts.size() >= kMaxTailCallStarts) {
      out.capped = true;
      break;
    }
    out.starts.push_back(TailCallStart{address, site});
  }
  return out;
}

Function tail_call_seed(const TailCallStart& start) {
  Function seed;
  seed.address = start.address;
  seed.from_tail_call = true;
  seed.tail_call_site = start.site;
  seed.name = synthetic_function_name(start.address);
  return seed;
}

/// One part of an executable section that the sweep decodes: `size` bytes at `address`, which
/// are at `file_offset` in the file, in the ARM code state `arm_mode` (G13).
struct CodePiece {
  std::uint64_t address = 0;
  std::uint64_t file_offset = 0;
  std::uint64_t size = 0;
  ArmMode arm_mode = ArmMode::Arm;
};

/// The parts of `section` outside every user data range, in address order, split where the ARM
/// code state changes. An empty result means the whole section is user data.
std::vector<CodePiece> code_pieces(const Section& section, const ByteRanges& user_data,
                                   const BinaryImage& image) {
  const std::uint64_t section_start = section.address;
  const std::uint64_t section_end =
      section.file_size > std::numeric_limits<std::uint64_t>::max() - section_start
          ? std::numeric_limits<std::uint64_t>::max()
          : section_start + section.file_size;
  std::vector<CodePiece> pieces;
  std::uint64_t cursor = section_start;
  const auto emit = [&](std::uint64_t start, std::uint64_t end) {
    if (start >= end) {
      return;
    }
    if (image.architecture != Architecture::Arm || image.thumb_ranges.empty()) {
      pieces.push_back(
          CodePiece{start, section.file_offset + (start - section_start), end - start});
      return;
    }
    // One piece per run of one code state: the next Thumb range boundary ends the run.
    std::uint64_t piece_start = start;
    while (piece_start < end) {
      const bool thumb = image.is_thumb_address(piece_start);
      std::uint64_t piece_end = end;
      for (const ThumbRange& range : image.thumb_ranges) {
        if (range.address > piece_start) {
          piece_end = std::min(piece_end, range.address);
          break;
        }
        if (piece_start < range.end()) {
          piece_end = std::min(piece_end, range.end());
          break;
        }
      }
      pieces.push_back(CodePiece{piece_start, section.file_offset + (piece_start - section_start),
                                 piece_end - piece_start, thumb ? ArmMode::Thumb : ArmMode::Arm});
      piece_start = piece_end;
    }
  };
  for (const auto& [start, end] : user_data) {
    if (end <= section_start || start >= section_end) {
      continue;
    }
    emit(cursor, std::max(cursor, std::min(start, section_end)));
    cursor = std::max(cursor, std::min(end, section_end));
  }
  emit(cursor, section_end);
  return pieces;
}

void fold_aarch64_data_references(std::vector<Instruction>& instructions) {
  std::unordered_map<std::string, std::uint64_t> page_regs;

  auto invalidate_reg = [&](const std::string& reg) {
    if (reg.empty()) {
      return;
    }
    page_regs.erase(reg);
    if (reg.front() == 'x') {
      page_regs.erase("w" + reg.substr(1));
    } else if (reg.front() == 'w') {
      page_regs.erase("x" + reg.substr(1));
    }
  };

  for (Instruction& instruction : instructions) {
    if (instruction.mnemonic == "adr") {
      if (instruction.structured_operands.size() >= 2 &&
          instruction.structured_operands[1].kind == OperandKind::Immediate) {
        instruction.data_references.push_back(
            static_cast<std::uint64_t>(instruction.structured_operands[1].immediate));
      }
      if (!instruction.structured_operands.empty() &&
          instruction.structured_operands[0].kind == OperandKind::Register) {
        invalidate_reg(instruction.structured_operands[0].reg);
      }
      continue;
    }

    if (instruction.mnemonic == "adrp") {
      if (instruction.structured_operands.size() >= 2 &&
          instruction.structured_operands[0].kind == OperandKind::Register &&
          instruction.structured_operands[1].kind == OperandKind::Immediate) {
        const std::string& reg = instruction.structured_operands[0].reg;
        page_regs[reg] = static_cast<std::uint64_t>(instruction.structured_operands[1].immediate);
        if (reg.front() == 'x') {
          page_regs["w" + reg.substr(1)] = page_regs[reg];
        }
      }
      continue;
    }

    if (instruction.mnemonic == "add" && instruction.structured_operands.size() >= 3 &&
        instruction.structured_operands[0].kind == OperandKind::Register &&
        instruction.structured_operands[1].kind == OperandKind::Register &&
        instruction.structured_operands[2].kind == OperandKind::Immediate) {
      const std::string& src_reg = instruction.structured_operands[1].reg;
      auto it = page_regs.find(src_reg);
      if (it != page_regs.end()) {
        const std::uint64_t resolved =
            it->second + static_cast<std::uint64_t>(instruction.structured_operands[2].immediate);
        instruction.data_references.push_back(resolved);
      }
      invalidate_reg(instruction.structured_operands[0].reg);
      continue;
    }

    if (instruction.structured_operands.size() >= 2 &&
        instruction.structured_operands[1].kind == OperandKind::Memory) {
      const auto& mem = instruction.structured_operands[1].memory;
      if (!mem.base.empty()) {
        auto it = page_regs.find(mem.base);
        if (it != page_regs.end()) {
          const std::uint64_t resolved = it->second + static_cast<std::uint64_t>(mem.displacement);
          instruction.data_references.push_back(resolved);
        }
      }
      if (instruction.mnemonic.rfind("ldr", 0) == 0 || instruction.mnemonic.rfind("ldur", 0) == 0) {
        if (instruction.structured_operands[0].kind == OperandKind::Register) {
          invalidate_reg(instruction.structured_operands[0].reg);
        }
      }
      continue;
    }

    if (instruction.classification == InstructionClass::Jump ||
        instruction.classification == InstructionClass::ConditionalJump ||
        instruction.classification == InstructionClass::Call ||
        instruction.classification == InstructionClass::Return ||
        instruction.classification == InstructionClass::Interrupt) {
      page_regs.clear();
      continue;
    }

    if (!instruction.structured_operands.empty() &&
        instruction.structured_operands[0].kind == OperandKind::Register &&
        instruction.mnemonic != "cmp" && instruction.mnemonic != "cmn" &&
        instruction.mnemonic != "tst") {
      invalidate_reg(instruction.structured_operands[0].reg);
    }
  }
}

/// Whether `name` names `objc_msgSend`: an import's own name, a stub's `name@plt`, or a
/// Mach-O symbol's `_objc_msgSend` (one leading underscore and any `@` suffix stripped).
bool is_objc_msg_send_name(std::string_view name) {
  if (!name.empty() && name.front() == '_') {
    name.remove_prefix(1);
  }
  if (const std::size_t at = name.find('@'); at != std::string_view::npos) {
    name = name.substr(0, at);
  }
  return name == "objc_msgSend";
}

/// The addresses a direct call or tail jump to which is a message send (G25-T3 follow-up):
/// functions Donkey already names `objc_msgSend` (an ELF PLT stub's import, a PE import thunk,
/// or a symbol at the stub), plus provable one-jump thunks to them (at most 8 links, as in
/// `name_thunks`). The G25-T0 plan names only `objc_msgSend`, so the `objc_msgSendSuper`
/// family is not included. A Mach-O `__stubs` entry has no name today (there is no `__stubs`
/// reader, G15), so on a stripped Mach-O image nothing is named and no xref is emitted.
std::set<std::uint64_t> objc_msg_send_targets(const AnalysisResult& result) {
  std::set<std::uint64_t> targets;
  for (const Function& function : result.functions) {
    if (is_objc_msg_send_name(function.import_name) ||
        is_objc_msg_send_name(function.stub_target) || is_objc_msg_send_name(function.name)) {
      targets.insert(function.address);
    }
  }
  for (int link = 0; link < 8; ++link) {
    bool changed = false;
    for (const Function& function : result.functions) {
      if (function.thunk && targets.contains(function.thunk_target) &&
          targets.insert(function.address).second) {
        changed = true;
      }
    }
    if (!changed) {
      break;
    }
  }
  return targets;
}

/// The x86-64 register family a name belongs to (`esi` is `rsi`'s family, `r8d` is `r8`'s).
std::string x86_register_family(const std::string& reg) {
  static const std::map<std::string, std::string> kFamilies = {
      {"rax", "rax"}, {"eax", "rax"}, {"ax", "rax"},  {"al", "rax"},  {"ah", "rax"},
      {"rbx", "rbx"}, {"ebx", "rbx"}, {"bx", "rbx"},  {"bl", "rbx"},  {"bh", "rbx"},
      {"rcx", "rcx"}, {"ecx", "rcx"}, {"cx", "rcx"},  {"cl", "rcx"},  {"ch", "rcx"},
      {"rdx", "rdx"}, {"edx", "rdx"}, {"dx", "rdx"},  {"dl", "rdx"},  {"dh", "rdx"},
      {"rsi", "rsi"}, {"esi", "rsi"}, {"si", "rsi"},  {"sil", "rsi"}, {"rdi", "rdi"},
      {"edi", "rdi"}, {"di", "rdi"},  {"dil", "rdi"}, {"rbp", "rbp"}, {"ebp", "rbp"},
      {"bp", "rbp"},  {"bpl", "rbp"}, {"rsp", "rsp"}, {"esp", "rsp"}, {"sp", "rsp"},
      {"spl", "rsp"},
  };
  if (const auto found = kFamilies.find(reg); found != kFamilies.end()) {
    return found->second;
  }
  // r8..r15 with a d/w/b suffix.
  if (reg.size() >= 3 && reg.front() == 'r' &&
      (reg.back() == 'd' || reg.back() == 'w' || reg.back() == 'b')) {
    const std::string base = reg.substr(0, reg.size() - 1);
    if (base.size() >= 2 &&
        std::all_of(base.begin() + 1, base.end(), [](char c) { return c >= '0' && c <= '9'; })) {
      return base;
    }
  }
  return reg;
}

bool is_x86_64_register(const std::string& reg) {
  const std::string family = x86_register_family(reg);
  return family == reg &&
         (family == "rax" || family == "rbx" || family == "rcx" || family == "rdx" ||
          family == "rsi" || family == "rdi" || family == "rbp" || family == "rsp" ||
          (family.size() >= 2 && family.front() == 'r' &&
           std::all_of(family.begin() + 1, family.end(),
                       [](char c) { return c >= '0' && c <= '9'; })));
}

/// The AArch64 register family a name belongs to (`w1` is `x1`'s family).
std::string aarch64_register_family(const std::string& reg) {
  if (reg == "wzr") {
    return "xzr";
  }
  if (reg == "wsp") {
    return "sp";
  }
  if (reg.size() >= 2 && reg.front() == 'w' &&
      std::all_of(reg.begin() + 1, reg.end(), [](char c) { return c >= '0' && c <= '9'; })) {
    return "x" + reg.substr(1);
  }
  return reg;
}

bool is_aarch64_x_register(const std::string& reg) {
  return reg.size() >= 2 && reg.front() == 'x' &&
         std::all_of(reg.begin() + 1, reg.end(), [](char c) { return c >= '0' && c <= '9'; });
}

/// Message-send selector cross-references (G25-T3 follow-up, the association the G25-T0 plan
/// recorded there). A direct call (or tail jump) to a function named `objc_msgSend` gets a
/// data xref to the selector-reference slot when, in the same basic block, the selector
/// register provably holds that slot's contents: a 64-bit load from the slot, or a copy of a
/// register that holds it, with no intervening write to the register, call, control flow, or
/// store that could overwrite the slot. The selector is the second argument: `rsi` on x86-64
/// System V (Mach-O and ELF, `src/ir/abi.cpp`) and `x1` on AAPCS64. The xref's target is the
/// slot, whose name the CLI already resolves to the selector. The receiver is not followed,
/// so no method `imp` is named: the reader exposes no class-reference slots, and a receiver
/// load would still not prove the receiver's class. Tracking is block-local over the decoded
/// instructions (the `fold_aarch64_data_references` precedent above, but reset at every block
/// start): a load through the stack, a partial (32-bit) load, and anything without structured
/// operands proves nothing and yields no xref.
void add_objc_msg_send_xrefs(AnalysisResult& result) {
  if (result.selector_refs.empty()) {
    return;
  }
  const Architecture architecture = result.architecture;
  if (architecture != Architecture::X86_64 && architecture != Architecture::AArch64) {
    return;
  }
  const std::set<std::uint64_t> targets = objc_msg_send_targets(result);
  if (targets.empty()) {
    return;
  }
  const std::string selector_register = architecture == Architecture::X86_64 ? "rsi" : "x1";
  std::set<std::uint64_t> block_starts;
  for (const BasicBlock& block : result.cfg.blocks) {
    block_starts.insert(block.address);
  }
  std::set<std::tuple<std::uint64_t, std::uint64_t, std::uint8_t>> seen;
  for (const Xref& xref : result.xrefs) {
    seen.emplace(xref.from, xref.to, static_cast<std::uint8_t>(xref.kind));
  }
  // family -> the selref slot whose contents the register provably holds.
  std::map<std::string, std::uint64_t> loaded;
  // AArch64 only: family -> the known address the register provably holds (adrp/adr/add).
  std::map<std::string, std::uint64_t> address_of;
  // Slots (or, with `taint_all`, every slot) a store in this sweep may have overwritten; a
  // load from a tainted slot proves nothing. Taint is not reset at block starts.
  std::set<std::uint64_t> tainted;
  bool taint_all = false;
  const auto clear_value = [&](const std::string& family) {
    loaded.erase(family);
    address_of.erase(family);
  };
  const auto clear_all = [&]() {
    loaded.clear();
    address_of.clear();
  };

  std::optional<std::uint64_t> previous_end;
  for (const Instruction& instruction : result.instructions) {
    if (block_starts.contains(instruction.address)) {
      clear_all();
    }
    if (previous_end.has_value() && instruction.address != *previous_end) {
      clear_all();
    }
    previous_end = instruction.address + instruction.length;

    const InstructionClass classification = instruction.classification;
    const bool direct_send =
        (classification == InstructionClass::Call || classification == InstructionClass::Jump) &&
        instruction.direct_target.has_value() && targets.contains(*instruction.direct_target);
    if (direct_send) {
      if (const auto found = loaded.find(selector_register);
          found != loaded.end() && !tainted.contains(found->second) && !taint_all) {
        const std::tuple<std::uint64_t, std::uint64_t, std::uint8_t> key{
            instruction.address, found->second, static_cast<std::uint8_t>(XrefKind::Data)};
        if (seen.insert(key).second) {
          result.xrefs.push_back(Xref{instruction.address, found->second, XrefKind::Data});
        }
      }
    }
    if (classification == InstructionClass::Call || classification == InstructionClass::Jump ||
        classification == InstructionClass::ConditionalJump ||
        classification == InstructionClass::Return ||
        classification == InstructionClass::Interrupt) {
      clear_all();
      continue;
    }
    const std::vector<Operand>& operands = instruction.structured_operands;
    if (operands.empty()) {
      clear_all();
      continue;
    }
    const std::string& mnemonic = instruction.mnemonic;

    if (architecture == Architecture::AArch64) {
      const auto register_operand = [&](std::size_t index) -> const Operand* {
        return index < operands.size() && operands[index].kind == OperandKind::Register
                   ? &operands[index]
                   : nullptr;
      };
      if ((mnemonic == "adrp" || mnemonic == "adr") && operands.size() >= 2 &&
          register_operand(0) != nullptr && operands[1].kind == OperandKind::Immediate) {
        const std::string family = aarch64_register_family(operands[0].reg);
        address_of[family] = static_cast<std::uint64_t>(operands[1].immediate);
        loaded.erase(family);
        continue;
      }
      if (mnemonic == "add" && operands.size() >= 3 && register_operand(0) != nullptr &&
          register_operand(1) != nullptr && operands[2].kind == OperandKind::Immediate) {
        const std::string source = aarch64_register_family(operands[1].reg);
        const auto known = address_of.find(source);
        if (known != address_of.end()) {
          const std::string family = aarch64_register_family(operands[0].reg);
          address_of[family] = known->second + static_cast<std::uint64_t>(operands[2].immediate);
          loaded.erase(family);
          continue;
        }
      }
      if (mnemonic.rfind("st", 0) == 0) {  // str, stp, stur and their sized forms
        for (const Operand& operand : operands) {
          if (operand.kind != OperandKind::Memory) {
            continue;
          }
          const MemoryOperand& memory = operand.memory;
          const std::string base = aarch64_register_family(memory.base);
          const auto known = address_of.find(base);
          if (known != address_of.end() && memory.index.empty()) {
            if (result.selector_refs.contains(known->second +
                                              static_cast<std::uint64_t>(memory.displacement))) {
              tainted.insert(known->second + static_cast<std::uint64_t>(memory.displacement));
            }
          } else if (base != "sp" && base != "x29") {
            taint_all = true;
          }
          if (memory.writeback) {
            clear_value(base);
          }
        }
        continue;
      }
      if ((mnemonic == "ldr" || mnemonic == "ldur") && operands.size() >= 2 &&
          register_operand(0) != nullptr && is_aarch64_x_register(operands[0].reg) &&
          operands[1].kind == OperandKind::Memory && operands[1].memory.index.empty()) {
        const std::string family = aarch64_register_family(operands[0].reg);
        const MemoryOperand& memory = operands[1].memory;
        // Read the base's known address before the destination is cleared: `ldr x1, [x1, #n]`
        // (adrp/ldr into one register, the usual selref load) erases the very entry that a held
        // iterator would then read -- undefined behaviour that libstdc++ happened to survive and
        // libc++ (macOS) did not.
        const auto known = address_of.find(aarch64_register_family(memory.base));
        const std::optional<std::uint64_t> base_address =
            known == address_of.end() ? std::nullopt : std::optional<std::uint64_t>(known->second);
        clear_value(family);
        if (base_address.has_value()) {
          const std::uint64_t effective =
              *base_address + static_cast<std::uint64_t>(memory.displacement);
          if (result.selector_refs.contains(effective) && !tainted.contains(effective) &&
              !taint_all) {
            loaded[family] = effective;
          }
        }
        continue;
      }
      if (mnemonic == "mov" && operands.size() >= 2 && register_operand(0) != nullptr &&
          is_aarch64_x_register(operands[0].reg) && register_operand(1) != nullptr) {
        const std::string family = aarch64_register_family(operands[0].reg);
        const std::string source = aarch64_register_family(operands[1].reg);
        const auto held = loaded.find(source);
        const auto addressed = address_of.find(source);
        const std::optional<std::uint64_t> held_value =
            held == loaded.end() ? std::nullopt : std::optional<std::uint64_t>(held->second);
        const std::optional<std::uint64_t> addressed_value =
            addressed == address_of.end() ? std::nullopt
                                          : std::optional<std::uint64_t>(addressed->second);
        clear_value(family);
        if (held_value.has_value()) {
          loaded[family] = *held_value;
        }
        if (addressed_value.has_value()) {
          address_of[family] = *addressed_value;
        }
        continue;
      }
      if (mnemonic == "ldp") {
        for (std::size_t index = 0; index < operands.size() && index < 2; ++index) {
          if (register_operand(index) != nullptr) {
            clear_value(aarch64_register_family(operands[index].reg));
          }
        }
        continue;
      }
      if (register_operand(0) != nullptr && mnemonic != "cmp" && mnemonic != "cmn" &&
          mnemonic != "tst") {
        clear_value(aarch64_register_family(operands[0].reg));
        if (operands.size() >= 2 && operands[1].kind == OperandKind::Memory &&
            operands[1].memory.writeback) {
          clear_value(aarch64_register_family(operands[1].memory.base));
        }
      }
      continue;
    }

    // x86-64.
    if (mnemonic == "mov" && operands.size() >= 2 && operands[0].kind == OperandKind::Register) {
      const Operand& dest = operands[0];
      const bool full_width = dest.size == 8 || (dest.size == 0 && is_x86_64_register(dest.reg));
      const std::string family = x86_register_family(dest.reg);
      if (full_width && operands[1].kind == OperandKind::Memory &&
          operands[1].memory.base == "rip" && operands[1].memory.index.empty()) {
        const std::uint64_t resolved = instruction.address + instruction.length +
                                       static_cast<std::uint64_t>(operands[1].memory.displacement);
        clear_value(family);
        if (result.selector_refs.contains(resolved) && !tainted.contains(resolved) && !taint_all) {
          loaded[family] = resolved;
        }
        continue;
      }
      if (full_width && operands[1].kind == OperandKind::Register) {
        const auto held = loaded.find(x86_register_family(operands[1].reg));
        const std::optional<std::uint64_t> held_value =
            held == loaded.end() ? std::nullopt : std::optional<std::uint64_t>(held->second);
        clear_value(family);
        if (held_value.has_value()) {
          loaded[family] = *held_value;
        }
        continue;
      }
    }
    if (mnemonic == "xchg") {
      for (const Operand& operand : operands) {
        if (operand.kind == OperandKind::Register) {
          clear_value(x86_register_family(operand.reg));
        }
      }
      continue;
    }
    if (!operands.empty() && operands[0].kind == OperandKind::Memory && mnemonic != "cmp" &&
        mnemonic != "test" && mnemonic != "push") {
      // A store (or read-modify-write) through the first operand.
      const MemoryOperand& memory = operands[0].memory;
      if (memory.base == "rip" && memory.index.empty()) {
        const std::uint64_t resolved = instruction.address + instruction.length +
                                       static_cast<std::uint64_t>(memory.displacement);
        if (result.selector_refs.contains(resolved)) {
          tainted.insert(resolved);
        }
      } else if ((x86_register_family(memory.base) == "rsp" ||
                  x86_register_family(memory.base) == "rbp") &&
                 memory.index.empty()) {
        // A frame store cannot alias a selref slot.
      } else {
        taint_all = true;
      }
      continue;
    }
    if (mnemonic == "leave") {
      clear_value("rbp");
      clear_value("rsp");
      continue;
    }
    if (!operands.empty() && operands[0].kind == OperandKind::Register && mnemonic != "cmp" &&
        mnemonic != "test" && mnemonic != "push" && mnemonic != "nop") {
      clear_value(x86_register_family(operands[0].reg));
    }
  }
}

/// Exception handler edges (G23-T5): a call inside a region an exception table protects may
/// transfer to the handler's funclets (a SEH filter or body, a C++ catch). The tables are read,
/// never executed, and the handler semantics are not modelled, so an analysis with any stays
/// Partial. The targets are other functions (x64 funclets have their own .pdata entries).
void add_exception_edges(const BinaryImage& image, std::span<const std::byte> file,
                         AnalysisResult& result) {
  auto xdata = read_xdata_of_image(image, file);
  if (!xdata) {
    result.partial = true;
    result.diagnostics.push_back(xdata.diagnostic());
    return;
  }
  const XdataReadResult& read = xdata.value();
  if (read.malformed > 0 || read.truncated) {
    result.partial = true;
    result.diagnostics.push_back(Diagnostic::make(
        Status::Partial, "analysis.xdata_incomplete",
        "the exception data was not read in full (" + std::to_string(read.malformed) +
            " unreadable entries" + (read.truncated ? ", entry limit reached" : "") +
            "); handler edges it names may be missing",
        std::nullopt));
  }
  if (read.handlers == 0) {
    return;
  }
  std::unordered_set<std::uint64_t> instruction_addresses;
  instruction_addresses.reserve(result.instructions.size());
  std::vector<std::uint64_t> calls;
  for (const Instruction& instruction : result.instructions) {
    instruction_addresses.insert(instruction.address);
    if (instruction.classification == InstructionClass::Call) {
      calls.push_back(instruction.address);
    }
  }
  std::sort(calls.begin(), calls.end());
  std::set<std::pair<std::uint64_t, std::uint64_t>> added;
  const auto add = [&](std::uint64_t from, std::uint64_t to) {
    if (to == 0 || !instruction_addresses.contains(from) || !instruction_addresses.contains(to)) {
      return;
    }
    if (!added.emplace(from, to).second) {
      return;
    }
    result.cfg.edges.push_back(CfgEdge{from, to, CfgEdgeKind::ExceptionHandler});
  };
  std::size_t functions_with_regions = 0;
  for (const XdataFunction& function : read.functions) {
    if (function.handler_rva == 0) {
      continue;
    }
    const std::uint64_t function_end =
        function.start > std::numeric_limits<std::uint64_t>::max() - function.size
            ? std::numeric_limits<std::uint64_t>::max()
            : function.start + function.size;
    bool has_region = false;
    if (function.exception.kind == ExceptionData::Kind::SehScopeTable) {
      for (const SehScope& scope : function.exception.seh_scopes) {
        has_region = true;
        for (auto call = std::lower_bound(calls.begin(), calls.end(), scope.begin);
             call != calls.end() && *call < scope.end; ++call) {
          add(*call, scope.handler);
          add(*call, scope.jump_target);
        }
      }
    } else if (function.exception.kind == ExceptionData::Kind::CxxFrameInfo3 ||
               function.exception.kind == ExceptionData::Kind::CxxFrameInfo4) {
      if (function.exception.incomplete) {
        continue;
      }
      const std::vector<CxxIpState>& states = function.exception.ip_states;
      // Only this function's calls can be in its try blocks: bound the scan once, as the SEH
      // branch bounds by scope, instead of visiting every call in the image per try block.
      const auto first_call = std::lower_bound(calls.begin(), calls.end(), function.start);
      const auto last_call = std::lower_bound(calls.begin(), calls.end(), function_end);
      for (const CxxTryBlock& block : function.exception.try_blocks) {
        for (auto call_it = first_call; call_it != last_call; ++call_it) {
          const std::uint64_t call = *call_it;
          // The state at a call is the last IP map entry at or before it.
          const auto after = std::upper_bound(
              states.begin(), states.end(), call,
              [](std::uint64_t value, const CxxIpState& entry) { return value < entry.ip; });
          if (after == states.begin()) {
            continue;
          }
          const std::int32_t state = std::prev(after)->state;
          if (state < static_cast<std::int32_t>(block.try_low) ||
              state > static_cast<std::int32_t>(block.try_high)) {
            continue;
          }
          has_region = true;
          for (const CxxCatch& clause : block.catches) {
            add(call, clause.handler);
          }
        }
      }
    }
    if (has_region) {
      ++functions_with_regions;
    }
  }
  result.partial = true;
  result.diagnostics.push_back(Diagnostic::make(
      Status::Partial, "analysis.exception_handling_not_modelled",
      "exception handling is not modelled: " + std::to_string(functions_with_regions) +
          " functions have protected regions whose handler funclets are linked as edges" +
          (read.undecoded_handlers > 0
               ? "; " + std::to_string(read.undecoded_handlers) +
                     " handlers were not decoded (unknown personality, ambiguous magic, or "
                     "incomplete data)"
               : ""),
      std::nullopt));
}

}  // namespace

const char* xref_kind_name(XrefKind kind) noexcept {
  switch (kind) {
    case XrefKind::Unknown:
      return "unknown";
    case XrefKind::Call:
      return "call";
    case XrefKind::Jump:
      return "jump";
    case XrefKind::Data:
      return "data";
  }
  return "unknown";
}

Result<std::vector<StringLiteral>> extract_strings(const BinaryImage& image,
                                                   std::span<const std::byte> file,
                                                   const AnalysisOptions& options) {
  if (options.cancellation_token.is_cancelled()) {
    return make_error<std::vector<StringLiteral>>(Status::Cancelled, "analysis.cancelled",
                                                  "string extraction was cancelled");
  }
  if (options.min_string_length == 0) {
    return make_error<std::vector<StringLiteral>>(Status::InvalidInput,
                                                  "analysis.invalid_min_length",
                                                  "minimum string length must be at least one");
  }
  std::vector<StringLiteral> strings;

  struct Range {
    std::uint64_t file_offset;
    std::uint64_t size;
  };
  std::vector<Range> ranges;
  for (const Section& section : image.sections) {
    if (!section.has_file_data || section.executable || !section.readable ||
        section.file_size == 0) {
      continue;
    }
    if (!checked::in_range(section.file_offset, section.file_size, file.size())) {
      continue;
    }
    ranges.push_back(Range{section.file_offset, section.file_size});
  }
  if (ranges.empty()) {
    if (image.sections.empty()) {
      ranges.push_back(Range{0, static_cast<std::uint64_t>(file.size())});
    } else if (!image.sections.empty()) {
      // All sections are executable or empty: nothing sensible to scan.
      return strings;
    }
  }

  for (const Range& range : ranges) {
    if (options.cancellation_token.is_cancelled()) {
      return make_error<std::vector<StringLiteral>>(Status::Cancelled, "analysis.cancelled",
                                                    "string extraction was cancelled");
    }
    const std::uint64_t begin = range.file_offset;
    const std::uint64_t end = begin + range.size;
    std::uint64_t offset = begin;
    while (offset < end) {
      if (options.cancellation_token.is_cancelled()) {
        return make_error<std::vector<StringLiteral>>(Status::Cancelled, "analysis.cancelled",
                                                      "string extraction was cancelled");
      }
      if (strings.size() >= options.max_strings) {
        break;
      }
      const std::size_t at = static_cast<std::size_t>(offset);

      // UTF-16LE: printable byte followed by NUL.
      if (offset + 1 < end && printable(file[at]) && file[at + 1] == std::byte{0}) {
        std::uint64_t cursor = offset;
        std::string text;
        while (cursor + 1 < end && printable(file[static_cast<std::size_t>(cursor)]) &&
               file[static_cast<std::size_t>(cursor) + 1] == std::byte{0} &&
               text.size() < options.max_string_length) {
          text.push_back(static_cast<char>(file[static_cast<std::size_t>(cursor)]));
          cursor += 2;
        }
        if (text.size() >= options.min_string_length && text.size() <= options.max_string_length &&
            cursor + 1 < end && file[static_cast<std::size_t>(cursor)] == std::byte{0} &&
            file[static_cast<std::size_t>(cursor) + 1] == std::byte{0}) {
          StringLiteral literal;
          literal.file_offset = offset;
          literal.text = text;
          literal.encoding = "utf-16le";
          auto address = image.file_offset_to_va(offset);
          if (address) {
            literal.address = address.value();
            literal.mapped = true;
          }
          strings.push_back(std::move(literal));
          offset = cursor + 2;
          continue;
        }
      }

      if (printable(file[at])) {
        std::uint64_t cursor = offset;
        while (cursor < end && printable(file[static_cast<std::size_t>(cursor)])) {
          ++cursor;
        }
        const std::uint64_t length = cursor - offset;
        if (length >= options.min_string_length && length <= options.max_string_length &&
            cursor < end && file[static_cast<std::size_t>(cursor)] == std::byte{0}) {
          StringLiteral literal;
          literal.file_offset = offset;
          literal.text.assign(reinterpret_cast<const char*>(file.data() + offset),
                              static_cast<std::size_t>(length));
          literal.encoding = "ascii";
          auto address = image.file_offset_to_va(offset);
          if (address) {
            literal.address = address.value();
            literal.mapped = true;
          }
          strings.push_back(std::move(literal));
        }
        offset = cursor + 1;
        continue;
      }
      ++offset;
    }
    if (strings.size() >= options.max_strings) {
      break;
    }
  }
  return strings;
}

namespace {

/// The function seeds one analysis pass starts from (G24, G16-T2): every source `analyze_pass`
/// seeds from, gathered in one place so an incremental re-analysis collects exactly the same
/// seeds. `instructions` is the pass's decoded stream (its call targets seed functions).
struct SeedCollection {
  std::vector<Function> functions;
  std::map<std::uint64_t, std::string> import_slots;
  std::map<std::uint64_t, std::string> selector_refs;
  ByteRanges unwind_ranges;
  bool partial = false;
  std::vector<Diagnostic> diagnostics;
};

/// Canonical GP register family for straight-line `_start` argument tracking: every width of a
/// register (`dil`, `di`, `edi`, `rdi`; `r8b` .. `r8`; `w0`, `x0`) names one entry.
std::string entry_reg_family(Architecture arch, const std::string& reg) {
  if (reg.empty()) {
    return {};
  }
  if (arch == Architecture::X86_64 || arch == Architecture::X86) {
    const bool wide = arch == Architecture::X86_64;
    static constexpr const char* kLegacy[][6] = {
        {"a", "rax", "eax", "ax", "al", "ah"},    {"b", "rbx", "ebx", "bx", "bl", "bh"},
        {"c", "rcx", "ecx", "cx", "cl", "ch"},    {"d", "rdx", "edx", "dx", "dl", "dh"},
        {"si", "rsi", "esi", "si", "sil", "sil"}, {"di", "rdi", "edi", "di", "dil", "dil"},
        {"bp", "rbp", "ebp", "bp", "bpl", "bpl"}, {"sp", "rsp", "esp", "sp", "spl", "spl"}};
    for (const auto& names : kLegacy) {
      for (std::size_t i = 1; i < 6; ++i) {
        if (reg == names[i]) {
          return names[wide ? 1 : 2];
        }
      }
    }
    if (reg[0] == 'r' && reg.size() >= 3 &&
        (reg.back() == 'd' || reg.back() == 'w' || reg.back() == 'b')) {
      return reg.substr(0, reg.size() - 1);
    }
    return reg;
  }
  if (arch == Architecture::AArch64) {
    if ((reg[0] == 'x' || reg[0] == 'w') && reg.size() >= 2 &&
        reg.find_first_not_of("0123456789", 1) == std::string::npos) {
      return "x" + reg.substr(1);
    }
    return reg;
  }
  return {};
}

/// Proves the `main` address passed as the first argument to `__libc_start_main` in a stripped
/// ELF image's `_start` (`image.entry_point`). Never guesses: stops on branches/traps and erases
/// any register modified by an unmodelled instruction.
std::optional<std::uint64_t> discover_elf_main(
    const BinaryImage& image, std::span<const std::byte> file,
    std::span<const Instruction> instructions, const std::map<std::uint64_t, std::string>& stubs,
    const std::map<std::uint64_t, std::string>& stub_targets,
    const std::map<std::uint64_t, std::string>& import_slots,
    const std::unordered_map<std::uint64_t, const Symbol*>& naming_symbol) {
  if (image.format != BinaryFormat::Elf || !image.has_entry_point()) {
    return std::nullopt;
  }
  if (image.architecture != Architecture::X86_64 && image.architecture != Architecture::AArch64 &&
      image.architecture != Architecture::X86) {
    return std::nullopt;
  }
  for (const Symbol& sym : image.symbols) {
    if (!sym.imported && sym.name == "main" && sym.address != 0) {
      return std::nullopt;
    }
  }

  std::size_t start_index = instructions.size();
  for (std::size_t i = 0; i < instructions.size(); ++i) {
    if (instructions[i].address == image.entry_point) {
      start_index = i;
      break;
    }
  }
  if (start_index == instructions.size()) {
    return std::nullopt;
  }

  std::optional<CodePointerScan> code_ptrs;
  bool memory_written = false;  // a store may have changed any slot's initial value
  const auto resolve_slot_pointer = [&](std::uint64_t slot_va) -> std::optional<std::uint64_t> {
    if (memory_written) {
      return std::nullopt;
    }
    if (!code_ptrs.has_value()) {
      code_ptrs = read_code_pointers(image, file);
    }
    for (const CodePointer& cp : code_ptrs->pointers) {
      if (cp.place == slot_va && cp.source == CodePointerSource::Relocation &&
          executable_contains(image, cp.address)) {
        return cp.address;
      }
    }
    if (!import_slots.contains(slot_va)) {
      for (const CodePointer& cp : code_ptrs->pointers) {
        if (cp.place == slot_va && cp.source == CodePointerSource::Word &&
            executable_contains(image, cp.address)) {
          return cp.address;
        }
      }
    }
    return std::nullopt;
  };

  const auto is_libc_start_main_call = [&](const Instruction& ins) {
    if (ins.classification != InstructionClass::Call) {
      return false;
    }
    if (ins.direct_target.has_value()) {
      const std::uint64_t target = *ins.direct_target;
      if (const auto it = stubs.find(target);
          it != stubs.end() && it->second == "__libc_start_main") {
        return true;
      }
      if (const auto it = stub_targets.find(target);
          it != stub_targets.end() && it->second == "__libc_start_main") {
        return true;
      }
      if (const auto it = naming_symbol.find(target);
          it != naming_symbol.end() && (it->second->name == "__libc_start_main" ||
                                        it->second->name == "__libc_start_main@plt")) {
        return true;
      }
      return false;
    }
    if (ins.data_references.size() == 1) {
      const auto it = import_slots.find(ins.data_references[0]);
      return it != import_slots.end() && it->second == "__libc_start_main";
    }
    return false;
  };

  std::unordered_map<std::string, std::uint64_t> regs;
  std::vector<std::optional<std::uint64_t>> pushed;
  std::uint64_t expected = image.entry_point;
  std::optional<std::uint64_t> candidate;
  constexpr std::size_t kMaxEntryInsns = 48;

  for (std::size_t step = 0; step < kMaxEntryInsns && start_index + step < instructions.size();
       ++step) {
    const Instruction& ins = instructions[start_index + step];
    if (ins.address != expected) {
      break;
    }
    expected = ins.address + ins.length;
    if (ins.classification == InstructionClass::Unknown || is_trap_instruction(ins) ||
        ins.classification == InstructionClass::Return ||
        ins.classification == InstructionClass::Jump ||
        ins.classification == InstructionClass::ConditionalJump) {
      break;
    }
    if (is_libc_start_main_call(ins)) {
      if (image.architecture == Architecture::X86_64) {
        if (const auto it = regs.find("rdi"); it != regs.end()) {
          candidate = it->second;
        }
      } else if (image.architecture == Architecture::AArch64) {
        if (const auto it = regs.find("x0"); it != regs.end()) {
          candidate = it->second;
        }
      } else if (image.architecture == Architecture::X86) {
        if (!pushed.empty() && pushed.back().has_value()) {
          candidate = pushed.back();
        }
      }
      break;
    }

    const auto& ops = ins.structured_operands;
    const std::string& m = ins.mnemonic;
    if (ins.classification == InstructionClass::Call) {
      // Another function may change any register, stack slot or data slot tracked here.
      regs.clear();
      pushed.clear();
      memory_written = true;
      continue;
    }
    const bool stores = image.architecture == Architecture::AArch64
                            ? m.starts_with("st") || m.starts_with("cas") || m.starts_with("swp")
                            : !ops.empty() && ops[0].kind == OperandKind::Memory && m != "push";
    if (stores) {
      memory_written = true;
      pushed.clear();
    }

    if (image.architecture == Architecture::X86_64) {
      if (ops.size() >= 2 && ops[0].kind == OperandKind::Register) {
        const std::string dst = entry_reg_family(image.architecture, ops[0].reg);
        if (ops[0].size < 4) {
          regs.erase(dst);
        } else if (m == "lea" && ops[1].kind == OperandKind::Memory &&
                   ops[1].memory.base == "rip" && ops[1].memory.index.empty()) {
          regs[dst] =
              ins.address + ins.length + static_cast<std::uint64_t>(ops[1].memory.displacement);
        } else if (m == "mov" && ops[1].kind == OperandKind::Immediate) {
          std::uint64_t val = static_cast<std::uint64_t>(ops[1].immediate);
          if (ops[0].size == 4) {
            val &= 0xffffffffULL;
          }
          regs[dst] = val;
        } else if (m == "mov" && ops[1].kind == OperandKind::Register) {
          const std::string src = entry_reg_family(image.architecture, ops[1].reg);
          if (const auto it = regs.find(src); it != regs.end()) {
            regs[dst] = ops[0].size == 4 ? (it->second & 0xffffffffULL) : it->second;
          } else {
            regs.erase(dst);
          }
        } else if (m == "mov" && ops[1].kind == OperandKind::Memory &&
                   ops[1].memory.base == "rip" && ops[1].memory.index.empty()) {
          const std::uint64_t slot =
              ins.address + ins.length + static_cast<std::uint64_t>(ops[1].memory.displacement);
          if (const auto target = resolve_slot_pointer(slot); target.has_value()) {
            regs[dst] = *target;
          } else {
            regs.erase(dst);
          }
        } else if (m == "xor" && ops[1].kind == OperandKind::Register && ops[0].reg == ops[1].reg) {
          regs[dst] = 0;
        } else {
          regs.erase(dst);
        }
      } else if (ops.size() == 1 && ops[0].kind == OperandKind::Register &&
                 (m == "pop" || m == "inc" || m == "dec" || m == "neg" || m == "not")) {
        regs.erase(entry_reg_family(image.architecture, ops[0].reg));
      }
    } else if (image.architecture == Architecture::AArch64) {
      if (!ops.empty() && ops[0].kind == OperandKind::Register) {
        const std::string dst = entry_reg_family(image.architecture, ops[0].reg);
        if ((m == "adr" || m == "adrp") && ops.size() >= 2 &&
            ops[1].kind == OperandKind::Immediate) {
          regs[dst] = static_cast<std::uint64_t>(ops[1].immediate);
        } else if (m == "add" && ops.size() >= 3 && ops[1].kind == OperandKind::Register &&
                   ops[2].kind == OperandKind::Immediate) {
          const std::string src = entry_reg_family(image.architecture, ops[1].reg);
          if (const auto it = regs.find(src); it != regs.end()) {
            regs[dst] = it->second + static_cast<std::uint64_t>(ops[2].immediate);
          } else {
            regs.erase(dst);
          }
        } else if (m == "mov" && ops.size() >= 2 && ops[1].kind == OperandKind::Register) {
          const std::string src = entry_reg_family(image.architecture, ops[1].reg);
          if (const auto it = regs.find(src); it != regs.end()) {
            regs[dst] = it->second;
          } else {
            regs.erase(dst);
          }
        } else if (m == "mov" && ops.size() >= 2 && ops[1].kind == OperandKind::Immediate) {
          regs[dst] = static_cast<std::uint64_t>(ops[1].immediate);
        } else if (m == "ldr" && ops.size() >= 2 && ops[1].kind == OperandKind::Memory &&
                   ops[1].memory.index.empty()) {
          std::optional<std::uint64_t> slot;
          if (!ops[1].memory.base.empty()) {
            const std::string base = entry_reg_family(image.architecture, ops[1].memory.base);
            if (const auto it = regs.find(base); it != regs.end()) {
              slot = it->second + static_cast<std::uint64_t>(ops[1].memory.displacement);
            }
          }
          if (!slot.has_value() && ins.data_references.size() == 1) {
            slot = ins.data_references[0];
          }
          if (slot.has_value()) {
            if (const auto target = resolve_slot_pointer(*slot); target.has_value()) {
              regs[dst] = *target;
            } else {
              regs.erase(dst);
            }
          } else {
            regs.erase(dst);
          }
        } else {
          regs.erase(dst);
        }
        if (ops[0].size == 4) {
          if (const auto it = regs.find(dst); it != regs.end()) {
            it->second &= 0xffffffffULL;
          }
        }
      }
    } else if (image.architecture == Architecture::X86) {
      if (m == "push" && ops.size() == 1) {
        if (ops[0].kind == OperandKind::Immediate) {
          pushed.emplace_back(static_cast<std::uint32_t>(ops[0].immediate));
        } else if (ops[0].kind == OperandKind::Register) {
          const auto it = regs.find(entry_reg_family(image.architecture, ops[0].reg));
          pushed.emplace_back(it != regs.end() ? std::optional<std::uint64_t>(it->second)
                                               : std::nullopt);
        } else {
          pushed.emplace_back(std::nullopt);
        }
      } else if (m == "pop" && ops.size() == 1 && ops[0].kind == OperandKind::Register) {
        regs.erase(entry_reg_family(image.architecture, ops[0].reg));
        if (!pushed.empty()) {
          pushed.pop_back();
        }
      } else if (ops.size() >= 2 && ops[0].kind == OperandKind::Register) {
        const std::string dst = entry_reg_family(image.architecture, ops[0].reg);
        if (dst == "esp") {
          pushed.clear();  // the pushed words are no longer at the top of the stack
        }
        if (ops[0].size < 4) {
          regs.erase(dst);
        } else if (m == "mov" && ops[1].kind == OperandKind::Immediate) {
          regs[dst] = static_cast<std::uint32_t>(ops[1].immediate);
        } else if (m == "mov" && ops[1].kind == OperandKind::Register) {
          if (const auto it = regs.find(entry_reg_family(image.architecture, ops[1].reg));
              it != regs.end()) {
            regs[dst] = it->second;
          } else {
            regs.erase(dst);
          }
        } else if (m == "add" && ops[1].kind == OperandKind::Immediate) {
          if (const auto it = regs.find(dst); it != regs.end()) {
            regs[dst] = static_cast<std::uint32_t>(it->second +
                                                   static_cast<std::uint64_t>(ops[1].immediate));
          } else {
            regs.erase(dst);
          }
        } else if (m == "lea" && ops[1].kind == OperandKind::Memory &&
                   !ops[1].memory.base.empty() && ops[1].memory.index.empty()) {
          if (const auto it = regs.find(entry_reg_family(image.architecture, ops[1].memory.base));
              it != regs.end()) {
            regs[dst] = static_cast<std::uint32_t>(
                it->second + static_cast<std::uint64_t>(ops[1].memory.displacement));
          } else {
            regs.erase(dst);
          }
        } else if (m == "xor" && ops[1].kind == OperandKind::Register && ops[0].reg == ops[1].reg) {
          regs[dst] = 0;
        } else {
          regs.erase(dst);
        }
      }
    }
  }

  if (!candidate.has_value() || *candidate == 0 || *candidate == image.entry_point ||
      !executable_contains(image, *candidate)) {
    return std::nullopt;
  }
  const bool matches_instruction =
      std::any_of(instructions.begin(), instructions.end(),
                  [&](const Instruction& ins) { return ins.address == *candidate; });
  if (!matches_instruction) {
    return std::nullopt;
  }
  return candidate;
}

SeedCollection collect_seeds(const BinaryImage& image, std::span<const std::byte> file,
                             std::span<const Instruction> instructions,
                             const AnalysisOptions& options, const ByteRanges& user_data) {
  SeedCollection collection;
  // Function seeds: entry point, exported function symbols and call targets.
  std::set<std::uint64_t> seeds;
  if (image.has_entry_point()) {
    seeds.insert(image.entry_point);
  }
  std::set<std::uint64_t> named;
  for (const Symbol& symbol : image.symbols) {
    // Typed function symbols, and exports in executable code (PE export
    // tables carry no type: an export in .text is an entry point).
    const bool code_symbol = symbol.kind == SymbolKind::Function ||
                             (symbol.kind == SymbolKind::Export && symbol.exported);
    if (symbol.imported || !code_symbol || symbol.address == 0) {
      continue;
    }
    if (executable_contains(image, symbol.address)) {
      seeds.insert(symbol.address);
      named.insert(symbol.address);
    }
  }
  for (const Instruction& instruction : instructions) {
    if (instruction.classification == InstructionClass::Call &&
        instruction.direct_target.has_value() &&
        executable_contains(image, *instruction.direct_target)) {
      seeds.insert(*instruction.direct_target);
    }
  }
  // Every named PLT stub is a function (G24-T4), also one that only a jump reaches (a tail call
  // or a conditional tail call into it).
  const std::map<std::uint64_t, std::string> stub_targets = plt_stub_targets(image, file);
  for (const auto& [address, name] : stub_targets) {
    if (executable_contains(image, address)) {
      seeds.insert(address);
    }
  }
  // Unwind tables (G23-T1): every FDE of `.eh_frame` names a function's range, stripped or not.
  // A start found only here is marked with the unwind provenance.
  // A table that could not be read in full may leave function starts out, so the result is
  // Partial and says why.
  std::set<std::uint64_t> unwind_starts;
  // Address ranges the unwind tables give (G24): code inside one belongs to that function.
  ByteRanges& unwind_ranges = collection.unwind_ranges;
  // Itanium LSDA (G23-T4): the protected ranges of each function, keyed by its start, and the
  // landing pads they name. The pads are seeded as functions of their own below, so handler
  // code is disassembled and lifted; the function they belong to stays Partial.
  std::map<std::uint64_t, std::vector<ExceptionRange>> exception_ranges;
  std::set<std::uint64_t> landing_pads;
  std::size_t unreadable_lsdas = 0;
  std::string first_lsda_error;
  if (auto frames = read_eh_frame_of_image(image, file); frames) {
    for (const EhFrameFunction& frame : frames.value().functions) {
      if (executable_contains(image, frame.start)) {
        seeds.insert(frame.start);
        unwind_starts.insert(frame.start);
      }
      unwind_ranges.emplace_back(frame.start, frame.start + frame.size);
      if (frame.lsda == 0) {
        continue;
      }
      auto lsda = read_lsda_of_image(image, file, frame.lsda, frame.start);
      if (!lsda) {
        if (unreadable_lsdas == 0) {
          first_lsda_error = lsda.diagnostic().code;
        }
        ++unreadable_lsdas;
        continue;
      }
      std::vector<ExceptionRange>& ranges = exception_ranges[frame.start];
      for (const LsdaCallSite& site : lsda.value().call_sites) {
        if (site.landing_pad == 0 || !executable_contains(image, site.landing_pad)) {
          continue;
        }
        const std::uint64_t end =
            site.length > std::numeric_limits<std::uint64_t>::max() - site.start
                ? std::numeric_limits<std::uint64_t>::max()
                : site.start + site.length;
        ranges.push_back(ExceptionRange{site.start, end, site.landing_pad, site.action});
        landing_pads.insert(site.landing_pad);
      }
      std::sort(ranges.begin(), ranges.end(), [](const ExceptionRange& a, const ExceptionRange& b) {
        return std::tie(a.start, a.end, a.landing_pad) < std::tie(b.start, b.end, b.landing_pad);
      });
      ranges.erase(std::unique(ranges.begin(), ranges.end(),
                               [](const ExceptionRange& a, const ExceptionRange& b) {
                                 return a.start == b.start && a.end == b.end &&
                                        a.landing_pad == b.landing_pad;
                               }),
                   ranges.end());
    }
    if (frames.value().unreadable_lsdas > 0) {
      unreadable_lsdas += frames.value().unreadable_lsdas;
      if (first_lsda_error.empty()) {
        first_lsda_error = "elf.eh_frame_lsda_encoding";
      }
    }
    if (frames.value().malformed_records > 0 || frames.value().truncated) {
      collection.partial = true;
      collection.diagnostics.push_back(Diagnostic::make(
          Status::Partial, "analysis.eh_frame_incomplete",
          ".eh_frame was not read in full (" + std::to_string(frames.value().malformed_records) +
              " unreadable records" + (frames.value().truncated ? ", walk stopped early" : "") +
              "); function starts it names may be missing",
          std::nullopt));
    }
  } else {
    collection.partial = true;
    collection.diagnostics.push_back(frames.diagnostic());
  }
  if (unreadable_lsdas > 0) {
    collection.partial = true;
    collection.diagnostics.push_back(Diagnostic::make(
        Status::Partial, "analysis.lsda_incomplete",
        std::to_string(unreadable_lsdas) + " language-specific data area(s) could not be read (" +
            first_lsda_error + "); landing pads they name may be missing",
        std::nullopt));
  }
  // A landing pad is code that no ordinary branch reaches: seed it so the handler is lifted.
  for (const std::uint64_t pad : landing_pads) {
    if (executable_contains(image, pad)) {
      seeds.insert(pad);
    }
  }
  // Go pclntab (G25-T1): every function `.gopclntab` (ELF) or `__gopclntab` (Mach-O)
  // names is a seed, stripped or not, and its range joins the unwind ranges the gap heuristic
  // treats as inside a function. A table that cannot be read in full — or at all — leaves
  // starts out, so the result is Partial and says why; the other seeds stand. A PE image has
  // no named section for the table and yields nothing here.
  std::set<std::uint64_t> go_starts;
  std::map<std::uint64_t, std::string> go_names;
  if (auto go = read_gopclntab_of_image(image, file); go) {
    for (const GoFunction& function : go.value().functions) {
      if (executable_contains(image, function.start)) {
        seeds.insert(function.start);
        go_starts.insert(function.start);
        if (!function.name.empty()) {
          go_names.emplace(function.start, function.name);
        }
      }
      unwind_ranges.emplace_back(function.start, function.start + function.size);
    }
    if (go.value().malformed > 0 || go.value().truncated) {
      collection.partial = true;
      collection.diagnostics.push_back(Diagnostic::make(
          Status::Partial, "analysis.gopclntab_incomplete",
          "the Go pclntab was not read in full (" + std::to_string(go.value().malformed) +
              " malformed entries" + (go.value().truncated ? ", read stopped early" : "") +
              "); function starts it names may be missing",
          std::nullopt));
    }
  } else {
    collection.partial = true;
    collection.diagnostics.push_back(
        Diagnostic::make(Status::Partial, "analysis.gopclntab_incomplete",
                         "the Go pclntab could not be read (" + go.diagnostic().code + ": " +
                             go.diagnostic().message + "); function starts it names may be missing",
                         std::nullopt));
  }
  // Mach-O LC_FUNCTION_STARTS (G23-T3): the linker's list of function starts, which a stripped
  // image keeps. A table that cannot be read leaves starts out, so the result is Partial.
  std::set<std::uint64_t> table_starts;
  if (auto listed = read_function_starts_of_image(image, file); listed) {
    for (const std::uint64_t start : listed.value()) {
      if (executable_contains(image, start)) {
        seeds.insert(start);
        table_starts.insert(start);
      }
    }
  } else {
    collection.partial = true;
    collection.diagnostics.push_back(listed.diagnostic());
  }
  // Mach-O compact unwind (G23-T3): each `__unwind_info` entry starts a function, unless its
  // encoding marks it as a range inside one (UNWIND_IS_NOT_FUNCTION_START). The linker folds
  // adjacent functions with one encoding into one entry, so the entries are a subset of the
  // starts. A section that cannot be read leaves starts out, so the result is Partial.
  if (auto compact = read_unwind_info_of_image(image, file); compact) {
    for (const std::uint64_t start : unwind_function_starts(compact.value())) {
      if (executable_contains(image, start)) {
        seeds.insert(start);
        unwind_starts.insert(start);
      }
    }
    // A continuation entry (UNWIND_IS_NOT_FUNCTION_START) is code of the function before it, not a
    // start: its range is an unwind range, so a tail-call target cannot be seeded inside it.
    const std::vector<UnwindInfoEntry>& entries = compact.value().entries;
    for (std::size_t i = 0; i + 1 < entries.size(); ++i) {
      if ((entries[i].encoding & kUnwindIsNotFunctionStart) != 0 &&
          entries[i].start < entries[i + 1].start) {
        unwind_ranges.emplace_back(entries[i].start, entries[i + 1].start);
      }
    }
  } else {
    collection.partial = true;
    collection.diagnostics.push_back(compact.diagnostic());
  }
  // Mach-O Objective-C metadata (G25-T3): each method list's `imp` in an executable section
  // starts a function, named `-[Class selector]` or `+[Class selector]` when no symbol or
  // stub names it (below), `-[Class(Category) selector]` for a category method, the first
  // class in class-list order winning a shared imp (classes before categories). A reader
  // refusal (chained fixups, an object file, a section outside the file) leaves the analysis
  // Partial with that diagnostic and seeds nothing from Objective-C; unreadable entries make
  // it Partial while the rest stand.
  std::set<std::uint64_t> objc_starts;
  std::map<std::uint64_t, std::string> objc_names;
  if (auto objc = read_objc_of_image(image, file); objc) {
    collection.selector_refs = objc.value().selector_refs;
    for (const ObjcClass& cls : objc.value().classes) {
      for (const ObjcMethod& method : cls.methods) {
        if (method.imp != 0 && executable_contains(image, method.imp)) {
          seeds.insert(method.imp);
          objc_starts.insert(method.imp);
          objc_names.emplace(method.imp, std::string(method.is_class_method ? "+[" : "-[") +
                                             cls.name + " " + method.selector + "]");
        }
      }
    }
    for (const ObjcCategory& category : objc.value().categories) {
      for (const ObjcMethod& method : category.methods) {
        if (method.imp != 0 && executable_contains(image, method.imp)) {
          seeds.insert(method.imp);
          objc_starts.insert(method.imp);
          objc_names.emplace(method.imp, std::string(method.is_class_method ? "+[" : "-[") +
                                             category.class_name + "(" + category.name + ") " +
                                             method.selector + "]");
        }
      }
    }
    if (objc.value().malformed > 0 || objc.value().truncated) {
      collection.partial = true;
      collection.diagnostics.push_back(
          Diagnostic::make(Status::Partial, "analysis.objc_incomplete",
                           "the Objective-C metadata was not read in full (" +
                               std::to_string(objc.value().malformed) + " unreadable entries" +
                               (objc.value().truncated ? ", a size limit was reached" : "") +
                               "); method starts it names may be missing",
                           std::nullopt));
    }
  } else {
    collection.partial = true;
    collection.diagnostics.push_back(objc.diagnostic());
  }
  // ELF initialisation and termination functions (G24): called by the loader or the C runtime,
  // so no call in the image reaches them (`_init`, `_fini`, `frame_dummy`, ...). An entry that
  // cannot be read may leave one out, so the result is then Partial.
  std::set<std::uint64_t> init_fini_starts;
  {
    const InitFiniStarts init_fini = read_init_fini_of_image(image, file);
    for (const std::uint64_t start : init_fini.starts) {
      if (executable_contains(image, start)) {
        seeds.insert(start);
        init_fini_starts.insert(start);
      }
    }
    if (init_fini.unreadable > 0) {
      collection.partial = true;
      collection.diagnostics.push_back(Diagnostic::make(
          Status::Partial, "analysis.init_fini_incomplete",
          std::to_string(init_fini.unreadable) +
              " initialisation or termination entries could not be read; the functions they "
              "name may be missing",
          std::nullopt));
    }
  }
  // PE x64 exception directory (G23-T2): each RUNTIME_FUNCTION names a function's range.
  if (auto pdata = read_pdata_of_image(image, file); pdata) {
    for (const PdataFunction& frame : pdata.value().functions) {
      if (executable_contains(image, frame.start)) {
        seeds.insert(frame.start);
        unwind_starts.insert(frame.start);
      }
      unwind_ranges.emplace_back(frame.start, frame.start + frame.size);
    }
    if (pdata.value().malformed > 0 || pdata.value().truncated) {
      collection.partial = true;
      collection.diagnostics.push_back(
          Diagnostic::make(Status::Partial, "analysis.pdata_incomplete",
                           "the exception directory was not read in full (" +
                               std::to_string(pdata.value().malformed) + " unreadable entries" +
                               (pdata.value().truncated ? ", entry limit reached" : "") +
                               "); function starts it names may be missing",
                           std::nullopt));
    }
  } else {
    collection.partial = true;
    collection.diagnostics.push_back(pdata.diagnostic());
  }
  std::set<std::uint64_t> user_defined;
  for (const std::uint64_t address : options.user_function_starts) {
    if (executable_contains(image, address)) {
      seeds.insert(address);
      user_defined.insert(address);
    }
  }
  for (const std::uint64_t address : options.user_code_starts) {
    if (executable_contains(image, address)) {
      seeds.insert(address);
      user_defined.insert(address);
    }
  }
  for (const std::uint64_t address : options.removed_function_starts) {
    if (user_defined.count(address) == 0) {
      seeds.erase(address);
    }
  }
  // A user data range is data, so no start inside one survives, whoever proposed it.
  for (auto it = seeds.begin(); it != seeds.end();) {
    it = in_user_data(user_data, *it) ? seeds.erase(it) : std::next(it);
  }

  // The symbol that names each address: the first one in the image's order. One pass over the
  // symbols, not one per seed (unwind tables can give tens of thousands of seeds).
  std::unordered_map<std::uint64_t, const Symbol*> naming_symbol;
  for (const Symbol& symbol : image.symbols) {
    if (!symbol.imported && !symbol.name.empty() &&
        (symbol.kind == SymbolKind::Function || symbol.exported)) {
      naming_symbol.emplace(symbol.address, &symbol);
    }
  }
  // Import stubs (G24-T4): a PLT entry is named by the import its relocation names, `abort@plt`,
  // the form `objdump` and the link stage use. A symbol at the same address names it first.
  const std::map<std::uint64_t, std::string> stubs = plt_stub_imports(image, file);
  collection.import_slots = got_import_slots(image, file);
  // PE: each imported name's IAT slot (pe.cpp gives the import symbol the slot's address). A call
  // or a jump through the slot (`call *slot(%rip)`) goes to that import.
  if (image.format == BinaryFormat::Pe) {
    for (const Symbol& symbol : image.symbols) {
      if (symbol.imported && symbol.address != 0 && !symbol.name.empty()) {
        collection.import_slots.emplace(symbol.address, symbol.name);
      }
    }
  }
  const std::optional<std::uint64_t> entry_main = discover_elf_main(
      image, file, instructions, stubs, stub_targets, collection.import_slots, naming_symbol);
  if (entry_main.has_value() && !in_user_data(user_data, *entry_main) &&
      (user_defined.count(*entry_main) != 0 ||
       std::find(options.removed_function_starts.begin(), options.removed_function_starts.end(),
                 *entry_main) == options.removed_function_starts.end())) {
    seeds.insert(*entry_main);
  }
  for (const std::uint64_t address : seeds) {
    Function seed;
    seed.address = address;
    seed.from_symbol = named.count(address) != 0;
    seed.from_unwind = unwind_starts.count(address) != 0;
    seed.from_exception_handler = landing_pads.count(address) != 0;
    seed.from_function_starts = table_starts.count(address) != 0;
    seed.from_gopclntab = go_starts.count(address) != 0;
    seed.from_init_fini = init_fini_starts.count(address) != 0;
    seed.from_objc = objc_starts.count(address) != 0;
    seed.from_entry_main = entry_main.has_value() && address == *entry_main;
    if (const auto ranges = exception_ranges.find(address); ranges != exception_ranges.end()) {
      seed.exception_ranges = ranges->second;
    }
    if (const auto symbol = naming_symbol.find(address); symbol != naming_symbol.end()) {
      seed.name = symbol->second->name;
      seed.exported = symbol->second->exported;
    }
    // A runtime-table name (the Go pclntab, G25-T1) next: an existing symbol name wins over
    // it, and it wins over a stub name and the synthetic name below.
    if (seed.name.empty()) {
      if (const auto go = go_names.find(address); go != go_names.end()) {
        seed.name = go->second;
      }
    }
    if (const auto stub = stub_targets.find(address); stub != stub_targets.end()) {
      seed.stub_target = stub->second;
      if (stubs.contains(address)) {
        seed.import_name = stub->second;
      }
      if (seed.name.empty()) {
        seed.name = stub->second + "@plt";
      }
    }
    // An Objective-C method name loses to a symbol and stub name above and wins over the
    // synthetic one below.
    if (seed.name.empty()) {
      if (const auto objc_name = objc_names.find(address); objc_name != objc_names.end()) {
        seed.name = objc_name->second;
      }
    }
    if (seed.name.empty() && seed.from_entry_main) {
      seed.name = "main";
    }
    if (seed.name.empty()) {
      seed.name = synthetic_function_name(address);
    }
    collection.functions.push_back(std::move(seed));
  }
  for (std::size_t i = 0; i < collection.functions.size(); ++i) {
    collection.functions[i].id = FunctionId{i + 1};
  }
  return collection;
}

/// One decoding pass (G24-T5): `proven_data` holds byte ranges that an earlier pass proved to
/// be data (jump-table bytes), which this pass does not decode and starts no function in.
/// `depth` bounds the passes: ranges only grow, so a few passes reach a fixed point.
Result<AnalysisResult> analyze_pass(const BinaryImage& image, std::span<const std::byte> file,
                                    const AnalysisOptions& options, const ByteRanges& proven_data,
                                    int depth) {
  if (options.cancellation_token.is_cancelled()) {
    return make_error<AnalysisResult>(Status::Cancelled, "analysis.cancelled",
                                      "analysis was cancelled");
  }
  AnalysisResult result;
  result.architecture = image.architecture;

  auto strings = extract_strings(image, file, options);
  if (!strings) {
    return strings.diagnostic();
  }
  result.strings = std::move(strings.value());

  if (options.cancellation_token.is_cancelled()) {
    return make_error<AnalysisResult>(Status::Cancelled, "analysis.cancelled",
                                      "analysis was cancelled");
  }

  const ByteRanges user_data =
      merged_ranges(merged_user_data(options.user_data_ranges), proven_data);
  std::optional<Decoder> decoder;
  std::optional<Decoder> thumb_decoder;
  auto created = Decoder::create(image.architecture, image.endian);
  if (created) {
    decoder.emplace(std::move(created.value()));
    if (image.architecture == Architecture::Arm && !image.thumb_ranges.empty()) {
      // The image mixes A32 and Thumb code (ELF mapping symbols, the entry bit or Thumb
      // function symbols), so Thumb ranges get their own decoder (G13).
      auto thumb = Decoder::create(Architecture::Arm, image.endian, ArmMode::Thumb);
      if (thumb) {
        thumb_decoder.emplace(std::move(thumb.value()));
      } else {
        result.partial = true;
        result.diagnostics.push_back(thumb.diagnostic());
      }
    }
  } else {
    result.partial = true;
    result.diagnostics.push_back(created.diagnostic());
  }

  std::set<std::tuple<std::uint64_t, std::uint64_t, std::uint8_t>> seen_xrefs;
  std::size_t decoded = 0;
  if (decoder.has_value()) {
    for (const Section& section : image.sections) {
      if (options.cancellation_token.is_cancelled()) {
        return make_error<AnalysisResult>(Status::Cancelled, "analysis.cancelled",
                                          "analysis was cancelled");
      }
      if (!section.executable || !section.has_file_data || section.file_size == 0) {
        continue;
      }
      if (decoded >= options.max_instructions) {
        break;
      }
      if (!checked::in_range(section.file_offset, section.file_size, file.size())) {
        result.partial = true;
        result.diagnostics.push_back(
            Diagnostic::make(Status::Partial, "analysis.section_out_of_bounds",
                             "executable section is not backed by the file", section.address));
        continue;
      }
      // The section is decoded in the parts the user did not declare as data (G12-T1) and in the
      // ARM code state of each part (G13). A part is decoded from its own address, so the
      // instructions keep their true addresses.
      for (const CodePiece& piece : code_pieces(section, user_data, image)) {
        if (decoded >= options.max_instructions) {
          break;
        }
        auto bytes = file.subspan(static_cast<std::size_t>(piece.file_offset),
                                  static_cast<std::size_t>(piece.size));
        const std::size_t remaining = options.max_instructions - decoded;
        Decoder* active = &decoder.value();
        if (piece.arm_mode == ArmMode::Thumb && thumb_decoder.has_value()) {
          active = &thumb_decoder.value();
        }
        auto stream = active->decode(bytes, piece.address, remaining);
        if (!stream) {
          result.partial = true;
          result.diagnostics.push_back(stream.diagnostic());
          continue;
        }

        if (image.architecture == Architecture::AArch64) {
          fold_aarch64_data_references(stream.value().instructions);
        }

        decoded += stream.value().instructions.size();
        for (const Instruction& instruction : stream.value().instructions) {
          if (instruction.direct_target.has_value()) {
            XrefKind kind = XrefKind::Jump;
            if (instruction.classification == InstructionClass::Call) {
              kind = XrefKind::Call;
            }
            const std::tuple<std::uint64_t, std::uint64_t, std::uint8_t> key{
                instruction.address, instruction.direct_target.value(),
                static_cast<std::uint8_t>(kind)};
            if (seen_xrefs.insert(key).second) {
              result.xrefs.push_back(
                  Xref{instruction.address, instruction.direct_target.value(), kind});
            }
          }
          for (const std::uint64_t reference : instruction.data_references) {
            const std::tuple<std::uint64_t, std::uint64_t, std::uint8_t> key{
                instruction.address, reference, static_cast<std::uint8_t>(XrefKind::Data)};
            if (seen_xrefs.insert(key).second) {
              result.xrefs.push_back(Xref{instruction.address, reference, XrefKind::Data});
            }
          }
          result.instructions.push_back(instruction);
        }
        if (stream.value().invalid_bytes != 0) {
          // Data in code or encodings the decoder does not know: skipped, so
          // the code after them is still decoded, but the sweep is Partial.
          result.partial = true;
          result.diagnostics.push_back(
              Diagnostic::make(Status::Partial, "analysis.undecodable_bytes",
                               std::to_string(stream.value().invalid_bytes) +
                                   " undecodable byte(s) skipped in '" + section.name + "'",
                               stream.value().first_invalid_address));
        }
        if (stream.value().truncated) {
          result.partial = true;
          result.diagnostics.push_back(Diagnostic::make(
              Status::Partial,
              stream.value().stop_reason.empty() ? "analysis.decode_stopped"
                                                 : stream.value().stop_reason,
              "disassembly stopped inside section '" + section.name + "'", section.address));
        }
      }
    }
  }
  if (decoder.has_value() && decoded >= options.max_instructions) {
    result.partial = true;
    result.diagnostics.push_back(
        Diagnostic::make(Status::ResourceLimit, "analysis.instruction_limit",
                         "analysis stopped at the configured instruction limit"));
  }

  // Function seeds (see collect_seeds): entry point, exported symbols, call targets, the
  // tables, and the user's edits, without starts inside declared data.
  SeedCollection collected = collect_seeds(image, file, result.instructions, options, user_data);
  result.partial = result.partial || collected.partial;
  for (Diagnostic& diagnostic : collected.diagnostics) {
    result.diagnostics.push_back(std::move(diagnostic));
  }
  result.import_slots = std::move(collected.import_slots);
  result.selector_refs = std::move(collected.selector_refs);
  ByteRanges unwind_ranges = std::move(collected.unwind_ranges);
  result.functions = std::move(collected.functions);
  name_import_thunks(result.functions, result.instructions, result.import_slots, image.format);

  // No-return imports (G24-T3): the stubs and slots of the fixed list's names, bound to a runtime
  // library. The CFG walk stops after a call to one.
  AnalysisOptions walk = options;
  if (options.no_return_analysis) {
    std::map<std::uint64_t, std::string> import_stubs;
    for (const Function& function : result.functions) {
      if (!function.import_name.empty()) {
        import_stubs.emplace(function.address, function.import_name);
      }
    }
    std::vector<std::string> unverified;
    RuntimeImportBindings bindings = bind_runtime_imports(
        image, file, import_stubs, result.import_slots, options.library_search, &unverified);
    result.no_return = std::move(bindings.no_return);
    result.c_library_imports = std::move(bindings.c_library);
    if (!unverified.empty()) {
      result.partial = true;  // calls that may never return keep a fall-through: not Complete
      std::string list;
      for (const std::string& item : unverified) {
        list += (list.empty() ? "" : "; ") + item;
      }
      result.diagnostics.push_back(Diagnostic::make(
          Status::Partial, "analysis.no_return_unverified",
          "calls to these no-return imports keep their fall-through, because where the import "
          "binds could not be shown (give the image's sysroot or library path, and for a shared "
          "library the program that loads it): " +
              list,
          std::nullopt));
    }
    for (Function& function : result.functions) {
      if (const auto mark = result.no_return.find(function.address);
          mark != result.no_return.end()) {
        function.no_return = true;
        function.no_return_reason = mark->second;
      }
    }
    for (const auto& [address, reason] : result.no_return) {
      walk.no_return_targets.insert(address);
    }
  }
  // Targets the caller gave are marks too, so the CFG and the lifter agree on every one.
  for (const std::uint64_t address : options.no_return_targets) {
    result.no_return.emplace(address, "given by the caller of the analysis");
  }

  if (options.build_control_flow) {
    auto graph = build_control_flow_graph(image, result.instructions, result.functions, walk, file);
    // Code addresses stored in data (G24-T2): a relocation names them, or a pointer-sized
    // word lands on an instruction boundary outside every known function. The graph is
    // built again with them as seeds.
    if (graph && options.data_pointer_function_starts) {
      std::set<std::uint64_t> known;
      for (const Function& function : result.functions) {
        known.insert(function.address);
      }
      const DataPointerScan scan =
          data_pointer_function_starts(image, file, result.instructions, graph.value(), known,
                                       unwind_ranges, user_data, options.removed_function_starts);
      if (scan.capped || scan.incomplete) {
        result.partial = true;
        result.diagnostics.push_back(Diagnostic::make(
            scan.capped ? Status::ResourceLimit : Status::Partial,
            scan.capped ? "analysis.data_pointer_limit" : "analysis.data_pointer_incomplete",
            scan.capped
                ? "stopped at " + std::to_string(kMaxDataPointerStarts) +
                      " function starts from code addresses in data; more may be missing"
                : "a relocation table or the code address list in data was not read in full; "
                  "function starts it names may be missing",
            std::nullopt));
      }
      if (!scan.starts.empty()) {
        for (const DataPointerStart& start : scan.starts) {
          result.functions.push_back(data_pointer_seed(start));
        }
        for (std::size_t i = 0; i < result.functions.size(); ++i) {
          result.functions[i].id = FunctionId{i + 1};
        }
        graph = build_control_flow_graph(image, result.instructions, result.functions, walk, file);
      }
    }
    // Tail-call targets (G24-T2): a jump out of its function into code no function starts at,
    // laid out like a start. The graph is built again with them as seeds, so the jump becomes a
    // tail call.
    if (graph && options.tail_call_function_starts) {
      std::set<std::uint64_t> known;
      for (const Function& function : result.functions) {
        known.insert(function.address);
      }
      const TailCallScan scan = tail_call_function_starts(
          image, result.instructions, graph.value(), result.functions, known, unwind_ranges,
          user_data, options.removed_function_starts, options.cancellation_token);
      if (scan.cancelled) {
        return make_error<AnalysisResult>(Status::Cancelled, "analysis.cancelled",
                                          "analysis was cancelled");
      }
      if (scan.capped) {
        result.partial = true;
        result.diagnostics.push_back(
            Diagnostic::make(Status::ResourceLimit, "analysis.tail_call_limit",
                             "stopped at " + std::to_string(kMaxTailCallStarts) +
                                 " function starts from tail-call targets; more may be missing",
                             std::nullopt));
      }
      if (!scan.starts.empty()) {
        for (const TailCallStart& start : scan.starts) {
          result.functions.push_back(tail_call_seed(start));
        }
        for (std::size_t i = 0; i < result.functions.size(); ++i) {
          result.functions[i].id = FunctionId{i + 1};
        }
        graph = build_control_flow_graph(image, result.instructions, result.functions, walk, file);
      }
    }
    // Gap starts (G24): code no known function reaches, laid out like a function start. The
    // graph is built again with them as seeds.
    // Not on Mach-O: its compact unwind marks ranges that are not function starts, and those
    // marks are not given to the heuristic.
    if (graph && options.gap_function_starts && image.format != BinaryFormat::MachO &&
        (image.architecture == Architecture::X86_64 || image.architecture == Architecture::X86)) {
      std::set<std::uint64_t> known;
      for (const Function& function : result.functions) {
        known.insert(function.address);
      }
      std::vector<std::uint64_t> gaps = gap_function_starts(
          image, result.instructions, graph.value(), known, unwind_ranges, result.import_slots);
      std::erase_if(gaps, [&](std::uint64_t address) {
        return in_user_data(user_data, address) ||
               std::find(options.removed_function_starts.begin(),
                         options.removed_function_starts.end(),
                         address) != options.removed_function_starts.end();
      });
      if (!gaps.empty()) {
        for (const std::uint64_t address : gaps) {
          Function seed;
          seed.address = address;
          seed.from_gap = true;
          seed.name = synthetic_function_name(address);
          result.functions.push_back(std::move(seed));
        }
        // A gap start can be an import thunk no call reached: name it by its import.
        name_import_thunks(result.functions, result.instructions, result.import_slots,
                           image.format);
        for (std::size_t i = 0; i < result.functions.size(); ++i) {
          result.functions[i].id = FunctionId{i + 1};
        }
        graph = build_control_flow_graph(image, result.instructions, result.functions, walk, file);
      }
    }
    // Propagation (owner decision 1): a function of the image whose every path ends in a call
    // that does not return is itself no-return. Each round rebuilds the graph with the new marks,
    // so code after a call to a newly marked function leaves its callers; at most 8 rounds.
    for (int round = 0; options.no_return_analysis && graph && round < 8; ++round) {
      result.cfg = std::move(graph.value());
      std::unordered_map<std::uint64_t, std::size_t> extent_at;
      for (std::size_t index = 0; index < result.cfg.functions.size(); ++index) {
        extent_at.emplace(result.cfg.functions[index].address, index);
      }
      for (Function& function : result.functions) {
        if (const auto found = extent_at.find(function.address); found != extent_at.end()) {
          function.has_extent = result.cfg.functions[found->second].has_extent;
        }
      }
      const std::vector<std::uint64_t> marked = propagate_no_return(
          result.functions, result.cfg, result.instructions, walk.no_return_targets);
      if (marked.empty()) {
        graph = Result<ControlFlowGraph>(std::move(result.cfg));
        result.cfg = ControlFlowGraph{};
        break;
      }
      const std::unordered_set<std::uint64_t> newly(marked.begin(), marked.end());
      for (Function& function : result.functions) {
        if (newly.contains(function.address)) {
          function.no_return = true;
          function.no_return_reason = "propagated:every path ends in a call that does not return";
          result.no_return.emplace(function.address, function.no_return_reason);
          walk.no_return_targets.insert(function.address);
        }
      }
      graph = build_control_flow_graph(image, result.instructions, result.functions, walk, file);
    }
    if (!graph) {
      if (graph.diagnostic().status == Status::Cancelled) {
        return make_error<AnalysisResult>(Status::Cancelled, "analysis.cancelled",
                                          "analysis was cancelled");
      }
      result.partial = true;
      result.diagnostics.push_back(graph.diagnostic());
    } else {
      result.cfg = std::move(graph.value());
      // Each graph function updates the first function at its address, found through an index
      // (a search per function was quadratic in the number of functions).
      std::unordered_map<std::uint64_t, std::size_t> function_at;
      for (std::size_t index = 0; index < result.functions.size(); ++index) {
        function_at.emplace(result.functions[index].address, index);
      }
      for (const Function& function : result.cfg.functions) {
        if (const auto found = function_at.find(function.address); found != function_at.end()) {
          Function& existing = result.functions[found->second];
          existing.end_address = function.end_address;
          existing.block_count = function.block_count;
          existing.has_extent = function.has_extent;
          existing.estimated = function.estimated;
        }
      }
      name_thunks(result);
      result.call_graph = build_call_graph(result.cfg, result.instructions);
      if (result.cfg.partial) {
        result.partial = true;
      }
      for (const Diagnostic& diagnostic : result.cfg.diagnostics) {
        result.diagnostics.push_back(diagnostic);
      }
    }
  }
  // PE exception data (G23-T5): handler funclets become edges from the calls they protect. The
  // tables are read, never executed; the handler semantics are not modelled, so this stays
  // Partial (see add_exception_edges).
  if (options.build_control_flow && !result.cfg.blocks.empty()) {
    add_exception_edges(image, file, result);
  }

  // Selector cross-references for provable `objc_msgSend` calls (G25-T3 follow-up); the sort
  // below orders them with the decode sweep's xrefs.
  add_objc_msg_send_xrefs(result);

  std::sort(result.xrefs.begin(), result.xrefs.end(), [](const Xref& a, const Xref& b) {
    if (a.from != b.from) {
      return a.from < b.from;
    }
    if (a.to != b.to) {
      return a.to < b.to;
    }
    return static_cast<std::uint8_t>(a.kind) < static_cast<std::uint8_t>(b.kind);
  });

  // Data in executable code (G24-T5): jump-table bytes and literal pools are not decoded,
  // and no function starts inside them. The graph that proved a range gives it; decode
  // again without it. Ranges only grow, so the passes reach a fixed point.
  ByteRanges next = proven_data;
  bool added = false;
  const auto add_proven = [&](std::uint64_t address, std::uint64_t length) {
    if (length == 0 || address > std::numeric_limits<std::uint64_t>::max() - length) {
      return;
    }
    const std::uint64_t end = address + length;
    const bool decoded_as_code = std::any_of(
        result.instructions.begin(), result.instructions.end(),
        [&](const Instruction& instruction) {
          return instruction.address < end && address < instruction.address + instruction.length;
        });
    if (!decoded_as_code) {
      return;  // a range outside the decoded code changes nothing
    }
    const bool covered = std::any_of(next.begin(), next.end(), [&](const auto& range) {
      return range.first <= address && end <= range.second;
    });
    if (!covered) {
      next.emplace_back(address, end);
      added = true;
    }
  };
  for (const JumpTable& table : result.cfg.jump_tables) {
    if (table.entry_size == 0 || table.targets.empty()) {
      continue;
    }
    add_proven(table.table_address,
               static_cast<std::uint64_t>(table.entry_size) * table.targets.size());
  }
  for (const LiteralPool& pool : result.cfg.literal_pools) {
    add_proven(pool.address, pool.size);
  }
  if (!added) {
    return result;
  }
  if (depth >= 3) {
    result.partial = true;
    result.diagnostics.push_back(
        Diagnostic::make(Status::Partial, "analysis.data_in_code_limit",
                         "data in code was found after the last decoding pass; its bytes are still "
                         "disassembled as code",
                         std::nullopt));
    return result;
  }
  return analyze_pass(image, file, options, merged_ranges(next, {}), depth + 1);
}

}  // namespace

Result<AnalysisResult> analyze(const BinaryImage& image, std::span<const std::byte> file,
                               const AnalysisOptions& options) {
  return analyze_pass(image, file, options, {}, 0);
}

namespace {

bool operand_equal(const Operand& left, const Operand& right) {
  return left.kind == right.kind && left.reg == right.reg && left.immediate == right.immediate &&
         left.memory.base == right.memory.base && left.memory.index == right.memory.index &&
         left.memory.scale == right.memory.scale &&
         left.memory.displacement == right.memory.displacement &&
         left.memory.size == right.memory.size && left.memory.writeback == right.memory.writeback &&
         left.memory.post_index == right.memory.post_index &&
         left.memory.segment == right.memory.segment && left.size == right.size &&
         left.shift == right.shift && left.extend == right.extend;
}

bool instruction_equal(const Instruction& left, const Instruction& right) {
  if (left.address != right.address || left.length != right.length || left.bytes != right.bytes ||
      left.mnemonic != right.mnemonic || left.operands != right.operands ||
      left.classification != right.classification || left.direct_target != right.direct_target ||
      left.data_references != right.data_references ||
      left.structured_operands.size() != right.structured_operands.size()) {
    return false;
  }
  for (std::size_t i = 0; i < left.structured_operands.size(); ++i) {
    if (!operand_equal(left.structured_operands[i], right.structured_operands[i])) {
      return false;
    }
  }
  return true;
}

bool pieces_equal(const std::vector<CodePiece>& left, const std::vector<CodePiece>& right) {
  if (left.size() != right.size()) {
    return false;
  }
  for (std::size_t i = 0; i < left.size(); ++i) {
    if (left[i].address != right[i].address || left[i].file_offset != right[i].file_offset ||
        left[i].size != right[i].size || left[i].arm_mode != right[i].arm_mode) {
      return false;
    }
  }
  return true;
}

bool is_limit_diagnostic(const Diagnostic& diagnostic) {
  return diagnostic.code == "analysis.block_limit" ||
         diagnostic.code == "analysis.traversal_limit" ||
         diagnostic.code == "analysis.instruction_limit";
}

bool has_limit_diagnostic(const ControlFlowGraph& graph) {
  return std::any_of(graph.diagnostics.begin(), graph.diagnostics.end(),
                     [](const Diagnostic& diagnostic) { return is_limit_diagnostic(diagnostic); });
}

/// True when every option that is not an annotation-derived edit agrees, so a full run would
/// see only the decoded pieces and seeds the edit moves. The cancellation token is the new
/// run's own and is not compared.
bool options_match_apart_from_annotations(const AnalysisOptions& left,
                                          const AnalysisOptions& right) {
  const ElfLibrarySearch& a = left.library_search;
  const ElfLibrarySearch& b = right.library_search;
  return left.max_instructions == right.max_instructions && left.max_strings == right.max_strings &&
         left.min_string_length == right.min_string_length &&
         left.max_string_length == right.max_string_length &&
         left.build_control_flow == right.build_control_flow &&
         left.no_return_analysis == right.no_return_analysis &&
         left.gap_function_starts == right.gap_function_starts &&
         left.data_pointer_function_starts == right.data_pointer_function_starts &&
         left.tail_call_function_starts == right.tail_call_function_starts &&
         left.budget.max_instructions == right.budget.max_instructions &&
         left.budget.max_strings == right.budget.max_strings &&
         left.budget.max_functions == right.budget.max_functions &&
         left.budget.max_blocks == right.budget.max_blocks &&
         left.budget.timeout == right.budget.timeout &&
         left.no_return_targets == right.no_return_targets && a.sysroot == b.sysroot &&
         a.paths == b.paths && a.system_directories == b.system_directories &&
         a.program == b.program && a.program_image == b.program_image &&
         a.program_data.data() == b.program_data.data() &&
         a.program_data.size() == b.program_data.size() && a.queue_limit == b.queue_limit &&
         a.library_limit == b.library_limit;
}

/// One function's slice of a CFG: its blocks, the edges its walk and blocks produced in the
/// order the full build appends them, the jump tables its walk recovered (in the order the
/// build encounters them), its indirect call records (G21-T6-S2), and its CFG function entry.
struct FunctionSlice {
  std::vector<BasicBlock> blocks;
  std::vector<CfgEdge> edges;
  std::vector<JumpTable> jump_tables;
  std::vector<IndirectCallTargets> indirect_calls;
  Function cfg_function;
};

}  // namespace

std::optional<Result<IncrementalAnalysis>> analyze_incremental(
    const BinaryImage& image, std::span<const std::byte> file, const AnalysisResult& previous,
    const AnalysisOptions& previous_options, const AnalysisOptions& new_options) {
  const auto fallback = [] { return std::optional<Result<IncrementalAnalysis>>{}; };
  const auto cancelled = [] {
    return std::optional<Result<IncrementalAnalysis>>{make_error<IncrementalAnalysis>(
        Status::Cancelled, "analysis.cancelled", "analysis was cancelled")};
  };
  if (new_options.cancellation_token.is_cancelled()) {
    return cancelled();
  }
  // Guards: anything whose full-run inputs the previous result does not already prove. The
  // one partial shape allowed is exception data (G23-T5): its edges are appended after the
  // CFG is built and recomputed on the merged graph below, so they are stripped from the
  // previous slices and added again exactly as a full pass adds them.
  const bool exception_diagnostics_only =
      !previous.diagnostics.empty() &&
      std::all_of(previous.diagnostics.begin(), previous.diagnostics.end(),
                  [](const Diagnostic& diagnostic) {
                    return diagnostic.code == "analysis.exception_handling_not_modelled" ||
                           diagnostic.code == "analysis.xdata_incomplete";
                  });
  if (previous.cfg.partial || !previous.cfg.diagnostics.empty() ||
      (!previous.diagnostics.empty() && !exception_diagnostics_only) ||
      previous.partial != exception_diagnostics_only) {
    return fallback();
  }
  if (!previous_options.build_control_flow || !new_options.build_control_flow) {
    return fallback();
  }
  if (!options_match_apart_from_annotations(previous_options, new_options)) {
    return fallback();
  }
  // Previous gap starts and jump tables are supported. Gap seeds need no guard of their
  // own: below they are changed seeds (collected seeds never include them), so their
  // dependents are re-walked for the pre-gap graph, and the gaps are then recomputed on it
  // exactly as a full pass computes them. A jump table whose proven bytes lie in decoded
  // code is supported for a function the pre-gap walk owns: its bytes are decoded again,
  // its walk recaptures it, and the rounds below exclude the bytes and decode again, as a
  // full pass does. A surviving gap's slice is carried only when nothing its walk read has
  // changed (see the gap stage below); otherwise it is re-walked as a final seed.
  // Propagated no-return marks from the previous run: allowed only at the propagation
  // fixed point (a further round on the previous graph marks nothing new, so the 8-round
  // cap did not bind) and only outside the affected closure computed below, where their
  // derivation cannot change. The rounds below re-derive them on the merged graph.
  std::set<std::uint64_t> propagated_previous;
  std::set<std::uint64_t> previous_target_addresses;
  for (const auto& [address, reason] : previous.no_return) {
    previous_target_addresses.insert(address);
    if (reason.rfind("propagated:", 0) == 0) {
      propagated_previous.insert(address);
    }
  }
  if (!propagated_previous.empty()) {
    ControlFlowGraph without_exceptions = previous.cfg;
    std::erase_if(without_exceptions.edges,
                  [](const CfgEdge& edge) { return edge.kind == CfgEdgeKind::ExceptionHandler; });
    const std::vector<std::uint64_t> more = propagate_no_return(
        previous.functions, without_exceptions, previous.instructions, previous_target_addresses);
    if (!more.empty()) {
      return fallback();
    }
  }

  const ByteRanges old_user_data = merged_user_data(previous_options.user_data_ranges);
  const ByteRanges new_user_data = merged_user_data(new_options.user_data_ranges);

  // The previous stream may leave holes: bytes an earlier pass proved to be data (an in-text
  // jump table or literal pool) and did not decode. A full pass reaches them again by decoding
  // them as code and excluding them only when a walk proves them again, so this slice does the
  // same: a hole is decoded again, resynchronising on the next previous instruction, and a
  // recovered table's bytes are excluded and decoded again in the rounds below. Sections whose
  // pieces did not move are carried instruction for instruction.
  struct Strip {
    const Section* section = nullptr;
    std::vector<CodePiece> old_pieces;  // the previous stream's pieces, holes included
  };
  std::vector<Strip> strips;
  ByteRanges previous_holes;
  {
    std::size_t cursor = 0;
    for (const Section& section : image.sections) {
      if (!section.executable || !section.has_file_data || section.file_size == 0) {
        continue;
      }
      if (!checked::in_range(section.file_offset, section.file_size, file.size())) {
        return fallback();
      }
      Strip strip;
      strip.section = &section;
      strip.old_pieces = code_pieces(section, old_user_data, image);
      // The previous instructions lie inside the old pieces, in order and without overlap; a
      // gap between them is a hole an earlier pass left.
      for (const CodePiece& piece : strip.old_pieces) {
        const std::uint64_t end = piece.address + piece.size;
        std::uint64_t expected = piece.address;
        while (cursor < previous.instructions.size()) {
          const Instruction& instruction = previous.instructions[cursor];
          if (instruction.address >= end) {
            break;
          }
          if (instruction.address < expected || instruction.length == 0) {
            return fallback();
          }
          if (instruction.address > expected) {
            previous_holes.emplace_back(expected, instruction.address);
          }
          expected = instruction.address + instruction.length;
          if (expected > end) {
            return fallback();
          }
          ++cursor;
        }
        if (expected < end) {
          previous_holes.emplace_back(expected, end);
        }
      }
      strips.push_back(std::move(strip));
    }
    if (cursor != previous.instructions.size()) {
      return fallback();
    }
  }
  // A hole is only modelled when a previous jump table proved it: its bytes are decoded
  // again and excluded again when the table's walk recovers it. Any other hole (a literal
  // pool, or data an earlier pass proved and the final graph no longer names) keeps the
  // fallback.
  previous_holes = merged_ranges(std::move(previous_holes), {});
  {
    ByteRanges table_ranges;
    for (const JumpTable& table : previous.cfg.jump_tables) {
      if (table.entry_size == 0 || table.targets.empty()) {
        continue;
      }
      const std::uint64_t length =
          static_cast<std::uint64_t>(table.entry_size) * table.targets.size();
      if (table.table_address > std::numeric_limits<std::uint64_t>::max() - length) {
        return fallback();
      }
      table_ranges.emplace_back(table.table_address, table.table_address + length);
    }
    table_ranges = merged_ranges(std::move(table_ranges), {});
    for (const auto& hole : previous_holes) {
      if (!range_inside(table_ranges, hole.first, hole.second)) {
        return fallback();
      }
    }
  }

  // Decode again only the pieces an edit moved. On x86 the decoder resynchronises with the
  // previous stream, so a hole or a removed data range is decoded from its start and the rest
  // of its section is carried; other architectures decode a whole new piece when its bytes
  // moved, because their decoding carries state across instructions (AArch64 data-reference
  // folding). Called again with the proven data added when a walk proves an in-text table.
  auto created = Decoder::create(image.architecture, image.endian);
  if (!created) {
    return fallback();
  }
  Decoder decoder = std::move(created.value());
  std::optional<Decoder> thumb_decoder;
  if (image.architecture == Architecture::Arm && !image.thumb_ranges.empty()) {
    auto thumb = Decoder::create(Architecture::Arm, image.endian, ArmMode::Thumb);
    if (!thumb) {
      return fallback();
    }
    thumb_decoder.emplace(std::move(thumb.value()));
  }
  const bool resync_decode =
      image.architecture == Architecture::X86_64 || image.architecture == Architecture::X86;
  std::vector<Instruction> instructions;
  std::size_t decoded_again = 0;
  const auto decode_stream = [&](const ByteRanges& exclusions) {
    std::vector<Instruction> out;
    out.reserve(previous.instructions.size());
    std::size_t cursor = 0;
    for (const Strip& strip : strips) {
      const Section& section = *strip.section;
      const std::uint64_t section_end = section.address + section.file_size;
      const std::vector<CodePiece> pieces = code_pieces(section, exclusions, image);
      if (!resync_decode) {
        if (pieces_equal(strip.old_pieces, pieces)) {
          while (cursor < previous.instructions.size() &&
                 previous.instructions[cursor].address < section_end) {
            out.push_back(previous.instructions[cursor]);
            ++cursor;
          }
          continue;
        }
        for (const CodePiece& piece : pieces) {
          if (!checked::in_range(piece.file_offset, piece.size, file.size())) {
            return false;
          }
          auto bytes = file.subspan(static_cast<std::size_t>(piece.file_offset),
                                    static_cast<std::size_t>(piece.size));
          Decoder* active = &decoder;
          if (piece.arm_mode == ArmMode::Thumb && thumb_decoder.has_value()) {
            active = &thumb_decoder.value();
          }
          auto stream = active->decode(bytes, piece.address, new_options.max_instructions);
          if (!stream || stream.value().invalid_bytes != 0 || stream.value().truncated) {
            return false;
          }
          if (image.architecture == Architecture::AArch64) {
            fold_aarch64_data_references(stream.value().instructions);
          }
          decoded_again += stream.value().instructions.size();
          out.insert(out.end(), stream.value().instructions.begin(),
                     stream.value().instructions.end());
        }
      } else {
        for (const CodePiece& piece : pieces) {
          Decoder* active = &decoder;
          if (piece.arm_mode == ArmMode::Thumb && thumb_decoder.has_value()) {
            active = &thumb_decoder.value();
          }
          const std::uint64_t end = piece.address + piece.size;
          std::uint64_t address = piece.address;
          bool decoding = false;  // the stream diverged from the previous one here
          while (address < end) {
            // Settle the previous instructions behind this address: those an exclusion
            // covers, and, once the stream diverged, the ones it decoded over.
            while (cursor < previous.instructions.size() &&
                   previous.instructions[cursor].address < address) {
              const Instruction& behind = previous.instructions[cursor];
              if (behind.address + behind.length <= address) {
                if (!decoding &&
                    !range_inside(exclusions, behind.address, behind.address + behind.length)) {
                  return false;
                }
                ++cursor;
                continue;
              }
              // It crosses this address: only an exclusion that ends here and starts
              // before it can cut it, and only when the piece before the exclusion ended
              // cleanly (an instruction starts exactly at the exclusion's start, or a
              // hole follows it).
              bool cut_out = false;
              for (const auto& range : exclusions) {
                if (range.first > behind.address || range.second != address) {
                  continue;
                }
                const auto first_after = std::lower_bound(
                    previous.instructions.begin(), previous.instructions.end(), range.first,
                    [](const Instruction& instruction, std::uint64_t value) {
                      return instruction.address < value;
                    });
                cut_out =
                    first_after == previous.instructions.begin() ||
                    std::prev(first_after)->address + std::prev(first_after)->length <= range.first;
              }
              if (!decoding && !cut_out) {
                return false;
              }
              ++cursor;
            }
            if (cursor < previous.instructions.size() &&
                previous.instructions[cursor].address == address) {
              // An instruction the previous stream decoded here: carry it. The bytes did not
              // move, so it decodes the same.
              const Instruction& instruction = previous.instructions[cursor];
              if (address + instruction.length > end) {
                return false;
              }
              out.push_back(instruction);
              address += instruction.length;
              ++cursor;
              decoding = false;
              continue;
            }
            // A hole of the previous stream (or bytes no longer excluded): decode one
            // instruction and follow the stream until it meets the previous one again.
            const std::size_t offset =
                static_cast<std::size_t>(section.file_offset + (address - section.address));
            const std::size_t available = static_cast<std::size_t>(end - address);
            if (!checked::in_range(offset, available, file.size())) {
              return false;
            }
            auto stream = active->decode(file.subspan(offset, available), address, 1);
            if (!stream || stream.value().instructions.empty() ||
                stream.value().invalid_bytes != 0) {
              return false;
            }
            const Instruction& instruction = stream.value().instructions.front();
            if (instruction.length == 0 || address + instruction.length > end) {
              return false;
            }
            out.push_back(instruction);
            ++decoded_again;
            address += instruction.length;
            decoding = true;
          }
        }
      }
      while (cursor < previous.instructions.size() &&
             previous.instructions[cursor].address < section_end) {
        const Instruction& instruction = previous.instructions[cursor];
        if (!range_inside(exclusions, instruction.address,
                          instruction.address + instruction.length)) {
          return false;
        }
        ++cursor;
      }
    }
    if (cursor != previous.instructions.size()) {
      return false;
    }
    instructions = std::move(out);
    return true;
  };
  if (!decode_stream(new_user_data)) {
    return fallback();
  }
  if (!resync_decode) {
    // Other architectures keep the whole-piece decode above: a table whose proven bytes are a
    // hole in the previous stream still falls back, because a hole inside a carried piece is
    // not modelled there.
    for (const JumpTable& table : previous.cfg.jump_tables) {
      if (table.entry_size == 0 || table.targets.empty()) {
        continue;
      }
      const std::uint64_t length =
          static_cast<std::uint64_t>(table.entry_size) * table.targets.size();
      if (table.table_address > std::numeric_limits<std::uint64_t>::max() - length) {
        return fallback();
      }
      const std::uint64_t end = table.table_address + length;
      for (const Strip& strip : strips) {
        for (const CodePiece& piece : strip.old_pieces) {
          if (table.table_address < piece.address + piece.size && piece.address < end) {
            return fallback();
          }
        }
      }
    }
  }
  if (new_options.cancellation_token.is_cancelled()) {
    return cancelled();
  }
  if (instructions.size() >= new_options.max_instructions) {
    return fallback();
  }

  std::unordered_map<std::uint64_t, std::size_t> new_index_by_address;
  new_index_by_address.reserve(instructions.size() * 2);
  for (std::size_t i = 0; i < instructions.size(); ++i) {
    new_index_by_address.emplace(instructions[i].address, i);
  }
  std::unordered_map<std::uint64_t, std::size_t> old_index_by_address;
  old_index_by_address.reserve(previous.instructions.size() * 2);
  for (std::size_t i = 0; i < previous.instructions.size(); ++i) {
    old_index_by_address.emplace(previous.instructions[i].address, i);
  }
  // The instructions whose decoding differs from the previous result (an edited
  // piece, or a previous hole now decoded). `new_index_by_address` is current.
  const auto changed_vs_previous = [&]() {
    std::set<std::uint64_t> changed;
    for (const Instruction& instruction : previous.instructions) {
      const auto found = new_index_by_address.find(instruction.address);
      if (found == new_index_by_address.end() ||
          !instruction_equal(instruction, instructions[found->second])) {
        changed.insert(instruction.address);
      }
    }
    for (const Instruction& instruction : instructions) {
      if (!old_index_by_address.contains(instruction.address)) {
        changed.insert(instruction.address);
      }
    }
    return changed;
  };
  std::set<std::uint64_t> changed_instructions = changed_vs_previous();

  // The new seeds, collected exactly as a full pass collects them.
  SeedCollection collected = collect_seeds(image, file, instructions, new_options, new_user_data);
  if (collected.partial || !collected.diagnostics.empty() ||
      collected.import_slots != previous.import_slots) {
    return fallback();
  }
  std::set<std::uint64_t> old_seed_addresses;
  for (const Function& function : previous.functions) {
    old_seed_addresses.insert(function.address);
  }
  std::set<std::uint64_t> new_seed_addresses;
  for (const Function& function : collected.functions) {
    new_seed_addresses.insert(function.address);
  }
  std::set<std::uint64_t> changed_seeds;
  std::set_symmetric_difference(old_seed_addresses.begin(), old_seed_addresses.end(),
                                new_seed_addresses.begin(), new_seed_addresses.end(),
                                std::inserter(changed_seeds, changed_seeds.end()));

  // Previous slices by seed, with first-instruction indices remapped to the new stream. An
  // instruction can sit in two functions' blocks (the call-next idiom walks into the called
  // code), and their blocks copy per seed regardless; only an edge from such an instruction
  // would be ambiguous, because either walk could have produced it.
  std::unordered_map<std::uint64_t, FunctionSlice> slices;
  std::unordered_map<std::uint64_t, std::uint64_t> owner_of;
  std::unordered_set<std::uint64_t> shared_instructions;
  if (previous.cfg.functions.size() != previous.functions.size()) {
    return fallback();
  }
  for (const BasicBlock& block : previous.cfg.blocks) {
    if (block.function.value() == 0 || block.function.value() > previous.functions.size()) {
      return fallback();
    }
    const std::uint64_t seed = previous.functions[block.function.value() - 1].address;
    FunctionSlice& slice = slices[seed];
    BasicBlock copy = block;
    if (copy.instruction_count > 0) {
      if (block.first_instruction >= previous.instructions.size()) {
        return fallback();
      }
      const auto found =
          new_index_by_address.find(previous.instructions[block.first_instruction].address);
      copy.first_instruction =
          found == new_index_by_address.end() ? 0 : static_cast<std::uint32_t>(found->second);
    }
    slice.blocks.push_back(copy);
    for (std::uint32_t i = 0; i < block.instruction_count; ++i) {
      const std::size_t at = static_cast<std::size_t>(block.first_instruction) + i;
      if (at >= previous.instructions.size()) {
        return fallback();
      }
      const std::uint64_t address = previous.instructions[at].address;
      const auto [it, inserted] = owner_of.emplace(address, seed);
      if (!inserted && it->second != seed) {
        shared_instructions.insert(address);
      }
    }
  }
  for (std::size_t i = 0; i < previous.cfg.functions.size(); ++i) {
    slices[previous.functions[i].address].cfg_function = previous.cfg.functions[i];
  }
  for (const CfgEdge& edge : previous.cfg.edges) {
    if (edge.kind == CfgEdgeKind::ExceptionHandler) {
      continue;  // re-added on the merged graph, as a full pass appends them last
    }
    if (shared_instructions.contains(edge.from)) {
      return fallback();
    }
    const auto owner = owner_of.find(edge.from);
    if (owner == owner_of.end()) {
      return fallback();
    }
    slices[owner->second].edges.push_back(edge);
  }
  // Previous jump tables ride with the slice of the function whose walk recovered them (the
  // owner of the indirect jump), in the order the previous build appended them. A jump two
  // walks share cannot be attributed, exactly as for an edge from it above.
  for (const JumpTable& table : previous.cfg.jump_tables) {
    if (shared_instructions.contains(table.jump_address)) {
      return fallback();
    }
    const auto owner = owner_of.find(table.jump_address);
    if (owner == owner_of.end()) {
      return fallback();
    }
    slices[owner->second].jump_tables.push_back(table);
  }
  // Previous indirect call records ride with the slice of the function whose walk made the
  // call (G21-T6-S2), as a jump table does. A call two walks share cannot be attributed.
  for (const IndirectCallTargets& record : previous.cfg.indirect_calls) {
    if (shared_instructions.contains(record.site)) {
      return fallback();
    }
    const auto owner = owner_of.find(record.site);
    if (owner == owner_of.end()) {
      return fallback();
    }
    slices[owner->second].indirect_calls.push_back(record);
  }

  // Import bindings, as a full pass computes them from the new seed functions. A changed
  // binding set changes walks everywhere a bound import is called, so it falls back.
  name_import_thunks(collected.functions, instructions, collected.import_slots, image.format);
  RuntimeImportBindings bindings;
  std::set<std::uint64_t> initial_targets;
  for (const std::uint64_t target : new_options.no_return_targets) {
    initial_targets.insert(target);
  }
  if (new_options.no_return_analysis) {
    std::map<std::uint64_t, std::string> import_stubs;
    for (const Function& function : collected.functions) {
      if (!function.import_name.empty()) {
        import_stubs.emplace(function.address, function.import_name);
      }
    }
    std::vector<std::string> unverified;
    bindings = bind_runtime_imports(image, file, import_stubs, collected.import_slots,
                                    new_options.library_search, &unverified);
    if (!unverified.empty()) {
      return fallback();
    }
    for (const auto& [address, reason] : bindings.no_return) {
      (void)reason;
      initial_targets.insert(address);
    }
    for (Function& function : collected.functions) {
      if (const auto mark = bindings.no_return.find(function.address);
          mark != bindings.no_return.end()) {
        function.no_return = true;
        function.no_return_reason = mark->second;
      }
    }
  }
  {
    std::set<std::uint64_t> expected_targets = initial_targets;
    expected_targets.insert(propagated_previous.begin(), propagated_previous.end());
    if (previous_target_addresses != expected_targets ||
        !std::all_of(propagated_previous.begin(), propagated_previous.end(),
                     [&](std::uint64_t address) { return !initial_targets.contains(address); })) {
      return fallback();
    }
  }

  // Direct dependents of a changed seed or instruction: the owners of blocks holding or
  // ending at the address, and the owners of edges into it (a walk stops, splits or goes
  // on differently there). No-return propagation can also move through callers, so when it
  // can mark anything, every ancestor of an affected function is re-walked too.
  const auto compute_affected = [&](const std::set<std::uint64_t>& changed_instructions_now,
                                    const std::set<std::uint64_t>& extra) {
    std::set<std::uint64_t> changed_addresses = changed_seeds;
    changed_addresses.insert(changed_instructions_now.begin(), changed_instructions_now.end());
    std::set<std::uint64_t> affected = extra;
    for (const auto& [seed, slice] : slices) {
      for (const BasicBlock& block : slice.blocks) {
        for (const std::uint64_t address : changed_addresses) {
          if (block.address <= address && address <= block.end_address) {
            affected.insert(seed);
            break;
          }
        }
      }
    }
    for (const CfgEdge& edge : previous.cfg.edges) {
      if (changed_addresses.contains(edge.to)) {
        if (const auto owner = owner_of.find(edge.from); owner != owner_of.end()) {
          affected.insert(owner->second);
        }
      }
    }
    for (const CallGraphEdge& edge : previous.call_graph.edges) {
      if (changed_seeds.contains(edge.callee)) {
        affected.insert(edge.caller);
      }
    }
    for (const std::uint64_t seed : changed_seeds) {
      if (new_seed_addresses.contains(seed)) {
        affected.insert(seed);
      }
    }
    // A previous gap start the edit turned into a collected seed is in neither set's
    // difference, but its slice carries the gap record (from_gap and the synthetic name): a
    // full pass's CFG function for it is built from the collected seed, so re-walk it.
    for (const Function& function : previous.functions) {
      if (function.from_gap && new_seed_addresses.contains(function.address)) {
        affected.insert(function.address);
      }
    }
    // A changed seed set can change an indirect call's proof without changing any of the
    // caller's instructions and without a previous edge naming the seed: a constant the
    // caller loads (or a table entry it reads) that was not a function start was dropped
    // from the record, leaving it incomplete and edgeless. Re-walk the owner of every
    // incomplete carried record (and of a complete one naming a changed seed) whenever
    // the seed set moved; a complete record over unchanged targets is unaffected.
    if (!changed_seeds.empty()) {
      for (const auto& [seed, slice] : slices) {
        for (const IndirectCallTargets& record : slice.indirect_calls) {
          bool names_changed = false;
          for (const std::uint64_t target : record.targets) {
            if (changed_seeds.contains(target)) {
              names_changed = true;
              break;
            }
          }
          if (!record.complete() || names_changed) {
            affected.insert(seed);
            break;
          }
        }
      }
    }
    // An indirect jump (or table call) the previous walk left unresolved may resolve now:
    // recovery validates every table entry against the instruction stream, so an instruction
    // the edit adds at an entry address changes this walk even though no previous block or
    // edge names that address (the unresolved jump's only edge goes to 0). Re-walk those
    // owners whenever any instruction changed. A walk of fewer than three instructions
    // cannot resolve either way (both resolvers need a compare, its branch and the transfer),
    // which keeps one-instruction PLT stubs out of the set.
    if (!changed_instructions_now.empty()) {
      for (const auto& [seed, slice] : slices) {
        std::size_t reached = 0;
        for (const BasicBlock& block : slice.blocks) {
          reached += block.instruction_count;
        }
        if (reached < 3) {
          continue;
        }
        for (const BasicBlock& block : slice.blocks) {
          for (std::uint32_t i = 0; i < block.instruction_count; ++i) {
            const std::size_t at = static_cast<std::size_t>(block.first_instruction) + i;
            if (at >= instructions.size()) {
              affected.insert(seed);
              break;
            }
            const Instruction& instruction = instructions[at];
            const bool indirect_jump = instruction.classification == InstructionClass::Jump &&
                                       !instruction.direct_target.has_value();
            bool table_call = false;
            if (instruction.classification == InstructionClass::Call &&
                !instruction.direct_target.has_value() &&
                instruction.structured_operands.size() == 1 &&
                instruction.structured_operands[0].kind == OperandKind::Memory) {
              const MemoryOperand& memory = instruction.structured_operands[0].memory;
              table_call = memory.segment.empty() && !memory.base.empty() &&
                           !memory.index.empty() &&
                           (memory.scale == 1 || memory.scale == 2 || memory.scale == 4 ||
                            memory.scale == 8);
            }
            if (indirect_jump || table_call) {
              affected.insert(seed);
              break;
            }
          }
          if (affected.contains(seed)) {
            break;
          }
        }
      }
    }
    if (new_options.no_return_analysis && !initial_targets.empty()) {
      std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> reverse_edges;
      const auto link = [&](std::uint64_t from_seed, std::uint64_t to_address) {
        if (old_seed_addresses.contains(to_address)) {
          reverse_edges[to_address].push_back(from_seed);
        }
      };
      for (const auto& [seed, slice] : slices) {
        for (const CfgEdge& edge : slice.edges) {
          link(seed, edge.to);
        }
      }
      for (const CallGraphEdge& edge : previous.call_graph.edges) {
        link(edge.caller, edge.callee);
      }
      std::set<std::uint64_t> seen = affected;
      std::vector<std::uint64_t> worklist(affected.begin(), affected.end());
      while (!worklist.empty()) {
        const std::uint64_t at = worklist.back();
        worklist.pop_back();
        for (const std::uint64_t caller : reverse_edges[at]) {
          if (seen.insert(caller).second) {
            affected.insert(caller);
            worklist.push_back(caller);
          }
        }
      }
    }
    return affected;
  };
  const auto propagated_touched = [&](const std::set<std::uint64_t>& affected_now) {
    return std::any_of(propagated_previous.begin(), propagated_previous.end(),
                       [&](std::uint64_t address) { return affected_now.contains(address); });
  };
  // A previous jump table whose proven bytes lie in decoded code: its function walks again
  // so the walk recaptures it (on the stream where its bytes are code again), and its bytes
  // are excluded again when the walk proves them. The table of a gap or data-pointer function
  // is settled by those later walks, which this pre-gap round cannot replace.
  std::set<std::uint64_t> forced_owners;
  for (const JumpTable& table : previous.cfg.jump_tables) {
    if (table.entry_size == 0 || table.targets.empty()) {
      continue;
    }
    const std::uint64_t length =
        static_cast<std::uint64_t>(table.entry_size) * table.targets.size();
    if (table.table_address > std::numeric_limits<std::uint64_t>::max() - length) {
      return fallback();
    }
    const std::uint64_t end = table.table_address + length;
    bool in_text = false;
    for (const Strip& strip : strips) {
      for (const CodePiece& piece : strip.old_pieces) {
        if (table.table_address < piece.address + piece.size && piece.address < end) {
          in_text = true;
          break;
        }
      }
      if (in_text) {
        break;
      }
    }
    if (!in_text || range_inside(new_user_data, table.table_address, end)) {
      continue;
    }
    const auto owner = owner_of.find(table.jump_address);
    if (owner == owner_of.end() || !new_seed_addresses.contains(owner->second)) {
      return fallback();
    }
    forced_owners.insert(owner->second);
  }
  std::set<std::uint64_t> affected = compute_affected(changed_instructions, forced_owners);
  if (propagated_touched(affected)) {
    return fallback();
  }

  std::unordered_set<std::uint64_t> reanalysed;
  // What a restricted walk proved whose bytes are still decoded code: the ranges a full
  // pass would exclude and decode again, and the seeds whose tables they are.
  struct RecoveredData {
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
    std::set<std::uint64_t> owners;
  };
  const auto overlaps_instructions = [&](std::uint64_t start, std::uint64_t end) {
    auto it = std::lower_bound(instructions.begin(), instructions.end(), start,
                               [](const Instruction& instruction, std::uint64_t value) {
                                 return instruction.address < value;
                               });
    if (it != instructions.begin()) {
      const Instruction& before = *std::prev(it);
      if (before.address + before.length > start) {
        return true;
      }
    }
    return it != instructions.end() && it->address < end;
  };
  // Re-walking `traverse` seeds of `seed_records` and replacing their slices. Returns 0 on
  // success, 1 to fall back, 2 when cancelled. A restricted build that reaches a resource
  // limit, finds a literal pool, or puts an edge or a jump table on an instruction two walks
  // share cannot be merged as the full build would produce it, so it falls back. A recovered
  // jump table whose proven bytes are still decoded code is reported in `proven`: the caller
  // excludes those bytes and decodes again, as a full pass does. Other recovered jump tables
  // replace the owner's carried ones: recovery is deterministic from the walk, the new
  // instructions and the file bytes (the same file the previous run read), all of which the
  // restricted build sees.
  const auto rebuild = [&](const std::vector<Function>& seed_records,
                           const std::set<std::uint64_t>& targets,
                           const std::unordered_set<std::uint64_t>& traverse,
                           ControlFlowGraph& graph, RecoveredData& proven) -> int {
    AnalysisOptions walk = new_options;
    walk.no_return_targets = targets;
    auto built = build_control_flow_graph(image, instructions, seed_records, walk, file, &traverse);
    if (!built) {
      return new_options.cancellation_token.is_cancelled() ? 2 : 1;
    }
    ControlFlowGraph& restricted = built.value();
    if (has_limit_diagnostic(restricted)) {
      return 1;
    }
    if (!restricted.literal_pools.empty()) {
      return 1;  // a full pass excludes their bytes and decodes again without them
    }
    std::vector<std::uint64_t> traversed;
    for (const Function& seed : seed_records) {
      if (traverse.contains(seed.address)) {
        traversed.push_back(seed.address);
      }
    }
    if (restricted.functions.size() != traversed.size()) {
      return 1;
    }
    std::unordered_map<std::uint64_t, FunctionSlice> fresh;
    for (std::size_t i = 0; i < traversed.size(); ++i) {
      fresh[traversed[i]].cfg_function = restricted.functions[i];
    }
    std::unordered_map<std::uint64_t, std::uint64_t> restricted_owner;
    std::unordered_set<std::uint64_t> restricted_shared;
    for (const BasicBlock& block : restricted.blocks) {
      if (block.function.value() == 0 || block.function.value() > seed_records.size()) {
        return 1;
      }
      const std::uint64_t seed = seed_records[block.function.value() - 1].address;
      fresh[seed].blocks.push_back(block);
      for (std::uint32_t i = 0; i < block.instruction_count; ++i) {
        const std::size_t at = static_cast<std::size_t>(block.first_instruction) + i;
        if (at >= instructions.size()) {
          return 1;
        }
        // As with the previous slices, blocks may overlap; only an edge from a shared
        // instruction cannot be assigned to the walk that produced it.
        const std::uint64_t address = instructions[at].address;
        const auto [it, inserted] = restricted_owner.emplace(address, seed);
        if (!inserted && it->second != seed) {
          restricted_shared.insert(address);
        }
      }
    }
    for (const CfgEdge& edge : restricted.edges) {
      if (restricted_shared.contains(edge.from)) {
        return 1;
      }
      const auto owner = restricted_owner.find(edge.from);
      if (owner == restricted_owner.end()) {
        return 1;
      }
      fresh[owner->second].edges.push_back(edge);
    }
    for (const JumpTable& table : restricted.jump_tables) {
      if (restricted_shared.contains(table.jump_address)) {
        return 1;
      }
      const auto owner = restricted_owner.find(table.jump_address);
      if (owner == restricted_owner.end()) {
        return 1;
      }
      if (table.entry_size != 0 && !table.targets.empty()) {
        const std::uint64_t length =
            static_cast<std::uint64_t>(table.entry_size) * table.targets.size();
        if (table.table_address > std::numeric_limits<std::uint64_t>::max() - length) {
          return 1;
        }
        const std::uint64_t end = table.table_address + length;
        if (overlaps_instructions(table.table_address, end)) {
          proven.ranges.emplace_back(table.table_address, end);
          proven.owners.insert(owner->second);
        }
      }
      fresh[owner->second].jump_tables.push_back(table);
    }
    for (const IndirectCallTargets& record : restricted.indirect_calls) {
      if (restricted_shared.contains(record.site)) {
        return 1;
      }
      const auto owner = restricted_owner.find(record.site);
      if (owner == restricted_owner.end()) {
        return 1;
      }
      fresh[owner->second].indirect_calls.push_back(record);
    }
    // A site a fresh walk now reaches may still be owned by a retained slice that this
    // rebuild does not replace: keeping both records (and their Call edges) would publish
    // two complete sets where a full build joins them into one incomplete record. Fall
    // back, unless the retained copy belongs to a slice being replaced right here.
    {
      std::unordered_set<std::uint64_t> retained_sites;
      for (const auto& [seed, slice] : slices) {
        if (fresh.contains(seed)) {
          continue;
        }
        for (const IndirectCallTargets& record : slice.indirect_calls) {
          retained_sites.insert(record.site);
        }
      }
      for (const auto& [seed, slice] : fresh) {
        (void)seed;
        for (const IndirectCallTargets& record : slice.indirect_calls) {
          if (retained_sites.contains(record.site)) {
            return 1;
          }
        }
      }
    }
    for (auto& [seed, slice] : fresh) {
      slices[seed] = std::move(slice);
      reanalysed.insert(seed);
    }
    graph = std::move(restricted);
    return 0;
  };

  const auto assemble = [&](const std::vector<Function>& seed_records) {
    std::optional<ControlFlowGraph> cfg;
    ControlFlowGraph graph;
    std::uint64_t block_id = 1;
    for (std::size_t i = 0; i < seed_records.size(); ++i) {
      const auto found = slices.find(seed_records[i].address);
      if (found == slices.end()) {
        return cfg;
      }
      Function entry = found->second.cfg_function;
      entry.id = FunctionId{i + 1};
      graph.functions.push_back(entry);
      for (BasicBlock block : found->second.blocks) {
        block.id = BasicBlockId{block_id++};
        block.function = FunctionId{i + 1};
        graph.blocks.push_back(block);
      }
      graph.edges.insert(graph.edges.end(), found->second.edges.begin(), found->second.edges.end());
      // A full build appends jump tables seed by seed in seed order, each function's in
      // encounter order; per-slice tables concatenated in seed order reproduce that order
      // whether a slice was carried or re-walked.
      graph.jump_tables.insert(graph.jump_tables.end(), found->second.jump_tables.begin(),
                               found->second.jump_tables.end());
      graph.indirect_calls.insert(graph.indirect_calls.end(), found->second.indirect_calls.begin(),
                                  found->second.indirect_calls.end());
    }
    // Slices are appended in seed order, which need not be site order (a low function can
    // jump to a high call): restore the full builder's site order (cfg.h promises it).
    std::sort(
        graph.indirect_calls.begin(), graph.indirect_calls.end(),
        [](const IndirectCallTargets& a, const IndirectCallTargets& b) { return a.site < b.site; });
    cfg = std::move(graph);
    return cfg;
  };

  // The pre-gap build, in rounds: a walk that recovers a jump table whose proven bytes are
  // still decoded code makes those bytes data, exactly as a full pass does, and the affected
  // walks run again on the decoded-again stream. The full pass gives up after three decoding
  // passes (analysis.data_in_code_limit), so a fourth range falls back here.
  std::unordered_set<std::uint64_t> traverse;
  const auto fill_traverse = [&]() {
    traverse.clear();
    for (const std::uint64_t seed : affected) {
      if (new_seed_addresses.contains(seed)) {
        traverse.insert(seed);
      }
    }
  };
  fill_traverse();
  ByteRanges current_exclusions = new_user_data;
  ControlFlowGraph stage_graph;
  std::vector<Diagnostic> final_diagnostics;
  bool final_partial = false;
  std::vector<Function> final_records = collected.functions;
  std::unordered_set<std::uint64_t> final_traverse = traverse;
  for (int round = 0;; ++round) {
    RecoveredData proven;
    const int stage_rc =
        rebuild(collected.functions, initial_targets, traverse, stage_graph, proven);
    if (stage_rc == 1) {
      return fallback();
    }
    if (stage_rc == 2) {
      return cancelled();
    }
    if (proven.ranges.empty()) {
      break;
    }
    if (round >= 3) {
      return fallback();
    }
    for (const std::uint64_t owner : proven.owners) {
      if (!new_seed_addresses.contains(owner)) {
        return fallback();  // a gap or data-pointer table is settled by later walks
      }
      forced_owners.insert(owner);
    }
    current_exclusions = merged_ranges(current_exclusions, proven.ranges);
    // The stream is decoded again without the proven bytes; block indices shift, so each
    // block's first instruction is looked up by address afterwards.
    std::vector<std::tuple<std::uint64_t, std::size_t, std::uint64_t>> block_starts;
    for (auto& [seed, slice] : slices) {
      for (std::size_t index = 0; index < slice.blocks.size(); ++index) {
        const BasicBlock& block = slice.blocks[index];
        if (block.instruction_count == 0) {
          continue;
        }
        if (block.first_instruction >= instructions.size()) {
          return fallback();
        }
        block_starts.emplace_back(seed, index, instructions[block.first_instruction].address);
      }
    }
    if (!decode_stream(current_exclusions)) {
      return fallback();
    }
    new_index_by_address.clear();
    new_index_by_address.reserve(instructions.size() * 2);
    for (std::size_t i = 0; i < instructions.size(); ++i) {
      new_index_by_address.emplace(instructions[i].address, i);
    }
    std::set<std::uint64_t> dropped;
    for (const auto& [seed, index, address] : block_starts) {
      const auto found = new_index_by_address.find(address);
      if (found == new_index_by_address.end()) {
        // The block's first instruction is gone. A seed the full pass re-walks (a collected
        // seed in this round) gets a fresh slice, and a gap or data-pointer seed is settled
        // by the later scans; anything else would be assembled with a stale block.
        if (new_seed_addresses.contains(seed) && !traverse.contains(seed)) {
          return fallback();
        }
        dropped.insert(seed);
        continue;
      }
      slices[seed].blocks[index].first_instruction = static_cast<std::uint32_t>(found->second);
    }
    for (const std::uint64_t seed : dropped) {
      slices.erase(seed);
    }
    changed_instructions = changed_vs_previous();
    // The full pass collects seeds again on the stream without the proven bytes; a seed
    // set the merge does not have would need slices this slice does not build.
    {
      SeedCollection again =
          collect_seeds(image, file, instructions, new_options, current_exclusions);
      std::set<std::uint64_t> again_addresses;
      for (const Function& function : again.functions) {
        again_addresses.insert(function.address);
      }
      if (again.partial || !again.diagnostics.empty() ||
          again.import_slots != collected.import_slots || again_addresses != new_seed_addresses) {
        return fallback();
      }
    }
    affected = compute_affected(changed_instructions, forced_owners);
    if (propagated_touched(affected)) {
      return fallback();
    }
    fill_traverse();
    final_traverse = traverse;
  }
  final_diagnostics = stage_graph.diagnostics;
  final_partial = stage_graph.partial;

  // Code addresses stored in data (G24-T2), computed from the pre-gap graph exactly as a full
  // pass computes them: a start found there is a new seed whose owners are re-walked, and the
  // graph is rebuilt before the gap scan, which the full pass also runs on the later graph.
  std::set<std::uint64_t> data_pointer_seeds;
  if (new_options.data_pointer_function_starts) {
    auto pre = assemble(collected.functions);
    if (!pre.has_value()) {
      return fallback();
    }
    std::set<std::uint64_t> known;
    for (const Function& function : collected.functions) {
      known.insert(function.address);
    }
    const DataPointerScan scan = data_pointer_function_starts(
        image, file, instructions, *pre, known, collected.unwind_ranges, new_user_data,
        new_options.removed_function_starts);
    if (scan.capped || scan.incomplete) {
      return fallback();  // the full pass would be Partial
    }
    if (!scan.starts.empty()) {
      std::vector<Function> records;
      for (const DataPointerStart& start : scan.starts) {
        data_pointer_seeds.insert(start.address);
        records.push_back(data_pointer_seed(start));
      }
      for (const Function& record : records) {
        final_records.push_back(record);
        final_traverse.insert(record.address);
      }
      // Owners whose walks run into a new start stop there in the full build's next graph.
      for (const auto& [seed, slice] : slices) {
        if (!new_seed_addresses.contains(seed)) {
          continue;
        }
        bool touched = false;
        for (const BasicBlock& block : slice.blocks) {
          for (const std::uint64_t start : data_pointer_seeds) {
            if (block.address <= start && start <= block.end_address) {
              touched = true;
              break;
            }
          }
          if (touched) {
            break;
          }
        }
        if (!touched) {
          for (const CfgEdge& edge : slice.edges) {
            if (data_pointer_seeds.contains(edge.to)) {
              touched = true;
              break;
            }
          }
        }
        if (touched) {
          final_traverse.insert(seed);
        }
      }
      if (new_options.cancellation_token.is_cancelled()) {
        return cancelled();
      }
      RecoveredData proven;
      const int rc = rebuild(final_records, initial_targets, final_traverse, stage_graph, proven);
      if (rc == 1) {
        return fallback();
      }
      if (rc == 2) {
        return cancelled();
      }
      if (!proven.ranges.empty()) {
        return fallback();  // a decoding round this stage does not run
      }
      final_diagnostics = stage_graph.diagnostics;
      final_partial = stage_graph.partial;
    }
  }

  // Tail-call targets (G24-T2), computed from the graph after the data pointer starts exactly as
  // a full pass computes them: a jump out of its function into code no function starts at, laid
  // out like a start, is a new seed whose owners are re-walked, and the graph is rebuilt before
  // the gap scan, which the full pass also runs on the later graph.
  std::set<std::uint64_t> tail_call_seeds;
  if (new_options.tail_call_function_starts) {
    auto pre = assemble(final_records);
    if (!pre.has_value()) {
      return fallback();
    }
    std::set<std::uint64_t> known;
    for (const Function& function : final_records) {
      known.insert(function.address);
    }
    const TailCallScan scan = tail_call_function_starts(
        image, instructions, *pre, final_records, known, collected.unwind_ranges, new_user_data,
        new_options.removed_function_starts, new_options.cancellation_token);
    if (scan.cancelled) {
      return cancelled();
    }
    if (scan.capped) {
      return fallback();  // the full pass would be Partial
    }
    if (!scan.starts.empty()) {
      std::vector<Function> records;
      for (const TailCallStart& start : scan.starts) {
        tail_call_seeds.insert(start.address);
        records.push_back(tail_call_seed(start));
      }
      for (const Function& record : records) {
        final_records.push_back(record);
        final_traverse.insert(record.address);
      }
      // Owners whose walks run into a new start stop there in the full build's next graph. Every
      // owner is checked, not only the owners of new seeds: an owner whose blocks or edges reach a
      // tail start, or whose constant indirect-call target is one, resolves differently now.
      const auto touches_tail_seed = [&](std::uint64_t low, std::uint64_t high_inclusive) {
        const auto at = tail_call_seeds.lower_bound(low);
        return at != tail_call_seeds.end() && *at <= high_inclusive;
      };
      for (const auto& [seed, slice] : slices) {
        bool touched = false;
        for (const BasicBlock& block : slice.blocks) {
          if (touches_tail_seed(block.address, block.end_address)) {
            touched = true;
            break;
          }
        }
        if (!touched) {
          for (const CfgEdge& edge : slice.edges) {
            if (tail_call_seeds.contains(edge.to)) {
              touched = true;
              break;
            }
          }
        }
        if (!touched) {
          for (const IndirectCallTargets& record : slice.indirect_calls) {
            // An incomplete record names only a lower bound, so a new start may be one of the
            // unnamed targets: that call resolves differently now, and its owner is re-walked.
            if (!record.complete()) {
              touched = true;
              break;
            }
            for (const std::uint64_t target : record.targets) {
              if (tail_call_seeds.contains(target)) {
                touched = true;
                break;
              }
            }
            if (touched) {
              break;
            }
          }
        }
        if (touched) {
          final_traverse.insert(seed);
        }
      }
      if (new_options.cancellation_token.is_cancelled()) {
        return cancelled();
      }
      RecoveredData proven;
      const int rc = rebuild(final_records, initial_targets, final_traverse, stage_graph, proven);
      if (rc == 1) {
        return fallback();
      }
      if (rc == 2) {
        return cancelled();
      }
      final_diagnostics = stage_graph.diagnostics;
      final_partial = stage_graph.partial;
    }
  }

  // Gap starts, computed from the pre-gap graph exactly as a full pass computes them. The
  // pre-gap graph is the assembled merged slices: a previous gap seed is a changed seed, so
  // every owner whose previous blocks or edges touch one was re-walked above with no gap
  // boundaries, which is the walk the full pass's first graph makes of it. A surviving gap
  // whose previous slice no changed instruction, changed seed boundary, stored table target
  // or indirect-call target touches (and which no earlier stage re-walked) is carried as a
  // final slice instead of being re-walked: its walk sees the same instructions, function
  // starts and initial no-return targets as the previous final graph, so it reproduces it.
  // Every other gap (new, or with a touched slice) is re-walked below as a final seed;
  // gaps that do not survive this scan are simply absent from the final records.
  std::vector<std::uint64_t> gaps;
  if (new_options.gap_function_starts && image.format != BinaryFormat::MachO &&
      (image.architecture == Architecture::X86_64 || image.architecture == Architecture::X86)) {
    auto pre_gap = assemble(final_records);
    if (!pre_gap.has_value()) {
      return fallback();
    }
    std::set<std::uint64_t> known = new_seed_addresses;
    known.insert(data_pointer_seeds.begin(), data_pointer_seeds.end());
    known.insert(tail_call_seeds.begin(), tail_call_seeds.end());
    gaps = gap_function_starts(image, instructions, *pre_gap, known, collected.unwind_ranges,
                               collected.import_slots);
    std::erase_if(gaps, [&](std::uint64_t address) {
      return in_user_data(new_user_data, address) ||
             std::find(new_options.removed_function_starts.begin(),
                       new_options.removed_function_starts.end(),
                       address) != new_options.removed_function_starts.end();
    });
  }
  std::set<std::uint64_t> carried_gaps;
  if (!gaps.empty()) {
    const std::set<std::uint64_t> gap_set(gaps.begin(), gaps.end());
    // Seed boundaries a full final graph would see that the previous final graph did not,
    // or no longer sees: collected and data-pointer seeds plus this scan's gaps, against
    // every previous function start (previous gaps included).
    std::set<std::uint64_t> final_seed_addresses = new_seed_addresses;
    final_seed_addresses.insert(data_pointer_seeds.begin(), data_pointer_seeds.end());
    final_seed_addresses.insert(tail_call_seeds.begin(), tail_call_seeds.end());
    final_seed_addresses.insert(gap_set.begin(), gap_set.end());
    std::set<std::uint64_t> boundary_changed;
    std::set_symmetric_difference(old_seed_addresses.begin(), old_seed_addresses.end(),
                                  final_seed_addresses.begin(), final_seed_addresses.end(),
                                  std::inserter(boundary_changed, boundary_changed.end()));
    const auto changed_in_range = [&](std::uint64_t low, std::uint64_t high_inclusive) {
      const auto touches = [&](const std::set<std::uint64_t>& addresses) {
        const auto at = addresses.lower_bound(low);
        return at != addresses.end() && *at <= high_inclusive;
      };
      return touches(changed_instructions) || touches(boundary_changed);
    };
    const auto changed_nowhere = [&](std::uint64_t address) {
      return !changed_instructions.contains(address) && !boundary_changed.contains(address);
    };
    std::set<std::uint64_t> previous_gap_addresses;
    for (const Function& function : previous.functions) {
      if (function.from_gap) {
        previous_gap_addresses.insert(function.address);
      }
    }
    for (const std::uint64_t gap : gaps) {
      Function seed;
      seed.address = gap;
      seed.from_gap = true;
      seed.name = synthetic_function_name(gap);
      final_records.push_back(std::move(seed));
      bool carry =
          previous_gap_addresses.contains(gap) && slices.contains(gap) && !reanalysed.contains(gap);
      if (carry) {
        const FunctionSlice& slice = slices.at(gap);
        carry = changed_nowhere(gap);
        std::size_t reached = 0;
        for (const BasicBlock& block : slice.blocks) {
          reached += block.instruction_count;
          if (changed_in_range(block.address, block.end_address)) {
            carry = false;
          }
        }
        for (const CfgEdge& edge : slice.edges) {
          if (!changed_nowhere(edge.to)) {
            carry = false;
          }
        }
        for (const JumpTable& table : slice.jump_tables) {
          if (!changed_nowhere(table.jump_address) || !changed_nowhere(table.default_target)) {
            carry = false;
          }
          for (const std::uint64_t target : table.targets) {
            if (!changed_nowhere(target)) {
              carry = false;
            }
          }
        }
        for (const IndirectCallTargets& record : slice.indirect_calls) {
          if (!changed_nowhere(record.site)) {
            carry = false;
          }
          for (const std::uint64_t target : record.targets) {
            if (!changed_nowhere(target)) {
              carry = false;
            }
          }
        }
        // An indirect call record's target set is joined over paths and validated against
        // the instruction stream and function starts, so an instruction added at an entry
        // address outside this slice can change it without touching a block, edge or
        // listed target above: any instruction change re-walks a slice carrying one.
        // A function start added or removed (the boundary set) changes which targets that join
        // keeps, with no instruction changed: the stored record cannot say what it discarded.
        if (carry && (!changed_instructions.empty() || !boundary_changed.empty()) &&
            !slice.indirect_calls.empty()) {
          carry = false;
        }
        // As for a collected owner above, an added instruction at a table entry address
        // (named by no previous block or edge) can resolve an indirect jump or table call
        // this walk left unresolved, so any instruction change re-walks such a slice.
        if (carry && !changed_instructions.empty() && reached >= 3) {
          for (const BasicBlock& block : slice.blocks) {
            const auto at = old_index_by_address.find(block.address);
            if (at == old_index_by_address.end()) {
              carry = false;
              break;
            }
            std::uint64_t expected = block.address;
            for (std::uint32_t i = 0; i < block.instruction_count; ++i) {
              const std::size_t index = at->second + i;
              if (index >= previous.instructions.size()) {
                carry = false;
                break;
              }
              const Instruction& instruction = previous.instructions[index];
              if (instruction.address != expected) {
                carry = false;
                break;
              }
              expected = instruction.address + instruction.length;
              const bool indirect_jump = instruction.classification == InstructionClass::Jump &&
                                         !instruction.direct_target.has_value();
              bool table_call = false;
              if (instruction.classification == InstructionClass::Call &&
                  !instruction.direct_target.has_value() &&
                  instruction.structured_operands.size() == 1 &&
                  instruction.structured_operands[0].kind == OperandKind::Memory) {
                const MemoryOperand& memory = instruction.structured_operands[0].memory;
                table_call = memory.segment.empty() && !memory.base.empty() &&
                             !memory.index.empty() &&
                             (memory.scale == 1 || memory.scale == 2 || memory.scale == 4 ||
                              memory.scale == 8);
              }
              if (indirect_jump || table_call) {
                carry = false;
                break;
              }
            }
            if (!carry) {
              break;
            }
          }
        }
      }
      if (carry) {
        carried_gaps.insert(gap);
      } else {
        final_traverse.insert(gap);
      }
    }
    // A gap start can be an import thunk no call reached. Name it by its import now, before the
    // final walk copies the records into the CFG, as the full pass does.
    name_import_thunks(final_records, instructions, collected.import_slots, image.format);
    // Owners whose walks run into a gap start stop there in the full build's second graph.
    for (const auto& [seed, slice] : slices) {
      if (!new_seed_addresses.contains(seed) && !data_pointer_seeds.contains(seed) &&
          !tail_call_seeds.contains(seed)) {
        continue;
      }
      for (const BasicBlock& block : slice.blocks) {
        for (const std::uint64_t gap : gap_set) {
          if (block.address <= gap && gap <= block.end_address) {
            final_traverse.insert(seed);
            break;
          }
        }
      }
      for (const CfgEdge& edge : slice.edges) {
        if (gap_set.contains(edge.to)) {
          final_traverse.insert(seed);
          break;
        }
      }
    }
    if (new_options.cancellation_token.is_cancelled()) {
      return cancelled();
    }
    RecoveredData proven;
    const int rc = rebuild(final_records, initial_targets, final_traverse, stage_graph, proven);
    if (rc == 1) {
      return fallback();
    }
    if (rc == 2) {
      return cancelled();
    }
    if (!proven.ranges.empty()) {
      return fallback();  // a decoding round this stage does not run
    }
    final_diagnostics = stage_graph.diagnostics;
    final_partial = stage_graph.partial;
  }

  // No-return propagation, in the full build's rounds and with its cap. A mark outside the
  // re-walked set would mean a dependent was missed, so it falls back instead of guessing.
  std::map<std::uint64_t, std::string> no_return_map;
  if (new_options.no_return_analysis) {
    no_return_map = bindings.no_return;
  }
  for (const std::uint64_t target : new_options.no_return_targets) {
    no_return_map.emplace(target, "given by the caller of the analysis");
  }
  if (new_options.no_return_analysis) {
    std::set<std::uint64_t> walk_targets = initial_targets;
    std::unordered_map<std::uint64_t, std::size_t> record_at;
    for (std::size_t i = 0; i < final_records.size(); ++i) {
      record_at.emplace(final_records[i].address, i);
    }
    for (int round = 0; round < 8; ++round) {
      if (new_options.cancellation_token.is_cancelled()) {
        return cancelled();
      }
      auto assembled = assemble(final_records);
      if (!assembled.has_value()) {
        return fallback();
      }
      std::vector<Function> current = final_records;
      for (std::size_t i = 0; i < current.size(); ++i) {
        current[i].id = FunctionId{i + 1};
        const auto slice = slices.find(current[i].address);
        if (slice != slices.end()) {
          current[i].has_extent = slice->second.cfg_function.has_extent;
        }
      }
      const std::vector<std::uint64_t> marked =
          propagate_no_return(current, *assembled, instructions, walk_targets);
      if (marked.empty()) {
        break;
      }
      // A mark this run derives beyond the previous run's fixed point changes the walk of
      // every caller that calls it (the code after the call leaves the caller), so a
      // carried gap that is newly marked, or that calls a newly marked function, joins
      // the re-walked set for the rebuild below instead of being carried stale. A mark
      // re-derived from the previous fixed point was already a target when the carried
      // slice was built, so it changes nothing.
      {
        std::set<std::uint64_t> newly_marked;
        for (const std::uint64_t address : marked) {
          if (!propagated_previous.contains(address) && !initial_targets.contains(address)) {
            newly_marked.insert(address);
          }
        }
        if (!newly_marked.empty()) {
          for (const std::uint64_t gap : carried_gaps) {
            if (newly_marked.contains(gap)) {
              final_traverse.insert(gap);
              continue;
            }
            const auto found = slices.find(gap);
            if (found == slices.end()) {
              return fallback();
            }
            for (const CfgEdge& edge : found->second.edges) {
              if (edge.kind == CfgEdgeKind::Call && newly_marked.contains(edge.to)) {
                final_traverse.insert(gap);
                break;
              }
            }
            if (final_traverse.contains(gap)) {
              continue;
            }
            // The walk also ends after an indirect call whose one data reference (its slot)
            // is a no-return target, and such a call has no Call edge.
            bool slot_marked = false;
            for (const BasicBlock& block : found->second.blocks) {
              for (std::uint32_t i = 0; i < block.instruction_count && !slot_marked; ++i) {
                const std::size_t index = static_cast<std::size_t>(block.first_instruction) + i;
                if (index >= instructions.size()) {
                  return fallback();
                }
                const Instruction& call = instructions[index];
                slot_marked = call.classification == InstructionClass::Call &&
                              !call.direct_target.has_value() && call.data_references.size() == 1 &&
                              newly_marked.contains(call.data_references.front());
              }
              if (slot_marked) {
                break;
              }
            }
            if (slot_marked) {
              final_traverse.insert(gap);
            }
          }
        }
      }
      for (const std::uint64_t address : marked) {
        // Outside the re-walked set only a previously propagated mark may re-derive: its
        // callee subgraph is untouched by the edit, so the fixed point carries it.
        if (!final_traverse.contains(address) && !propagated_previous.contains(address)) {
          return fallback();
        }
      }
      for (const std::uint64_t address : marked) {
        Function& record = final_records[record_at.at(address)];
        record.no_return = true;
        record.no_return_reason = "propagated:every path ends in a call that does not return";
        no_return_map.emplace(address, record.no_return_reason);
        walk_targets.insert(address);
      }
      RecoveredData proven;
      const int rc = rebuild(final_records, walk_targets, final_traverse, stage_graph, proven);
      if (rc == 1) {
        return fallback();
      }
      if (rc == 2) {
        return cancelled();
      }
      if (!proven.ranges.empty()) {
        return fallback();  // a decoding round this stage does not run
      }
      final_diagnostics = stage_graph.diagnostics;
      final_partial = stage_graph.partial;
    }
  }

  // The merged graph must stay inside the budgets a full build applies in seed order: the
  // block bound and the visit budget (both from cfg.cpp). Reaching either falls back.
  {
    std::size_t total_blocks = 0;
    std::size_t total_visits = 0;
    for (const Function& record : final_records) {
      const auto found = slices.find(record.address);
      if (found == slices.end()) {
        return fallback();
      }
      total_blocks += found->second.blocks.size();
      for (const BasicBlock& block : found->second.blocks) {
        total_visits += block.instruction_count;
        if (block.instruction_count > 0 &&
            static_cast<std::size_t>(block.first_instruction) + block.instruction_count >
                instructions.size()) {
          return fallback();
        }
      }
    }
    const std::size_t block_bound = std::max<std::size_t>(200'000, instructions.size());
    const std::size_t visit_budget = std::max<std::size_t>(4'000'000, instructions.size() * 16);
    if (total_blocks >= block_bound || total_visits >= visit_budget) {
      return fallback();
    }
  }
  if (new_options.cancellation_token.is_cancelled()) {
    return cancelled();
  }

  auto final_cfg = assemble(final_records);
  if (!final_cfg.has_value()) {
    return fallback();
  }
  final_cfg->partial = final_partial;
  final_cfg->diagnostics = final_diagnostics;

  AnalysisResult result;
  result.architecture = image.architecture;
  result.strings = previous.strings;
  result.import_slots = collected.import_slots;
  result.no_return = std::move(no_return_map);
  result.c_library_imports = bindings.c_library;
  result.partial = final_partial;
  result.diagnostics = final_diagnostics;
  {
    std::set<std::tuple<std::uint64_t, std::uint64_t, std::uint8_t>> seen_xrefs;
    for (const Instruction& instruction : instructions) {
      if (instruction.direct_target.has_value()) {
        XrefKind kind =
            instruction.classification == InstructionClass::Call ? XrefKind::Call : XrefKind::Jump;
        const std::tuple<std::uint64_t, std::uint64_t, std::uint8_t> key{
            instruction.address, *instruction.direct_target, static_cast<std::uint8_t>(kind)};
        if (seen_xrefs.insert(key).second) {
          result.xrefs.push_back(Xref{instruction.address, *instruction.direct_target, kind});
        }
      }
      for (const std::uint64_t reference : instruction.data_references) {
        const std::tuple<std::uint64_t, std::uint64_t, std::uint8_t> key{
            instruction.address, reference, static_cast<std::uint8_t>(XrefKind::Data)};
        if (seen_xrefs.insert(key).second) {
          result.xrefs.push_back(Xref{instruction.address, reference, XrefKind::Data});
        }
      }
    }
    std::sort(result.xrefs.begin(), result.xrefs.end(), [](const Xref& a, const Xref& b) {
      if (a.from != b.from) {
        return a.from < b.from;
      }
      if (a.to != b.to) {
        return a.to < b.to;
      }
      return static_cast<std::uint8_t>(a.kind) < static_cast<std::uint8_t>(b.kind);
    });
  }
  for (std::size_t i = 0; i < final_records.size(); ++i) {
    Function function = final_records[i];
    function.id = FunctionId{i + 1};
    const FunctionSlice& slice = slices.at(function.address);
    function.end_address = slice.cfg_function.end_address;
    function.block_count = slice.cfg_function.block_count;
    function.has_extent = slice.cfg_function.has_extent;
    function.estimated = slice.cfg_function.estimated;
    result.functions.push_back(std::move(function));
  }
  result.cfg = std::move(*final_cfg);
  result.instructions = std::move(instructions);
  name_thunks(result);
  if (!result.cfg.blocks.empty()) {
    add_exception_edges(image, file, result);
  }
  result.call_graph = build_call_graph(result.cfg, result.instructions);

  IncrementalAnalysis out;
  out.result = std::move(result);
  out.stats.functions_reanalysed = reanalysed.size();
  out.stats.instructions_decoded_again = decoded_again;
  return Result<IncrementalAnalysis>(std::move(out));
}

CallGraph build_call_graph(const ControlFlowGraph& cfg, std::span<const Instruction> instructions) {
  CallGraph graph;
  // Function entry by id, and blocks sorted by address for site lookup.
  std::unordered_map<std::uint64_t, std::uint64_t> entry_of;
  for (const Function& function : cfg.functions) {
    entry_of[function.id.value()] = function.address;
  }
  std::vector<const BasicBlock*> blocks;
  blocks.reserve(cfg.blocks.size());
  for (const BasicBlock& block : cfg.blocks) {
    blocks.push_back(&block);
  }
  std::sort(blocks.begin(), blocks.end(),
            [](const BasicBlock* a, const BasicBlock* b) { return a->address < b->address; });
  auto caller_of = [&](std::uint64_t site) -> std::optional<std::uint64_t> {
    auto it = std::upper_bound(
        blocks.begin(), blocks.end(), site,
        [](std::uint64_t value, const BasicBlock* block) { return value < block->address; });
    if (it == blocks.begin()) {
      return std::nullopt;
    }
    --it;
    if (site >= (*it)->end_address) {
      return std::nullopt;
    }
    const auto entry = entry_of.find((*it)->function.value());
    if (entry == entry_of.end()) {
      return std::nullopt;
    }
    return entry->second;
  };
  for (const Instruction& instruction : instructions) {
    if (instruction.classification != InstructionClass::Call) {
      continue;
    }
    const auto caller = caller_of(instruction.address);
    if (!caller) {
      ++graph.orphan_sites;
      continue;
    }
    if (instruction.direct_target.has_value()) {
      graph.edges.push_back({*caller, *instruction.direct_target, instruction.address});
    } else {
      graph.unresolved.push_back({*caller, instruction.address});
    }
  }
  std::sort(graph.edges.begin(), graph.edges.end(),
            [](const CallGraphEdge& a, const CallGraphEdge& b) {
              return a.caller != b.caller ? a.caller < b.caller : a.site < b.site;
            });
  return graph;
}

std::vector<CallGraphEdge> CallGraph::callers_of(std::uint64_t function) const {
  std::vector<CallGraphEdge> out;
  for (const CallGraphEdge& edge : edges) {
    if (edge.callee == function) {
      out.push_back(edge);
    }
  }
  return out;
}

std::vector<CallGraphEdge> CallGraph::callees_of(std::uint64_t function) const {
  std::vector<CallGraphEdge> out;
  for (const CallGraphEdge& edge : edges) {
    if (edge.caller == function) {
      out.push_back(edge);
    }
  }
  return out;
}

bool is_c_identifier(std::string_view text) noexcept {
  if (text.empty()) {
    return false;
  }
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char c = text[i];
    const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    const bool digit = c >= '0' && c <= '9';
    if (!letter && !(digit && i > 0)) {
      return false;
    }
  }
  return true;
}

std::string function_call_name(const Function& function) {
  const std::string& name = !function.import_name.empty()   ? function.import_name
                            : !function.stub_target.empty() ? function.stub_target
                                                            : function.name;
  if (name == synthetic_function_name(function.address) || !is_c_identifier(name)) {
    return {};
  }
  return name;
}

std::string call_target_name(const AnalysisResult& analysis, std::uint64_t address) {
  // Functions are not assumed to be in address order (a caller may add them in any order), so the
  // lookup is linear.
  const auto found =
      std::find_if(analysis.functions.begin(), analysis.functions.end(),
                   [address](const Function& function) { return function.address == address; });
  return found == analysis.functions.end() ? std::string() : function_call_name(*found);
}

}  // namespace donkey
