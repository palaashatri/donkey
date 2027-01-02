#include "donkey/ir/abi.h"

#include "registers.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace donkey {
namespace {

/// An XMM register (x86) or a scalar s or d register (AArch64) used as an argument.
bool is_fp_register(const std::string& name) {
  return name.rfind("xmm", 0) == 0 || name.rfind("ymm", 0) == 0 ||
         internal::scalar_fp_width(name) != 0 || internal::is_simd_register(name);
}

/// Whether `width` is the whole width of the vector register `name` carries
/// it (G08-T3 stage 4): 16 on an XMM or AArch64 v register, 32 on a YMM.
/// Such a read or result is a vector argument or result by value, seeded
/// and read back whole; any other wide access stays the capped Partial.
bool is_vector_width(const std::string& name, std::uint8_t width) {
  if (width == 16) {
    return name.rfind("xmm", 0) == 0 || internal::is_simd_register(name);
  }
  return width == 32 && name.rfind("ymm", 0) == 0;
}

struct Alias {
  std::string name;
  std::uint8_t width = 8;
};

struct RegisterFamily {
  std::vector<Alias> aliases;
};

struct AbiModel {
  std::vector<RegisterFamily> arguments;
  std::vector<Alias> return_aliases;
  std::string convention_name = "ABI";
};

AbiModel model_for(Architecture architecture, BinaryFormat format) {
  AbiModel model;
  switch (architecture) {
    case Architecture::X86_64:
      if (format == BinaryFormat::Pe) {
        // Microsoft x64 calling convention: integer arguments in rcx, rdx, r8, r9, floating-point
        // and vector arguments in xmm0 to xmm3 by argument position, and the result in rax (or
        // xmm0 for a floating-point result).
        // The integer and XMM registers are separate families, as under System V: the same
        // position is one register or the other, and a function that reads both is never proven
        // to take one argument (the call summary refuses a floating-point parameter).
        model.arguments = {
            {{{"rcx", 8}, {"ecx", 4}, {"cx", 2}, {"cl", 1}}},
            {{{"rdx", 8}, {"edx", 4}, {"dx", 2}, {"dl", 1}}},
            {{{"r8", 8}, {"r8d", 4}, {"r8w", 2}, {"r8b", 1}}},
            {{{"r9", 8}, {"r9d", 4}, {"r9w", 2}, {"r9b", 1}}},
        };
        for (int index = 0; index < 4; ++index) {
          model.arguments.push_back({{{"xmm" + std::to_string(index), 8}}});
        }
        model.return_aliases = {{"rax", 8}, {"eax", 4}, {"ax", 2}, {"al", 1}, {"xmm0", 8}};
        model.convention_name = "Microsoft x64 calling convention";
      } else {
        // System V AMD64: integer arguments in rdi, rsi, rdx, rcx, r8, r9 and the
        // result in rax. Only aliases the x86-64 lifter can emit are listed.
        // Floating-point arguments use xmm0 to xmm7 in order, independently of the
        // integer registers.
        model.arguments = {
            {{{"rdi", 8}, {"edi", 4}, {"di", 2}, {"dil", 1}}},
            {{{"rsi", 8}, {"esi", 4}, {"si", 2}, {"sil", 1}}},
            {{{"rdx", 8}, {"edx", 4}, {"dx", 2}, {"dl", 1}}},
            {{{"rcx", 8}, {"ecx", 4}, {"cx", 2}, {"cl", 1}}},
            {{{"r8", 8}, {"r8d", 4}, {"r8w", 2}, {"r8b", 1}}},
            {{{"r9", 8}, {"r9d", 4}, {"r9w", 2}, {"r9b", 1}}},
        };
        for (int index = 0; index < 8; ++index) {
          model.arguments.push_back(
              {{{"xmm" + std::to_string(index), 16}, {"ymm" + std::to_string(index), 32}}});
        }
        model.return_aliases = {{"rax", 8}, {"eax", 4},   {"ax", 2},
                                {"al", 1},  {"xmm0", 16}, {"ymm0", 32}};
        model.convention_name = "System V AMD64 ABI";
      }
      break;
    case Architecture::AArch64:
      // AAPCS64: integer arguments in x0..x7, integer result in x0. x0 is both
      // the first argument and the return register, so `ret`'s read of x0 is
      // excluded from argument detection below.
      for (int index = 0; index < 8; ++index) {
        model.arguments.push_back(
            {{{("x" + std::to_string(index)), 8}, {("w" + std::to_string(index)), 4}}});
      }
      // Floating-point arguments use v0 to v7, read as d (8 bytes) or s (4 bytes).
      for (int index = 0; index < 8; ++index) {
        model.arguments.push_back({{{"v" + std::to_string(index), 16},
                                    {"d" + std::to_string(index), 8},
                                    {"s" + std::to_string(index), 4}}});
      }
      model.return_aliases = {{"x0", 8}, {"w0", 4}, {"v0", 16}, {"d0", 8}, {"s0", 4}};
      model.convention_name = "AAPCS64 ABI";
      break;
    case Architecture::X86:
      // x86-32 cdecl passes every argument on the stack, so there are no
      // argument registers to recover. The result is in eax (formally
      // edx:eax for 64-bit values, which this model does not cover). Leaving
      // `arguments` empty means infer_signature reports no parameters, which
      // is the honest reading rather than inventing stack slots.
      model.return_aliases = {{"eax", 4}, {"ax", 2}, {"al", 1}};
      model.convention_name = "x86-32 ABI";
      break;
    default:
      break;
  }
  return model;
}

std::optional<std::size_t> family_of(const std::vector<RegisterFamily>& families,
                                     const std::string& name) {
  for (std::size_t index = 0; index < families.size(); ++index) {
    for (const Alias& alias : families[index].aliases) {
      if (alias.name == name) {
        return index;
      }
    }
  }
  return std::nullopt;
}

std::optional<std::uint8_t> width_of(const std::vector<Alias>& aliases, const std::string& name) {
  for (const Alias& alias : aliases) {
    if (alias.name == name) {
      return alias.width;
    }
  }
  return std::nullopt;
}

/// The width at which `statement` reads register `name`, or 8 when it does not say. A register a
/// memory operand's address is computed from is read whole, whatever width another operand of the
/// statement reads it at (`str w0, [x0]` reads all of x0).
std::uint8_t read_width(const IrStatement& statement, const std::string& name) {
  const std::string family = internal::register_family(name);
  for (const IrOperand* operand : {&statement.a, &statement.b, &statement.c, &statement.dest}) {
    if (operand->kind == IrOperandKind::Memory &&
        ((!operand->reg.empty() && internal::register_family(operand->reg) == family) ||
         (!operand->index.empty() && internal::register_family(operand->index) == family))) {
      return 8;
    }
  }
  for (const IrOperand& argument : statement.call_arguments) {
    if (argument.kind == IrOperandKind::Memory &&
        ((!argument.reg.empty() && internal::register_family(argument.reg) == family) ||
         (!argument.index.empty() && internal::register_family(argument.index) == family))) {
      return 8;
    }
  }
  for (const IrOperand* operand : {&statement.a, &statement.b, &statement.c}) {
    if (operand->kind == IrOperandKind::Register && operand->reg == name && operand->width != 0) {
      return operand->width;
    }
  }
  for (const IrOperand& argument : statement.call_arguments) {
    if (argument.kind == IrOperandKind::Register && argument.reg == name && argument.width != 0) {
      return argument.width;
    }
  }
  return 8;
}

/// Registers an operand reads. Block operands read nothing.
void collect_reads(const IrOperand& operand, std::vector<std::string>& out) {
  switch (operand.kind) {
    case IrOperandKind::Register:
      out.push_back(operand.reg);
      break;
    case IrOperandKind::Memory:
      if (!operand.reg.empty()) {
        out.push_back(operand.reg);
      }
      if (!operand.index.empty()) {
        out.push_back(operand.index);
      }
      break;
    case IrOperandKind::None:
    case IrOperandKind::Constant:
    case IrOperandKind::Block:
      break;
  }
}

struct Scan {
  std::vector<bool> argument_read;  // read before any write of the family on some path
  std::vector<std::uint8_t> argument_width;
  // The register each argument was first read from. A family can name several
  // (Microsoft x64 position 1 is rdx or xmm1), so the parameter keeps this one.
  std::vector<std::string> argument_register;
  bool has_value_return = false;
  bool has_bare_return = false;
  // The returned value is in a floating-point register (xmm0, v0, d0 or s0).
  bool return_is_fp = false;
  // A register was read wider than 8 bytes before any write on a
  // non-vector register: signature inference cannot seed it whole, so the
  // parameter stays at its seeded low half and the function is Partial.
  bool wide_argument_read = false;
  // Default to the width of the ABI's own return register (rax/x0: 8, eax: 4)
  // so a function that never writes it still reports the right size.
  std::uint8_t current_return_width = 8;
  std::uint8_t widest_return_width = 0;
};

/// Whether an argument family is a floating-point or vector register.
bool is_fp_family(const RegisterFamily& family) {
  for (const Alias& alias : family.aliases) {
    if (is_fp_register(alias.name)) {
      return true;
    }
  }
  return false;
}

/// The blocks control can pass to from the end of block `index`.
std::vector<std::size_t> successor_blocks(const IrFunction& function, std::size_t index) {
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

/// Applies one block to `written`, the families written on every path into it. A read
/// of a family that is not written yet is an incoming argument value, and `scan`
/// records it when it is given.
void walk_block(const IrBlock& block, const AbiModel& model, std::vector<bool>& written,
                Scan* scan) {
  std::vector<std::string> reads;
  for (const IrStatement& statement : block.statements) {
    if (statement.op == IrOp::Unsupported) {
      // The effect of an unsupported statement is unknown. Such statements are mostly
      // vector or floating-point instructions, so it is taken to write every FP and
      // vector argument register. This keeps a vector temporary from being reported as
      // a floating-point parameter, which would move the integer arguments. Integer
      // arguments are placed by position, so they are not changed here.
      for (std::size_t index = 0; index < model.arguments.size(); ++index) {
        if (is_fp_family(model.arguments[index])) {
          written[index] = true;
        }
      }
      continue;
    }
    // A return reads the result register, not an incoming argument.
    if (statement.op == IrOp::Return) {
      continue;
    }

    reads.clear();
    if (!is_zeroing_idiom(statement)) {  // `xor ecx, ecx` reads no incoming value of rcx
      collect_reads(statement.a, reads);
      collect_reads(statement.b, reads);
    }
    collect_reads(statement.c, reads);  // the divisor of Div and Rem
    if (statement.dest.kind == IrOperandKind::Memory) {
      collect_reads(statement.dest, reads);
    }
    // A resolved call reads its argument registers at the call: a function that only forwards
    // its own arguments to a callee reads them there.
    for (const IrOperand& argument : statement.call_arguments) {
      collect_reads(argument, reads);
    }

    // Reads happen before the write in one statement, so a read of an
    // as-yet-unwritten argument register is an incoming value.
    for (const std::string& name : reads) {
      const auto family = family_of(model.arguments, name);
      if (!family.has_value() || written[family.value()]) {
        continue;
      }
      const std::size_t index = family.value();
      if (scan != nullptr) {
        if (!scan->argument_read[index]) {
          scan->argument_register[index] = name;
        }
        scan->argument_read[index] = true;
        // An XMM argument is as wide as the read that uses it: 4 for a single.
        // The width is the one the read uses: a 4-byte read of edi is a 4-byte
        // argument, even though the family is rdi. A read at a vector
        // register's whole width (16 on XMM/v, 32 on YMM; G08-T3 stage 4)
        // makes a whole vector parameter, seeded whole by the evaluator.
        // Any other read wider than 8 bytes keeps the seeded low half's
        // width and marks the function Partial below.
        std::uint8_t width = read_width(statement, name);
        if (width > 8 && !is_vector_width(name, width)) {
          scan->wide_argument_read = true;
          width = 8;
        }
        if (width > scan->argument_width[index]) {
          scan->argument_width[index] = width;
        }
      }
    }

    if (statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty()) {
      if (const auto family = family_of(model.arguments, statement.dest.reg); family.has_value()) {
        written[family.value()] = true;
      }
    }
  }
}

Scan scan(const IrFunction& function, const AbiModel& model) {
  Scan result;
  if (!model.return_aliases.empty()) {
    result.current_return_width = model.return_aliases.front().width;
  }
  const std::size_t argument_count = model.arguments.size();
  result.argument_read.assign(argument_count, false);
  result.argument_width.assign(argument_count, 0);
  result.argument_register.assign(argument_count, std::string());

  // Whether each family is written on every path from the entry into each block. The
  // layout order of the blocks says nothing about the paths, so a write in one block
  // hides a later read only when every path to the read passes through that write. A
  // block the entry cannot reach keeps "all written" and contributes no argument reads.
  const std::size_t count = function.blocks.size();
  std::vector<std::vector<bool>> written_on_entry(count, std::vector<bool>(argument_count, true));
  if (count > 0) {
    written_on_entry[0].assign(argument_count, false);
  }
  std::vector<std::vector<std::size_t>> successors(count);
  for (std::size_t b = 0; b < count; ++b) {
    successors[b] = successor_blocks(function, b);
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t b = 0; b < count; ++b) {
      std::vector<bool> written = written_on_entry[b];
      walk_block(function.blocks[b], model, written, nullptr);
      for (const std::size_t next : successors[b]) {
        if (next == 0 || next >= count) {
          continue;  // the entry starts with nothing written, whatever reaches it
        }
        for (std::size_t index = 0; index < argument_count; ++index) {
          if (!written[index] && written_on_entry[next][index]) {
            written_on_entry[next][index] = false;
            changed = true;
          }
        }
      }
    }
  }
  for (std::size_t b = 0; b < count; ++b) {
    std::vector<bool> written = written_on_entry[b];
    walk_block(function.blocks[b], model, written, &result);
  }

  // Track return-register write widths along CFG paths, keeping integer and
  // floating-point/vector return families independent so unrelated writes in
  // other blocks or across register classes do not corrupt the inferred width.
  struct ReturnTrack {
    std::uint8_t max_written = 0;
    bool may_be_unwritten = false;

    bool operator==(const ReturnTrack&) const = default;
  };
  struct ReturnState {
    bool reached = false;
    ReturnTrack integer;
    ReturnTrack fp;

    bool operator==(const ReturnState&) const = default;
  };
  const auto step_return_state = [&model](const IrStatement& statement, ReturnState& state) {
    if (statement.op == IrOp::Return || statement.op == IrOp::Switch) {
      return;
    }
    if (statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty() &&
        width_of(model.return_aliases, statement.dest.reg).has_value()) {
      // A merge leaves the family at full width, but the value it carries is narrower:
      // the return is as wide as that value (al, ax, or a single-precision xmm0).
      std::uint8_t width =
          statement.merged_width != 0
              ? statement.merged_width
              : (statement.dest.width != 0 ? statement.dest.width : statement.width);
      // A write at a vector register's whole width (a packed move or
      // packed arithmetic, G08-T3 stages 3 and 4) makes a vector return;
      // any other wide write stays at the low half's 8 bytes.
      if (width > 8 && !is_vector_width(statement.dest.reg, width)) {
        width = 8;
      }
      if (width != 0) {
        ReturnTrack& track = is_fp_register(statement.dest.reg) ? state.fp : state.integer;
        if (statement.op == IrOp::CondAssign) {
          track.max_written = std::max(track.max_written, width);
        } else {
          track = ReturnTrack{width, false};
        }
      }
      return;
    }
    if (statement.op == IrOp::Call && statement.dest.kind != IrOperandKind::Register) {
      // An unresolved call may clobber both integer and floating-point return registers.
      state.integer = ReturnTrack{0, true};
      state.fp = ReturnTrack{0, true};
    }
  };

  std::vector<ReturnState> return_entry(count);
  if (count > 0) {
    return_entry[0] = ReturnState{true, ReturnTrack{0, true}, ReturnTrack{0, true}};
  }
  changed = true;
  while (changed) {
    changed = false;
    for (std::size_t b = 0; b < count; ++b) {
      if (!return_entry[b].reached) {
        continue;
      }
      ReturnState state = return_entry[b];
      for (const IrStatement& statement : function.blocks[b].statements) {
        step_return_state(statement, state);
      }
      for (const std::size_t next : successors[b]) {
        if (next >= count) {
          continue;
        }
        ReturnState& dst = return_entry[next];
        const ReturnState before = dst;
        if (!dst.reached) {
          dst = state;
        } else {
          dst.integer.max_written = std::max(dst.integer.max_written, state.integer.max_written);
          dst.integer.may_be_unwritten =
              dst.integer.may_be_unwritten || state.integer.may_be_unwritten;
          dst.fp.max_written = std::max(dst.fp.max_written, state.fp.max_written);
          dst.fp.may_be_unwritten = dst.fp.may_be_unwritten || state.fp.may_be_unwritten;
        }
        if (!(dst == before)) {
          changed = true;
        }
      }
    }
  }

  const auto record_return_width = [&result](const std::string& reg, std::uint8_t width) {
    // A return operand at a vector register's whole width is a vector
    // result by value (G08-T3 stage 4), read back whole; any other
    // wide return stays the seeded low half's 8 bytes.
    if (width > 8 && !is_vector_width(reg, width)) {
      width = 8;
    }
    if (width > result.widest_return_width) {
      result.widest_return_width = width;
    }
  };
  for (std::size_t b = 0; b < count; ++b) {
    if (!return_entry[b].reached) {
      continue;
    }
    ReturnState state = return_entry[b];
    for (const IrStatement& statement : function.blocks[b].statements) {
      if (statement.op == IrOp::Return) {
        if (statement.a.kind == IrOperandKind::Register) {
          result.has_value_return = true;
          const bool fp_ret = is_fp_register(statement.a.reg);
          if (fp_ret) {
            result.return_is_fp = true;
          }
          // The lifter spells the return operand as the full pointer register
          // (`rax`, `x0`), so its width says nothing about the source type. The
          // last write to that family along a path reaching the return is the
          // better signal (`mov eax, ...` returns 4 bytes); fall back to the
          // ABI's default width when a reaching path never wrote it, and to the
          // operand width for a register the ABI model does not know.
          const std::uint8_t operand_width = statement.a.width != 0 ? statement.a.width : 8;
          if (width_of(model.return_aliases, statement.a.reg).has_value()) {
            const ReturnTrack& track = fp_ret ? state.fp : state.integer;
            const std::uint8_t default_width = fp_ret ? operand_width : result.current_return_width;
            if (track.max_written != 0) {
              record_return_width(statement.a.reg, track.max_written);
            }
            if (track.may_be_unwritten) {
              record_return_width(statement.a.reg, default_width);
            }
          } else {
            record_return_width(statement.a.reg, operand_width);
          }
        } else if (statement.a.kind == IrOperandKind::None && !statement.unreachable) {
          // An unreachable return after a no-return call (G24-T3) is not a path that returns.
          result.has_bare_return = true;
        }
        continue;
      }
      step_return_state(statement, state);
    }
  }
  return result;
}

}  // namespace

void infer_signature(IrFunction& function, Architecture architecture, BinaryFormat format) {
  const AbiModel model = model_for(architecture, format);
  // x86-32 has no argument registers, so `arguments` is empty, but its return
  // register is still modelled. Only skip entirely when the architecture has
  // neither.
  if (model.arguments.empty() && model.return_aliases.empty()) {
    return;
  }

  const Scan result = scan(function, model);

  function.parameters.clear();
  for (std::size_t index = 0; index < model.arguments.size(); ++index) {
    // `argument_read` means "read before the first write", so a register that is
    // read and later written (like w0 in `add w0, w0, w1`) is still a parameter.
    if (!result.argument_read[index]) {
      continue;
    }
    IrParameter parameter;
    parameter.name = "a" + std::to_string(function.parameters.size());
    std::uint8_t width = result.argument_width[index] == 0 ? 8 : result.argument_width[index];
    // A library prototype can pass 3, 5, 6 or 7 bytes. A parameter has one of
    // the widths the IR knows, so it takes the next one up.
    if (width == 3) {
      width = 4;
    } else if (width > 4 && width < 8) {
      width = 8;
    }
    parameter.width = width;
    // Integer arguments name their family's 64-bit register; an XMM argument names the
    // XMM register it was read from.
    const std::string& read_as = result.argument_register[index];
    parameter.abi_register =
        is_fp_register(read_as) ? read_as : model.arguments[index].aliases.front().name;
    parameter.floating_point = is_fp_register(read_as);
    function.parameters.push_back(std::move(parameter));
  }

  function.return_width = result.has_value_return ? result.widest_return_width : 0;
  function.return_floating_point = result.has_value_return && result.return_is_fp;
  function.signature_inferred = true;

  function.add_note("signature_inferred", "signature inferred from " + model.convention_name +
                                              " register use, not debug info");
  if (result.wide_argument_read) {
    function.partial = true;
    function.add_note("wide_argument_read",
                      "a register is read wider than 8 bytes before it is written on a non-vector "
                      "register; it is not seeded whole");
  }
  if (result.has_value_return && result.has_bare_return) {
    function.add_note("return_paths_mixed",
                      "some return paths carry no value; return type is a guess");
  }
}

}  // namespace donkey
