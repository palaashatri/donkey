#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"
#include "donkey/core/status.h"

namespace donkey {

/// A deliberately small, verifiable IR. It is produced only by the x86-64
/// lifter today; no pseudocode is ever synthesised from strings or a model.
enum class IrOp : std::uint8_t {
  Nop = 0,
  Assign,           ///< dest = a
  Add,              ///< dest = a + b
  Sub,              ///< dest = a - b
  Mul,              ///< dest = a * b
  And,              ///< dest = a & b
  Or,               ///< dest = a | b
  Xor,              ///< dest = a ^ b
  Shl,              ///< dest = a << b
  Shr,              ///< dest = a >> b (logical)
  Sar,              ///< dest = a >> b (arithmetic)
  ZeroExtend,       ///< dest = (dest.width)a, zero-extended
  SignExtend,       ///< dest = (dest.width)a, sign-extended
  Lea,              ///< dest = address of a     (a is a memory operand)
  Load,             ///< dest = *(width*)a        (a is a memory operand)
  Store,            ///< *(width*)a = b           (a is a memory operand)
  Call,             ///< dest = call(a)           (a is a constant address, 0 = indirect)
  Return,           ///< return a (a may be None)
  Branch,           ///< goto block a.block
  CondBranch,       ///< if (condition over a) goto block b.block
  Switch,           ///< switch (dest) { case: goto target_block; default: goto a.block; }
  Compare,          ///< flags = a <condition> b
  Test,             ///< flags = a & b
  Unsupported,      ///< an instruction the lifter does not model; `text` is raw
  CondAssign,       ///< if (condition over the last Compare/Test) dest = a  (cmovcc, setcc)
  AddCarry,         ///< dest = a + b + CF, CF taken from the last Compare/Test in the block (adc)
  SubBorrow,        ///< dest = a - b - CF, CF taken from the last Compare/Test in the block (sbb)
  MulHighUnsigned,  ///< dest = high part of a * b, unsigned (mul)
  MulHighSigned,    ///< dest = high part of a * b, signed (imul one operand)
  DivUnsigned,      ///< dest = (a:b) / c, the 2w-byte dividend a:b (high:low); fault on overflow
  DivSigned,        ///< dest = (a:b) / c, signed (idiv); fault on overflow
  RemUnsigned,      ///< dest = (a:b) % c, unsigned
  RemSigned,        ///< dest = (a:b) % c, signed
  CountTrailingZeros,  ///< dest = trailing zero bits of a; a == 0 gives the operand width in bits
  CountLeadingZeros,   ///< dest = leading zero bits of a; a == 0 gives the operand width in bits
  PopCount,            ///< dest = number of set bits in a
  ByteSwap,            ///< dest = a with its bytes in reverse order (bswap)
  // Conditional compare (AArch64 ccmp and ccmn). It sets the flags, which the
  // interpreter then holds as an explicit NZCV value: if `condition` holds over
  // the current flags, NZCV is the flags of a - b (CondCompare) or of a + b
  // (CondCompareAdd); otherwise NZCV is the constant c, 0 to 15, in bits N Z C V.
  // IrCondition::None means unconditionally: AArch64 cmn and adds.
  CondCompare,     ///< flags = condition ? flags(a - b) : c
  CondCompareAdd,  ///< flags = condition ? flags(a + b) : c
  // Add with carry that sets the flags (AArch64 adcs, and sbcs with the lifter's
  // NOT of b): dest = a + b + C, and NZCV is the flags of that addition, with C
  // the carry out and V the signed overflow. The carry in is read from the flags
  // before, as AddCarry reads it.
  AddCarryFlags,
  // Floating point. A float is 4 bytes (IEEE single) and a double 8 bytes. The
  // width of the statement is the width of the floating-point values it reads or
  // produces. The operands hold the bits of those values.
  FAdd,           ///< dest = a + b
  FSub,           ///< dest = a - b
  FMul,           ///< dest = a * b
  FDiv,           ///< dest = a / b
  FSqrt,          ///< dest = sqrt(a)
  FNeg,           ///< dest = -a: flips the sign bit, NaN included
  FAbs,           ///< dest = |a|: clears the sign bit, NaN included
  FCompare,       ///< flags = compare(a, b), set as ucomis* (x86) or fcmp (AArch64) set them
  IntToFloat,     ///< dest (float) = a (signed integer of a's width), rounded to nearest
  UIntToFloat,    ///< dest (float) = a (unsigned integer of a's width), rounded to nearest
  FloatToInt,     ///< dest (integer) = a (float of a's width) truncated toward zero
  FloatExtend,    ///< dest (double) = a (float), exact
  FloatTruncate,  ///< dest (float) = a (double), rounded to nearest
  // Fused multiply-add with one rounding (AArch64 fmadd and fmsub). FMulAdd is
  // dest = a * b + c; FMulSub is dest = c - a * b. Both follow the AArch64 rules.
  FMulAdd,
  FMulSub,
  // Packed saturating arithmetic (x86 padds*/psubs*): each lane's result is
  // clamped to the lane range instead of wrapping. The signed forms clamp
  // to the signed range of the lane width and the unsigned forms to
  // [0, 2^(8*width) - 1]. These operations exist only as whole 16- or
  // 32-byte packed statements with a lane width of 1 or 2 bytes (the lane
  // width of the saturating forms SSE defines); `verify_ir` rejects every
  // other width, and the interpreter refuses them elsewhere rather than
  // saturating at 64 bits.
  SaturatingAddSigned,
  SaturatingAddUnsigned,
  SaturatingSubSigned,
  SaturatingSubUnsigned,
  /// Packed widening unsigned dword multiply (pmuludq): each 64-bit result
  /// lane is the product of the corresponding even 32-bit input lanes,
  /// zero-extended; the odd input lanes are ignored. Whole 16- or 32-byte
  /// statements only, with lane width 4 naming the input lane width.
  MultiplyUnsignedDwords,
  /// Packed compare to an all-ones mask (pcmpeqb/w/d): each result lane is
  /// all ones when the corresponding input lanes are equal and zero
  /// otherwise. Whole 16- or 32-byte statements only, with a lane width of
  /// 1, 2 or 4 bytes.
  CompareEqualMask,
  /// Packed per-lane shifts (psrlw/psllw/psraw, psrld/pslld/psrad,
  /// psrlq/psllq): each lane of `a` is shifted by the count in `b` (the low
  /// 64 bits of a 128-bit count operand, or an immediate constant), within
  /// its lane. A count at or past the lane width in bits shifts a logical
  /// or left lane to zero and an arithmetic lane to its sign fill; the
  /// count is never masked to the lane width. Whole 16- or 32-byte
  /// statements only, with a lane width of 2, 4 or 8 bytes (arithmetic
  /// right shifts at 2 and 4 only: no psraq exists).
  PackedShiftLeft,
  PackedShiftRightLogical,
  PackedShiftRightArithmetic,
  /// Packed byte shifts (pslldq/psrldq): the whole 128-bit lane of `a` is
  /// shifted by `b` bytes (an immediate constant), zero filling; a count
  /// of 16 or more bytes gives zero. Whole 16- or 32-byte statements only,
  /// with lane width 16 naming the 128-bit lane (one per 128-bit half).
  PackedByteShiftLeft,
  PackedByteShiftRightLogical,
  /// Packed byte shuffle (pshufb): each result byte comes from the same
  /// 128-bit lane of `a` at the index in the corresponding byte of `b`,
  /// or is zero when that index byte's high bit is set; the other index
  /// bits wrap within the lane. Whole 16- or 32-byte statements only,
  /// with lane width 1.
  PackedShuffleBytes,
  /// Packed bitwise and-not (the VEX integer logical vpandn, and the legacy
  /// pandn lowered the same way): dest = ~a & b. Whole 16- or 32-byte
  /// statements only, like the wide And/Or/Xor of the same group.
  AndNot,
  /// Packed high multiply (pmulhw/pmulhuw): each 16-bit result lane is the
  /// high half of the product of the corresponding 16-bit input lanes,
  /// signed (pmulhw) or unsigned (pmulhuw). Whole 16- or 32-byte statements
  /// only, with lane width 2.
  MultiplyHighSigned,
  MultiplyHighUnsigned,
  /// Packed multiply-add (pmaddwd): each 32-bit result lane is the sum of
  /// the products of two adjacent signed 16-bit input lanes of `a` and `b`,
  /// wrapping at 32 bits. Whole 16- or 32-byte statements only, lane width 2.
  MultiplyAddAdjacent,
  /// Packed horizontal add/subtract (phaddw/phaddd, phsubw/phsubd): within
  /// each 128-bit lane, adjacent pairs of lanes of `a` are added (or
  /// subtracted), then the same for `b`, and the results concatenated into
  /// the lane. Whole 16- or 32-byte statements only, lane width 2 or 4.
  PackedHorizontalAdd,
  PackedHorizontalSub,
  /// Packed dword shuffle (pshufd / vpshufd): each 32-bit result lane is
  /// selected within its 128-bit lane from `a` by the corresponding 2-bit
  /// field of the 8-bit immediate constant `b` (`(b >> (2 * lane)) & 3`).
  /// Width 16 (legacy SSE2 or VEX.128) or width 32 (VEX.256), lane width 4.
  PackedShuffleDwords,
  /// Packed interleave low/high (punpckl*/punpckh* and vpunpckl*/vpunpckh*):
  /// within each 128-bit lane, interleaves lanes from the low (PackedUnpackLow)
  /// or high (PackedUnpackHigh) 64-bit half of `a` (even result lanes) and `b`
  /// (odd result lanes). Width 16 (legacy SSE2 or VEX.128) or width 32
  /// (VEX.256), lane width 1, 2, 4 or 8.
  PackedUnpackLow,
  PackedUnpackHigh,
  /// Packed word shuffle (pshuflw/pshufhw and vpshuflw/vpshufhw): within each
  /// 128-bit lane, shuffles the low (PackedShuffleLowWords) or high
  /// (PackedShuffleHighWords) four 16-bit lanes of `a` by the four 2-bit
  /// fields of the 8-bit immediate constant `b` and copies the other four
  /// 16-bit lanes unchanged. Width 16 or 32, lane width 2.
  PackedShuffleLowWords,
  PackedShuffleHighWords,
  /// Two-operand packed shuffle (shufps/vshufps at lane width 4,
  /// shufpd/vshufpd at lane width 8): within each 128-bit lane, selects the
  /// low half of the lane from `a` and the high half from `b` using the 8-bit
  /// immediate constant `c`. For 256-bit `vshufpd`, the upper 128-bit lane
  /// uses bits 2 and 3 of `c`. Width 16 or 32, lane width 4 or 8.
  PackedShuffleTwo,
  /// Packed scalar broadcast (vpbroadcastb/w/d/q, vbroadcastss/sd): replicates
  /// the scalar operand `a` (register, memory or constant of width
  /// `lane_width`) across every lane of the destination. Width 16 or 32, lane
  /// width 1, 2, 4 or 8.
  PackedBroadcast,
};

const char* ir_op_name(IrOp op) noexcept;

enum class IrCondition : std::uint8_t {
  None = 0,
  Equal,
  NotEqual,
  UnsignedLess,
  UnsignedGreaterEqual,
  UnsignedGreater,
  UnsignedLessEqual,
  SignedLess,
  SignedGreaterEqual,
  SignedGreater,
  SignedLessEqual,
  Zero,
  NonZero,
  Negative,
  Positive,
  Overflow,
  NoOverflow,
  Carry,
  NoCarry,
  // x86 PF after ucomis*: set when the comparison was unordered. AArch64 has no
  // parity flag, so these are never asked of AArch64 flags.
  Parity,
  NoParity,
};

const char* ir_condition_name(IrCondition condition) noexcept;
/// Textual form of a condition for a comparison between two operands.
const char* ir_condition_operator(IrCondition condition) noexcept;

enum class IrOperandKind : std::uint8_t {
  None = 0,
  Constant,
  Register,
  Memory,
  Block,
};

/// A stable name for an operand kind: "none", "constant", "register", "memory" or "block".
/// Used by the versioned JSON form (donkey/ir/ir_json.h); never an enum ordinal, which a new
/// kind would silently renumber.
const char* ir_operand_kind_name(IrOperandKind kind) noexcept;

struct IrOperand {
  IrOperandKind kind = IrOperandKind::None;
  /// Constant value or displacement.
  std::uint64_t constant = 0;
  /// Register name, or base register for a memory operand.
  std::string reg;
  /// Index register for a memory operand.
  std::string index;
  std::int32_t scale = 1;
  /// Target block index for Block operands.
  std::uint32_t block = 0;
  /// Access/operation width in bytes. Width 16 exists for assign, load and
  /// store moves (G08-T3 stage 1) and for packed arithmetic with a lane width
  /// (stage 3); width 32 carries the same statement kinds over two 128-bit
  /// lanes (stage 4). `verify_ir` rejects every other wide use. The
  /// interpreter's register file holds a vector register whole (stage 2,
  /// extended to 256 bits in stage 4): its 8-byte views are its quarters.
  std::uint8_t width = 0;
  /// Display name for a memory operand that is a named frame slot (G04-T4), or for a register
  /// operand whose register the user renamed (G12-T3, `reg:<register>`). The access is
  /// unchanged; only the text of the operand is replaced. Empty when unnamed.
  std::string name;

  [[nodiscard]] static IrOperand none() { return {}; }
  [[nodiscard]] static IrOperand constant_value(std::uint64_t value, std::uint8_t width);
  [[nodiscard]] static IrOperand register_ref(std::string name, std::uint8_t width);
  [[nodiscard]] static IrOperand block_ref(std::uint32_t index);
  [[nodiscard]] static IrOperand memory_reference(std::string base_reg, std::string index_reg,
                                                  std::int32_t scale, std::int64_t displacement,
                                                  std::uint8_t width) {
    IrOperand op;
    op.kind = IrOperandKind::Memory;
    op.reg = std::move(base_reg);
    op.index = std::move(index_reg);
    op.scale = scale;
    op.constant = static_cast<std::uint64_t>(displacement);
    op.width = width;
    return op;
  }
};

struct IrSwitchCase {
  std::uint64_t value = 0;
  std::uint32_t target_block = 0;
};

/// The architecture whose floating-point rules an operation follows where they
/// differ: the NaN an invalid operation produces, the integer a conversion gives
/// for a NaN or an out-of-range value, and the flags a comparison sets.
enum class IrFloatModel : std::uint8_t { X86, AArch64 };

/// A stable name for a float model: "x86" or "aarch64".
const char* ir_float_model_name(IrFloatModel model) noexcept;

struct IrStatement {
  IrOp op = IrOp::Nop;
  IrOperand dest;
  IrOperand a;
  IrOperand b;
  /// Third operand: the divisor of the Div and Rem operations.
  IrOperand c;
  IrCondition condition = IrCondition::None;
  /// Only for the floating-point operations.
  IrFloatModel float_model = IrFloatModel::X86;
  std::uint8_t width = 0;
  /// Only for the final OR of a merge into a register family: the width, in bytes, of
  /// the value merged in (a sub-word write, or a single-precision result). Zero otherwise.
  /// Return inference reads the width of the value a register holds from this field.
  std::uint8_t merged_width = 0;
  /// Only for a width-16 or width-32 packed arithmetic statement (G08-T3
  /// stages 3 and 4): the lane width in bytes the operation applies per lane
  /// (4 or 8 for packed floating point, four float lanes or two double lanes
  /// per 128-bit lane; 1, 2, 4 or 8 for packed integer add/subtract; 1 or 2
  /// for saturating add/subtract; 2 or 4 for a packed low multiply, whose
  /// `Mul` operation it shares; 4 for the widening unsigned dword multiply
  /// (the input lane width; result lanes are 8 bytes); 1, 2 or 4 for a
  /// compare-to-mask; 4 for PackedShuffleDwords; 2 for
  /// PackedShuffleLowWords/PackedShuffleHighWords; 4 or 8 for
  /// PackedShuffleTwo; 1, 2, 4 or 8 for PackedUnpackLow/PackedUnpackHigh and
  /// PackedBroadcast). Zero for every other statement.
  std::uint8_t lane_width = 0;
  /// Address of the machine instruction this statement came from (0 for
  /// synthesized statements).
  std::uint64_t source_address = 0;
  /// Raw text for Unsupported statements only.
  std::string text;
  /// Case targets for Switch operations (dest is selector expression, a is default block).
  std::vector<IrSwitchCase> switch_cases;
  /// False for an AArch64 adc or sbc without the S suffix: it reads the flags and leaves them
  /// as they were, so the next carry reader reads the same carry. Every other statement sets
  /// flags (or may, when the IR does not model that).
  bool writes_flags = true;
  /// Only for Call (G21): the argument operands, in ABI order, each read at the call. Empty for a
  /// call whose signature is not known. The result, when the callee returns a value, is `dest`.
  std::vector<IrOperand> call_arguments;
  /// Only for Call (G21): the argument list and the result come from the callee's signature as
  /// this lifter inferred it from the callee's register use (an inference, not debug information).
  bool signature_inferred = false;
  /// Only for a Call (G24-T3): the callee does not return (a bound no-return import, or a function
  /// propagated from one). The call is followed, in its block, by a Return marked `unreachable`.
  bool no_return = false;
  /// Only for a Call (G23-T4): the landing pad of the Itanium LSDA call-site range that holds it,
  /// or 0. Exception handling is not modelled: the handler is not reached from this statement in
  /// the IR, and the function stays Partial. The printer marks the call with it.
  std::uint64_t exception_handler = 0;
  /// Only for a Return (G24-T3): the block's last statement after a `no_return` call. It is never
  /// reached: it prints nothing, and the evaluator stops at the call before it.
  bool unreachable = false;
  /// Only for a resolved Call: the register families the callee's own IR writes. The callee is
  /// Complete and makes no calls, so these are every register it can change; a caller-saved
  /// register outside this set keeps its value across the call (the clobber check uses this).
  std::vector<std::string> call_writes;
  /// Only for a Call whose target set was proven (G21-T6-S3): every function the call can reach,
  /// sorted and unique. Non-empty only with `signature_inferred`, never with `call_model` or
  /// `signature_source`. The call's operand stays what it was (a register or a memory reference),
  /// never a constant: a proven target is not printed as a direct call. The arguments are the
  /// agreement of the targets' summaries and `call_writes` the union of their write sets.
  std::vector<std::uint64_t> indirect_targets;
  /// Only for Call (G21-T7): the C library function the call runs, when its target is an import
  /// shown to bind to the C library and the function has an executable model
  /// (donkey/ir/libc_models.h). The arguments then come from the function's C prototype (not an
  /// inference), the result is `dest`, and the call may change every caller-saved register.
  std::string call_model;
  /// Only for a Call whose arguments come from a library prototype (G22-T4): the library that
  /// declared it (`musl-libc 1.2.4`). The callee is an import with no body here, so the call is
  /// not executed and its caller is not Complete; `signature_inferred` stays false.
  std::string signature_source;
  /// Only for an indirect Call whose vtable slot was proved (G10-T3): the method the slot names,
  /// or every possible one joined by " | " when the dynamic type is not one value. Display only:
  /// the call stays indirect and the IR is not changed.
  std::string virtual_call_name;
  /// True for legacy SSE width-16 register writes, which leave bits 255:128
  /// unmodified. False (default) for VEX.128 writes, which zero bits 255:128.
  bool preserve_upper_lane = false;
};

/// The `signature_source` of a call of a no-return import with a fixed C prototype (G21-T5): its
/// arguments are the prototype's, it has no result, and it must not return (`no_return`).
inline constexpr std::string_view kNoReturnPrototypeSource =
    "the runtime library (does not return)";

struct IrBlock {
  std::uint64_t address = 0;
  std::vector<IrStatement> statements;
};

/// One inferred incoming argument. The name is synthetic (`a0`, `a1`, …)
/// because no debug information, symbol table or type system is consulted.
struct IrParameter {
  std::string name;
  /// Width of the register the value is read from, in bytes.
  std::uint8_t width = 8;
  /// ABI register the value arrives in (`rdi`, `x0`, …).
  std::string abi_register;
  /// The value is floating-point (an XMM, s, d or v register): it is rendered as float or
  /// double, not as an integer of the same width.
  bool floating_point = false;
  /// Set by apply_prototype when the parameter is a pointer to this structure
  /// (`struct corpus_point *`). Empty when no prototype applies.
  std::string pointee_struct;
  /// The user's type for this parameter (G12-T3), as a whole C declaration with the parameter's
  /// name in it (`char *count`). Set only by apply_user_local_types; empty when untyped, and the
  /// printer then derives the type from the width as before. Display only: neither the evaluator
  /// nor the verifier reads it, so a type never changes what the function computes.
  std::string user_declaration;
};

struct IrLocalVariable {
  std::string name;
  std::uint8_t width = 4;
  std::int64_t offset = 0;
  std::string base_reg;
  bool is_parameter = false;
  /// The user's type for this slot (G12-T3), as a whole C declaration with the slot's name in it
  /// (`int total[4]`). Set only by apply_user_local_types; empty when untyped, and the printer
  /// then declares the width as before. Display only, like IrParameter::user_declaration.
  std::string user_declaration;
};

/// A field of a structure reached through a pointer parameter.
struct IrStructField {
  std::int64_t offset = 0;
  std::uint8_t width = 0;
  /// The member's name when a prototype supplied it (apply_prototype); empty
  /// otherwise, and the field then renders as `f_<offset>`.
  std::string name;
};

/// A layout inferred from constant-offset accesses through a pointer
/// parameter the function never reassigns. Only accessed fields are known;
/// gaps and the total size are not.
struct IrPointerStruct {
  std::string parameter;      ///< "a0"
  std::string base_register;  ///< "rdi", "x0"
  std::string type_name;      ///< "a0_fields", or the prototype's structure name
  std::vector<IrStructField> fields;
  /// True when a prototype named the structure: the printer then shows the
  /// real name and member names, not an inferred `struct a0_fields` block.
  bool applied = false;
};

/// A call the lifter could not give arguments and a result (G21 call census), and why: what kind
/// of target it has. Measurement only; the call itself stays in the IR as it is.
struct IrUnresolvedCall {
  enum class Kind : std::uint8_t {
    /// A direct call of an import stub (a PLT entry or an import thunk) with no model or prototype.
    Import,
    /// A call through an import's GOT or IAT slot (`call *slot`) with no model.
    ImportSlot,
    /// A direct call of a function of this image whose summary did not resolve: it is Partial, it
    /// reads a stack argument it cannot prove, it is on a cycle, or it is deeper than the depth
    /// limit.
    SameImage,
    /// A direct call of an address that is no function the analysis found.
    UnknownTarget,
    /// A call through a register or memory that is no import slot.
    Indirect,
    /// An AArch64 call, as output of a CLI before G21-T6-S1 classified AArch64 calls by target
    /// kind like every other architecture. Kept so old census output still reads.
    AArch64,
  };
  /// The operand class of a call through a register or memory (G21-T6-S1): the evidence that
  /// would resolve it, or why it cannot be resolved. None for a direct call.
  enum class OperandClass : std::uint8_t {
    None,
    /// The address is an import's GOT or IAT slot: the import paths own it.
    ImportSlot,
    /// The analysis proved the targets of a bounded table (G24-T7).
    BoundedTable,
    /// The RTTI proof names the slot (G10-T3). Display only: the call stays indirect.
    VtableSlot,
    /// A fixed data address that is no import slot.
    DataSlot,
    /// The operand is a register.
    Register,
    /// Anything else: memory through registers, with no proof.
    Other,
  };
  std::uint64_t address = 0;  ///< the call instruction
  std::uint64_t target = 0;   ///< the called address, or the slot address; 0 when indirect
  Kind kind = Kind::Indirect;
  OperandClass operand_class = OperandClass::None;
  /// The targets the analysis proved for this site (a bounded table), sorted and unique; empty
  /// otherwise.
  std::vector<std::uint64_t> targets;
  /// The targets of the bounded table that are not function starts: they would make the record
  /// T6-S2 defines incomplete.
  std::size_t dropped_targets = 0;
  std::string name;  ///< the import's name for Import and ImportSlot; empty otherwise
};

/// A stable name for a kind: "import", "import_slot", "same_image", "unknown_target", "indirect",
/// "aarch64".
[[nodiscard]] const char* unresolved_call_kind_name(IrUnresolvedCall::Kind kind) noexcept;

/// A stable name for an operand class: "import_slot", "bounded_table", "vtable_slot", "data_slot",
/// "register", "other", and "" for None.
[[nodiscard]] const char* unresolved_call_class_name(
    IrUnresolvedCall::OperandClass operand_class) noexcept;

/// A structured reason attached to a lifted function (whole-function when `address` is nullopt,
/// or bound to the call, branch, return, or instruction at `*address`, including `0x0`, #402).
struct IrNote {
  std::string code;  ///< stable machine-readable tag, e.g. "call_args_unknown"
  std::string text;  ///< human-readable explanation
  std::optional<std::uint64_t> address =
      std::nullopt;  ///< nullopt = whole-function; set = instruction address
};

struct IrFunction {
  std::uint64_t address = 0;
  std::string name;
  std::vector<IrBlock> blocks;
  bool partial = false;
  std::vector<std::string> notes;
  /// Structured notes with machine-readable code and optional affected instruction address (#402).
  std::vector<IrNote> structured_notes;
  /// Indexed deduplication caches for `add_note_once` so recording many site-specific notes stays
  /// O(n log n) instead of O(n^2) (#402). Re-synced lazily if callers mutate `notes` or
  /// `structured_notes` directly.
  std::set<std::string> seen_note_texts_;
  std::size_t seen_note_texts_synced_ = 0;
  std::set<std::tuple<std::string, std::string, std::optional<std::uint64_t>>>
      seen_structured_notes_;
  std::size_t seen_structured_notes_synced_ = 0;

  /// Append a note to both `notes` (for backward compatibility) and `structured_notes`.
  void add_note(std::string code, std::string text,
                std::optional<std::uint64_t> note_address = std::nullopt) {
    if (seen_note_texts_synced_ == notes.size()) {
      seen_note_texts_.insert(text);
      ++seen_note_texts_synced_;
    }
    if (seen_structured_notes_synced_ == structured_notes.size()) {
      seen_structured_notes_.emplace(code, text, note_address);
      ++seen_structured_notes_synced_;
    }
    notes.push_back(text);
    structured_notes.push_back(IrNote{std::move(code), std::move(text), note_address});
  }

  /// Append a structured note unless an identical `(code, text, note_address)` is already present.
  /// The plain `notes` list avoids repeating the same `text` more than once.
  void add_note_once(std::string code, std::string text,
                     std::optional<std::uint64_t> note_address = std::nullopt) {
    if (seen_structured_notes_synced_ != structured_notes.size()) {
      seen_structured_notes_.clear();
      for (const IrNote& existing : structured_notes) {
        seen_structured_notes_.emplace(existing.code, existing.text, existing.address);
      }
      seen_structured_notes_synced_ = structured_notes.size();
    }
    if (!seen_structured_notes_.emplace(code, text, note_address).second) {
      return;
    }
    structured_notes.push_back(IrNote{std::move(code), text, note_address});
    ++seen_structured_notes_synced_;
    if (seen_note_texts_synced_ != notes.size()) {
      seen_note_texts_.clear();
      for (const std::string& existing_text : notes) {
        seen_note_texts_.insert(existing_text);
      }
      seen_note_texts_synced_ = notes.size();
    }
    if (seen_note_texts_.insert(text).second) {
      notes.push_back(std::move(text));
      ++seen_note_texts_synced_;
    }
  }
  /// Signature recovered from ABI register use. Empty `parameters` plus
  /// `return_width == 0` renders as `void f(void)`. This is an inference, not
  /// debug-info truth; `signature_inferred` records that it was derived here.
  std::vector<IrParameter> parameters;
  /// Width of the returned value in bytes; 0 means no value is returned.
  std::uint8_t return_width = 0;
  /// The returned value is floating-point (it is in xmm0, or in v0, d0 or s0).
  bool return_floating_point = false;
  bool signature_inferred = false;
  /// Stack local variables and arguments recovered from stack frames.
  std::vector<IrLocalVariable> local_variables;
  /// Structures recovered behind pointer parameters (recover_pointer_structs).
  std::vector<IrPointerStruct> pointer_structs;
  /// Names the printer shows for call targets (G24-T4), keyed by the called address, or for a call
  /// through a GOT slot (`call *slot(%rip)`), by the slot's address. Each name is a C identifier:
  /// an import's own name (`abort`), or a function's symbol or thunk name. A target with no entry
  /// prints as `sub_<hex>`. Display only: the IR and the evaluator use the address.
  std::map<std::uint64_t, std::string> call_names;
  /// The `call_names` keys that name an import (an import stub or a bound slot), not a function
  /// of this image. Only these may select an import hook's library behaviour.
  std::set<std::uint64_t> import_call_targets;
  /// Each call that stayed without arguments and a result, in address order (G21 call census).
  std::vector<IrUnresolvedCall> unresolved_calls;
};

/// Infer structure layouts behind pointer parameters: a parameter register
/// that is never written in the function (and no call clobbers), used as the
/// base of constant-offset memory accesses at two or more distinct offsets
/// with no overlapping fields. Rendering then shows `a0->f_8`. The IR itself
/// is unchanged.
void recover_pointer_structs(IrFunction& function);

/// Recover local variables and stack arguments from stack frame memory accesses. The stack
/// pointer and frame pointer offsets at each statement (G24-T6, stack_delta.h) map an access
/// through either register to its slot, so an access is named by where it is in the frame, not
/// by the stack pointer's value at that point: `[rbp - 0x18]` and `[rsp + 8]` after a 0x20-byte
/// frame are the same slot and get the same name. Accesses whose offset is unknown keep the
/// stack pointer's literal displacement in their name.
void recover_stack_variables(IrFunction& function, Architecture architecture);

struct PassOptions {
  /// Chooses the ABI for signature inference.
  Architecture architecture = Architecture::Unknown;
  BinaryFormat format = BinaryFormat::Unknown;
  /// Called after each pass with the pass name and the function as that pass
  /// left it. The callee must only read the function. The state before the
  /// first pass is not reported; a caller that needs it copies the function.
  std::function<void(std::string_view pass, const IrFunction& function)> after_pass;
};

/// Run the passes that follow lifting, in the fixed order lift_function uses:
/// signature inference, then pointer-structure recovery, then copy propagation,
/// dead temporary removal and removal of overwritten writes. The first two annotate
/// the function (parameters, return width, pointer_structs); the statement passes
/// make it smaller. None of them may change what the function computes. The decompiler corpus
/// interprets the IR before and after every pass to check this
/// (DecompilerCorpus.EveryPassPreservesSemantics).
void run_ir_passes(IrFunction& function, const PassOptions& options);

/// What the verifier checks against besides the function itself (G21-T6-S5).
struct IrVerifyContext {
  /// Every function start the analysis found, sorted and unique. When set, a proven indirect
  /// call target must be one of them: a target the analysis did not decode as a function start
  /// is a verifier error, never a warning. Null: the check is skipped (a hand-built function has
  /// no analysis behind it).
  const std::vector<std::uint64_t>* function_starts = nullptr;
};

/// Check structural invariants: operand widths, block indices, def-use order
/// within each block, and required block terminators. Returns InvalidData with
/// a precise message; never throws.
[[nodiscard]] Result<bool> verify_ir(const IrFunction& function);
/// The same, plus the checks that need what the analysis knows (G21-T6-S5): every proven
/// indirect call target is a decoded function start.
[[nodiscard]] Result<bool> verify_ir(const IrFunction& function, const IrVerifyContext& context);

/// True for `r ^ r` and `r - r` of one register at one width (`xor eax, eax`, `sub rax, rax`): the
/// result is 0 whatever the register holds, so the statement reads no value of it. A check of
/// which values a statement depends on (parameters, a register clobbered by a call) skips it.
[[nodiscard]] bool is_zeroing_idiom(const IrStatement& statement) noexcept;

struct PseudocodeLine {
  std::string text;
  std::uint64_t source_address = 0;
  /// Addresses of other statements this line prints in place: the step of a counted loop is
  /// printed in its `for (...)` header, which carries the init's address as `source_address`.
  std::vector<std::uint64_t> folded_addresses = {};
  /// Structured notes attached to the instruction(s) printed on this line (#402).
  std::vector<IrNote> notes = {};
  /// True when `source_address` names a real instruction (including `0x0` in raw binaries loaded
  /// at base 0); false for synthetic header, brace, label, and declaration lines (#402).
  bool has_source_address = false;
};

struct Pseudocode {
  std::string full_text;
  std::vector<PseudocodeLine> lines;
  /// Whole-function notes (plus any note whose address did not match a printed line, #402).
  std::vector<IrNote> function_notes;
};

/// How the pseudocode renders addresses that the user has given meaning to (G12-T2).
struct PseudocodeOptions {
  /// Address of a NUL-terminated string the user defined, to its C literal (quotes included). A
  /// `lea` of exactly that address, or a 4- or 8-byte constant assigned to a register that is
  /// exactly that address (a `mov` of an absolute address), prints the literal in place of the
  /// address. Other uses of the address print as before.
  std::map<std::uint64_t, std::string> string_literals;
  /// Function starts of the image, sorted and unique (G21-T6-S5). When set, the verifier that
  /// guards the printer also checks that every proven indirect call target is one of them.
  const std::vector<std::uint64_t>* function_starts = nullptr;
  /// When true (default for plain-text output), address-bearing notes are also printed as inline
  /// `/* note: ... */` comments at the end of the affected line. Desktop UI sets this false and
  /// renders interactive inline badges/tooltips from `PseudocodeLine::notes` instead (#402).
  bool inline_note_comments = true;
};

/// Verified C-like rendering of an IR function broken into line records with source addresses.
[[nodiscard]] Result<Pseudocode> format_pseudocode_lines(const IrFunction& function);
[[nodiscard]] Result<Pseudocode> format_pseudocode_lines(const IrFunction& function,
                                                         const PseudocodeOptions& options);

/// Verified C-like rendering of an IR function. Returns the verifier's
/// diagnostic if the IR is malformed; it never prints partial garbage.
[[nodiscard]] Result<std::string> format_pseudocode(const IrFunction& function);
[[nodiscard]] Result<std::string> format_pseudocode(const IrFunction& function,
                                                    const PseudocodeOptions& options);

/// How the printer shows a function's control flow (see classify_structure).
enum class StructureClass : std::uint8_t {
  Structured,      ///< printed as structured code, with no goto
  GotoStructured,  ///< printed as structured code, with goto for the edges no structure expresses
  Other,  ///< not printed as structured code (labelled form): an invalid graph, or one that nests
          ///< deeper than the structurer's bound of 128 levels
};

struct StructureVerdict {
  StructureClass cls = StructureClass::Other;
  /// Why the layout-based structurer rejected the function (GotoStructured), or why the graph is
  /// irreducible and could not be split (when that is the case), or the reason for Other.
  std::string reason;
  bool irreducible = false;  ///< a retreating edge enters a block that does not dominate it
  std::size_t gotos = 0;     ///< goto statements printed
  /// Candidate structures the control-flow check refused before the printed one passed.
  std::size_t oracle_rejections = 0;
  /// The first refusal of the control-flow check, or empty.
  std::string oracle_detail;
};

/// Classifies a function's printed control flow (G04-T5): structured, structured with gotos, or not
/// structured. Used by the printer note and by the audit tools.
[[nodiscard]] StructureVerdict classify_structure(const IrFunction& function);

}  // namespace donkey
