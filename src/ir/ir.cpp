#include "donkey/ir/ir.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "donkey/ir/abi.h"
#include "donkey/ir/libc_models.h"
#include "donkey/ir/stack_delta.h"
#include "ir_internal.h"
#include "optimize.h"
#include "registers.h"

namespace donkey {
namespace {

bool valid_width(std::uint8_t width) {
  // Width 16 is a valid width (G08-T3 stage 1) for assign, load and store,
  // and for packed arithmetic with a lane width (stage 3); width 32 carries
  // the same kinds over two 128-bit lanes (stage 4). verify_ir rejects a
  // wide width for every other statement kind.
  return width == 1 || width == 2 || width == 4 || width == 8 || width == 16 || width == 32;
}

bool is_terminator(IrOp op) {
  return op == IrOp::Branch || op == IrOp::CondBranch || op == IrOp::Return || op == IrOp::Switch;
}

/// Exact logical complement of a condition, when one exists. Negative/Positive
/// are deliberately excluded: `!sign` is `>= 0`, not `> 0`.
const IrCondition* complement_of(IrCondition condition) {
  static const std::pair<IrCondition, IrCondition> kComplements[] = {
      {IrCondition::Equal, IrCondition::NotEqual},
      {IrCondition::UnsignedLess, IrCondition::UnsignedGreaterEqual},
      {IrCondition::UnsignedGreater, IrCondition::UnsignedLessEqual},
      {IrCondition::SignedLess, IrCondition::SignedGreaterEqual},
      {IrCondition::SignedGreater, IrCondition::SignedLessEqual},
      {IrCondition::Zero, IrCondition::NonZero},
      {IrCondition::Carry, IrCondition::NoCarry},
      {IrCondition::Parity, IrCondition::NoParity},
      {IrCondition::Overflow, IrCondition::NoOverflow},
  };
  for (const auto& [first, second] : kComplements) {
    if (condition == first) {
      return &second;
    }
    if (condition == second) {
      return &first;
    }
  }
  return nullptr;
}

const char* width_type(std::uint8_t width) {
  switch (width) {
    case 1:
      return "u8";
    case 2:
      return "u16";
    case 4:
      return "u32";
    case 8:
      return "u64";
    case 16:
      // The printer's vector type (G08-T3 stage 3): a 16-byte value.
      return "__m128";
    case 32:
      // The 256-bit vector type (G08-T3 stage 4).
      return "__m256";
    default:
      return "u64";
  }
}

/// The C type of a value `width` bytes wide: float or double for a floating-point value.
const char* value_type(std::uint8_t width, bool floating_point) {
  if (floating_point && width == 4) {
    return "float";
  }
  if (floating_point && width == 8) {
    return "double";
  }
  return width_type(width);
}

/// An exact hexadecimal floating-point literal for the bits of a float (width 4)
/// or double (width 8), such as 0x1.8p+1. NaN and infinity are spelled out with
/// their payload or sign. Nothing is rounded to decimal.
std::string hex_float_literal(std::uint64_t bits, std::uint8_t width) {
  const bool single = width == 4;
  const unsigned frac_bits = single ? 23U : 52U;
  const unsigned exp_bits = single ? 8U : 11U;
  const int bias = single ? 127 : 1023;
  const std::uint64_t frac = bits & ((1ULL << frac_bits) - 1U);
  const std::uint64_t exp = (bits >> frac_bits) & ((1ULL << exp_bits) - 1U);
  const bool negative = ((bits >> (frac_bits + exp_bits)) & 1U) != 0;
  const std::string sign = negative ? "-" : "";
  char buffer[64];
  if (exp == (1ULL << exp_bits) - 1U) {
    if (frac == 0) {
      return sign + "INF";
    }
    std::snprintf(buffer, sizeof(buffer), "NAN(0x%llx)", static_cast<unsigned long long>(frac));
    return sign + buffer;
  }
  // The fraction in hexadecimal, with its trailing zeros removed. The fraction is aligned
  // to whole hexadecimal digits first: a single-precision fraction has 23 bits, which is
  // printed as six digits (24 bits), so it is shifted left by one.
  const unsigned digits = (frac_bits + 3U) / 4U;
  const std::uint64_t aligned = frac << (digits * 4U - frac_bits);
  char hex[32];
  std::snprintf(hex, sizeof(hex), "%0*llx", static_cast<int>(digits),
                static_cast<unsigned long long>(aligned));
  std::string fraction = hex;
  while (!fraction.empty() && fraction.back() == '0') {
    fraction.pop_back();
  }
  const bool dot = !fraction.empty();
  if (exp == 0 && frac == 0) {
    return sign + "0x0p+0";
  }
  const long long power = exp == 0 ? 1 - bias : static_cast<long long>(exp) - bias;
  std::snprintf(buffer, sizeof(buffer), "p%+lld", power);
  return sign + (exp == 0 ? "0x0" : "0x1") + (dot ? "." : "") + fraction + buffer;
}

class Renderer {
 public:
  explicit Renderer(const IrFunction& function,
                    const std::map<std::uint64_t, std::string>* string_literals = nullptr)
      : function_(function), string_literals_(string_literals) {}

  /// The literal of a constant that is exactly a user-defined string's address, or null.
  const std::string* string_literal_of_constant(const IrOperand& value) const {
    if (string_literals_ == nullptr || value.kind != IrOperandKind::Constant) {
      return nullptr;
    }
    const auto found = string_literals_->find(value.constant);
    return found == string_literals_->end() ? nullptr : &found->second;
  }

  /// The literal for a `lea` source that is exactly a user-defined string's address, or null.
  /// Only a memory operand with no base or index is an address constant.
  const std::string* string_literal_for(const IrOperand& value) const {
    if (string_literals_ == nullptr || value.kind != IrOperandKind::Memory || !value.reg.empty() ||
        !value.index.empty()) {
      return nullptr;
    }
    const auto found = string_literals_->find(value.constant);
    return found == string_literals_->end() ? nullptr : &found->second;
  }

  std::string address_expression(const IrOperand& value) const {
    std::string out;
    bool wrote = false;
    if (!value.reg.empty() && value.reg != "rip") {
      out += value.reg;
      wrote = true;
    }
    if (!value.index.empty()) {
      if (wrote) {
        out += " + ";
      }
      out += value.index;
      if (value.scale != 1) {
        out += " * " + std::to_string(value.scale);
      }
      wrote = true;
    }
    const auto displacement = static_cast<std::int64_t>(value.constant);
    if (displacement != 0 || !wrote) {
      char buffer[32];
      if (displacement < 0) {
        std::snprintf(buffer, sizeof(buffer), "0x%llx",
                      static_cast<unsigned long long>(-displacement));
        out += wrote ? " - " : "-";
      } else {
        std::snprintf(buffer, sizeof(buffer), "0x%llx",
                      static_cast<unsigned long long>(displacement));
        if (wrote) {
          out += " + ";
        }
      }
      out += buffer;
    }
    return out;
  }

  /// A floating-point operand: a constant is an exact hexadecimal float, and a 4- or 8-byte
  /// memory operand loads as `float` / `double` rather than an integer bit pattern.
  std::string float_operand(const IrOperand& value, std::uint8_t width) const {
    if (value.kind == IrOperandKind::Constant) {
      return hex_float_literal(value.constant, width);
    }
    if (value.kind == IrOperandKind::Memory && (width == 4 || width == 8)) {
      return "*(" + std::string(width == 4 ? "float" : "double") + " *)(" +
             address_expression(value) + ")";
    }
    // A register read here is a floating-point value: the integer width cast of operand()
    // would misstate it, so the register is shown by name.
    return operand_text(value);
  }

  /// A destination: a write to a canonical register is shown by name, because its
  /// width is the write rule (a 4-byte write zero-extends).
  std::string destination(const IrOperand& value) const { return operand_text(value); }

  /// A value read. A read narrower than the 8-byte register it names shows its width,
  /// so that (u8)rax is not mistaken for all of rax.
  std::string operand(const IrOperand& value) const {
    std::string text = operand_text(value);
    if (value.kind == IrOperandKind::Register && value.width != 0 && value.width < 8 &&
        value.reg.rfind("var_", 0) != 0 && internal::register_family(value.reg) == value.reg) {
      return std::string("(") + width_type(value.width) + ")" + text;
    }
    return text;
  }

  /// A value read as a signed integer of its width, for a signed condition: `(i32)rsi`.
  /// Printing it unsigned would give the opposite answer for a negative value.
  std::string signed_operand(const IrOperand& value) const {
    const char* type = "i64";
    switch (value.width) {
      case 1:
        type = "i8";
        break;
      case 2:
        type = "i16";
        break;
      case 4:
        type = "i32";
        break;
      default:
        break;
    }
    if (value.kind == IrOperandKind::Constant) {
      const unsigned bits = (value.width >= 1 && value.width < 8) ? value.width * 8U : 64U;
      if ((value.constant >> (bits - 1)) == 0) {
        return operand_text(value);  // non-negative as a signed value: no cast needed
      }
    }
    return std::string("(") + type + ")" + operand_text(value);
  }

  std::string operand_text(const IrOperand& value) const {
    switch (value.kind) {
      case IrOperandKind::None:
        return "?";
      case IrOperandKind::Constant: {
        const std::uint64_t mask = (value.width >= 1 && value.width < 8)
                                       ? ((std::uint64_t{1} << (8U * value.width)) - 1U)
                                       : ~std::uint64_t{0};
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "0x%llx",
                      static_cast<unsigned long long>(value.constant & mask));
        return buffer;
      }
      case IrOperandKind::Register:
        // A register the user renamed (G12-T3) prints its user name; the register itself is
        // unchanged, as for a named frame slot.
        return value.name.empty() ? value.reg : value.name;
      case IrOperandKind::Block: {
        char buffer[32];
        const std::uint64_t address =
            value.block < function_.blocks.size() ? function_.blocks[value.block].address : 0;
        std::snprintf(buffer, sizeof(buffer), "loc_%llx", static_cast<unsigned long long>(address));
        return buffer;
      }
      case IrOperandKind::Memory: {
        if (!value.name.empty()) {
          return value.name;
        }
        if (value.index.empty()) {
          for (const IrPointerStruct& recovered : function_.pointer_structs) {
            if (recovered.base_register != value.reg) {
              continue;
            }
            for (const IrStructField& field : recovered.fields) {
              if (field.offset == static_cast<std::int64_t>(value.constant) &&
                  field.width == value.width) {
                if (!field.name.empty()) {
                  return recovered.parameter + "->" + field.name;
                }
                char buffer[96];
                std::snprintf(buffer, sizeof(buffer), "%s->f_%llx", recovered.parameter.c_str(),
                              static_cast<unsigned long long>(field.offset));
                return buffer;
              }
            }
          }
        }
        if (!function_.local_variables.empty()) {
          for (const auto& var : function_.local_variables) {
            if (var.base_reg == value.reg &&
                var.offset == static_cast<std::int64_t>(value.constant)) {
              if (!value.index.empty()) {
                return var.name + "[" + value.index + "]";
              }
              return var.name;
            }
          }
        }
        if (!value.reg.empty() && !value.index.empty() && value.constant == 0 &&
            value.scale == value.width && value.width != 0) {
          return "((" + std::string(width_type(value.width)) + " *)" + value.reg + ")[" +
                 value.index + "]";
        }
        std::string out = "*(";
        out += width_type(value.width);
        out += " *)(";
        out += address_expression(value);
        out += ")";
        return out;
      }
    }
    return "?";
  }

  /// The operand behind an unsigned cast, added only when it does not print with one already.
  std::string unsigned_operand(const IrOperand& value, const std::string& cast) const {
    const std::string text = operand(value);
    return text.rfind(cast, 0) == 0 ? text : cast + text;
  }

  /// Whether an explicit 4-bit AArch64 NZCV constant satisfies `condition`.
  static bool nzcv_condition_holds(std::uint64_t nzcv, IrCondition condition) noexcept {
    const bool n = (nzcv & 8U) != 0;
    const bool z = (nzcv & 4U) != 0;
    const bool c = (nzcv & 2U) != 0;
    const bool v = (nzcv & 1U) != 0;
    switch (condition) {
      case IrCondition::Equal:
      case IrCondition::Zero:
        return z;
      case IrCondition::NotEqual:
      case IrCondition::NonZero:
        return !z;
      case IrCondition::UnsignedLess:
        return !c;
      case IrCondition::UnsignedGreaterEqual:
        return c;
      case IrCondition::UnsignedGreater:
        return c && !z;
      case IrCondition::UnsignedLessEqual:
        return !c || z;
      case IrCondition::SignedLess:
        return n != v;
      case IrCondition::SignedGreaterEqual:
        return n == v;
      case IrCondition::SignedGreater:
        return !z && n == v;
      case IrCondition::SignedLessEqual:
        return z || n != v;
      case IrCondition::Negative:
        return n;
      case IrCondition::Positive:
        return !n;
      case IrCondition::Overflow:
        return v;
      case IrCondition::NoOverflow:
        return !v;
      case IrCondition::Carry:
        return c;
      case IrCondition::NoCarry:
        return !c;
      case IrCondition::Parity:
      case IrCondition::NoParity:
      case IrCondition::None:
        return false;
    }
    return false;
  }

  /// Exact NaN-aware ISO C expression for a condition over `FCompare(a, b)`.
  std::optional<std::string> float_compare_condition(const IrStatement& producer,
                                                     IrCondition condition_kind) const {
    const std::string a = float_operand(producer.a, producer.width);
    const std::string b = float_operand(producer.b, producer.width);
    if (producer.float_model == IrFloatModel::X86) {
      switch (condition_kind) {
        case IrCondition::Equal:
        case IrCondition::Zero:
        case IrCondition::SignedLessEqual:
          return "!(" + a + " < " + b + ") && !(" + a + " > " + b + ")";
        case IrCondition::NotEqual:
        case IrCondition::NonZero:
        case IrCondition::SignedGreater:
          return "(" + a + " < " + b + ") || (" + a + " > " + b + ")";
        case IrCondition::UnsignedLess:
        case IrCondition::Carry:
          return "!(" + a + " >= " + b + ")";
        case IrCondition::UnsignedGreaterEqual:
        case IrCondition::NoCarry:
          return a + " >= " + b;
        case IrCondition::UnsignedGreater:
          return a + " > " + b;
        case IrCondition::UnsignedLessEqual:
          return "!(" + a + " > " + b + ")";
        case IrCondition::Parity:
          return "(" + a + " != " + a + ") || (" + b + " != " + b + ")";
        case IrCondition::NoParity:
          return "(" + a + " == " + a + ") && (" + b + " == " + b + ")";
        case IrCondition::SignedLess:
        case IrCondition::Negative:
        case IrCondition::Overflow:
          return std::string("0");
        case IrCondition::SignedGreaterEqual:
        case IrCondition::Positive:
        case IrCondition::NoOverflow:
          return std::string("1");
        case IrCondition::None:
          return std::nullopt;
      }
      return std::nullopt;
    }
    // AArch64 fcmp: unordered=0011, equal=0110, less=1000, greater=0010.
    switch (condition_kind) {
      case IrCondition::Equal:
      case IrCondition::Zero:
        return a + " == " + b;
      case IrCondition::NotEqual:
      case IrCondition::NonZero:
        return a + " != " + b;
      case IrCondition::UnsignedLess:
      case IrCondition::NoCarry:
      case IrCondition::Negative:
        return a + " < " + b;
      case IrCondition::UnsignedGreaterEqual:
      case IrCondition::Carry:
      case IrCondition::Positive:
        return "!(" + a + " < " + b + ")";
      case IrCondition::UnsignedGreater:
        return "!(" + a + " <= " + b + ")";
      case IrCondition::UnsignedLessEqual:
        return a + " <= " + b;
      case IrCondition::SignedLess:
        return "!(" + a + " >= " + b + ")";
      case IrCondition::SignedGreaterEqual:
        return a + " >= " + b;
      case IrCondition::SignedGreater:
        return a + " > " + b;
      case IrCondition::SignedLessEqual:
        return "!(" + a + " > " + b + ")";
      case IrCondition::Overflow:
        return "(" + a + " != " + a + ") || (" + b + " != " + b + ")";
      case IrCondition::NoOverflow:
        return "(" + a + " == " + a + ") && (" + b + " == " + b + ")";
      case IrCondition::Parity:
      case IrCondition::NoParity:
      case IrCondition::None:
        return std::nullopt;
    }
    return std::nullopt;
  }

  /// Exact C expression for an AArch64 NZCV condition over `a - b` (`!is_add`) or `a + b`
  /// (`is_add`).
  std::optional<std::string> nzcv_arith_condition(bool is_add, const IrStatement& producer,
                                                  IrCondition condition_kind) const {
    const unsigned width = producer.a.width == 1 || producer.a.width == 2 || producer.a.width == 4
                               ? producer.a.width
                               : 8;
    const std::string bits = std::to_string(width * 8U);
    const std::string ucast = "(u" + bits + ")";
    const std::string icast = "(i" + bits + ")";
    const std::string ua = unsigned_operand(producer.a, ucast);
    const std::string ub = unsigned_operand(producer.b, ucast);

    if (!is_add) {
      switch (condition_kind) {
        case IrCondition::Equal:
        case IrCondition::Zero:
          return operand(producer.a) + " == " + operand(producer.b);
        case IrCondition::NotEqual:
        case IrCondition::NonZero:
          return operand(producer.a) + " != " + operand(producer.b);
        case IrCondition::UnsignedLess:
        case IrCondition::NoCarry:
          return operand(producer.a) + " < " + operand(producer.b);
        case IrCondition::UnsignedGreaterEqual:
        case IrCondition::Carry:
          return operand(producer.a) + " >= " + operand(producer.b);
        case IrCondition::UnsignedGreater:
          return operand(producer.a) + " > " + operand(producer.b);
        case IrCondition::UnsignedLessEqual:
          return operand(producer.a) + " <= " + operand(producer.b);
        case IrCondition::SignedLess:
        case IrCondition::SignedGreaterEqual:
        case IrCondition::SignedGreater:
        case IrCondition::SignedLessEqual:
          return signed_operand(producer.a) + " " + ir_condition_operator(condition_kind) + " " +
                 signed_operand(producer.b);
        case IrCondition::Negative:
        case IrCondition::Positive:
          return icast + "(" + ua + " - " + ub + ") " + ir_condition_operator(condition_kind) +
                 " 0";
        case IrCondition::Overflow:
        case IrCondition::NoOverflow:
          return icast + "((" + ua + " ^ " + ub + ") & (" + ua + " ^ (" + ua + " - " + ub + "))) " +
                 (condition_kind == IrCondition::Overflow ? "<" : ">=") + " 0";
        case IrCondition::Parity:
        case IrCondition::NoParity:
        case IrCondition::None:
          return std::nullopt;
      }
      return std::nullopt;
    }

    // Addition (adds / cmn / ccmn): N, Z, C, V of `ua + ub` modulo 2^(bits).
    const std::string sum = ucast + "(" + ua + " + " + ub + ")";
    const std::string ovf = "(~(" + ua + " ^ " + ub + ") & (" + ua + " ^ " + sum + "))";
    switch (condition_kind) {
      case IrCondition::Equal:
      case IrCondition::Zero:
        return sum + " == 0";
      case IrCondition::NotEqual:
      case IrCondition::NonZero:
        return sum + " != 0";
      case IrCondition::Carry:
      case IrCondition::UnsignedGreaterEqual:
        return sum + " < " + ua;
      case IrCondition::NoCarry:
      case IrCondition::UnsignedLess:
        return sum + " >= " + ua;
      case IrCondition::UnsignedGreater:
        return "(" + sum + " < " + ua + ") && (" + sum + " != 0)";
      case IrCondition::UnsignedLessEqual:
        return "(" + sum + " >= " + ua + ") || (" + sum + " == 0)";
      case IrCondition::Negative:
        return icast + sum + " < 0";
      case IrCondition::Positive:
        return icast + sum + " >= 0";
      case IrCondition::Overflow:
        return icast + ovf + " < 0";
      case IrCondition::NoOverflow:
        return icast + ovf + " >= 0";
      case IrCondition::SignedLess:
        return icast + "(" + sum + " ^ " + ovf + ") < 0";
      case IrCondition::SignedGreaterEqual:
        return icast + "(" + sum + " ^ " + ovf + ") >= 0";
      case IrCondition::SignedGreater:
        return "(" + sum + " != 0) && (" + icast + "(" + sum + " ^ " + ovf + ") >= 0)";
      case IrCondition::SignedLessEqual:
        return "(" + sum + " == 0) || (" + icast + "(" + sum + " ^ " + ovf + ") < 0)";
      case IrCondition::Parity:
      case IrCondition::NoParity:
      case IrCondition::None:
        return std::nullopt;
    }
    return std::nullopt;
  }

  /// Resolve a condition against a flag producer at `producer_index` in `block` (or a standalone
  /// `previous` pointer when `block == nullptr`), tracking registers/memory written between the
  /// producer and the consuming branch/select.
  std::optional<std::string> condition_from_producer(
      const IrStatement* previous, IrCondition condition_kind, bool negate, const IrBlock* block,
      std::size_t producer_index, const std::vector<std::string>& written_after,
      bool memory_written_after, unsigned depth, bool aarch64_context = false) const {
    if (previous == nullptr || depth > 8) {
      return std::nullopt;
    }
    bool wrap = false;
    if (negate) {
      if (const IrCondition* complement = complement_of(condition_kind); complement != nullptr) {
        condition_kind = *complement;
      } else {
        wrap = true;
      }
    }
    auto finish = [&](std::string expr) -> std::string { return wrap ? "!(" + expr + ")" : expr; };
    const bool is_signed = condition_kind == IrCondition::SignedLess ||
                           condition_kind == IrCondition::SignedGreaterEqual ||
                           condition_kind == IrCondition::SignedGreater ||
                           condition_kind == IrCondition::SignedLessEqual ||
                           condition_kind == IrCondition::Negative ||
                           condition_kind == IrCondition::Positive;
    if (previous->op == IrOp::FCompare) {
      auto expr = float_compare_condition(*previous, condition_kind);
      return expr ? std::optional<std::string>(finish(std::move(*expr))) : std::nullopt;
    }
    if (previous->op == IrOp::AddCarryFlags) {
      if (block == nullptr || producer_index == 0) {
        return std::nullopt;
      }
      // `adcs`/`sbcs` reads carry-in from the preceding flag writer and writes `dest` before the
      // consuming branch executes, so `previous->dest` is also clobbered for any operand read at
      // the branch.
      std::vector<std::string> written = written_after;
      bool mem_written = memory_written_after;
      if (previous->dest.kind == IrOperandKind::Register) {
        written.push_back(internal::register_family(previous->dest.reg));
      }
      for (const IrOperand* op : {&previous->a, &previous->b}) {
        if (op->kind == IrOperandKind::Memory && mem_written) {
          return std::nullopt;
        }
        const std::string families[] = {internal::register_family(op->reg),
                                        internal::register_family(op->index)};
        for (const std::string& family : families) {
          if (!family.empty() &&
              std::find(written.begin(), written.end(), family) != written.end()) {
            return std::nullopt;
          }
        }
      }
      std::optional<std::size_t> prior;
      for (std::size_t i = producer_index; i-- > 0;) {
        const IrStatement& cand = block->statements[i];
        if (cand.op == IrOp::Compare || cand.op == IrOp::Test || cand.op == IrOp::FCompare ||
            cand.op == IrOp::CondCompare || cand.op == IrOp::CondCompareAdd ||
            cand.op == IrOp::AddCarryFlags) {
          std::vector<std::string> check_written = written;
          if (cand.op == IrOp::AddCarryFlags && cand.dest.kind == IrOperandKind::Register) {
            check_written.push_back(internal::register_family(cand.dest.reg));
          }
          bool clobbered = false;
          for (const IrOperand* op : {&cand.a, &cand.b}) {
            if (op->kind == IrOperandKind::Memory && mem_written) {
              clobbered = true;
              break;
            }
            const std::string families[] = {internal::register_family(op->reg),
                                            internal::register_family(op->index)};
            for (const std::string& family : families) {
              if (!family.empty() && std::find(check_written.begin(), check_written.end(),
                                               family) != check_written.end()) {
                clobbered = true;
                break;
              }
            }
            if (clobbered) {
              break;
            }
          }
          if (!clobbered) {
            prior = i;
          }
          break;
        }
        if (cand.op == IrOp::Store) {
          mem_written = true;
        }
        if (cand.dest.kind == IrOperandKind::Register) {
          written.push_back(internal::register_family(cand.dest.reg));
        }
        for (const std::string& name : cand.call_writes) {
          written.push_back(internal::register_family(name));
        }
        if (cand.op == IrOp::Call || cand.op == IrOp::Unsupported ||
            ((cand.op == IrOp::AddCarry || cand.op == IrOp::SubBorrow) && cand.writes_flags)) {
          break;
        }
      }
      if (!prior) {
        return std::nullopt;
      }
      auto prev_carry = condition_from_producer(&block->statements[*prior], IrCondition::Carry,
                                                /*negate=*/false, block, *prior, written,
                                                mem_written, depth + 1, /*aarch64_context=*/true);
      if (!prev_carry) {
        return std::nullopt;
      }
      const unsigned width =
          previous->a.width == 1 || previous->a.width == 2 || previous->a.width == 4
              ? previous->a.width
              : 8;
      const std::string bits = std::to_string(width * 8U);
      const std::string ucast = "(u" + bits + ")";
      const std::string icast = "(i" + bits + ")";
      const std::string ua = unsigned_operand(previous->a, ucast);
      const std::string ub = unsigned_operand(previous->b, ucast);
      const std::string cin = ucast + "((" + *prev_carry + ") ? 1 : 0)";
      const std::string partial = ucast + "(" + ua + " + " + ub + ")";
      const std::string sum = ucast + "(" + partial + " + " + cin + ")";
      const std::string carry_expr =
          "((" + partial + " < " + ua + ") || (" + sum + " < " + partial + "))";
      const std::string nocarry_expr =
          "((" + partial + " >= " + ua + ") && (" + sum + " >= " + partial + "))";
      const std::string ovf = "(~(" + ua + " ^ " + ub + ") & (" + ua + " ^ " + sum + "))";
      switch (condition_kind) {
        case IrCondition::Equal:
        case IrCondition::Zero:
          return finish(sum + " == 0");
        case IrCondition::NotEqual:
        case IrCondition::NonZero:
          return finish(sum + " != 0");
        case IrCondition::Carry:
        case IrCondition::UnsignedGreaterEqual:
          return finish(carry_expr);
        case IrCondition::NoCarry:
        case IrCondition::UnsignedLess:
          return finish(nocarry_expr);
        case IrCondition::UnsignedGreater:
          return finish(carry_expr + " && (" + sum + " != 0)");
        case IrCondition::UnsignedLessEqual:
          return finish(nocarry_expr + " || (" + sum + " == 0)");
        case IrCondition::Negative:
          return finish(icast + sum + " < 0");
        case IrCondition::Positive:
          return finish(icast + sum + " >= 0");
        case IrCondition::Overflow:
          return finish(icast + ovf + " < 0");
        case IrCondition::NoOverflow:
          return finish(icast + ovf + " >= 0");
        case IrCondition::SignedLess:
          return finish(icast + "(" + sum + " ^ " + ovf + ") < 0");
        case IrCondition::SignedGreaterEqual:
          return finish(icast + "(" + sum + " ^ " + ovf + ") >= 0");
        case IrCondition::SignedGreater:
          return finish("(" + sum + " != 0) && (" + icast + "(" + sum + " ^ " + ovf + ") >= 0)");
        case IrCondition::SignedLessEqual:
          return finish("(" + sum + " == 0) || (" + icast + "(" + sum + " ^ " + ovf + ") < 0)");
        case IrCondition::Parity:
        case IrCondition::NoParity:
        case IrCondition::None:
          return std::nullopt;
      }
      return std::nullopt;
    }
    if (previous->op == IrOp::CondCompare || previous->op == IrOp::CondCompareAdd) {
      const bool is_add = previous->op == IrOp::CondCompareAdd;
      auto rhs = nzcv_arith_condition(is_add, *previous, condition_kind);
      if (!rhs) {
        return std::nullopt;
      }
      if (previous->condition == IrCondition::None) {
        return finish(std::move(*rhs));
      }
      if (block == nullptr || producer_index == 0) {
        return std::nullopt;
      }
      // Walk backward from `producer_index` inside `block`, extending `written_after` and
      // `memory_written_after` so any clobber between the prior compare and the final branch
      // rejects reusing stale operands.
      std::vector<std::string> written = written_after;
      bool mem_written = memory_written_after;
      std::optional<std::size_t> prior;
      for (std::size_t i = producer_index; i-- > 0;) {
        const IrStatement& cand = block->statements[i];
        if (cand.op == IrOp::Compare || cand.op == IrOp::Test || cand.op == IrOp::FCompare ||
            cand.op == IrOp::CondCompare || cand.op == IrOp::CondCompareAdd ||
            cand.op == IrOp::AddCarryFlags) {
          std::vector<std::string> check_written = written;
          if (cand.op == IrOp::AddCarryFlags && cand.dest.kind == IrOperandKind::Register) {
            check_written.push_back(internal::register_family(cand.dest.reg));
          }
          bool clobbered = false;
          for (const IrOperand* op : {&cand.a, &cand.b}) {
            if (op->kind == IrOperandKind::Memory && mem_written) {
              clobbered = true;
              break;
            }
            const std::string families[] = {internal::register_family(op->reg),
                                            internal::register_family(op->index)};
            for (const std::string& family : families) {
              if (!family.empty() && std::find(check_written.begin(), check_written.end(),
                                               family) != check_written.end()) {
                clobbered = true;
                break;
              }
            }
            if (clobbered) {
              break;
            }
          }
          if (!clobbered) {
            prior = i;
          }
          break;
        }
        if (cand.op == IrOp::Store) {
          mem_written = true;
        }
        if (cand.dest.kind == IrOperandKind::Register) {
          written.push_back(internal::register_family(cand.dest.reg));
        }
        for (const std::string& name : cand.call_writes) {
          written.push_back(internal::register_family(name));
        }
        if (cand.op == IrOp::Call || cand.op == IrOp::Unsupported ||
            ((cand.op == IrOp::AddCarry || cand.op == IrOp::SubBorrow) && cand.writes_flags)) {
          break;
        }
      }
      if (!prior) {
        return std::nullopt;
      }
      const bool fallback = nzcv_condition_holds(previous->c.constant, condition_kind);
      auto lhs = condition_from_producer(&block->statements[*prior], previous->condition,
                                         /*negate=*/fallback, block, *prior, written, mem_written,
                                         depth + 1, /*aarch64_context=*/true);
      if (!lhs) {
        return std::nullopt;
      }
      std::string combined =
          fallback ? ("(" + *lhs + ") || (" + *rhs + ")") : ("(" + *lhs + ") && (" + *rhs + ")");
      return finish(std::move(combined));
    }
    if (previous->op == IrOp::Compare &&
        (condition_kind == IrCondition::Overflow || condition_kind == IrCondition::NoOverflow)) {
      const unsigned width =
          previous->a.width == 1 || previous->a.width == 2 || previous->a.width == 4
              ? previous->a.width
              : 8;
      const std::string cast = "(u" + std::to_string(width * 8U) + ")";
      const std::string a = unsigned_operand(previous->a, cast);
      const std::string b = unsigned_operand(previous->b, cast);
      return finish("(i" + std::to_string(width * 8U) + ")((" + a + " ^ " + b + ") & (" + a +
                    " ^ (" + a + " - " + b + "))) " +
                    (condition_kind == IrCondition::Overflow ? "<" : ">=") + " 0");
    }
    if (previous->op == IrOp::Compare &&
        (condition_kind == IrCondition::Negative || condition_kind == IrCondition::Positive)) {
      const unsigned width =
          previous->a.width == 1 || previous->a.width == 2 || previous->a.width == 4
              ? previous->a.width
              : 8;
      const std::string bits = std::to_string(width * 8U);
      return finish("(i" + bits + ")(" + unsigned_operand(previous->a, "(u" + bits + ")") + " - " +
                    unsigned_operand(previous->b, "(u" + bits + ")") + ") " +
                    ir_condition_operator(condition_kind) + " 0");
    }
    if (previous->op == IrOp::Compare &&
        (condition_kind == IrCondition::Carry || condition_kind == IrCondition::NoCarry)) {
      if (aarch64_context) {
        return finish(operand(previous->a) +
                      (condition_kind == IrCondition::Carry ? " >= " : " < ") +
                      operand(previous->b));
      }
      return std::nullopt;
    }
    if (previous->op == IrOp::Compare &&
        (condition_kind == IrCondition::Parity || condition_kind == IrCondition::NoParity)) {
      return std::nullopt;
    }
    if (previous->op == IrOp::Compare && is_signed) {
      return finish(signed_operand(previous->a) + " " + ir_condition_operator(condition_kind) +
                    " " + signed_operand(previous->b));
    }
    if (previous->op == IrOp::Test) {
      if (condition_kind == IrCondition::Carry || condition_kind == IrCondition::Overflow) {
        return finish("0");
      }
      if (condition_kind == IrCondition::NoCarry || condition_kind == IrCondition::NoOverflow) {
        return finish("1");
      }
      if (aarch64_context && (condition_kind == IrCondition::UnsignedLess ||
                              condition_kind == IrCondition::UnsignedLessEqual)) {
        return finish("1");
      }
      if (aarch64_context && (condition_kind == IrCondition::UnsignedGreater ||
                              condition_kind == IrCondition::UnsignedGreaterEqual)) {
        return finish("0");
      }
      if (condition_kind == IrCondition::Parity || condition_kind == IrCondition::NoParity) {
        return std::nullopt;
      }
      if (is_signed) {
        return finish("(" + signed_operand(previous->a) + " & " + signed_operand(previous->b) +
                      ") " + ir_condition_operator(condition_kind) + " 0");
      }
      return finish("(" + operand(previous->a) + " & " + operand(previous->b) + ") " +
                    ir_condition_operator(condition_kind) + " 0");
    }
    if (previous->op == IrOp::Compare) {
      return finish(operand(previous->a) + " " + ir_condition_operator(condition_kind) + " " +
                    operand(previous->b));
    }
    return std::nullopt;
  }

  /// The condition of a conditional branch. A compare/test/fcompare/ccmp statement
  /// before the branch supplies the operands; otherwise only the condition
  /// kind is known. `negate` selects an exactly complementary condition when one
  /// exists (`==` becomes `!=`); otherwise the whole condition is wrapped.
  std::string condition(const IrStatement& statement, const IrStatement* previous,
                        bool negate = false, const IrBlock* block = nullptr,
                        std::size_t index = 0) const {
    // A condition the lifter proved constant (flags after a logical test).
    if (statement.text == "always" || statement.text == "never") {
      return (statement.text == "always") != negate ? "1" : "0";
    }
    if (statement.condition != IrCondition::None && previous != nullptr) {
      std::size_t producer_index = 0;
      std::vector<std::string> written_after;
      bool mem_written_after = false;
      const IrBlock* use_block = nullptr;
      if (block != nullptr && index <= block->statements.size()) {
        for (std::size_t i = index; i-- > 0;) {
          if (&block->statements[i] == previous) {
            producer_index = i;
            use_block = block;
            break;
          }
          const IrStatement& mid = block->statements[i];
          if (mid.op == IrOp::Store) {
            mem_written_after = true;
          }
          if (mid.dest.kind == IrOperandKind::Register) {
            written_after.push_back(internal::register_family(mid.dest.reg));
          }
          for (const std::string& name : mid.call_writes) {
            written_after.push_back(internal::register_family(name));
          }
        }
      }
      if (auto resolved =
              condition_from_producer(previous, statement.condition, negate, use_block,
                                      producer_index, written_after, mem_written_after, 0)) {
        return *resolved;
      }
    }
    IrCondition condition_kind = statement.condition;
    bool wrap = false;
    if (negate) {
      if (const IrCondition* complement = complement_of(condition_kind); complement != nullptr) {
        condition_kind = *complement;
      } else {
        wrap = true;
      }
    }
    std::string text;
    if (condition_kind != IrCondition::None) {
      text = "flags " + std::string(ir_condition_operator(condition_kind));
    } else {
      text = operand(statement.a);
    }
    if (wrap) {
      text = "!(" + text + ")";
    }
    return text;
  }

  std::string statement(const IrStatement& statement, const IrStatement* previous,
                        const IrBlock* block = nullptr, std::size_t index = 0) const {
    switch (statement.op) {
      case IrOp::Nop:
        return "";
      case IrOp::Assign:
        if (statement.text == "float") {
          return destination(statement.dest) + " = " + float_operand(statement.a, statement.width) +
                 ";";
        }
        // A pointer-sized constant that is exactly a user-defined string's address is that string
        // (G12-T2): a `mov` of an absolute address, as a non-PIE build loads a string.
        if (statement.a.kind == IrOperandKind::Constant &&
            (statement.a.width == 4 || statement.a.width == 8)) {
          if (const std::string* literal = string_literal_of_constant(statement.a)) {
            return destination(statement.dest) + " = (u64)(" + *literal + ");";
          }
        }
        return destination(statement.dest) + " = " + operand(statement.a) + ";";
      case IrOp::Add:
      case IrOp::Sub:
      case IrOp::Mul:
      case IrOp::And:
      case IrOp::Or:
      case IrOp::Xor:
      case IrOp::Shl:
      case IrOp::Shr:
      case IrOp::Sar: {
        // A width-16 packed integer add/subtract (G08-T3 stage 3) prints as
        // the intrinsic it lifts from, at its lane width.
        if ((statement.op == IrOp::Add || statement.op == IrOp::Sub) &&
            (statement.width == 16 || statement.width == 32) &&
            (statement.lane_width == 1 || statement.lane_width == 2 || statement.lane_width == 4 ||
             statement.lane_width == 8)) {
          return destination(statement.dest) + " = " +
                 (statement.op == IrOp::Add ? "v_add_epi" : "v_sub_epi") +
                 std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
                 operand(statement.a) + ", " + operand(statement.b) + ");";
        }
        // A width-16/32 packed low multiply (pmullw/pmulld, G08-T2
        // remainder) keeps the low bits of each lane product, at lane
        // widths 2 and 4 only.
        if (statement.op == IrOp::Mul && (statement.width == 16 || statement.width == 32) &&
            (statement.lane_width == 2 || statement.lane_width == 4)) {
          return destination(statement.dest) + " = v_mullo_epi" +
                 std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
                 operand(statement.a) + ", " + operand(statement.b) + ");";
        }
        const char* symbol = "?";
        switch (statement.op) {
          case IrOp::Add:
            symbol = "+";
            break;
          case IrOp::Sub:
            symbol = "-";
            break;
          case IrOp::Mul:
            symbol = "*";
            break;
          case IrOp::And:
            symbol = "&";
            break;
          case IrOp::Or:
            symbol = "|";
            break;
          case IrOp::Xor:
            symbol = "^";
            break;
          case IrOp::Shl:
            symbol = "<<";
            break;
          case IrOp::Shr:
            symbol = ">>";
            break;
          case IrOp::Sar:
            symbol = ">>";
            break;
          default:
            break;
        }
        // The CPU masks a variable shift count: to 5 bits, or 6 for 8-byte
        // operands. A C count at or above the operand's width is undefined.
        // Constant counts were masked when lifted.
        const bool shift =
            statement.op == IrOp::Shl || statement.op == IrOp::Shr || statement.op == IrOp::Sar;
        std::string count = operand(statement.b);
        if (shift && statement.width >= 1 && statement.width <= 8 &&
            statement.b.kind != IrOperandKind::Constant) {
          count = "(" + count + (statement.width == 8 ? " & 0x3f)" : " & 0x1f)");
        }
        if (statement.op == IrOp::Sar && statement.width >= 1 && statement.width <= 8) {
          // The shift copies the sign bit, so its operand is signed; the result is written back at
          // its own width, without the sign extension C would give a wider register.
          const std::string bits = std::to_string(static_cast<unsigned>(statement.width) * 8U);
          return destination(statement.dest) + " = (u" + bits + ")(" + signed_operand(statement.a) +
                 " >> " + count + ");";
        }
        return destination(statement.dest) + " = " + operand(statement.a) + " " + symbol + " " +
               count + ";";
      }
      case IrOp::SaturatingAddSigned:
      case IrOp::SaturatingAddUnsigned:
      case IrOp::SaturatingSubSigned:
      case IrOp::SaturatingSubUnsigned:
        // Whole-value packed saturating arithmetic (G08-T2 remainder) prints
        // as the intrinsic it lifts from, at its lane width: `epi` lanes
        // clamp signed, `epu` lanes unsigned.
        return destination(statement.dest) + " = " +
               ((statement.op == IrOp::SaturatingAddSigned ||
                 statement.op == IrOp::SaturatingAddUnsigned)
                    ? "v_adds_"
                    : "v_subs_") +
               ((statement.op == IrOp::SaturatingAddUnsigned ||
                 statement.op == IrOp::SaturatingSubUnsigned)
                    ? "epu"
                    : "epi") +
               std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
               operand(statement.a) + ", " + operand(statement.b) + ");";
      case IrOp::MultiplyUnsignedDwords:
        // pmuludq widens even 32-bit lanes to 64-bit products.
        return destination(statement.dest) + " = v_mul_epu32(" + operand(statement.a) + ", " +
               operand(statement.b) + ");";
      case IrOp::CompareEqualMask:
        // pcmpeqb/w/d compare lanes to an all-ones mask.
        return destination(statement.dest) + " = v_cmpeq_epi" +
               std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
               operand(statement.a) + ", " + operand(statement.b) + ");";
      case IrOp::PackedShiftLeft:
      case IrOp::PackedShiftRightLogical:
      case IrOp::PackedShiftRightArithmetic:
        // psll*/psrl*/psra* shift each lane by the count operand (a
        // register count or an immediate), at its lane width.
        return destination(statement.dest) + " = " +
               (statement.op == IrOp::PackedShiftLeft           ? "v_sll_epi"
                : statement.op == IrOp::PackedShiftRightLogical ? "v_srl_epi"
                                                                : "v_sra_epi") +
               std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
               operand(statement.a) + ", " + operand(statement.b) + ");";
      case IrOp::PackedByteShiftLeft:
      case IrOp::PackedByteShiftRightLogical:
        // pslldq/psrldq shift the whole 128-bit lane by a byte count.
        return destination(statement.dest) + " = " +
               (statement.op == IrOp::PackedByteShiftLeft ? "v_sll_si128(" : "v_srl_si128(") +
               operand(statement.a) + ", " + operand(statement.b) + ");";
      case IrOp::PackedShuffleBytes:
        // pshufb shuffles bytes of `a` by the indices in `b`.
        return destination(statement.dest) + " = v_shuffle_epi8(" + operand(statement.a) + ", " +
               operand(statement.b) + ");";
      case IrOp::AndNot:
        // pandn/vpandn combine the complement of `a` with `b`.
        return destination(statement.dest) + " = ~" + operand(statement.a) + " & " +
               operand(statement.b) + ";";
      case IrOp::MultiplyHighSigned:
      case IrOp::MultiplyHighUnsigned:
        // pmulhw/pmulhuw keep the high half of each 16-bit product.
        return destination(statement.dest) + " = " +
               (statement.op == IrOp::MultiplyHighSigned ? "v_mulhi_epi16(" : "v_mulhi_epu16(") +
               operand(statement.a) + ", " + operand(statement.b) + ");";
      case IrOp::MultiplyAddAdjacent:
        // pmaddwd sums the products of adjacent signed 16-bit lanes.
        return destination(statement.dest) + " = v_madd_epi16(" + operand(statement.a) + ", " +
               operand(statement.b) + ");";
      case IrOp::PackedHorizontalAdd:
      case IrOp::PackedHorizontalSub:
        // phadd*/phsub* pair adjacent lanes within each operand's 128-bit lane.
        return destination(statement.dest) + " = " +
               (statement.op == IrOp::PackedHorizontalAdd ? "v_hadd_epi" : "v_hsub_epi") +
               std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
               operand(statement.a) + ", " + operand(statement.b) + ");";
      case IrOp::PackedShuffleDwords:
        // pshufd selects 32-bit lanes of `a` by the 8-bit immediate in `b`.
        return destination(statement.dest) + " = v_shuffle_epi32(" + operand(statement.a) + ", " +
               operand(statement.b) + ");";
      case IrOp::PackedUnpackLow:
      case IrOp::PackedUnpackHigh:
        // punpckl*/punpckh* interleave the low or high 64-bit halves of `a` and `b`.
        return destination(statement.dest) + " = " +
               (statement.op == IrOp::PackedUnpackLow ? "v_unpacklo_epi" : "v_unpackhi_epi") +
               std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
               operand(statement.a) + ", " + operand(statement.b) + ");";
      case IrOp::PackedShuffleLowWords:
        return destination(statement.dest) + " = v_shufflelo_epi16(" + operand(statement.a) + ", " +
               operand(statement.b) + ");";
      case IrOp::PackedShuffleHighWords:
        return destination(statement.dest) + " = v_shufflehi_epi16(" + operand(statement.a) + ", " +
               operand(statement.b) + ");";
      case IrOp::PackedShuffleTwo:
        return destination(statement.dest) + " = " +
               (statement.lane_width == 4 ? "v_shuffle_ps(" : "v_shuffle_pd(") +
               operand(statement.a) + ", " + operand(statement.b) + ", " + operand(statement.c) +
               ");";
      case IrOp::PackedBroadcast:
        return destination(statement.dest) + " = v_broadcast_epi" +
               std::to_string(static_cast<unsigned>(statement.lane_width) * 8U) + "(" +
               operand(statement.a) + ");";
      case IrOp::ZeroExtend:
        return destination(statement.dest) + " = (" + width_type(statement.dest.width) + ")" +
               operand(statement.a) + ";";
      case IrOp::SignExtend: {
        const std::string bits = std::to_string(static_cast<unsigned>(statement.dest.width) * 8U);
        const std::string ext = "(s" + bits + ")" + signed_operand(statement.a);
        if (statement.dest.width >= 1 && statement.dest.width < 8) {
          return destination(statement.dest) + " = (" + width_type(statement.dest.width) + ")" +
                 ext + ";";
        }
        return destination(statement.dest) + " = " + ext + ";";
      }
      case IrOp::Lea: {
        const char* cast = (statement.dest.width >= 1 && statement.dest.width <= 8)
                               ? width_type(statement.dest.width)
                               : "u64";
        if (const std::string* literal = string_literal_for(statement.a)) {
          return destination(statement.dest) + " = (" + std::string(cast) + ")(" + *literal + ");";
        }
        return destination(statement.dest) + " = (" + std::string(cast) + ")(" +
               address_expression(statement.a) + ");";
      }
      case IrOp::Load:
        if (statement.text == "float" && statement.a.kind == IrOperandKind::Memory &&
            (statement.width == 4 || statement.width == 8)) {
          return destination(statement.dest) + " = " + float_operand(statement.a, statement.width) +
                 ";";
        }
        return destination(statement.dest) + " = " + operand(statement.a) + ";";
      case IrOp::Store:
        return operand(statement.a) + " = " + operand(statement.b) + ";";
      case IrOp::Call: {
        // `r = f(a, b);` when the result is used; the arguments are the callee's inferred ones.
        // A named target (an import, a symbol or a thunk, G24-T4) prints by its name; a GOT
        // slot that an import's relocation names prints as that import.
        std::string target;
        const auto named = function_.call_names.find(statement.a.constant);
        const bool by_name =
            named != function_.call_names.end() &&
            ((statement.a.kind == IrOperandKind::Constant && statement.a.constant != 0) ||
             (statement.a.kind == IrOperandKind::Memory && statement.a.reg.empty() &&
              statement.a.index.empty()));
        if (by_name) {
          target = named->second;
        } else if (statement.a.kind == IrOperandKind::Constant && statement.a.constant != 0) {
          target = "sub_" + hex(statement.a.constant);
        } else {
          target = "((void (*)(void))" + operand(statement.a) + ")";
        }
        std::string arguments;
        for (const IrOperand& argument : statement.call_arguments) {
          arguments += (arguments.empty() ? "" : ", ") + operand(argument);
        }
        std::string line =
            (statement.dest.kind == IrOperandKind::Register ? destination(statement.dest) + " = "
                                                            : std::string()) +
            target + "(" + arguments + ");";
        if (!statement.indirect_targets.empty()) {
          // A proven indirect target set (G21-T6-S3), bounded to four names. The target above
          // stays the indirect operand, so the call never reads as a direct call.
          constexpr std::size_t kMaxNames = 4;
          line +=
              " /* " + std::to_string(statement.indirect_targets.size()) +
              (statement.indirect_targets.size() == 1 ? " proven target: " : " proven targets: ");
          for (std::size_t i = 0; i < statement.indirect_targets.size() && i < kMaxNames; ++i) {
            if (i != 0) {
              line += " | ";
            }
            const std::uint64_t address = statement.indirect_targets[i];
            const auto known_name = function_.call_names.find(address);
            line += known_name != function_.call_names.end() ? known_name->second
                                                             : "sub_" + hex(address);
          }
          if (statement.indirect_targets.size() > kMaxNames) {
            line +=
                " and " + std::to_string(statement.indirect_targets.size() - kMaxNames) + " more";
          }
          line += "; signature agreed */";
        } else if (statement.signature_inferred && !statement.call_arguments.empty()) {
          line += " /* arguments inferred from callee */";
        } else if (!statement.signature_source.empty() &&
                   !(statement.signature_source == kNoReturnPrototypeSource &&
                     statement.call_arguments.empty())) {
          // A no-return call without arguments (`abort();`) is exactly what it prints.
          line += " /* prototype from " + statement.signature_source + " */";
        }
        if (!statement.virtual_call_name.empty()) {
          line += " /* vtable slot: " + statement.virtual_call_name + " */";
        }
        if (statement.exception_handler != 0) {
          line += " /* may throw: landing pad 0x" + hex(statement.exception_handler) + " */";
        }
        return line;
      }
      case IrOp::Return:
        if (statement.unreachable) {
          return std::string();  // after a call that does not return: nothing to print
        }
        if (statement.a.kind == IrOperandKind::None) {
          return "return;";
        }
        return "return " + operand(statement.a) + ";";
      case IrOp::Branch:
        return "goto " + operand(statement.a) + ";";
      case IrOp::CondBranch:
        return "if (" + condition(statement, previous, false, block, index) + ") goto " +
               operand(statement.b) + ";";
      case IrOp::Switch: {
        std::string out = "switch (" + operand(statement.dest) + ") {";
        for (const auto& sc : statement.switch_cases) {
          char buffer[32];
          std::snprintf(buffer, sizeof(buffer), "0x%llx",
                        static_cast<unsigned long long>(sc.value));
          const std::uint64_t address = sc.target_block < function_.blocks.size()
                                            ? function_.blocks[sc.target_block].address
                                            : 0;
          char blk[32];
          std::snprintf(blk, sizeof(blk), "loc_%llx", static_cast<unsigned long long>(address));
          out += " case " + std::string(buffer) + ": goto " + std::string(blk) + ";";
        }
        if (statement.a.kind == IrOperandKind::Block) {
          const std::uint64_t address = statement.a.block < function_.blocks.size()
                                            ? function_.blocks[statement.a.block].address
                                            : 0;
          char blk[32];
          std::snprintf(blk, sizeof(blk), "loc_%llx", static_cast<unsigned long long>(address));
          out += " default: goto " + std::string(blk) + ";";
        }
        out += " }";
        return out;
      }
      case IrOp::CondCompare:
      case IrOp::CondCompareAdd:
        if (statement.text == "carried") {
          return "";
        }
        // IrCondition::None is an unconditional compare (AArch64 cmn and cmp
        // forms, which set the flags unconditionally).
        return "/* flags = " + operand(statement.a) +
               (statement.op == IrOp::CondCompare ? " - " : " + ") + operand(statement.b) +
               (statement.condition == IrCondition::None
                    ? std::string()
                    : " when " + std::string(ir_condition_operator(statement.condition))) +
               ", else nzcv " + operand(statement.c) + " */";
      case IrOp::Compare:
        if (statement.text == "carried") {
          return "";
        }
        return "/* flags = " + operand(statement.a) + " " +
               ir_condition_operator(statement.condition) + " " + operand(statement.b) + " */";
      case IrOp::Test:
        if (statement.text == "carried") {
          return "";
        }
        return "/* flags = " + operand(statement.a) + " & " + operand(statement.b) + " */";
      case IrOp::Unsupported:
        return "/* unsupported: " + statement.text + " */";
      case IrOp::CondAssign:
        return "if (" + condition(statement, previous, false, block, index) + ") " +
               destination(statement.dest) + " = " + operand(statement.a) + ";";
      case IrOp::FAdd:
      case IrOp::FSub:
      case IrOp::FMul:
      case IrOp::FDiv: {
        // A width-16 packed FP operation (G08-T3 stage 3) prints as the
        // intrinsic it lifts from: four float lanes (`ps`, lane width 4) or
        // two double lanes (`pd`, lane width 8).
        if (statement.width == 16 || statement.width == 32) {
          const char* verb = statement.op == IrOp::FAdd   ? "v_add"
                             : statement.op == IrOp::FSub ? "v_sub"
                             : statement.op == IrOp::FMul ? "v_mul"
                                                          : "v_div";
          return destination(statement.dest) + " = " + verb +
                 (statement.lane_width == 4 ? "_ps(" : "_pd(") + operand(statement.a) + ", " +
                 operand(statement.b) + ");";
        }
        const char* symbol = statement.op == IrOp::FAdd   ? " + "
                             : statement.op == IrOp::FSub ? " - "
                             : statement.op == IrOp::FMul ? " * "
                                                          : " / ";
        return destination(statement.dest) + " = " + float_operand(statement.a, statement.width) +
               symbol + float_operand(statement.b, statement.width) + "; /* " +
               (statement.width == 4 ? "float" : "double") + " */";
      }
      case IrOp::FSqrt:
        return destination(statement.dest) + " = sqrt(" +
               float_operand(statement.a, statement.width) + "); /* " +
               (statement.width == 4 ? "float" : "double") + " */";
      case IrOp::FNeg:
        return destination(statement.dest) + " = -" + float_operand(statement.a, statement.width) +
               "; /* " + (statement.width == 4 ? "float" : "double") + " */";
      case IrOp::FAbs:
        return destination(statement.dest) + " = fabs(" +
               float_operand(statement.a, statement.width) + "); /* " +
               (statement.width == 4 ? "float" : "double") + " */";
      case IrOp::FCompare:
        if (statement.text == "carried") {
          return "";
        }
        return "/* flags = fcompare(" + float_operand(statement.a, statement.width) + ", " +
               float_operand(statement.b, statement.width) + ") */";
      case IrOp::IntToFloat:
      case IrOp::UIntToFloat:
        // An unsigned source keeps all of its bytes: the cast names the source's width.
        return destination(statement.dest) + " = (" + (statement.width == 4 ? "float" : "double") +
               ")" +
               (statement.op == IrOp::UIntToFloat
                    ? (statement.a.width == 8 ? "(unsigned long long)" : "(unsigned)")
                    : "") +
               operand(statement.a) + ";";
      case IrOp::FloatToInt:
        return destination(statement.dest) + " = (int" + std::to_string(statement.width * 8) + ")" +
               float_operand(statement.a, statement.a.width) + ";";
      case IrOp::FloatExtend:
        return destination(statement.dest) + " = (double)" + float_operand(statement.a, 4) + ";";
      case IrOp::FloatTruncate:
        return destination(statement.dest) + " = (float)" + float_operand(statement.a, 8) + ";";
      case IrOp::FMulAdd:
        return destination(statement.dest) + " = fma(" +
               float_operand(statement.a, statement.width) + ", " +
               float_operand(statement.b, statement.width) + ", " +
               float_operand(statement.c, statement.width) + ");";
      case IrOp::FMulSub:
        // c - a * b with one rounding: fma(-a, b, c) is the same operation, fused.
        return destination(statement.dest) + " = fma(-" +
               float_operand(statement.a, statement.width) + ", " +
               float_operand(statement.b, statement.width) + ", " +
               float_operand(statement.c, statement.width) + ");";
      case IrOp::AddCarry:
      case IrOp::AddCarryFlags:
      case IrOp::SubBorrow: {
        const bool add = statement.op != IrOp::SubBorrow;
        return destination(statement.dest) + " = " + operand(statement.a) + (add ? " + " : " - ") +
               operand(statement.b) + (add ? " + CF;" : " - CF;") +
               (statement.op == IrOp::AddCarryFlags ? " /* sets NZCV */" : "");
      }
      case IrOp::MulHighUnsigned:
      case IrOp::MulHighSigned:
        return destination(statement.dest) + " = mulh" +
               (statement.op == IrOp::MulHighSigned ? "s(" : "u(") + operand(statement.a) + ", " +
               operand(statement.b) + ");";
      case IrOp::DivUnsigned:
      case IrOp::DivSigned:
      case IrOp::RemUnsigned:
      case IrOp::RemSigned: {
        const bool quotient = statement.op == IrOp::DivUnsigned || statement.op == IrOp::DivSigned;
        const bool is_signed = statement.op == IrOp::DivSigned || statement.op == IrOp::RemSigned;
        return destination(statement.dest) + " = (" + operand(statement.a) + ":" +
               operand(statement.b) + (is_signed ? " signed) " : " unsigned) ") +
               (quotient ? "/ " : "% ") + operand(statement.c) + ";";
      }
      case IrOp::CountTrailingZeros:
        return destination(statement.dest) + " = ctz(" + operand(statement.a) + ");";
      case IrOp::CountLeadingZeros:
        return destination(statement.dest) + " = clz(" + operand(statement.a) + ");";
      case IrOp::PopCount:
        return destination(statement.dest) + " = popcount(" + operand(statement.a) + ");";
      case IrOp::ByteSwap:
        return destination(statement.dest) + " = bswap(" + operand(statement.a) + ");";
    }
    return "";
  }

  static std::string hex(std::uint64_t value) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%llx", static_cast<unsigned long long>(value));
    return buffer;
  }

 private:
  const IrFunction& function_;
  const std::map<std::uint64_t, std::string>* string_literals_ = nullptr;
};

/// A constant operand whose value has bits above the statement width, which the statement
/// could not read at that width. Widths of 8 bytes or more have no such bits.
bool constant_wider_than(const IrOperand& operand, std::uint8_t width) {
  return operand.kind == IrOperandKind::Constant && width < 8 &&
         (operand.constant >> (8U * width)) != 0;
}

}  // namespace

namespace detail {

/// True when a Compare or Test earlier in the block sets the flags, with no call
/// or unsupported statement after it that could change them. The interpreter
/// keeps the operand values the flag writer read, so later writes to those
/// operands do not change the flags. An add or subtract with carry in between
/// does not qualify: its carry out is not represented in the IR, so the carry
/// the later statement reads would still be the earlier flag writer's.
bool flags_written_in_block(const IrBlock& block, std::size_t index) {
  for (std::size_t i = index; i-- > 0;) {
    const IrStatement& candidate = block.statements[i];
    if (candidate.op == IrOp::Compare || candidate.op == IrOp::Test ||
        candidate.op == IrOp::CondCompare || candidate.op == IrOp::CondCompareAdd ||
        candidate.op == IrOp::AddCarryFlags || candidate.op == IrOp::FCompare) {
      return true;
    }
    if (candidate.op == IrOp::Call || candidate.op == IrOp::Unsupported ||
        ((candidate.op == IrOp::AddCarry || candidate.op == IrOp::SubBorrow) &&
         candidate.writes_flags)) {
      return false;  // flags may have changed in a way the IR does not show
    }
  }
  return false;
}

const IrStatement* flags_producer(const IrBlock& block, std::size_t index) {
  auto find_chain = [](const IrBlock& blk, std::size_t from, std::vector<std::string> written,
                       bool mem_written, unsigned depth, auto&& self) -> const IrStatement* {
    if (depth > 8) {
      return nullptr;
    }
    for (std::size_t i = from; i-- > 0;) {
      const IrStatement& candidate = blk.statements[i];
      if (candidate.op == IrOp::Call || candidate.op == IrOp::Unsupported ||
          ((candidate.op == IrOp::AddCarry || candidate.op == IrOp::SubBorrow) &&
           candidate.writes_flags)) {
        return nullptr;
      }
      if (candidate.op == IrOp::Compare || candidate.op == IrOp::Test ||
          candidate.op == IrOp::FCompare || candidate.op == IrOp::CondCompare ||
          candidate.op == IrOp::CondCompareAdd || candidate.op == IrOp::AddCarryFlags) {
        if (candidate.op == IrOp::AddCarryFlags && candidate.dest.kind == IrOperandKind::Register) {
          written.push_back(internal::register_family(candidate.dest.reg));
        }
        for (const IrOperand* operand : {&candidate.a, &candidate.b}) {
          if (operand->kind == IrOperandKind::Memory && mem_written) {
            return nullptr;
          }
          const std::string families[] = {internal::register_family(operand->reg),
                                          internal::register_family(operand->index)};
          for (const std::string& family : families) {
            if (!family.empty() &&
                std::find(written.begin(), written.end(), family) != written.end()) {
              return nullptr;
            }
          }
        }
        if (((candidate.op == IrOp::CondCompare || candidate.op == IrOp::CondCompareAdd) &&
             candidate.condition != IrCondition::None) ||
            candidate.op == IrOp::AddCarryFlags) {
          if (self(blk, i, written, mem_written, depth + 1, self) == nullptr) {
            return nullptr;
          }
        }
        return &candidate;
      }
      if (candidate.op == IrOp::Store) {
        mem_written = true;
      }
      if (candidate.dest.kind == IrOperandKind::Register) {
        written.push_back(internal::register_family(candidate.dest.reg));
      }
      for (const std::string& name : candidate.call_writes) {
        written.push_back(internal::register_family(name));
      }
    }
    return nullptr;
  };
  return find_chain(block, index, {}, false, 0, find_chain);
}

std::string render_statement(const IrFunction& function, const IrStatement& statement,
                             const IrStatement* previous,
                             const std::map<std::uint64_t, std::string>* string_literals,
                             const IrBlock* block, std::size_t index) {
  return Renderer(function, string_literals).statement(statement, previous, block, index);
}

std::string render_operand(const IrFunction& function, const IrOperand& operand,
                           const std::map<std::uint64_t, std::string>* string_literals) {
  return Renderer(function, string_literals).operand(operand);
}

std::string render_condition(const IrFunction& function, const IrStatement& statement,
                             const IrStatement* previous, bool negate,
                             const std::map<std::uint64_t, std::string>* string_literals,
                             const IrBlock* block, std::size_t index) {
  return Renderer(function, string_literals).condition(statement, previous, negate, block, index);
}

}  // namespace detail

const char* unresolved_call_kind_name(IrUnresolvedCall::Kind kind) noexcept {
  switch (kind) {
    case IrUnresolvedCall::Kind::Import:
      return "import";
    case IrUnresolvedCall::Kind::ImportSlot:
      return "import_slot";
    case IrUnresolvedCall::Kind::SameImage:
      return "same_image";
    case IrUnresolvedCall::Kind::UnknownTarget:
      return "unknown_target";
    case IrUnresolvedCall::Kind::Indirect:
      return "indirect";
    case IrUnresolvedCall::Kind::AArch64:
      return "aarch64";
  }
  return "indirect";
}

const char* unresolved_call_class_name(IrUnresolvedCall::OperandClass operand_class) noexcept {
  switch (operand_class) {
    case IrUnresolvedCall::OperandClass::None:
      return "";
    case IrUnresolvedCall::OperandClass::ImportSlot:
      return "import_slot";
    case IrUnresolvedCall::OperandClass::BoundedTable:
      return "bounded_table";
    case IrUnresolvedCall::OperandClass::VtableSlot:
      return "vtable_slot";
    case IrUnresolvedCall::OperandClass::DataSlot:
      return "data_slot";
    case IrUnresolvedCall::OperandClass::Register:
      return "register";
    case IrUnresolvedCall::OperandClass::Other:
      return "other";
  }
  return "";
}

const char* ir_op_name(IrOp op) noexcept {
  switch (op) {
    case IrOp::Nop:
      return "nop";
    case IrOp::Assign:
      return "assign";
    case IrOp::Add:
      return "add";
    case IrOp::Sub:
      return "sub";
    case IrOp::Mul:
      return "mul";
    case IrOp::And:
      return "and";
    case IrOp::Or:
      return "or";
    case IrOp::Xor:
      return "xor";
    case IrOp::Shl:
      return "shl";
    case IrOp::Shr:
      return "shr";
    case IrOp::Sar:
      return "sar";
    case IrOp::ZeroExtend:
      return "zero_extend";
    case IrOp::SignExtend:
      return "sign_extend";
    case IrOp::Lea:
      return "lea";
    case IrOp::Load:
      return "load";
    case IrOp::Store:
      return "store";
    case IrOp::Call:
      return "call";
    case IrOp::Return:
      return "return";
    case IrOp::Branch:
      return "branch";
    case IrOp::CondBranch:
      return "cond_branch";
    case IrOp::Switch:
      return "switch";
    case IrOp::CondCompare:
      return "cond_compare";
    case IrOp::CondCompareAdd:
      return "cond_compare_add";
    case IrOp::AddCarryFlags:
      return "add_carry_flags";
    case IrOp::FAdd:
      return "f_add";
    case IrOp::FSub:
      return "f_sub";
    case IrOp::FMul:
      return "f_mul";
    case IrOp::FDiv:
      return "f_div";
    case IrOp::FSqrt:
      return "f_sqrt";
    case IrOp::FNeg:
      return "f_neg";
    case IrOp::FAbs:
      return "f_abs";
    case IrOp::FCompare:
      return "f_compare";
    case IrOp::IntToFloat:
      return "int_to_float";
    case IrOp::UIntToFloat:
      return "uint_to_float";
    case IrOp::FloatToInt:
      return "float_to_int";
    case IrOp::FloatExtend:
      return "float_extend";
    case IrOp::FloatTruncate:
      return "float_truncate";
    case IrOp::FMulAdd:
      return "fused_multiply_add";
    case IrOp::FMulSub:
      return "fused_multiply_subtract";
    case IrOp::Compare:
      return "compare";
    case IrOp::Test:
      return "test";
    case IrOp::Unsupported:
      return "unsupported";
    case IrOp::CondAssign:
      return "cond_assign";
    case IrOp::AddCarry:
      return "add_carry";
    case IrOp::SubBorrow:
      return "sub_borrow";
    case IrOp::MulHighUnsigned:
      return "mul_high_unsigned";
    case IrOp::MulHighSigned:
      return "mul_high_signed";
    case IrOp::DivUnsigned:
      return "div_unsigned";
    case IrOp::DivSigned:
      return "div_signed";
    case IrOp::RemUnsigned:
      return "rem_unsigned";
    case IrOp::RemSigned:
      return "rem_signed";
    case IrOp::CountTrailingZeros:
      return "count_trailing_zeros";
    case IrOp::CountLeadingZeros:
      return "count_leading_zeros";
    case IrOp::PopCount:
      return "popcount";
    case IrOp::ByteSwap:
      return "byte_swap";
    case IrOp::SaturatingAddSigned:
      return "saturating_add_signed";
    case IrOp::SaturatingAddUnsigned:
      return "saturating_add_unsigned";
    case IrOp::SaturatingSubSigned:
      return "saturating_sub_signed";
    case IrOp::SaturatingSubUnsigned:
      return "saturating_sub_unsigned";
    case IrOp::MultiplyUnsignedDwords:
      return "multiply_unsigned_dwords";
    case IrOp::CompareEqualMask:
      return "compare_equal_mask";
    case IrOp::PackedShiftLeft:
      return "packed_shift_left";
    case IrOp::PackedShiftRightLogical:
      return "packed_shift_right_logical";
    case IrOp::PackedShiftRightArithmetic:
      return "packed_shift_right_arithmetic";
    case IrOp::PackedByteShiftLeft:
      return "packed_byte_shift_left";
    case IrOp::PackedByteShiftRightLogical:
      return "packed_byte_shift_right_logical";
    case IrOp::PackedShuffleBytes:
      return "packed_shuffle_bytes";
    case IrOp::AndNot:
      return "and_not";
    case IrOp::MultiplyHighSigned:
      return "multiply_high_signed";
    case IrOp::MultiplyHighUnsigned:
      return "multiply_high_unsigned";
    case IrOp::MultiplyAddAdjacent:
      return "multiply_add_adjacent";
    case IrOp::PackedHorizontalAdd:
      return "packed_horizontal_add";
    case IrOp::PackedHorizontalSub:
      return "packed_horizontal_sub";
    case IrOp::PackedShuffleDwords:
      return "packed_shuffle_dwords";
    case IrOp::PackedUnpackLow:
      return "packed_unpack_low";
    case IrOp::PackedUnpackHigh:
      return "packed_unpack_high";
    case IrOp::PackedShuffleLowWords:
      return "packed_shuffle_low_words";
    case IrOp::PackedShuffleHighWords:
      return "packed_shuffle_high_words";
    case IrOp::PackedShuffleTwo:
      return "packed_shuffle_two";
    case IrOp::PackedBroadcast:
      return "packed_broadcast";
  }
  return "unknown";
}

const char* ir_condition_name(IrCondition condition) noexcept {
  switch (condition) {
    case IrCondition::None:
      return "none";
    case IrCondition::Equal:
      return "equal";
    case IrCondition::NotEqual:
      return "not_equal";
    case IrCondition::UnsignedLess:
      return "unsigned_less";
    case IrCondition::UnsignedGreaterEqual:
      return "unsigned_greater_equal";
    case IrCondition::UnsignedGreater:
      return "unsigned_greater";
    case IrCondition::UnsignedLessEqual:
      return "unsigned_less_equal";
    case IrCondition::SignedLess:
      return "signed_less";
    case IrCondition::SignedGreaterEqual:
      return "signed_greater_equal";
    case IrCondition::SignedGreater:
      return "signed_greater";
    case IrCondition::SignedLessEqual:
      return "signed_less_equal";
    case IrCondition::Zero:
      return "zero";
    case IrCondition::NonZero:
      return "non_zero";
    case IrCondition::Negative:
      return "negative";
    case IrCondition::Positive:
      return "positive";
    case IrCondition::Overflow:
      return "overflow";
    case IrCondition::NoOverflow:
      return "no_overflow";
    case IrCondition::Carry:
      return "carry";
    case IrCondition::NoCarry:
      return "no_carry";
    case IrCondition::Parity:
      return "parity";
    case IrCondition::NoParity:
      return "no_parity";
  }
  return "none";
}

const char* ir_operand_kind_name(IrOperandKind kind) noexcept {
  switch (kind) {
    case IrOperandKind::None:
      return "none";
    case IrOperandKind::Constant:
      return "constant";
    case IrOperandKind::Register:
      return "register";
    case IrOperandKind::Memory:
      return "memory";
    case IrOperandKind::Block:
      return "block";
  }
  return "unknown";
}

const char* ir_float_model_name(IrFloatModel model) noexcept {
  switch (model) {
    case IrFloatModel::X86:
      return "x86";
    case IrFloatModel::AArch64:
      return "aarch64";
  }
  return "unknown";
}

const char* ir_condition_operator(IrCondition condition) noexcept {
  switch (condition) {
    case IrCondition::Equal:
    case IrCondition::Zero:
      return "==";
    case IrCondition::NotEqual:
    case IrCondition::NonZero:
      return "!=";
    case IrCondition::UnsignedLess:
      return "<";
    case IrCondition::UnsignedGreaterEqual:
      return ">=";
    case IrCondition::UnsignedGreater:
      return ">";
    case IrCondition::UnsignedLessEqual:
      return "<=";
    case IrCondition::SignedLess:
      return "<";
    case IrCondition::SignedGreaterEqual:
      return ">=";
    case IrCondition::SignedGreater:
      return ">";
    case IrCondition::SignedLessEqual:
      return "<=";
    case IrCondition::Negative:
      return "<";
    case IrCondition::Positive:
      return ">=";  // SF clear: zero counts too
    case IrCondition::Overflow:
    case IrCondition::NoOverflow:
    case IrCondition::Carry:
    case IrCondition::NoCarry:
    case IrCondition::Parity:
    case IrCondition::NoParity:
    case IrCondition::None:
      return "?";
  }
  return "?";
}

IrOperand IrOperand::constant_value(std::uint64_t value, std::uint8_t width) {
  IrOperand operand;
  operand.kind = IrOperandKind::Constant;
  operand.constant = value;
  operand.width = width;
  return operand;
}

IrOperand IrOperand::register_ref(std::string name, std::uint8_t width) {
  IrOperand operand;
  operand.kind = IrOperandKind::Register;
  operand.reg = std::move(name);
  operand.width = width;
  return operand;
}

IrOperand IrOperand::block_ref(std::uint32_t index) {
  IrOperand operand;
  operand.kind = IrOperandKind::Block;
  operand.block = index;
  return operand;
}

Result<bool> verify_ir(const IrFunction& function) {
  return verify_ir(function, IrVerifyContext{});
}

Result<bool> verify_ir(const IrFunction& function, const IrVerifyContext& context) {
  if (context.function_starts != nullptr &&
      !std::is_sorted(context.function_starts->begin(), context.function_starts->end())) {
    // The lookup is a binary search: an unsorted list would make it lie about a target.
    return make_error<bool>(Status::InternalError, "ir.bad_function_starts",
                            "the function starts given to the verifier are not sorted",
                            function.address);
  }
  for (const IrParameter& parameter : function.parameters) {
    if (parameter.name.empty()) {
      return make_error<bool>(Status::InternalError, "ir.bad_parameter",
                              "inferred parameter has an empty name", function.address);
    }
    if (!valid_width(parameter.width)) {
      return make_error<bool>(Status::InternalError, "ir.bad_parameter",
                              "inferred parameter has an invalid width", function.address);
    }
    // A vector parameter belongs on the vector register that carries it: a
    // 16-byte parameter on an XMM (or AArch64 v) register, a 32-byte one on
    // a YMM register. It is seeded whole by the evaluator (G08-T3 stage 4).
    if (parameter.width == 16 && parameter.abi_register.rfind("xmm", 0) != 0 &&
        !internal::is_simd_register(parameter.abi_register)) {
      return make_error<bool>(Status::InternalError, "ir.bad_parameter",
                              "inferred parameter has a 16-byte width on a non-vector "
                              "register",
                              function.address);
    }
    if (parameter.width == 32 && parameter.abi_register.rfind("ymm", 0) != 0) {
      return make_error<bool>(Status::InternalError, "ir.bad_parameter",
                              "inferred parameter has a 32-byte width on a non-YMM register",
                              function.address);
    }
  }
  if (function.return_width != 0 && !valid_width(function.return_width)) {
    return make_error<bool>(Status::InternalError, "ir.bad_return_width",
                            "inferred return width is invalid", function.address);
  }
  for (std::size_t block_index = 0; block_index < function.blocks.size(); ++block_index) {
    const IrBlock& block = function.blocks[block_index];
    auto fail = [&](std::string code, std::string message) {
      return make_error<bool>(Status::InternalError, std::move(code), std::move(message),
                              block.address);
    };
    if (block.statements.empty()) {
      return fail("ir.empty_block", "block has no statements");
    }
    bool seen_terminator = false;
    for (std::size_t index = 0; index < block.statements.size(); ++index) {
      const IrStatement& statement = block.statements[index];
      if (seen_terminator) {
        return fail("ir.dead_statements_after_terminator",
                    "block contains statements after terminator");
      }
      if (is_terminator(statement.op)) {
        seen_terminator = true;
      }
      // G24-T3: a no-return call is followed by an unreachable Return, the block's last statement,
      // and an unreachable Return follows only such a call.
      if (statement.op == IrOp::Call && statement.no_return &&
          (index + 2 != block.statements.size() || block.statements[index + 1].op != IrOp::Return ||
           !block.statements[index + 1].unreachable)) {
        return fail("ir.no_return_call_not_last",
                    "a call that does not return is not followed by the block's unreachable end");
      }
      if (statement.op == IrOp::Return && statement.unreachable &&
          (index == 0 || block.statements[index - 1].op != IrOp::Call ||
           !block.statements[index - 1].no_return)) {
        return fail("ir.unreachable_return_without_call",
                    "an unreachable return does not follow a call that does not return");
      }
      if (statement.op != IrOp::Call && statement.no_return) {
        return fail("ir.no_return_on_non_call", "only a call can be marked as not returning");
      }
      // G21-T5: a call given a no-return prototype has no result and ends its path.
      if (statement.op == IrOp::Call && statement.signature_source == kNoReturnPrototypeSource &&
          (!statement.no_return || statement.dest.kind != IrOperandKind::None)) {
        return fail("ir.no_return_prototype",
                    "a call with a no-return prototype must not return and has no result");
      }
      if (statement.op != IrOp::Return && statement.unreachable) {
        return fail("ir.unreachable_on_non_return", "only a return can be marked unreachable");
      }
      // G21-T6-S5: proven indirect targets belong to a call and nothing else.
      if (statement.op != IrOp::Call && !statement.indirect_targets.empty()) {
        return fail("ir.indirect_targets_on_non_call",
                    "only a call can carry proven indirect targets");
      }
      auto check_operand = [&](const IrOperand& operand,
                               const char* role) -> std::optional<Diagnostic> {
        if (operand.kind == IrOperandKind::None) {
          return std::nullopt;
        }
        if (operand.kind == IrOperandKind::Block) {
          if (operand.block >= function.blocks.size()) {
            return Diagnostic::make(Status::InternalError, "ir.bad_block_index",
                                    std::string(role) + " block index out of range", block.address);
          }
          return std::nullopt;
        }
        if (operand.kind == IrOperandKind::Register && operand.reg.empty()) {
          return Diagnostic::make(Status::InternalError, "ir.empty_register",
                                  std::string(role) + " register name is empty", block.address);
        }
        if (!valid_width(operand.width)) {
          return Diagnostic::make(Status::InternalError, "ir.bad_width",
                                  std::string(role) + " has an invalid width", block.address);
        }
        if (operand.kind == IrOperandKind::Constant && operand.width >= 16) {
          return Diagnostic::make(Status::InternalError, "ir.bad_width",
                                  std::string(role) +
                                      " is a wide constant, which a 64-bit "
                                      "constant cannot carry",
                                  block.address);
        }
        return std::nullopt;
      };

      const IrOperand* operands[] = {&statement.dest, &statement.a, &statement.b, &statement.c};
      const char* roles[] = {"dest", "a", "b", "c"};
      for (std::size_t i = 0; i < 4; ++i) {
        if (auto problem = check_operand(*operands[i], roles[i]); problem.has_value()) {
          return make_error<bool>(Status::InternalError, problem->code, problem->message,
                                  problem->offset);
        }
      }
      if (!valid_width(statement.width)) {
        return fail("ir.bad_width", "statement width is invalid");
      }
      // G08-T3 stages 1, 3 and 4: widths 16 and 32 are modelled for the moves
      // (assign, load, store), for packed arithmetic with a lane width --
      // floating point at lane widths 4 and 8, integer add/subtract at 1, 2,
      // 4 and 8 -- and for a vector return operand. Every other statement
      // kind at a wide width (or with a lane width at any other width) would
      // truncate to 64 bits in the interpreter. The G08-T2 remainder slice
      // adds its packed forms to the same gate, each at the lane widths
      // its instruction defines: saturating add/subtract at 1 and 2, a
      // packed low multiply (`Mul`) at 2 and 4, the widening unsigned
      // dword multiply at 4 (its input lanes; the results are 8 bytes),
      // and compare-to-mask at 1, 2 and 4.
      const bool wide = statement.width == 16 || statement.width == 32;
      const bool wide_move =
          statement.op == IrOp::Assign || statement.op == IrOp::Load || statement.op == IrOp::Store;
      const bool packed_fp = wide &&
                             (statement.op == IrOp::FAdd || statement.op == IrOp::FSub ||
                              statement.op == IrOp::FMul || statement.op == IrOp::FDiv) &&
                             (statement.lane_width == 4 || statement.lane_width == 8);
      const bool packed_int = wide && (statement.op == IrOp::Add || statement.op == IrOp::Sub) &&
                              (statement.lane_width == 1 || statement.lane_width == 2 ||
                               statement.lane_width == 4 || statement.lane_width == 8);
      const bool packed_saturating = wide &&
                                     (statement.op == IrOp::SaturatingAddSigned ||
                                      statement.op == IrOp::SaturatingAddUnsigned ||
                                      statement.op == IrOp::SaturatingSubSigned ||
                                      statement.op == IrOp::SaturatingSubUnsigned) &&
                                     (statement.lane_width == 1 || statement.lane_width == 2);
      const bool packed_mul_low = wide && statement.op == IrOp::Mul &&
                                  (statement.lane_width == 2 || statement.lane_width == 4);
      const bool packed_mul_wide_dwords =
          wide && statement.op == IrOp::MultiplyUnsignedDwords && statement.lane_width == 4;
      const bool packed_compare_mask = wide && statement.op == IrOp::CompareEqualMask &&
                                       (statement.lane_width == 1 || statement.lane_width == 2 ||
                                        statement.lane_width == 4 || statement.lane_width == 8);
      // The high multiplies and pmaddwd read 16-bit lanes (G08-T2 remainder,
      // high-multiply slice), and the horizontal forms pair lanes at 2 or 4.
      const bool packed_mul_high = wide &&
                                   (statement.op == IrOp::MultiplyHighSigned ||
                                    statement.op == IrOp::MultiplyHighUnsigned) &&
                                   statement.lane_width == 2;
      const bool packed_madd =
          wide && statement.op == IrOp::MultiplyAddAdjacent && statement.lane_width == 2;
      const bool packed_horizontal = wide &&
                                     (statement.op == IrOp::PackedHorizontalAdd ||
                                      statement.op == IrOp::PackedHorizontalSub) &&
                                     (statement.lane_width == 2 || statement.lane_width == 4);
      // The packed shifts slice: per-lane shifts at 2, 4 and 8 bytes
      // (arithmetic right at 2 and 4 only), the byte shifts at lane
      // width 16 (one 128-bit lane), and pshufb at lane width 1.
      const bool packed_shift =
          wide && ((((statement.op == IrOp::PackedShiftLeft ||
                      statement.op == IrOp::PackedShiftRightLogical) &&
                     (statement.lane_width == 2 || statement.lane_width == 4 ||
                      statement.lane_width == 8)) ||
                    (statement.op == IrOp::PackedShiftRightArithmetic &&
                     (statement.lane_width == 2 || statement.lane_width == 4))));
      const bool packed_byte_shift = wide &&
                                     (statement.op == IrOp::PackedByteShiftLeft ||
                                      statement.op == IrOp::PackedByteShiftRightLogical) &&
                                     statement.lane_width == 16;
      const bool packed_shuffle_bytes =
          wide && statement.op == IrOp::PackedShuffleBytes && statement.lane_width == 1;
      // Legacy SSE2 and VEX dword shuffle and low/high unpacks (G08-T2 shuffle slice):
      // width 16 (XMM) or width 32 (YMM, per 128-bit lane).
      const bool packed_shuffle_dwords =
          wide && statement.op == IrOp::PackedShuffleDwords && statement.lane_width == 4;
      const bool packed_unpack =
          wide &&
          (statement.op == IrOp::PackedUnpackLow || statement.op == IrOp::PackedUnpackHigh) &&
          (statement.lane_width == 1 || statement.lane_width == 2 || statement.lane_width == 4 ||
           statement.lane_width == 8);
      const bool packed_shuffle_words = wide &&
                                        (statement.op == IrOp::PackedShuffleLowWords ||
                                         statement.op == IrOp::PackedShuffleHighWords) &&
                                        statement.lane_width == 2;
      const bool packed_shuffle_two = wide && statement.op == IrOp::PackedShuffleTwo &&
                                      (statement.lane_width == 4 || statement.lane_width == 8);
      const bool packed_broadcast = wide && statement.op == IrOp::PackedBroadcast &&
                                    (statement.lane_width == 1 || statement.lane_width == 2 ||
                                     statement.lane_width == 4 || statement.lane_width == 8);
      // The VEX integer logicals (G08-T2 remainder, VEX forms): a bitwise
      // And/Or/Xor over the whole 16- or 32-byte value, with no lane width.
      const bool packed_logical = wide &&
                                  (statement.op == IrOp::And || statement.op == IrOp::Or ||
                                   statement.op == IrOp::Xor || statement.op == IrOp::AndNot) &&
                                  statement.lane_width == 0;
      const bool packed_remainder = packed_saturating || packed_mul_low || packed_mul_wide_dwords ||
                                    packed_compare_mask || packed_shift || packed_byte_shift ||
                                    packed_shuffle_bytes || packed_mul_high || packed_madd ||
                                    packed_horizontal || packed_shuffle_dwords || packed_unpack ||
                                    packed_shuffle_words || packed_shuffle_two || packed_broadcast;
      const bool vector_return = statement.op == IrOp::Return &&
                                 statement.a.kind == IrOperandKind::Register &&
                                 (statement.a.width == 16 || statement.a.width == 32);
      const bool wide_operand = statement.dest.width == 16 || statement.dest.width == 32 ||
                                statement.a.width == 16 || statement.a.width == 32 ||
                                statement.b.width == 16 || statement.b.width == 32 ||
                                statement.c.width == 16 || statement.c.width == 32;
      if ((wide || wide_operand) && !wide_move && !packed_fp && !packed_int && !packed_remainder &&
          !packed_logical && !vector_return) {
        return fail("ir.bad_width",
                    "16- and 32-byte widths are only modelled for assign, load and store, for "
                    "packed arithmetic with a lane width, and for a vector return");
      }
      if (statement.lane_width != 0 && !packed_fp && !packed_int && !packed_remainder) {
        return fail("ir.bad_width",
                    "a lane width is only modelled for 16- and 32-byte packed arithmetic");
      }
      // The remainder slice's operations exist only as wide packed forms:
      // at a scalar width there is no lane to saturate, widen or mask, and
      // running them at 64 bits would invent a scalar semantics.
      const bool packed_remainder_op =
          statement.op == IrOp::SaturatingAddSigned ||
          statement.op == IrOp::SaturatingAddUnsigned ||
          statement.op == IrOp::SaturatingSubSigned ||
          statement.op == IrOp::SaturatingSubUnsigned ||
          statement.op == IrOp::MultiplyUnsignedDwords || statement.op == IrOp::CompareEqualMask ||
          statement.op == IrOp::PackedShiftLeft || statement.op == IrOp::PackedShiftRightLogical ||
          statement.op == IrOp::PackedShiftRightArithmetic ||
          statement.op == IrOp::PackedByteShiftLeft ||
          statement.op == IrOp::PackedByteShiftRightLogical ||
          statement.op == IrOp::PackedShuffleBytes || statement.op == IrOp::MultiplyHighSigned ||
          statement.op == IrOp::MultiplyHighUnsigned || statement.op == IrOp::MultiplyAddAdjacent ||
          statement.op == IrOp::PackedHorizontalAdd || statement.op == IrOp::PackedHorizontalSub ||
          statement.op == IrOp::PackedShuffleDwords || statement.op == IrOp::PackedUnpackLow ||
          statement.op == IrOp::PackedUnpackHigh || statement.op == IrOp::PackedShuffleLowWords ||
          statement.op == IrOp::PackedShuffleHighWords || statement.op == IrOp::PackedShuffleTwo ||
          statement.op == IrOp::PackedBroadcast;
      // The packed shifts whose count operand may be an immediate (the
      // per-lane shifts and the byte shifts); pshufb's indices never are.
      const bool packed_shift_count = statement.op == IrOp::PackedShiftLeft ||
                                      statement.op == IrOp::PackedShiftRightLogical ||
                                      statement.op == IrOp::PackedShiftRightArithmetic ||
                                      statement.op == IrOp::PackedByteShiftLeft ||
                                      statement.op == IrOp::PackedByteShiftRightLogical;
      const bool packed_shuffle_imm = statement.op == IrOp::PackedShuffleDwords ||
                                      statement.op == IrOp::PackedShuffleLowWords ||
                                      statement.op == IrOp::PackedShuffleHighWords;
      if (packed_remainder_op && !packed_remainder) {
        return fail("ir.bad_width",
                    "saturating, widening-multiply, compare-to-mask, packed-shift, "
                    "shuffle, unpack and broadcast operations are only modelled as wide "
                    "packed forms with a valid lane width");
      }
      switch (statement.op) {
        case IrOp::Nop:
          break;
        case IrOp::Assign:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None) {
            return fail("ir.malformed_assign", "assign needs a register destination and a source");
          }
          if (statement.dest.width != statement.width) {
            return fail("ir.type_width_mismatch",
                        "assign destination width must match statement width");
          }
          if (statement.a.kind == IrOperandKind::Register &&
              statement.a.width != statement.dest.width) {
            return fail("ir.type_width_mismatch",
                        "assign register source width must match destination");
          }
          if (statement.a.kind == IrOperandKind::Constant &&
              statement.a.width > statement.dest.width) {
            return fail("ir.type_width_mismatch",
                        "assign constant source width cannot exceed destination");
          }
          if (statement.width >= 16 && ((statement.a.kind != IrOperandKind::Register &&
                                         statement.a.kind != IrOperandKind::Memory) ||
                                        statement.a.width != statement.width)) {
            return fail("ir.type_width_mismatch",
                        "a wide assign needs a register or memory source of the same width");
          }
          break;
        case IrOp::CondAssign:
          if (statement.condition == IrCondition::None) {
            return fail("ir.malformed_cond_assign", "conditional assign needs a condition");
          }
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None) {
            return fail("ir.malformed_cond_assign",
                        "conditional assign needs a register destination and a source");
          }
          if (statement.dest.width != statement.width ||
              (statement.a.kind == IrOperandKind::Register &&
               statement.a.width != statement.dest.width)) {
            return fail("ir.type_width_mismatch",
                        "conditional assign source and destination widths must match");
          }
          break;
        case IrOp::MulHighUnsigned:
        case IrOp::MulHighSigned:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None || statement.b.kind == IrOperandKind::None ||
              statement.a.kind == IrOperandKind::Block ||
              statement.b.kind == IrOperandKind::Block) {
            return fail("ir.malformed_mul_high",
                        "high multiply needs a register destination and two sources");
          }
          if (statement.dest.width != statement.width ||
              statement.a.width != statement.dest.width ||
              ((statement.b.kind == IrOperandKind::Register ||
                statement.b.kind == IrOperandKind::Memory) &&
               statement.b.width != statement.dest.width) ||
              constant_wider_than(statement.a, statement.width) ||
              constant_wider_than(statement.b, statement.width)) {
            return fail("ir.type_width_mismatch",
                        "high multiply operand widths must match statement width");
          }
          break;
        case IrOp::DivUnsigned:
        case IrOp::DivSigned:
        case IrOp::RemUnsigned:
        case IrOp::RemSigned:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None || statement.b.kind == IrOperandKind::None ||
              statement.c.kind == IrOperandKind::None || statement.a.kind == IrOperandKind::Block ||
              statement.b.kind == IrOperandKind::Block ||
              statement.c.kind == IrOperandKind::Block) {
            return fail("ir.malformed_divide",
                        "divide needs a register destination and a 2-part dividend and divisor");
          }
          // Register and memory divisors must have the statement width, since the evaluator reads
          // them at it. A constant source must fit that width, so no bits are dropped unnoticed.
          if (statement.dest.width != statement.width || statement.a.width != statement.width ||
              statement.b.width != statement.width ||
              ((statement.c.kind == IrOperandKind::Register ||
                statement.c.kind == IrOperandKind::Memory) &&
               statement.c.width != statement.width) ||
              constant_wider_than(statement.a, statement.width) ||
              constant_wider_than(statement.b, statement.width) ||
              constant_wider_than(statement.c, statement.width)) {
            return fail("ir.type_width_mismatch",
                        "divide operand widths must match statement width");
          }
          break;
        case IrOp::CountTrailingZeros:
        case IrOp::CountLeadingZeros:
        case IrOp::PopCount:
        case IrOp::ByteSwap:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None || statement.a.kind == IrOperandKind::Block) {
            return fail("ir.malformed_bit_op",
                        "bit operation needs a register destination and a value source");
          }
          if (statement.dest.width != statement.width || statement.a.width != statement.width) {
            return fail("ir.type_width_mismatch",
                        "bit operation operand widths must match statement width");
          }
          break;
        case IrOp::FAdd:
        case IrOp::FSub:
        case IrOp::FMul:
        case IrOp::FDiv:
        case IrOp::FSqrt:
        case IrOp::FNeg:
        case IrOp::FAbs:
        case IrOp::FCompare: {
          // A 16-byte packed FP operation (G08-T3 stage 3; the width gate above
          // has already confined this width to the four binary operations at
          // lane widths 4 and 8) reads and writes 16-byte registers, as the
          // scalar forms read and write registers of the statement width.
          if (statement.width >= 16) {
            const std::uint8_t wide_width = statement.width;
            const auto wide_ok = [wide_width](const IrOperand& o) {
              return o.kind == IrOperandKind::Register && o.width == wide_width;
            };
            if (!wide_ok(statement.a) || !wide_ok(statement.b) ||
                statement.dest.kind != IrOperandKind::Register ||
                statement.dest.width != wide_width) {
              return fail("ir.malformed_float",
                          "wide packed floating-point operands and destination must be "
                          "registers of the statement width");
            }
            break;
          }
          // Floating-point operands are read at the statement's width, so an
          // integer operand of another width is rejected here.
          const auto float_width = [](std::uint8_t w) { return w == 4 || w == 8; };
          const auto operand_ok = [&statement](const IrOperand& o) {
            return (o.kind == IrOperandKind::Register || o.kind == IrOperandKind::Constant) &&
                   o.width == statement.width;
          };
          const bool binary = statement.op != IrOp::FSqrt && statement.op != IrOp::FNeg &&
                              statement.op != IrOp::FAbs;
          if (!float_width(statement.width) || !operand_ok(statement.a) ||
              (binary && !operand_ok(statement.b)) ||
              (statement.op != IrOp::FCompare &&
               (statement.dest.kind != IrOperandKind::Register ||
                (statement.dest.width != 0 && statement.dest.width != statement.width)))) {
            return fail("ir.malformed_float",
                        "floating-point operands and destination must have the statement's width "
                        "(4 or 8)");
          }
          break;
        }
        case IrOp::FMulAdd:
        case IrOp::FMulSub: {
          // Three float operands of the statement width, and a float destination.
          const auto operand_ok = [&statement](const IrOperand& o) {
            return (o.kind == IrOperandKind::Register || o.kind == IrOperandKind::Constant) &&
                   o.width == statement.width;
          };
          if (!(statement.width == 4 || statement.width == 8) || !operand_ok(statement.a) ||
              !operand_ok(statement.b) || !operand_ok(statement.c) ||
              statement.dest.kind != IrOperandKind::Register ||
              (statement.dest.width != 0 && statement.dest.width != statement.width)) {
            return fail("ir.malformed_float",
                        "fused multiply-add operands and destination must have the statement's "
                        "width (4 or 8)");
          }
          break;
        }
        case IrOp::IntToFloat:
        case IrOp::UIntToFloat:
        case IrOp::FloatToInt:
        case IrOp::FloatExtend:
        case IrOp::FloatTruncate: {
          // The source width is the width of a's values; the statement width is the
          // width of the result.
          const bool source_ok = (statement.a.kind == IrOperandKind::Register ||
                                  statement.a.kind == IrOperandKind::Constant) &&
                                 (statement.a.width == 4 || statement.a.width == 8);
          bool shape_ok = true;
          if (statement.op == IrOp::FloatExtend) {
            shape_ok = statement.width == 8 && statement.a.width == 4;
          } else if (statement.op == IrOp::FloatTruncate) {
            shape_ok = statement.width == 4 && statement.a.width == 8;
          }
          if (!source_ok || !shape_ok || !(statement.width == 4 || statement.width == 8) ||
              statement.dest.kind != IrOperandKind::Register ||
              (statement.dest.width != 0 && statement.dest.width != statement.width)) {
            return fail("ir.malformed_float_conversion",
                        "conversion widths: a float is 4 or 8 bytes and an integer 4 or 8");
          }
          break;
        }
        case IrOp::AddCarry:
        case IrOp::AddCarryFlags:
        case IrOp::SubBorrow:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None || statement.b.kind == IrOperandKind::None ||
              statement.a.kind == IrOperandKind::Block ||
              statement.b.kind == IrOperandKind::Block) {
            return fail(
                "ir.malformed_carry",
                "add or subtract with carry needs a register destination and two value sources");
          }
          if (statement.dest.width != statement.width ||
              statement.a.width != statement.dest.width ||
              (statement.b.kind == IrOperandKind::Register &&
               statement.b.width != statement.dest.width) ||
              (statement.b.kind == IrOperandKind::Constant &&
               statement.b.width > statement.dest.width)) {
            return fail("ir.type_width_mismatch",
                        "add or subtract with carry operand widths must match statement width");
          }
          // The carry must come from a flag writer earlier in this block; otherwise
          // it is not known.
          if (!detail::flags_written_in_block(block, index)) {
            return fail("ir.carry_without_flags",
                        "add or subtract with carry has no flag writer earlier in its block");
          }
          break;
        case IrOp::PackedShuffleTwo:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.dest.width != statement.width) {
            return fail("ir.malformed_binary",
                        "packed two-operand shuffle needs a register destination of statement "
                        "width");
          }
          if ((statement.a.kind != IrOperandKind::Register &&
               statement.a.kind != IrOperandKind::Memory) ||
              statement.a.width != statement.width ||
              (statement.b.kind != IrOperandKind::Register &&
               statement.b.kind != IrOperandKind::Memory) ||
              statement.b.width != statement.width) {
            return fail("ir.type_width_mismatch",
                        "packed two-operand shuffle sources must be register or memory operands "
                        "of statement width");
          }
          if (statement.c.kind != IrOperandKind::Constant || statement.c.width != 1) {
            return fail("ir.type_width_mismatch",
                        "packed two-operand shuffle order must be a 1-byte immediate constant");
          }
          break;
        case IrOp::PackedBroadcast: {
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.dest.width != statement.width) {
            return fail("ir.malformed_binary",
                        "packed broadcast needs a register destination of statement width");
          }
          if (statement.b.kind != IrOperandKind::None || statement.c.kind != IrOperandKind::None) {
            return fail("ir.malformed_binary", "packed broadcast takes a single scalar operand");
          }
          const bool reg_or_mem = (statement.a.kind == IrOperandKind::Register ||
                                   statement.a.kind == IrOperandKind::Memory) &&
                                  statement.a.width == statement.lane_width;
          const bool constant_ok = statement.a.kind == IrOperandKind::Constant &&
                                   statement.a.width != 0 &&
                                   statement.a.width <= statement.lane_width;
          if (!reg_or_mem && !constant_ok) {
            return fail("ir.type_width_mismatch",
                        "packed broadcast source must be a scalar register, memory operand or "
                        "constant fitting lane width");
          }
          break;
        }
        case IrOp::Add:
        case IrOp::Sub:
        case IrOp::Mul:
        case IrOp::And:
        case IrOp::Or:
        case IrOp::Xor:
        case IrOp::Shl:
        case IrOp::Shr:
        case IrOp::Sar:
        // The G08-T2 remainder slice's packed forms are binary operations
        // of the same shape (the gate above has confined them to wide
        // packed statements at their lane widths).
        case IrOp::SaturatingAddSigned:
        case IrOp::SaturatingAddUnsigned:
        case IrOp::SaturatingSubSigned:
        case IrOp::SaturatingSubUnsigned:
        case IrOp::MultiplyUnsignedDwords:
        case IrOp::CompareEqualMask:
        case IrOp::PackedShiftLeft:
        case IrOp::PackedShiftRightLogical:
        case IrOp::PackedShiftRightArithmetic:
        case IrOp::PackedByteShiftLeft:
        case IrOp::PackedByteShiftRightLogical:
        case IrOp::PackedShuffleBytes:
        // The high-multiply slice's forms (G08-T2 remainder) are binary
        // operations of the same shape too.
        case IrOp::AndNot:
        case IrOp::MultiplyHighSigned:
        case IrOp::MultiplyHighUnsigned:
        case IrOp::MultiplyAddAdjacent:
        case IrOp::PackedHorizontalAdd:
        case IrOp::PackedHorizontalSub:
        case IrOp::PackedShuffleDwords:
        case IrOp::PackedShuffleLowWords:
        case IrOp::PackedShuffleHighWords:
        case IrOp::PackedUnpackLow:
        case IrOp::PackedUnpackHigh:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None || statement.b.kind == IrOperandKind::None) {
            return fail("ir.malformed_binary",
                        "binary operation needs a register destination and two sources");
          }
          if (statement.dest.width != statement.width ||
              statement.a.width != statement.dest.width) {
            return fail("ir.type_width_mismatch",
                        "binary operation destination and operand 'a' width must match statement "
                        "width");
          }
          // A 16-byte packed integer add/subtract (G08-T3 stage 3) has no
          // 16-byte constant to read (a constant operand is 64 bits), so its
          // sources are registers or memory, loaded whole by the lifter.
          // The remainder slice's wide forms (a packed low multiply and
          // the saturating, widening and compare-to-mask forms) read the
          // same way. The packed shifts and pshuf* are the exception for
          // operand `b`: their immediate forms carry the count or lane order
          // as a constant (the value operand `a` is still a register or
          // memory, never a constant).
          if (statement.width >= 16 &&
              (statement.op == IrOp::Add || statement.op == IrOp::Sub ||
               statement.op == IrOp::Mul || packed_remainder_op) &&
              (statement.a.kind == IrOperandKind::Constant ||
               (statement.b.kind == IrOperandKind::Constant && !packed_shift_count &&
                !packed_shuffle_imm))) {
            return fail("ir.type_width_mismatch",
                        "wide packed arithmetic reads register or memory operands, not "
                        "constants");
          }
          if ((statement.op == IrOp::PackedByteShiftLeft ||
               statement.op == IrOp::PackedByteShiftRightLogical) &&
              statement.b.kind != IrOperandKind::Constant) {
            return fail("ir.type_width_mismatch",
                        "a packed byte shift count must be an immediate constant");
          }
          if (packed_shuffle_imm &&
              (statement.b.kind != IrOperandKind::Constant || statement.b.width != 1)) {
            return fail("ir.type_width_mismatch",
                        "a packed shuffle order must be a 1-byte immediate constant");
          }
          if ((statement.op == IrOp::PackedUnpackLow || statement.op == IrOp::PackedUnpackHigh) &&
              statement.b.kind == IrOperandKind::Memory && statement.b.width != statement.width) {
            return fail("ir.type_width_mismatch",
                        "packed unpack memory source width must match statement width");
          }
          if (statement.op == IrOp::Shl || statement.op == IrOp::Shr || statement.op == IrOp::Sar ||
              packed_shift_count) {
            // A packed shift's variable count is a 128-bit operand (its
            // low 64 bits), also at width 32, where the destination is
            // 32 bytes but the count operand stays 16.
            if (statement.b.kind == IrOperandKind::Register &&
                statement.b.width != statement.dest.width && statement.b.width != 1 &&
                !(packed_shift_count && statement.b.width == 16)) {
              return fail("ir.type_width_mismatch",
                          "shift count register width must match operand or be 1 byte");
            }
            if (statement.b.kind == IrOperandKind::Constant &&
                statement.b.width > statement.dest.width) {
              return fail("ir.type_width_mismatch",
                          "shift count constant width cannot exceed destination");
            }
          } else {
            if (statement.b.kind == IrOperandKind::Register &&
                statement.b.width != statement.dest.width) {
              return fail("ir.type_width_mismatch",
                          "binary operation register operands must have matching widths");
            }
            if (statement.b.kind == IrOperandKind::Constant &&
                statement.b.width > statement.dest.width) {
              return fail("ir.type_width_mismatch",
                          "binary operation constant cannot exceed destination width");
            }
          }
          break;
        case IrOp::Lea:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind != IrOperandKind::Memory) {
            return fail("ir.malformed_lea", "lea needs a register destination and memory source");
          }
          if (statement.dest.width != statement.width) {
            return fail("ir.type_width_mismatch",
                        "lea destination width must match statement width");
          }
          break;
        case IrOp::ZeroExtend:
        case IrOp::SignExtend:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind == IrOperandKind::None ||
              statement.dest.width <= statement.a.width) {
            return fail("ir.malformed_extend",
                        "extend needs a register destination strictly wider than its source");
          }
          if (statement.dest.width != statement.width) {
            return fail("ir.type_width_mismatch",
                        "extend statement width must match destination width");
          }
          break;
        case IrOp::Load:
          if (statement.dest.kind != IrOperandKind::Register ||
              statement.a.kind != IrOperandKind::Memory) {
            return fail("ir.malformed_load", "load needs a register destination and memory source");
          }
          if (statement.dest.width < statement.width) {
            return fail("ir.type_width_mismatch",
                        "load destination width must be at least statement memory access width");
          }
          if (statement.width >= 16 &&
              (statement.dest.width != statement.width || statement.a.width != statement.width)) {
            return fail("ir.type_width_mismatch",
                        "a wide load needs a destination and memory operand of the same width");
          }
          break;
        case IrOp::Store:
          if (statement.a.kind != IrOperandKind::Memory ||
              statement.b.kind == IrOperandKind::None) {
            return fail("ir.malformed_store", "store needs a memory destination and a value");
          }
          if (statement.b.width != statement.width) {
            return fail("ir.type_width_mismatch", "store value width must match statement width");
          }
          if (statement.width >= 16 && statement.a.width != statement.width) {
            return fail("ir.type_width_mismatch",
                        "a wide store needs a memory operand of the same width");
          }
          break;
        case IrOp::Call:
          if (statement.a.kind == IrOperandKind::None) {
            return fail("ir.malformed_call", "call needs a target");
          }
          if (statement.dest.kind != IrOperandKind::None &&
              statement.dest.kind != IrOperandKind::Register) {
            return fail("ir.malformed_call", "a call's result must be a register");
          }
          // Arguments come from a known signature only (G21-T2): an unknown one has none.
          if (!statement.call_arguments.empty() && !statement.signature_inferred &&
              statement.call_model.empty() && statement.signature_source.empty()) {
            return fail("ir.call_signature", "call arguments need a signature");
          }
          if (!statement.call_model.empty()) {
            const LibcModel* model = find_libc_model(statement.call_model);
            if (model == nullptr || statement.signature_inferred ||
                statement.call_arguments.size() != model->arguments.size()) {
              return fail("ir.call_signature",
                          "a modelled call names a C function with a model and passes its "
                          "arguments");
            }
          }
          for (const IrOperand& argument : statement.call_arguments) {
            // A stack argument (G21-T3) is a read of a stack slot: a memory operand addressed by
            // the stack pointer, with no index.
            if (argument.kind == IrOperandKind::Memory) {
              const std::string family =
                  argument.reg.empty() ? std::string() : internal::register_family(argument.reg);
              if ((family != "rsp" && family != "sp") || !argument.index.empty()) {
                return fail("ir.call_signature",
                            "a memory call argument must be a stack slot, addressed by the stack "
                            "pointer");
              }
            } else if (argument.kind != IrOperandKind::Register &&
                       argument.kind != IrOperandKind::Constant) {
              return fail("ir.call_signature",
                          "a call argument must be a register, a constant or a stack slot");
            }
            if (argument.width == 0 || argument.width > 8) {
              return fail("ir.call_signature", "a call argument must be 1 to 8 bytes");
            }
          }
          // G21-T6-S5: the proven target set is the evidence the evaluator's membership check
          // (G21-T6-S4) relies on. It is sorted, unique, non-zero, exclusive with a named
          // signature, and the operand stays indirect; an indirect call with an inferred
          // signature must carry it, or the evaluator would run a target nothing proved.
          if (!statement.indirect_targets.empty()) {
            if (!statement.signature_inferred) {
              return fail("ir.indirect_targets_without_signature",
                          "proven indirect targets need an inferred signature");
            }
            if (!statement.call_model.empty() || !statement.signature_source.empty()) {
              return fail("ir.indirect_targets_with_a_named_signature",
                          "proven indirect targets are exclusive with a modelled or library "
                          "signature");
            }
            if (statement.a.kind == IrOperandKind::Constant) {
              return fail("ir.indirect_targets_on_direct_call",
                          "a call with proven indirect targets keeps its indirect operand");
            }
            for (std::size_t i = 0; i < statement.indirect_targets.size(); ++i) {
              const std::uint64_t target = statement.indirect_targets[i];
              if (target == 0 || (i != 0 && target <= statement.indirect_targets[i - 1])) {
                return fail("ir.bad_indirect_target",
                            "proven indirect targets must be non-zero, sorted and unique");
              }
              if (context.function_starts != nullptr &&
                  !std::binary_search(context.function_starts->begin(),
                                      context.function_starts->end(), target)) {
                return fail("ir.indirect_target_is_not_a_function",
                            "a proven indirect target is not a decoded function start");
              }
            }
          } else if (statement.signature_inferred && statement.a.kind != IrOperandKind::Constant) {
            return fail("ir.indirect_signature_without_targets",
                        "an indirect call with an inferred signature needs its proven target "
                        "set");
          }
          break;
        case IrOp::Return:
          // A vector return (G08-T3 stage 4) reads a wide register whole; the
          // width gate above has confined wide operands to this, the moves
          // and packed arithmetic.
          if (statement.a.width >= 16 && statement.a.kind != IrOperandKind::Register) {
            return fail("ir.malformed_return", "a vector return needs a register operand");
          }
          break;
        case IrOp::Branch:
          if (statement.a.kind != IrOperandKind::Block) {
            return fail("ir.malformed_branch", "branch needs a block target");
          }
          break;
        case IrOp::CondBranch:
          if (statement.a.kind == IrOperandKind::None || statement.b.kind != IrOperandKind::Block ||
              statement.condition == IrCondition::None) {
            return fail("ir.malformed_cond_branch",
                        "conditional branch needs a condition and a block target");
          }
          break;
        case IrOp::Switch:
          if (statement.dest.kind == IrOperandKind::None) {
            return fail("ir.malformed_switch", "switch needs a selector operand");
          }
          if (statement.a.kind != IrOperandKind::Block) {
            return fail("ir.malformed_switch", "switch needs a default block target");
          }
          break;
        case IrOp::CondCompare:
        case IrOp::CondCompareAdd:
          if (statement.a.kind == IrOperandKind::None || statement.b.kind == IrOperandKind::None ||
              statement.c.kind != IrOperandKind::Constant || statement.c.constant > 15) {
            return fail("ir.malformed_cond_compare",
                        "conditional compare needs two operands and an NZCV value 0-15");
          }
          if (statement.a.width != statement.width ||
              (statement.b.kind == IrOperandKind::Register &&
               statement.b.width != statement.width) ||
              (statement.b.kind == IrOperandKind::Constant &&
               statement.b.width > statement.width)) {
            return fail("ir.type_width_mismatch",
                        "conditional compare operand widths must match statement width");
          }
          break;
        case IrOp::Compare:
          if (statement.a.kind == IrOperandKind::None || statement.b.kind == IrOperandKind::None ||
              statement.condition == IrCondition::None) {
            return fail("ir.malformed_compare", "compare needs two operands and a condition");
          }
          if (statement.width != statement.a.width) {
            return fail("ir.type_width_mismatch",
                        "compare statement width must match operand 'a' width");
          }
          if (statement.b.kind == IrOperandKind::Register &&
              statement.b.width != statement.a.width) {
            return fail("ir.type_width_mismatch",
                        "compare register operands must have matching widths");
          }
          if (statement.b.kind == IrOperandKind::Constant &&
              statement.b.width > statement.a.width) {
            return fail("ir.type_width_mismatch",
                        "compare constant operand width cannot exceed operand 'a'");
          }
          break;
        case IrOp::Test:
          if (statement.a.kind == IrOperandKind::None || statement.b.kind == IrOperandKind::None) {
            return fail("ir.malformed_test", "test needs two operands");
          }
          if (statement.width != statement.a.width) {
            return fail("ir.type_width_mismatch",
                        "test statement width must match operand 'a' width");
          }
          if (statement.b.kind == IrOperandKind::Register &&
              statement.b.width != statement.a.width) {
            return fail("ir.type_width_mismatch",
                        "test register operands must have matching widths");
          }
          if (statement.b.kind == IrOperandKind::Constant &&
              statement.b.width > statement.a.width) {
            return fail("ir.type_width_mismatch",
                        "test constant operand width cannot exceed operand 'a'");
          }
          break;
        case IrOp::Unsupported:
          if (statement.text.empty()) {
            return fail("ir.empty_unsupported", "unsupported statement needs raw text");
          }
          break;
      }
    }

    const IrStatement& last = block.statements.back();
    if (!is_terminator(last.op)) {
      return fail("ir.missing_terminator", "block does not end in a branch or return");
    }
    // A conditional branch always falls through to the next block. In the last
    // block there is no next block, so the false path would leave the function
    // with no modelled exit and the printer could not render it honestly.
    if (last.op == IrOp::CondBranch && block_index == function.blocks.size() - 1) {
      return fail("ir.cond_branch_tail",
                  "last block ends in a conditional branch with no fallthrough block");
    }
    if (last.op == IrOp::Branch && last.a.kind == IrOperandKind::Block &&
        last.a.block >= function.blocks.size()) {
      return fail("ir.bad_block_index", "branch target is out of range");
    }
    if (last.op == IrOp::CondBranch && last.b.kind == IrOperandKind::Block &&
        last.b.block >= function.blocks.size()) {
      return fail("ir.bad_block_index", "conditional branch target is out of range");
    }
    if (last.op == IrOp::Switch) {
      if (last.a.kind == IrOperandKind::Block && last.a.block >= function.blocks.size()) {
        return fail("ir.bad_block_index", "switch default target is out of range");
      }
      for (const auto& sc : last.switch_cases) {
        if (sc.target_block >= function.blocks.size()) {
          return fail("ir.bad_block_index", "switch case target is out of range");
        }
      }
    }
  }

  // CFG construction, reachability, dominators, and SSA def-use validation
  if (!function.blocks.empty()) {
    detail::Graph graph = detail::build_graph(function);
    if (!graph.valid) {
      return make_error<bool>(Status::InternalError, "ir.malformed_control_flow",
                              "control flow graph has invalid edges", function.address);
    }
    std::vector<bool> reachable(function.blocks.size(), false);
    std::vector<std::size_t> worklist = {0};
    reachable[0] = true;
    while (!worklist.empty()) {
      std::size_t curr = worklist.back();
      worklist.pop_back();
      for (std::size_t succ : graph.successors[curr]) {
        if (succ < reachable.size() && !reachable[succ]) {
          reachable[succ] = true;
          worklist.push_back(succ);
        }
      }
    }
    for (std::size_t i = 1; i < reachable.size(); ++i) {
      if (!reachable[i]) {
        return make_error<bool>(Status::InternalError, "ir.unreachable_block",
                                "block is unreachable from function entry",
                                function.blocks[i].address);
      }
    }

    const detail::Dominators dominators = detail::compute_dominators(graph);

    struct VarDef {
      std::size_t block_index = 0;
      std::size_t statement_index = 0;
      std::uint64_t address = 0;
    };
    std::unordered_map<std::string, std::vector<VarDef>> var_defs;

    auto is_temp_var = [](std::string_view name) {
      return name.starts_with("var_") || name.starts_with("tmp_");
    };

    for (std::size_t b_idx = 0; b_idx < function.blocks.size(); ++b_idx) {
      const auto& blk = function.blocks[b_idx];
      for (std::size_t s_idx = 0; s_idx < blk.statements.size(); ++s_idx) {
        const auto& stmt = blk.statements[s_idx];
        if (stmt.dest.kind == IrOperandKind::Register && is_temp_var(stmt.dest.reg)) {
          var_defs[stmt.dest.reg].push_back(
              VarDef{b_idx, s_idx, stmt.source_address ? stmt.source_address : blk.address});
        }
      }
    }

    for (std::size_t b_idx = 0; b_idx < function.blocks.size(); ++b_idx) {
      const auto& blk = function.blocks[b_idx];
      for (std::size_t s_idx = 0; s_idx < blk.statements.size(); ++s_idx) {
        const auto& stmt = blk.statements[s_idx];
        auto check_use = [&](const IrOperand& op) -> std::optional<Diagnostic> {
          if (op.kind == IrOperandKind::Register && is_temp_var(op.reg)) {
            auto it = var_defs.find(op.reg);
            if (it == var_defs.end()) {
              return Diagnostic::make(Status::InternalError, "ir.undefined_variable",
                                      "temporary '" + op.reg + "' used without definition",
                                      stmt.source_address ? stmt.source_address : blk.address);
            }
            const std::vector<VarDef>& defs = it->second;
            bool defined_before_in_block = false;
            bool defined_later_in_block = false;
            for (const auto& def : defs) {
              if (def.block_index == b_idx) {
                if (def.statement_index < s_idx) {
                  defined_before_in_block = true;
                } else if (def.statement_index >= s_idx) {
                  defined_later_in_block = true;
                }
              }
            }
            if (defined_before_in_block) {
              return std::nullopt;
            }
            if (defined_later_in_block) {
              return Diagnostic::make(Status::InternalError, "ir.use_before_def",
                                      "temporary '" + op.reg + "' used before definition in block",
                                      stmt.source_address ? stmt.source_address : blk.address);
            }
            bool dominated = false;
            for (const auto& def : defs) {
              if (def.block_index != b_idx && dominators[b_idx].test(def.block_index)) {
                dominated = true;
                break;
              }
            }
            if (!dominated) {
              return Diagnostic::make(
                  Status::InternalError, "ir.invalid_dominator_use",
                  "temporary '" + op.reg + "' used in block not dominated by definition",
                  stmt.source_address ? stmt.source_address : blk.address);
            }
          }
          return std::nullopt;
        };

        if (auto diag = check_use(stmt.a); diag.has_value()) {
          return make_error<bool>(diag->status, diag->code, diag->message, diag->offset);
        }
        if (auto diag = check_use(stmt.b); diag.has_value()) {
          return make_error<bool>(diag->status, diag->code, diag->message, diag->offset);
        }
        if (auto diag = check_use(stmt.c); diag.has_value()) {
          return make_error<bool>(diag->status, diag->code, diag->message, diag->offset);
        }
        if (stmt.op == IrOp::Switch) {
          if (auto diag = check_use(stmt.dest); diag.has_value()) {
            return make_error<bool>(diag->status, diag->code, diag->message, diag->offset);
          }
        }
      }
    }
  }

  return true;
}

Result<Pseudocode> format_pseudocode_lines(const IrFunction& function) {
  return format_pseudocode_lines(function, PseudocodeOptions{});
}

Result<Pseudocode> format_pseudocode_lines(const IrFunction& function,
                                           const PseudocodeOptions& options) {
  IrVerifyContext context;
  context.function_starts = options.function_starts;
  auto verified = verify_ir(function, context);
  if (!verified) {
    return make_error<Pseudocode>(verified.diagnostic().status, verified.diagnostic().code,
                                  verified.diagnostic().message, verified.diagnostic().offset);
  }

  const Renderer renderer(function, &options.string_literals);
  Pseudocode out;

  // Collect structured notes plus any legacy string-only notes pushed directly to `function.notes`.
  std::vector<IrNote> effective_notes = function.structured_notes;
  {
    std::set<std::string> covered;
    for (const IrNote& note : effective_notes) {
      covered.insert(note.text);
    }
    for (const std::string& raw : function.notes) {
      if (covered.insert(raw).second) {
        effective_notes.push_back(IrNote{"note", raw, std::nullopt});
      }
    }
  }

  // Whole-function notes (plus pointer-struct notes) are kept deduplicated in `out.function_notes`
  // and summarized on a single header line so code always starts within 3 lines of top (#402).
  std::unordered_set<std::string> seen_function_notes;
  auto add_function_note = [&](std::string code, std::string text,
                               std::optional<std::uint64_t> addr = std::nullopt) {
    if (!seen_function_notes.insert(text).second) {
      return;
    }
    out.function_notes.push_back(IrNote{std::move(code), std::move(text), addr});
  };

  std::vector<PseudocodeLine> body_lines;
  std::vector<std::vector<std::uint64_t>> body_condition_addrs;
  auto append_body = [&](std::string line, std::uint64_t source_address = 0,
                         std::vector<std::uint64_t> folded_addresses = {},
                         std::optional<bool> explicit_has_address = std::nullopt,
                         std::vector<std::uint64_t> condition_addresses = {}) {
    const bool has_addr = explicit_has_address.value_or(source_address != 0);
    body_lines.push_back(
        PseudocodeLine{std::move(line), source_address, std::move(folded_addresses), {}, has_addr});
    body_condition_addrs.push_back(std::move(condition_addresses));
  };

  for (const IrPointerStruct& recovered : function.pointer_structs) {
    if (recovered.applied) {
      add_function_note("applied_prototype_struct", recovered.parameter + " points to struct " +
                                                        recovered.type_name +
                                                        " from the applied prototype");
      continue;
    }
    add_function_note("inferred_pointer_struct",
                      "struct " + recovered.type_name + " inferred from accesses through " +
                          recovered.parameter + "; only accessed fields are known");
    append_body("struct " + recovered.type_name + " {");
    for (const IrStructField& field : recovered.fields) {
      char buffer[96];
      std::snprintf(buffer, sizeof(buffer), "  %s f_%llx;  // +0x%llx", width_type(field.width),
                    static_cast<unsigned long long>(field.offset),
                    static_cast<unsigned long long>(field.offset));
      append_body(buffer);
    }
    append_body("};");
  }

  std::string signature;
  signature += function.return_width != 0
                   ? value_type(function.return_width, function.return_floating_point)
                   : "void";
  signature += " ";
  signature += function.name.empty() ? std::string("sub") : function.name;
  signature += "(";
  if (function.parameters.empty()) {
    signature += "void";
  } else {
    for (std::size_t index = 0; index < function.parameters.size(); ++index) {
      if (index != 0) {
        signature += ", ";
      }
      const IrPointerStruct* recovered = nullptr;
      for (const IrPointerStruct& candidate : function.pointer_structs) {
        if (candidate.parameter == function.parameters[index].name) {
          recovered = &candidate;
        }
      }
      if (!function.parameters[index].user_declaration.empty()) {
        // The user's type (G12-T3) is a whole declaration with the name in it and wins over the
        // derived type: it is the annotation the user asked to see.
        signature += function.parameters[index].user_declaration;
        continue;
      }
      if (!function.parameters[index].pointee_struct.empty()) {
        signature += "struct " + function.parameters[index].pointee_struct + " *";
      } else if (recovered != nullptr) {
        signature += "struct " + recovered->type_name + " *";
      } else {
        signature +=
            value_type(function.parameters[index].width, function.parameters[index].floating_point);
        signature += " ";
      }
      signature += function.parameters[index].name;
    }
  }
  signature += ") {";
  append_body(std::move(signature));

  std::set<std::string> declared;
  for (const auto& var : function.local_variables) {
    if (!var.is_parameter && declared.insert(var.name).second) {
      // A typed slot (G12-T3) declares its user's whole declaration; an untyped one keeps the
      // width-derived declaration it had before.
      if (!var.user_declaration.empty()) {
        append_body("  " + var.user_declaration + ";");
      } else {
        append_body("  " + std::string(width_type(var.width)) + " " + var.name + ";");
      }
    }
  }

  // Prefer structured control flow. When the graph does not match a shape the
  // structurer models, fall back to labeled blocks with explicit `goto`; the
  // fallback is still verified IR, never guessed structure.
  const detail::StructureResult structure =
      detail::structure_function(function, &options.string_literals);
  if (structure.outcome != detail::StructureOutcome::Labelled) {
    if (structure.gotos > 0) {
      append_body("// note: " + std::to_string(structure.gotos) +
                  " goto(s) where control flow has no structured form");
    }
    for (const auto& sline : structure.lines) {
      if (!sline.text.empty()) {  // markers carry a block's start, not text
        append_body(sline.text, sline.source_address, sline.folded_addresses,
                    sline.has_source_address, sline.condition_addresses);
      }
    }
    append_body("}");
  } else {
    append_body("// note: control flow not fully structured; showing labeled blocks");
    if (const StructureVerdict verdict = classify_structure(function); !verdict.reason.empty()) {
      append_body("// note: " + verdict.reason);
    }
    for (std::size_t index = 0; index < function.blocks.size(); ++index) {
      const IrBlock& block = function.blocks[index];
      append_body("loc_" + Renderer::hex(block.address) + ":", block.address, {}, false);
      for (std::size_t statement_index = 0; statement_index < block.statements.size();
           ++statement_index) {
        const IrStatement& statement = block.statements[statement_index];
        const IrStatement* previous = detail::flags_producer(block, statement_index);
        std::string line = renderer.statement(statement, previous, &block, statement_index);
        if (line.empty()) {
          continue;
        }
        append_body("  " + line, statement.source_address, {},
                    statement.source_address != 0 || block.address == 0);
      }
    }
    append_body("}");
  }

  auto sanitize_inline_comment = [](std::string text) {
    std::size_t pos = 0;
    while ((pos = text.find("*/", pos)) != std::string::npos) {
      text.replace(pos, 2, "* /");
      pos += 3;
    }
    for (char& ch : text) {
      if (ch == '\n' || ch == '\r') {
        ch = ' ';
      }
    }
    return text;
  };

  // Index body lines by source, folded, and condition addresses once so attaching many
  // site-specific notes runs in O(lines + notes) instead of O(notes * lines) (#402).
  std::unordered_map<std::uint64_t, std::size_t> first_line_by_addr;
  first_line_by_addr.reserve(body_lines.size() * 2U + 1U);
  for (std::size_t idx = 0; idx < body_lines.size(); ++idx) {
    const PseudocodeLine& pl = body_lines[idx];
    const auto last = pl.text.find_last_not_of(" \t");
    if (last != std::string::npos && pl.text[last] == ':') {
      continue;  // bare label line, not a statement
    }
    if (pl.has_source_address) {
      first_line_by_addr.try_emplace(pl.source_address, idx);
    }
    for (const std::uint64_t folded : pl.folded_addresses) {
      first_line_by_addr.try_emplace(folded, idx);
    }
    for (const std::uint64_t cond_addr : body_condition_addrs[idx]) {
      first_line_by_addr.try_emplace(cond_addr, idx);
    }
  }

  for (const IrNote& note : effective_notes) {
    if (!note.address.has_value()) {
      add_function_note(note.code, note.text, std::nullopt);
      continue;
    }
    const auto it = first_line_by_addr.find(*note.address);
    if (it == first_line_by_addr.end()) {
      add_function_note(note.code, note.text, note.address);
      continue;
    }
    PseudocodeLine& pl = body_lines[it->second];
    bool dup = false;
    for (const IrNote& existing : pl.notes) {
      if (existing.text == note.text) {
        dup = true;
        break;
      }
    }
    if (!dup) {
      pl.notes.push_back(note);
    }
  }

  // Also record Unsupported statements in `PseudocodeLine::notes` so the desktop UI marks them
  // inline without appending duplicate comment text (their line already says `/* unsupported: ...
  // */`).
  std::map<std::uint64_t, std::string> unsupported_by_addr;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& st : block.statements) {
      if (st.op == IrOp::Unsupported && (st.source_address != 0 || block.address == 0) &&
          !st.text.empty()) {
        unsupported_by_addr.try_emplace(st.source_address, st.text);
      }
    }
  }

  if (options.inline_note_comments) {
    for (PseudocodeLine& pl : body_lines) {
      if (pl.notes.empty()) {
        continue;
      }
      std::string joined;
      for (const IrNote& n : pl.notes) {
        if (!joined.empty()) {
          joined += "; ";
        }
        joined += sanitize_inline_comment(n.text);
      }
      pl.text += "  /* note: " + joined + " */";
    }
  }

  for (PseudocodeLine& pl : body_lines) {
    if (!pl.has_source_address) {
      continue;
    }
    if (const auto it = unsupported_by_addr.find(pl.source_address);
        it != unsupported_by_addr.end()) {
      const std::string text = "unsupported instruction: " + it->second;
      bool dup = false;
      for (const IrNote& existing : pl.notes) {
        if (existing.text == text) {
          dup = true;
          break;
        }
      }
      if (!dup) {
        pl.notes.push_back(IrNote{"unsupported_instruction", text, pl.source_address});
      }
    }
  }

  auto emit_line = [&](PseudocodeLine pl) {
    out.full_text += pl.text + "\n";
    out.lines.push_back(std::move(pl));
  };

  std::string header = "// " + (function.name.empty() ? std::string("sub_1000") : function.name);
  if (function.partial) {
    header += "  [partial]";
  }
  emit_line(PseudocodeLine{std::move(header), 0, {}, {}, false});

  if (options.inline_note_comments && !out.function_notes.empty()) {
    std::string summary = "// note: ";
    for (std::size_t i = 0; i < out.function_notes.size(); ++i) {
      if (i != 0) {
        summary += "; ";
      }
      std::string text = out.function_notes[i].text;
      for (char& ch : text) {
        if (ch == '\n' || ch == '\r') {
          ch = ' ';
        }
      }
      summary += text;
    }
    emit_line(PseudocodeLine{std::move(summary), 0, {}, {}, false});
  }

  for (PseudocodeLine& pl : body_lines) {
    emit_line(std::move(pl));
  }
  return out;
}

Result<std::string> format_pseudocode(const IrFunction& function) {
  return format_pseudocode(function, PseudocodeOptions{});
}

Result<std::string> format_pseudocode(const IrFunction& function,
                                      const PseudocodeOptions& options) {
  auto res = format_pseudocode_lines(function, options);
  if (!res) {
    return make_error<std::string>(res.diagnostic().status, res.diagnostic().code,
                                   res.diagnostic().message, res.diagnostic().offset);
  }
  return res.value().full_text;
}

void recover_pointer_structs(IrFunction& function) {
  function.pointer_structs.clear();
  std::vector<std::string> written;
  bool calls = false;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      calls = calls || statement.op == IrOp::Call || statement.op == IrOp::Unsupported;
      if (statement.dest.kind == IrOperandKind::Register) {
        written.push_back(internal::register_family(statement.dest.reg));
      }
    }
  }
  if (calls) {
    return;  // a call may clobber the argument registers
  }
  // In straight-line code an access made before the register's first write
  // still uses the incoming pointer; with branches, any write disqualifies.
  const bool straight_line = function.blocks.size() == 1;
  for (const IrParameter& parameter : function.parameters) {
    const std::string family = internal::register_family(parameter.abi_register);
    std::size_t first_write = static_cast<std::size_t>(-1);
    if (straight_line) {
      const auto& statements = function.blocks.front().statements;
      for (std::size_t i = 0; i < statements.size(); ++i) {
        if (statements[i].dest.kind == IrOperandKind::Register &&
            internal::register_family(statements[i].dest.reg) == family) {
          first_write = i;
          break;
        }
      }
    }
    if (parameter.width != 8 ||
        (!straight_line && std::find(written.begin(), written.end(), family) != written.end())) {
      continue;
    }
    std::vector<IrStructField> fields;
    bool usable = true;
    bool touched = false;
    std::string base;
    auto visit = [&](const IrOperand& operand) {
      if (operand.kind != IrOperandKind::Memory ||
          internal::register_family(operand.reg) !=
              internal::register_family(parameter.abi_register)) {
        return;
      }
      touched = true;
      const auto offset = static_cast<std::int64_t>(operand.constant);
      if (!operand.index.empty() || offset < 0 || offset >= 4096 || operand.width == 0) {
        usable = false;  // indexed or far: an array or a computed address
        return;
      }
      base = operand.reg;
      for (IrStructField& field : fields) {
        if (field.offset == offset) {
          if (field.width != operand.width) {
            usable = false;  // the same offset read at two widths
          }
          return;
        }
      }
      fields.push_back(IrStructField{offset, operand.width, std::string()});
    };
    for (const IrBlock& block : function.blocks) {
      for (std::size_t i = 0; i < block.statements.size(); ++i) {
        const IrStatement& statement = block.statements[i];
        if (statement.op == IrOp::Lea) {
          continue;  // an address computation, not an access
        }
        touched = false;
        visit(statement.dest);
        visit(statement.a);
        visit(statement.b);
        visit(statement.c);
        // The writing statement itself may still read the old value; any
        // access after it goes through the new value.
        if (straight_line && i > first_write && touched) {
          usable = false;
        }
      }
    }
    if (!usable || fields.size() < 2) {
      continue;
    }
    std::sort(fields.begin(), fields.end(),
              [](const IrStructField& a, const IrStructField& b) { return a.offset < b.offset; });
    for (std::size_t i = 1; i < fields.size() && usable; ++i) {
      usable = fields[i - 1].offset + fields[i - 1].width <= fields[i].offset;
    }
    if (!usable) {
      continue;
    }
    function.pointer_structs.push_back(
        IrPointerStruct{parameter.name, base, parameter.name + "_fields", std::move(fields)});
  }
}

void recover_stack_variables(IrFunction& function, Architecture architecture) {
  function.local_variables.clear();

  const std::string stack_family = architecture == Architecture::AArch64 ? "sp" : "rsp";
  const std::string frame_family = architecture == Architecture::AArch64 ? "x29" : "rbp";
  const StackDeltas deltas = stack_deltas(function, architecture);
  const std::int64_t return_address = deltas.return_address_size;

  auto is_frame_reg = [&](std::string_view reg) {
    return internal::register_family(std::string(reg)) == frame_family;
  };
  auto is_stack_reg = [&](std::string_view reg) {
    return internal::register_family(std::string(reg)) == stack_family;
  };

  // One name per slot, so both views of a slot (through rbp and through rsp) print the same
  // variable. A slot at or above the return address is an argument; below it is a local.
  std::map<std::int64_t, std::string> slot_names;
  auto slot_name = [&](std::int64_t slot, bool& is_parameter) -> std::string {
    is_parameter = slot >= return_address;
    const auto found = slot_names.find(slot);
    if (found != slot_names.end()) {
      return found->second;
    }
    char buffer[32];
    std::string name;
    if (is_parameter) {
      std::snprintf(buffer, sizeof(buffer), "arg_%llx", static_cast<unsigned long long>(slot));
      name = buffer;
    } else if (return_address != 0 && slot == 0) {
      name = "saved_ret";
    } else if (return_address != 0 && slot == -return_address) {
      name = "saved_fp";
    } else if (slot < 0) {
      std::snprintf(buffer, sizeof(buffer), "local_%llx", static_cast<unsigned long long>(-slot));
      name = buffer;
    } else {
      std::snprintf(buffer, sizeof(buffer), "saved_%llx", static_cast<unsigned long long>(slot));
      name = buffer;
    }
    slot_names.emplace(slot, name);
    return name;
  };

  std::set<std::pair<std::string, std::int64_t>> seen;
  auto add = [&](const IrOperand& op, std::string name, bool is_parameter) {
    const auto displacement = static_cast<std::int64_t>(op.constant);
    if (!seen.emplace(op.reg, displacement).second) {
      return;
    }
    IrLocalVariable var;
    var.name = std::move(name);
    var.width = op.width != 0 ? op.width : 4;
    var.offset = displacement;
    var.base_reg = op.reg;
    var.is_parameter = is_parameter;
    function.local_variables.push_back(std::move(var));
  };

  for (std::size_t block = 0; block < function.blocks.size(); ++block) {
    const auto& statements = function.blocks[block].statements;
    for (std::size_t index = 0; index < statements.size(); ++index) {
      const IrStatement& statement = statements[index];
      const StackDelta* delta = deltas.statement(static_cast<std::uint32_t>(block), index);
      std::optional<std::int64_t> frame_offset;
      if (block < deltas.frame_pointer.size() && index < deltas.frame_pointer[block].size()) {
        frame_offset = deltas.frame_pointer[block][index];
      }
      for (const IrOperand* op : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        if (op->kind != IrOperandKind::Memory || op->reg.empty() || !op->index.empty()) {
          continue;
        }
        const auto displacement = static_cast<std::int64_t>(op->constant);
        std::optional<std::int64_t> base;
        if (is_stack_reg(op->reg)) {
          base = delta != nullptr ? delta->before : std::nullopt;
        } else if (is_frame_reg(op->reg)) {
          base = frame_offset;
        } else {
          continue;
        }
        if (base.has_value()) {
          bool is_parameter = false;
          const std::string name = slot_name(*base + displacement, is_parameter);
          add(*op, name, is_parameter);
          continue;
        }
        // Unknown offset: keep the literal register and displacement.
        char buffer[32];
        std::string name;
        bool is_parameter = false;
        if (is_stack_reg(op->reg)) {
          if (displacement >= 0) {
            std::snprintf(buffer, sizeof(buffer), "local_sp_%llx",
                          static_cast<unsigned long long>(displacement));
          } else {
            std::snprintf(buffer, sizeof(buffer), "local_sp_neg_%llx",
                          static_cast<unsigned long long>(-displacement));
          }
          name = buffer;
        } else if (displacement > 0) {
          std::snprintf(buffer, sizeof(buffer), "arg_%llx",
                        static_cast<unsigned long long>(displacement));
          name = buffer;
          is_parameter = true;
        } else if (displacement < 0) {
          std::snprintf(buffer, sizeof(buffer), "local_%llx",
                        static_cast<unsigned long long>(-displacement));
          name = buffer;
        } else {
          name = "saved_fp";
        }
        add(*op, name, is_parameter);
      }
    }
  }

  std::sort(function.local_variables.begin(), function.local_variables.end(),
            [](const IrLocalVariable& a, const IrLocalVariable& b) {
              if (a.is_parameter != b.is_parameter) {
                return a.is_parameter < b.is_parameter;
              }
              return a.offset < b.offset;
            });
}

namespace internal {

void arrange_loop_tests(IrFunction& function) {
  // A loop that a compiler lays out with its test at the bottom and a jump to the test on entry:
  //   goto test;  body: ...; goto test;  test: if (c) goto body;  exit: ...
  // becomes a while loop in block order, with the test first and its condition negated:
  //   test: if (!c) goto exit;  body: ...; goto test;  exit: ...
  // The two adjacent blocks are swapped and every reference is renumbered. The blocks run in the
  // same order and the test reads the same flags, so the change is exact. Only this shape is
  // changed: the body ends with an explicit branch to the test, the block before the body does
  // not fall into it, and the test ends with a conditional branch back to the body whose
  // condition has an exact complement.
  std::vector<IrBlock>& blocks = function.blocks;
  for (std::size_t test = 2; test + 1 < blocks.size(); ++test) {
    const std::size_t body = test - 1;
    const IrBlock& before = blocks[test - 2];
    if (before.statements.empty()) {
      continue;  // falls through into the body
    }
    const IrOp before_op = before.statements.back().op;
    if (before_op != IrOp::Branch && before_op != IrOp::Switch && before_op != IrOp::Return) {
      continue;  // a conditional branch or a fall-through would fall into the body
    }
    IrBlock& body_block = blocks[body];
    if (body_block.statements.empty()) {
      continue;
    }
    const IrStatement& enter = body_block.statements.back();
    if (enter.op != IrOp::Branch || enter.a.kind != IrOperandKind::Block || enter.a.block != test) {
      continue;
    }
    IrBlock& test_block = blocks[test];
    if (test_block.statements.empty()) {
      continue;
    }
    IrStatement& test_branch = test_block.statements.back();
    if (test_branch.op != IrOp::CondBranch || test_branch.b.kind != IrOperandKind::Block ||
        test_branch.b.block != body || test_branch.condition == IrCondition::None) {
      continue;
    }
    const IrCondition* complement = complement_of(test_branch.condition);
    if (complement == nullptr) {
      continue;
    }
    // The test now jumps to the exit when its complement holds and falls through into the body.
    test_branch.condition = *complement;
    test_branch.b = IrOperand::block_ref(static_cast<std::uint32_t>(test + 1));
    std::swap(blocks[body], blocks[test]);

    const auto renumber = [body, test](std::uint32_t index) -> std::uint32_t {
      if (index == body) {
        return static_cast<std::uint32_t>(test);
      }
      if (index == test) {
        return static_cast<std::uint32_t>(body);
      }
      return index;
    };
    for (IrBlock& block : blocks) {
      for (IrStatement& statement : block.statements) {
        for (IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
          if (operand->kind == IrOperandKind::Block) {
            operand->block = renumber(operand->block);
          }
        }
        for (IrSwitchCase& switch_case : statement.switch_cases) {
          switch_case.target_block = renumber(switch_case.target_block);
        }
      }
    }
  }
}

}  // namespace internal

void run_ir_passes(IrFunction& function, const PassOptions& options) {
  infer_signature(function, options.architecture, options.format);
  if (options.after_pass) {
    options.after_pass("infer_signature", function);
  }
  // The statement passes run after the signature is inferred, so the parameters do not
  // change when a read of an argument register is removed. A parameter that the code spills
  // to the stack and reloads (an unoptimised build) is read through the copies that the slot
  // forwarding and the copy propagation leave, so the accesses it makes are recovered below.
  internal::forward_slot_copies(function);
  if (options.after_pass) {
    options.after_pass("forward_slot_copies", function);
  }
  internal::propagate_copies(function);
  if (options.after_pass) {
    options.after_pass("propagate_copies", function);
  }
  recover_pointer_structs(function);
  if (options.after_pass) {
    options.after_pass("recover_pointer_structs", function);
  }
  internal::remove_dead_temporaries(function);
  if (options.after_pass) {
    options.after_pass("remove_dead_temporaries", function);
  }
  internal::remove_dead_register_writes(function);
  if (options.after_pass) {
    options.after_pass("remove_dead_register_writes", function);
  }
  // The register writes removed above can leave temporaries with no reader.
  internal::remove_dead_temporaries(function);
  if (options.after_pass) {
    options.after_pass("remove_dead_temporaries", function);
  }
  internal::forward_compare_loads(function);
  if (options.after_pass) {
    options.after_pass("forward_compare_loads", function);
  }
  // Last, so the blocks are laid out as the loops read: a block order change does not affect
  // the dataflow the passes above compute.
  internal::arrange_loop_tests(function);
  if (options.after_pass) {
    options.after_pass("arrange_loop_tests", function);
  }
}

bool is_zeroing_idiom(const IrStatement& statement) noexcept {
  return (statement.op == IrOp::Xor || statement.op == IrOp::Sub) &&
         statement.a.kind == IrOperandKind::Register &&
         statement.b.kind == IrOperandKind::Register && !statement.a.reg.empty() &&
         statement.a.reg == statement.b.reg && statement.a.width == statement.b.width;
}

}  // namespace donkey
