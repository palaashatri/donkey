#include "donkey/analysis/analysis.h"

#include "donkey/analysis/no_return.h"
#include "donkey/binary/eh_frame.h"
#include "donkey/binary/function_starts.h"
#include "donkey/binary/init_fini.h"
#include "donkey/binary/pdata.h"
#include "donkey/binary/plt.h"
#include "donkey/binary/unwind_info.h"
#include "donkey/binary/xdata.h"

#include <algorithm>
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
  const Section* section = image.section_for_va(address);
  if (section != nullptr) {
    return section->executable;
  }
  // `section_for_va` passes over sections at address 0, which in ELF are the non-allocated ones
  // (.symtab, .strtab, debug data), never code. In a Mach-O relocatable object (MH_OBJECT) the
  // sections keep the addresses they were written with, so `__text` starts at 0 and is code.
  for (const Section& candidate : image.sections) {
    if (candidate.address == 0 && candidate.executable && address < candidate.virtual_size) {
      return true;
    }
  }
  // An image with sections names its code: an address in an executable segment but in no section
  // is a header or padding (the Mach-O header at the start of __TEXT, which the exported
  // `__mh_execute_header` names; the ELF header of an executable first segment), not code. Only an
  // image without sections (an ELF with its section headers removed, a raw image) falls back to
  // its segments.
  if (!image.sections.empty()) {
    return false;
  }
  const Segment* segment = image.segment_for_va(address);
  return segment != nullptr && segment->executable;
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

/// Gap function starts (G24): addresses of code that no function of `cfg` reaches and that begin
/// a function by layout. A candidate follows a return, a trap (`ud2`, `int3`, `hlt`) or, when it
/// is 16-aligned, an unconditional jump, with only padding between; no direct jump or
/// conditional jump anywhere in the image targets it (that would make it a block of a function);
/// and a straight run of valid instructions from it reaches a terminator within 4096 bytes. x86
/// only, and only in `.text` (`__text`): other instruction sets have no such layout rule here.
std::vector<std::uint64_t> gap_function_starts(
    const BinaryImage& image, const AnalysisResult& result, const ControlFlowGraph& cfg,
    const std::set<std::uint64_t>& known,
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges) {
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
  for (const Instruction& instruction : result.instructions) {
    if ((instruction.classification == InstructionClass::Jump ||
         instruction.classification == InstructionClass::ConditionalJump) &&
        instruction.direct_target.has_value()) {
      jumped_to.insert(*instruction.direct_target);
    }
  }
  const auto is_padding = [](const Instruction& instruction) {
    const std::string& m = instruction.mnemonic;
    // `xchg ax, ax` is the two-byte nop; any other xchg writes a register or memory.
    return m.rfind("nop", 0) == 0 || m == "int3" || m == "data16" || m == "cs" ||
           (m == "xchg" && instruction.operands == "ax, ax") || m == "fnop";
  };
  // The instructions that end a path for good. Other Interrupt-class instructions (`int 0x80`,
  // `syscall`-like) resume after the call, so code after them is the same function.
  const auto is_trap = [](const Instruction& instruction) {
    const std::string& m = instruction.mnemonic;
    return m == "int3" || m == "ud2" || m == "hlt" || m == "ud1" || m == "ud0";
  };
  std::vector<std::uint64_t> found;
  const std::vector<Instruction>& all = result.instructions;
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
    if (start_candidate && in_text && opens_function && !in_unwind_range(instruction.address) &&
        !known.contains(instruction.address) && !is_covered(instruction.address) &&
        !jumped_to.contains(instruction.address)) {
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
void name_import_thunks(AnalysisResult& result, BinaryFormat format) {
  if (result.import_slots.empty()) {
    return;
  }
  std::unordered_map<std::uint64_t, std::size_t> instruction_at;
  instruction_at.reserve(result.instructions.size());
  for (std::size_t index = 0; index < result.instructions.size(); ++index) {
    instruction_at.emplace(result.instructions[index].address, index);
  }
  for (Function& function : result.functions) {
    if (!function.import_name.empty() || !function.stub_target.empty()) {
      continue;
    }
    const auto at = instruction_at.find(function.address);
    if (at == instruction_at.end()) {
      continue;
    }
    std::size_t index = at->second;
    if (result.instructions[index].mnemonic == "endbr64" ||
        result.instructions[index].mnemonic == "endbr32") {
      const Instruction& endbr = result.instructions[index];
      ++index;
      // Decoded instructions from separate pieces sit next to each other in the vector, so the
      // jump must start where the ENDBR ends.
      if (index >= result.instructions.size() ||
          result.instructions[index].address != endbr.address + endbr.length) {
        continue;
      }
    }
    if (index >= result.instructions.size()) {
      continue;
    }
    const Instruction& jump = result.instructions[index];
    if (jump.classification != InstructionClass::Jump || jump.direct_target.has_value() ||
        jump.data_references.size() != 1) {
      continue;
    }
    const auto slot = result.import_slots.find(jump.data_references.front());
    if (slot == result.import_slots.end()) {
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
std::vector<std::uint64_t> propagate_no_return(const AnalysisResult& result,
                                               const std::set<std::uint64_t>& targets) {
  std::unordered_map<std::uint64_t, std::vector<const BasicBlock*>> blocks_of;
  for (const BasicBlock& block : result.cfg.blocks) {
    blocks_of[block.function.value()].push_back(&block);
  }
  std::unordered_map<std::uint64_t, std::vector<const CfgEdge*>> edges_from;
  for (const CfgEdge& edge : result.cfg.edges) {
    edges_from[edge.from].push_back(&edge);
  }
  std::vector<std::uint64_t> found;
  for (const Function& function : result.functions) {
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
          result.instructions[block->first_instruction + block->instruction_count - 1];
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
    } else if (function.exception.kind == ExceptionData::Kind::CxxFrameInfo3) {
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
                     " handlers were not decoded (__CxxFrameHandler4 or an unknown personality)"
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
                             "executable section is not backed by the file", section.file_offset));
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
          result.diagnostics.push_back(Diagnostic::make(
              Status::Partial, "analysis.undecodable_bytes",
              std::to_string(stream.value().invalid_bytes) + " undecodable byte(s) skipped in '" +
                  section.name + "'",
              section.file_offset + (stream.value().first_invalid_address - section.address)));
        }
        if (stream.value().truncated) {
          result.partial = true;
          result.diagnostics.push_back(Diagnostic::make(
              Status::Partial,
              stream.value().stop_reason.empty() ? "analysis.decode_stopped"
                                                 : stream.value().stop_reason,
              "disassembly stopped inside section '" + section.name + "'", section.file_offset));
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
  for (const Xref& xref : result.xrefs) {
    if (xref.kind == XrefKind::Call && executable_contains(image, xref.to)) {
      seeds.insert(xref.to);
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
  std::vector<std::pair<std::uint64_t, std::uint64_t>> unwind_ranges;
  if (auto frames = read_eh_frame_of_image(image, file); frames) {
    for (const EhFrameFunction& frame : frames.value().functions) {
      if (executable_contains(image, frame.start)) {
        seeds.insert(frame.start);
        unwind_starts.insert(frame.start);
      }
      unwind_ranges.emplace_back(frame.start, frame.start + frame.size);
    }
    if (frames.value().malformed_records > 0 || frames.value().truncated) {
      result.partial = true;
      result.diagnostics.push_back(Diagnostic::make(
          Status::Partial, "analysis.eh_frame_incomplete",
          ".eh_frame was not read in full (" + std::to_string(frames.value().malformed_records) +
              " unreadable records" + (frames.value().truncated ? ", walk stopped early" : "") +
              "); function starts it names may be missing",
          std::nullopt));
    }
  } else {
    result.partial = true;
    result.diagnostics.push_back(frames.diagnostic());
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
    result.partial = true;
    result.diagnostics.push_back(listed.diagnostic());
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
  } else {
    result.partial = true;
    result.diagnostics.push_back(compact.diagnostic());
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
      result.partial = true;
      result.diagnostics.push_back(Diagnostic::make(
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
      result.partial = true;
      result.diagnostics.push_back(
          Diagnostic::make(Status::Partial, "analysis.pdata_incomplete",
                           "the exception directory was not read in full (" +
                               std::to_string(pdata.value().malformed) + " unreadable entries" +
                               (pdata.value().truncated ? ", entry limit reached" : "") +
                               "); function starts it names may be missing",
                           std::nullopt));
    }
  } else {
    result.partial = true;
    result.diagnostics.push_back(pdata.diagnostic());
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
  result.import_slots = got_import_slots(image, file);
  // PE: each imported name's IAT slot (pe.cpp gives the import symbol the slot's address). A call
  // or a jump through the slot (`call *slot(%rip)`) goes to that import.
  if (image.format == BinaryFormat::Pe) {
    for (const Symbol& symbol : image.symbols) {
      if (symbol.imported && symbol.address != 0 && !symbol.name.empty()) {
        result.import_slots.emplace(symbol.address, symbol.name);
      }
    }
  }
  for (const std::uint64_t address : seeds) {
    Function seed;
    seed.address = address;
    seed.from_symbol = named.count(address) != 0;
    seed.from_unwind = unwind_starts.count(address) != 0;
    seed.from_function_starts = table_starts.count(address) != 0;
    seed.from_init_fini = init_fini_starts.count(address) != 0;
    if (const auto symbol = naming_symbol.find(address); symbol != naming_symbol.end()) {
      seed.name = symbol->second->name;
      seed.exported = symbol->second->exported;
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
    if (seed.name.empty()) {
      seed.name = synthetic_function_name(address);
    }
    result.functions.push_back(std::move(seed));
  }
  for (std::size_t i = 0; i < result.functions.size(); ++i) {
    result.functions[i].id = FunctionId{i + 1};
  }
  name_import_thunks(result, image.format);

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
      std::vector<std::uint64_t> gaps =
          gap_function_starts(image, result, graph.value(), known, unwind_ranges);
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
      const std::vector<std::uint64_t> marked = propagate_no_return(result, walk.no_return_targets);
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

  std::sort(result.xrefs.begin(), result.xrefs.end(), [](const Xref& a, const Xref& b) {
    if (a.from != b.from) {
      return a.from < b.from;
    }
    if (a.to != b.to) {
      return a.to < b.to;
    }
    return static_cast<std::uint8_t>(a.kind) < static_cast<std::uint8_t>(b.kind);
  });

  // Jump tables in executable code are data (G24-T5): their bytes are not decoded, and no
  // function starts inside them. The graph that recovered a table gives its range; decode
  // again without it. Ranges only grow, so the passes reach a fixed point.
  ByteRanges next = proven_data;
  bool added = false;
  for (const JumpTable& table : result.cfg.jump_tables) {
    if (table.entry_size == 0 || table.targets.empty()) {
      continue;
    }
    const std::uint64_t length = table.entry_size * table.targets.size();
    if (table.table_address > std::numeric_limits<std::uint64_t>::max() - length) {
      continue;
    }
    const std::uint64_t end = table.table_address + length;
    const bool decoded_as_code =
        std::any_of(result.instructions.begin(), result.instructions.end(),
                    [&](const Instruction& instruction) {
                      return instruction.address < end &&
                             table.table_address < instruction.address + instruction.length;
                    });
    if (!decoded_as_code) {
      continue;  // a table outside the decoded code changes nothing
    }
    const bool covered = std::any_of(next.begin(), next.end(), [&](const auto& range) {
      return range.first <= table.table_address && end <= range.second;
    });
    if (!covered) {
      next.emplace_back(table.table_address, end);
      added = true;
    }
  }
  if (!added) {
    return result;
  }
  if (depth >= 3) {
    result.partial = true;
    result.diagnostics.push_back(Diagnostic::make(
        Status::Partial, "analysis.jump_table_data_limit",
        "jump-table data was found after the last decoding pass; its bytes are still "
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
