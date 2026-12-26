// Concrete interpreter for lifted IR: the oracle the differential decompiler
// tests compare against real compiled code.

#include "donkey/ir/eval.h"

#include "donkey/ir/libc_models.h"

#include "registers.h"

#include <set>
#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <optional>
#include <unordered_map>
#include <utility>

namespace donkey {
namespace {

std::uint64_t mask(std::uint8_t width) {
  return width >= 8 ? ~0ULL : ((1ULL << (width * 8U)) - 1U);
}

std::int64_t sign_extend(std::uint64_t value, std::uint8_t width);

/// NZCV in bits 3 to 0 (N, Z, C, V), as AArch64 sets them after a - b (add
/// false) or a + b (add true). C is the AArch64 carry: after a subtraction it is
/// set when there is no borrow.
std::uint8_t nzcv_of(bool add, std::uint64_t a, std::uint64_t b, std::uint8_t width) {
  const std::uint64_t m = mask(width);
  a &= m;
  b &= m;
  const std::uint64_t result = (add ? a + b : a - b) & m;
  const bool n = ((result >> (width * 8U - 1U)) & 1U) != 0;
  const bool z = result == 0;
  bool c = false;
  if (add) {
    c = width >= 8 ? (a + b) < a : ((a + b) >> (width * 8U)) != 0;
  } else {
    c = a >= b;
  }
  const std::int64_t sa = sign_extend(a, width);
  const std::int64_t sb = sign_extend(b, width);
  const bool result_negative = sign_extend(result, width) < 0;
  const bool v = add ? ((sa < 0) == (sb < 0)) && (result_negative != (sa < 0))
                     : ((sa < 0) != (sb < 0)) && (result_negative != (sa < 0));
  return static_cast<std::uint8_t>((n ? 8U : 0U) | (z ? 4U : 0U) | (c ? 2U : 0U) | (v ? 1U : 0U));
}

/// An addition with a carry in, as adcs computes it: the result and the NZCV that
/// the flags take. C is the carry out and V the signed overflow of a + b + carry.
struct AddWithCarry {
  std::uint64_t result = 0;
  std::uint8_t nzcv = 0;
};

AddWithCarry add_with_carry(std::uint64_t a, std::uint64_t b, bool carry_in, std::uint8_t width) {
  const std::uint64_t m = mask(width);
  a &= m;
  b &= m;
  const std::uint64_t in = carry_in ? 1U : 0U;
  std::uint64_t sum = 0;
  bool carry = false;
  if (width >= 8) {
    const std::uint64_t partial = a + b;
    const bool carry_from_pair = partial < a;
    sum = partial + in;
    // The two carries cannot both occur: a carry in needs partial == all ones.
    carry = carry_from_pair || sum < partial;
  } else {
    const std::uint64_t wide = a + b + in;
    sum = wide & m;
    carry = (wide >> (width * 8U)) != 0;
  }
  const std::uint64_t result = sum & m;
  const bool n = ((result >> (width * 8U - 1U)) & 1U) != 0;
  const bool z = result == 0;
  const bool a_negative = sign_extend(a, width) < 0;
  const bool b_negative = sign_extend(b, width) < 0;
  const bool result_negative = sign_extend(result, width) < 0;
  const bool v = (a_negative == b_negative) && (result_negative != a_negative);
  AddWithCarry out;
  out.result = result;
  out.nzcv =
      static_cast<std::uint8_t>((n ? 8U : 0U) | (z ? 4U : 0U) | (carry ? 2U : 0U) | (v ? 1U : 0U));
  return out;
}

// ---- floating point --------------------------------------------------------
// The bits of a float (width 4) or a double (width 8). Host arithmetic runs only
// on operands that are not NaN, in the operand's own precision, with the default
// round-to-nearest-even and no fast-math. NaN handling is explicit, so the
// result does not depend on the host's operand order.

bool fp_is_nan(std::uint64_t bits, std::uint8_t width) {
  if (width == 4) {
    return ((bits >> 23U) & 0xFFU) == 0xFFU && (bits & 0x7FFFFFU) != 0;
  }
  return ((bits >> 52U) & 0x7FFU) == 0x7FFU && (bits & 0xFFFFFFFFFFFFFULL) != 0;
}

/// A NaN with its quiet bit set and its payload kept.
std::uint64_t fp_quiet(std::uint64_t bits, std::uint8_t width) {
  return width == 4 ? ((bits | 0x400000ULL) & 0xFFFFFFFFULL) : (bits | (1ULL << 51U));
}

/// The NaN an invalid operation produces. x86 gives the negative "real indefinite"
/// NaN and AArch64 the positive default NaN; both were checked against native
/// execution (docs/SUPPORT_MATRIX.md, the floating-point corpus).
std::uint64_t fp_default_nan(IrFloatModel model, std::uint8_t width) {
  const bool negative = model == IrFloatModel::X86;
  if (width == 4) {
    return negative ? 0xFFC00000ULL : 0x7FC00000ULL;
  }
  return negative ? 0xFFF8000000000000ULL : 0x7FF8000000000000ULL;
}

/// The value of float or double bits, exactly, as a double.
double fp_as_double(std::uint64_t bits, std::uint8_t width) {
  if (width == 4) {
    return static_cast<double>(std::bit_cast<float>(static_cast<std::uint32_t>(bits)));
  }
  return std::bit_cast<double>(bits);
}

/// a + b, a - b, a * b or a / b. A NaN operand is returned quieted: the first one
/// when both are NaN, which both architectures do. An invalid operation (such as
/// inf - inf, or 0 / 0) returns the model's default NaN.
std::uint64_t fp_binary(IrOp op, std::uint64_t x, std::uint64_t y, std::uint8_t width,
                        IrFloatModel model) {
  if (fp_is_nan(x, width)) {
    return fp_quiet(x, width);
  }
  if (fp_is_nan(y, width)) {
    return fp_quiet(y, width);
  }
  if (width == 4) {
    const float a = std::bit_cast<float>(static_cast<std::uint32_t>(x));
    const float b = std::bit_cast<float>(static_cast<std::uint32_t>(y));
    const float r = op == IrOp::FAdd   ? a + b
                    : op == IrOp::FSub ? a - b
                    : op == IrOp::FMul ? a * b
                                       : a / b;
    return std::isnan(r) ? fp_default_nan(model, 4) : std::bit_cast<std::uint32_t>(r);
  }
  const double a = std::bit_cast<double>(x);
  const double b = std::bit_cast<double>(y);
  const double r = op == IrOp::FAdd   ? a + b
                   : op == IrOp::FSub ? a - b
                   : op == IrOp::FMul ? a * b
                                      : a / b;
  return std::isnan(r) ? fp_default_nan(model, 8) : std::bit_cast<std::uint64_t>(r);
}

/// Quarter `index` (0 to 3) of a wide value: its 8-byte quarters from the
/// low byte. A 16-byte value uses quarters 0 and 1 (`low` and `high`).
std::uint64_t wide_quarter(const IrWideValue& value, unsigned index) {
  switch (index) {
    case 0:
      return value.low;
    case 1:
      return value.high;
    case 2:
      return value.upper_low;
    default:
      return value.upper_high;
  }
}

std::uint64_t& wide_quarter_mut(IrWideValue& value, unsigned index) {
  switch (index) {
    case 0:
      return value.low;
    case 1:
      return value.high;
    case 2:
      return value.upper_low;
    default:
      return value.upper_high;
  }
}

/// One lane of a wide value (G08-T3 stages 3 and 4): lane `lane` of
/// `lane_width` bytes, counted from the low byte. A lane never straddles a
/// quarter, because every lane width divides 8.
std::uint64_t wide_lane(const IrWideValue& value, unsigned lane, std::uint8_t lane_width) {
  const unsigned bit = lane * static_cast<unsigned>(lane_width) * 8U;
  return (wide_quarter(value, bit / 64U) >> (bit % 64U)) & mask(lane_width);
}

void put_wide_lane(IrWideValue& value, unsigned lane, std::uint8_t lane_width, std::uint64_t bits) {
  const unsigned bit = lane * static_cast<unsigned>(lane_width) * 8U;
  std::uint64_t& quarter = wide_quarter_mut(value, bit / 64U);
  const unsigned shift = bit % 64U;
  const std::uint64_t field = mask(lane_width) << shift;
  quarter = (quarter & ~field) | ((bits & mask(lane_width)) << shift);
}

/// A packed floating-point operation on a whole 16- or 32-byte value
/// (G08-T3 stages 3 and 4): each lane is the scalar operation of the lane
/// width, with the scalar operation's per-lane NaN and rounding rules --
/// exactly the G08-T1 lane decomposition, evaluated inside one statement
/// (two 128-bit lanes for a 256-bit value).
IrWideValue packed_fp_wide(IrOp op, const IrWideValue& x, const IrWideValue& y,
                           std::uint8_t lane_width, unsigned total_bytes, IrFloatModel model) {
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / lane_width; ++lane) {
    put_wide_lane(out, lane, lane_width,
                  fp_binary(op, wide_lane(x, lane, lane_width), wide_lane(y, lane, lane_width),
                            lane_width, model));
  }
  return out;
}

/// A packed integer add or subtract on a whole 16- or 32-byte value (G08-T3
/// stages 3 and 4): each lane wraps at the lane width, with no carry into
/// the next lane -- exactly the G08-T2 lane decomposition, evaluated inside
/// one statement.
IrWideValue packed_int_wide(bool add, const IrWideValue& x, const IrWideValue& y,
                            std::uint8_t lane_width, unsigned total_bytes) {
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / lane_width; ++lane) {
    const std::uint64_t a = wide_lane(x, lane, lane_width);
    const std::uint64_t b = wide_lane(y, lane, lane_width);
    put_wide_lane(out, lane, lane_width, (add ? a + b : a - b) & mask(lane_width));
  }
  return out;
}

/// A bitwise operation on a whole 16- or 32-byte value (G08-T2 remainder,
/// VEX logicals): And, Or or Xor applied 64 bits at a time -- the same
/// per-bit rule the scalar operation has, at every lane width.
IrWideValue packed_bitwise_wide(IrOp op, const IrWideValue& x, const IrWideValue& y,
                                unsigned total_bytes) {
  IrWideValue out;
  for (unsigned quarter = 0; quarter < total_bytes / 8U; ++quarter) {
    const std::uint64_t a = wide_quarter(x, quarter);
    const std::uint64_t b = wide_quarter(y, quarter);
    wide_quarter_mut(out, quarter) = op == IrOp::And      ? (a & b)
                                     : op == IrOp::Or     ? (a | b)
                                     : op == IrOp::AndNot ? (~a & b)
                                                          : (a ^ b);
  }
  return out;
}

/// One saturating lane (G08-T2 remainder): padds*/psubs* clamp each lane to
/// its range instead of wrapping -- the signed range of the lane width, or
/// [0, 2^(8*width) - 1] unsigned, where a subtraction below zero clamps to
/// zero. Lane widths here are 1 and 2 bytes, so the signed arithmetic in
/// int64 cannot overflow before the clamp.
std::uint64_t saturating_lane(bool add, bool is_signed, std::uint64_t a, std::uint64_t b,
                              std::uint8_t lane_width) {
  if (is_signed) {
    const std::int64_t x = sign_extend(a, lane_width);
    const std::int64_t y = sign_extend(b, lane_width);
    const std::int64_t result = add ? x + y : x - y;
    const std::int64_t low = -(std::int64_t{1} << (lane_width * 8U - 1U));
    const std::int64_t high = (std::int64_t{1} << (lane_width * 8U - 1U)) - 1;
    const std::int64_t clamped = result < low ? low : (result > high ? high : result);
    return static_cast<std::uint64_t>(clamped) & mask(lane_width);
  }
  const std::uint64_t high = mask(lane_width);
  if (add) {
    const std::uint64_t result = a + b;
    return result > high ? high : result;
  }
  return a >= b ? a - b : 0;
}

/// A packed saturating add or subtract on a whole 16- or 32-byte value
/// (G08-T2 remainder): each lane clamps independently, with no carry into
/// the next lane.
IrWideValue packed_saturating_wide(IrOp op, const IrWideValue& x, const IrWideValue& y,
                                   std::uint8_t lane_width, unsigned total_bytes) {
  const bool add = op == IrOp::SaturatingAddSigned || op == IrOp::SaturatingAddUnsigned;
  const bool is_signed = op == IrOp::SaturatingAddSigned || op == IrOp::SaturatingSubSigned;
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / lane_width; ++lane) {
    put_wide_lane(out, lane, lane_width,
                  saturating_lane(add, is_signed, wide_lane(x, lane, lane_width),
                                  wide_lane(y, lane, lane_width), lane_width));
  }
  return out;
}

/// A packed low multiply on a whole 16- or 32-byte value (pmullw/pmulld,
/// G08-T2 remainder): each lane keeps the low bits of its product, which
/// are the same bits signed or unsigned multiplication gives, at lane
/// widths 2 and 4. No lane product crosses into the next lane.
IrWideValue packed_mul_low_wide(const IrWideValue& x, const IrWideValue& y, std::uint8_t lane_width,
                                unsigned total_bytes) {
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / lane_width; ++lane) {
    const std::uint64_t a = wide_lane(x, lane, lane_width);
    const std::uint64_t b = wide_lane(y, lane, lane_width);
    put_wide_lane(out, lane, lane_width, (a * b) & mask(lane_width));
  }
  return out;
}

/// A packed widening unsigned dword multiply on a whole 16- or 32-byte
/// value (pmuludq, G08-T2 remainder): within each 128-bit lane, the two
/// 64-bit results are the zero-extended products of the even 32-bit input
/// lanes; the odd input lanes are ignored. `lane_width` is the 4-byte
/// input lane width of the statement.
IrWideValue packed_muludq_wide(const IrWideValue& x, const IrWideValue& y, unsigned total_bytes) {
  IrWideValue out;
  for (unsigned result_lane = 0; result_lane < total_bytes / 8U; ++result_lane) {
    const std::uint64_t a = wide_lane(x, 2U * result_lane, 4);
    const std::uint64_t b = wide_lane(y, 2U * result_lane, 4);
    put_wide_lane(out, result_lane, 8, a * b);
  }
  return out;
}

/// A packed compare to an all-ones mask on a whole 16- or 32-byte value
/// (pcmpeqb/w/d, G08-T2 remainder): each lane is all ones when the input
/// lanes are equal and zero otherwise. Equality of the lane bits is the
/// whole rule, signedness aside (the forms are equality only).
IrWideValue packed_compare_equal_wide(const IrWideValue& x, const IrWideValue& y,
                                      std::uint8_t lane_width, unsigned total_bytes) {
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / lane_width; ++lane) {
    put_wide_lane(
        out, lane, lane_width,
        wide_lane(x, lane, lane_width) == wide_lane(y, lane, lane_width) ? mask(lane_width) : 0);
  }
  return out;
}

/// A packed high multiply on a whole 16- or 32-byte value (pmulhw/pmulhuw,
/// G08-T2 remainder, high-multiply slice): each 16-bit result lane is the
/// high half of the signed or unsigned product of the corresponding input
/// lanes.
IrWideValue packed_mul_high_wide(const IrWideValue& x, const IrWideValue& y, bool is_signed,
                                 unsigned total_bytes) {
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / 2U; ++lane) {
    const std::uint64_t a = wide_lane(x, lane, 2);
    const std::uint64_t b = wide_lane(y, lane, 2);
    const std::uint64_t product =
        is_signed ? static_cast<std::uint64_t>(sign_extend(a, 2) * sign_extend(b, 2)) : a * b;
    put_wide_lane(out, lane, 2, product >> 16);
  }
  return out;
}

/// A packed multiply-add on a whole 16- or 32-byte value (pmaddwd): each
/// 32-bit result lane is the sum of the products of its two adjacent signed
/// 16-bit input lanes, wrapping at 32 bits (Intel documents the 0x80000000
/// wrap when both pairs are 0x8000 * 0x8000).
IrWideValue packed_madd_wide(const IrWideValue& x, const IrWideValue& y, unsigned total_bytes) {
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / 4U; ++lane) {
    std::uint64_t sum = 0;
    for (unsigned part = 0; part < 2; ++part) {
      const std::int64_t a = sign_extend(wide_lane(x, 2U * lane + part, 2), 2);
      const std::int64_t b = sign_extend(wide_lane(y, 2U * lane + part, 2), 2);
      sum += static_cast<std::uint64_t>(a * b);
    }
    put_wide_lane(out, lane, 4, sum);
  }
  return out;
}

/// A packed horizontal add or subtract on a whole 16- or 32-byte value
/// (phaddw/phaddd, phsubw/phsubd): within each 128-bit lane, adjacent pairs
/// of lanes of `a` are combined, then the same for `b`, and the results
/// concatenated into the lane; each result wraps at the lane width.
IrWideValue packed_horizontal_wide(bool add, const IrWideValue& x, const IrWideValue& y,
                                   std::uint8_t lane_width, unsigned total_bytes) {
  IrWideValue out;
  const unsigned lanes_per_128 = 16U / lane_width;
  for (unsigned source = 0; source < 2; ++source) {
    const IrWideValue& value = source == 0 ? x : y;
    for (unsigned lane128 = 0; lane128 < total_bytes / 16U; ++lane128) {
      for (unsigned pair = 0; pair < lanes_per_128 / 2U; ++pair) {
        const unsigned index = lane128 * lanes_per_128 + 2U * pair;
        const std::uint64_t a = wide_lane(value, index, lane_width);
        const std::uint64_t b = wide_lane(value, index + 1U, lane_width);
        const unsigned result_lane = lane128 * lanes_per_128 + source * (lanes_per_128 / 2U) + pair;
        put_wide_lane(out, result_lane, lane_width, add ? a + b : a - b);
      }
    }
  }
  return out;
}

/// One packed-shift lane (G08-T2 shifts slice): the lane value shifted by
/// `count` bits within its lane width. Unlike the scalar shifts, the count
/// is not masked: a count at or past the lane width in bits gives zero for
/// a logical or left shift and the sign fill for an arithmetic right
/// shift, exactly as the packed instructions behave on the native host.
std::uint64_t packed_shift_lane(IrOp op, std::uint64_t value, std::uint64_t count,
                                std::uint8_t lane_width) {
  const unsigned bits = static_cast<unsigned>(lane_width) * 8U;
  if (op == IrOp::PackedShiftRightArithmetic) {
    if (count >= bits) {
      return sign_extend(value, lane_width) < 0 ? mask(lane_width) : 0;
    }
    return static_cast<std::uint64_t>(sign_extend(value, lane_width) >> static_cast<int>(count)) &
           mask(lane_width);
  }
  if (count >= bits) {
    return 0;
  }
  if (op == IrOp::PackedShiftLeft) {
    return (value << count) & mask(lane_width);
  }
  return (value & mask(lane_width)) >> count;
}

/// A packed per-lane shift on a whole 16- or 32-byte value: every lane is
/// shifted by the same count, with no bit crossing a lane boundary.
IrWideValue packed_shift_wide(IrOp op, const IrWideValue& x, std::uint64_t count,
                              std::uint8_t lane_width, unsigned total_bytes) {
  IrWideValue out;
  for (unsigned lane = 0; lane < total_bytes / lane_width; ++lane) {
    put_wide_lane(out, lane, lane_width,
                  packed_shift_lane(op, wide_lane(x, lane, lane_width), count, lane_width));
  }
  return out;
}

/// A packed byte shift on a whole 16- or 32-byte value (pslldq/psrldq):
/// each 128-bit lane shifts by whole bytes toward the high (left) or low
/// (right) end of its own lane, zero filling; bytes never cross between
/// the two 128-bit lanes of a 256-bit value.
IrWideValue packed_byte_shift_wide(bool left, const IrWideValue& x, std::uint64_t byte_count,
                                   unsigned total_bytes) {
  IrWideValue out;
  if (byte_count >= 16) {
    return out;
  }
  for (unsigned segment = 0; segment < total_bytes / 16U; ++segment) {
    for (unsigned byte = 0; byte < 16; ++byte) {
      const unsigned source =
          left ? byte >= byte_count ? byte - static_cast<unsigned>(byte_count) : 16U
               : byte + static_cast<unsigned>(byte_count);
      const std::uint64_t value = source < 16 ? wide_lane(x, segment * 16U + source, 1) : 0;
      put_wide_lane(out, segment * 16U + byte, 1, value);
    }
  }
  return out;
}

/// A packed byte shuffle on a whole 16- or 32-byte value (pshufb): each
/// result byte is the byte of `x` in the same 128-bit lane at index
/// `y & 0x0f`, or zero when the index byte's high bit is set.
IrWideValue packed_shuffle_bytes_wide(const IrWideValue& x, const IrWideValue& y,
                                      unsigned total_bytes) {
  IrWideValue out;
  for (unsigned segment = 0; segment < total_bytes / 16U; ++segment) {
    for (unsigned byte = 0; byte < 16; ++byte) {
      const std::uint64_t index = wide_lane(y, segment * 16U + byte, 1);
      const std::uint64_t value =
          (index & 0x80U) != 0 ? 0 : wide_lane(x, segment * 16U + (index & 0x0fU), 1);
      put_wide_lane(out, segment * 16U + byte, 1, value);
    }
  }
  return out;
}

/// A packed dword shuffle on a whole 16- or 32-byte value (pshufd/vpshufd):
/// within each 128-bit lane, each 32-bit result lane is selected from the same
/// 128-bit lane of `x` by its 2-bit index in `order`.
IrWideValue packed_shuffle_dwords_wide(const IrWideValue& x, std::uint64_t order,
                                       std::uint8_t width) {
  IrWideValue out;
  const unsigned lanes128 = width / 16U;
  for (unsigned half = 0; half < lanes128; ++half) {
    const unsigned base_dword = half * 4U;
    for (unsigned lane = 0; lane < 4U; ++lane) {
      const unsigned source_lane =
          base_dword + static_cast<unsigned>((order >> (lane * 2U)) & 0x3U);
      put_wide_lane(out, base_dword + lane, 4, wide_lane(x, source_lane, 4));
    }
  }
  return out;
}

/// A packed interleave on a whole 16- or 32-byte value (punpck*/vpunpck*):
/// within each 128-bit lane, interleaves lanes from its low or high 64-bit half
/// of `x` (even result lanes) and `y` (odd result lanes) at `lane_width` bytes.
IrWideValue packed_unpack_wide(bool high, const IrWideValue& x, const IrWideValue& y,
                               std::uint8_t lane_width, std::uint8_t width) {
  IrWideValue out;
  const unsigned lanes128 = width / 16U;
  const unsigned lanes_per_128 = 16U / lane_width;
  const unsigned half = 8U / lane_width;
  for (unsigned group = 0; group < lanes128; ++group) {
    const unsigned group_base = group * lanes_per_128;
    const unsigned src_base = group_base + (high ? half : 0U);
    for (unsigned pair = 0; pair < half; ++pair) {
      put_wide_lane(out, group_base + 2U * pair, lane_width,
                    wide_lane(x, src_base + pair, lane_width));
      put_wide_lane(out, group_base + 2U * pair + 1U, lane_width,
                    wide_lane(y, src_base + pair, lane_width));
    }
  }
  return out;
}

/// Packed low/high 16-bit word shuffle (pshuflw/pshufhw and VEX forms): within
/// each 128-bit lane, shuffles the low or high four words by `order` and copies
/// the other four words unchanged.
IrWideValue packed_shuffle_words_wide(bool high, const IrWideValue& x, std::uint64_t order,
                                      std::uint8_t width) {
  IrWideValue out;
  const unsigned lanes128 = width / 16U;
  for (unsigned half = 0; half < lanes128; ++half) {
    const unsigned base_word = half * 8U;
    const unsigned shuf_base = base_word + (high ? 4U : 0U);
    const unsigned copy_base = base_word + (high ? 0U : 4U);
    for (unsigned lane = 0; lane < 4U; ++lane) {
      const unsigned source_lane = shuf_base + static_cast<unsigned>((order >> (lane * 2U)) & 0x3U);
      put_wide_lane(out, shuf_base + lane, 2, wide_lane(x, source_lane, 2));
      put_wide_lane(out, copy_base + lane, 2, wide_lane(x, copy_base + lane, 2));
    }
  }
  return out;
}

/// Two-operand packed shuffle (shufps/vshufps at lane width 4, shufpd/vshufpd
/// at lane width 8): selects the low half of each 128-bit lane from `x` and
/// the high half from `y`. On 256-bit `vshufpd`, the upper 128-bit lane uses
/// bits 2 and 3 of `order`.
IrWideValue packed_shuffle_two_wide(const IrWideValue& x, const IrWideValue& y, std::uint64_t order,
                                    std::uint8_t lane_width, std::uint8_t width) {
  IrWideValue out;
  const unsigned lanes128 = width / 16U;
  if (lane_width == 4) {
    for (unsigned half = 0; half < lanes128; ++half) {
      const unsigned base = half * 4U;
      put_wide_lane(out, base + 0U, 4,
                    wide_lane(x, base + static_cast<unsigned>((order >> 0U) & 0x3U), 4));
      put_wide_lane(out, base + 1U, 4,
                    wide_lane(x, base + static_cast<unsigned>((order >> 2U) & 0x3U), 4));
      put_wide_lane(out, base + 2U, 4,
                    wide_lane(y, base + static_cast<unsigned>((order >> 4U) & 0x3U), 4));
      put_wide_lane(out, base + 3U, 4,
                    wide_lane(y, base + static_cast<unsigned>((order >> 6U) & 0x3U), 4));
    }
    return out;
  }
  for (unsigned half = 0; half < lanes128; ++half) {
    const unsigned base = half * 2U;
    put_wide_lane(out, base + 0U, 8,
                  wide_lane(x, base + static_cast<unsigned>((order >> (2U * half)) & 0x1U), 8));
    put_wide_lane(
        out, base + 1U, 8,
        wide_lane(y, base + static_cast<unsigned>((order >> (2U * half + 1U)) & 0x1U), 8));
  }
  return out;
}

/// Scalar broadcast (vpbroadcastb/w/d/q, vbroadcastss/sd): replicates the low
/// `lane_width` bytes of `value` across every lane of a `width`-byte value.
IrWideValue packed_broadcast_wide(std::uint64_t value, std::uint8_t lane_width,
                                  std::uint8_t width) {
  IrWideValue out;
  const std::uint64_t lane_value = value & mask(lane_width);
  const unsigned lanes = width / lane_width;
  for (unsigned lane = 0; lane < lanes; ++lane) {
    put_wide_lane(out, lane, lane_width, lane_value);
  }
  return out;
}

/// a * b + c with one rounding (FMulAdd), or c - a * b (FMulSub). The rules were
/// checked against AArch64 hardware (qemu-aarch64). An inf times zero is invalid
/// whatever the addend is. Otherwise a NaN addend propagates first, then the NaN
/// product operands in order. The product of FMulSub is negated, so a NaN taken
/// from it has its sign flipped.
std::uint64_t fp_fused(IrOp op, std::uint64_t a, std::uint64_t b, std::uint64_t c,
                       std::uint8_t width, IrFloatModel model) {
  const bool subtract = op == IrOp::FMulSub;
  const std::uint64_t sign = width == 4 ? 0x80000000ULL : 0x8000000000000000ULL;
  if (!fp_is_nan(a, width) && !fp_is_nan(b, width)) {
    const double x = fp_as_double(a, width);
    const double y = fp_as_double(b, width);
    if ((std::isinf(x) && y == 0) || (x == 0 && std::isinf(y))) {
      return fp_default_nan(model, width);
    }
  }
  if (fp_is_nan(c, width)) {
    return fp_quiet(c, width);
  }
  if (fp_is_nan(a, width)) {
    return fp_quiet(a, width) ^ (subtract ? sign : 0);
  }
  if (fp_is_nan(b, width)) {
    return fp_quiet(b, width) ^ (subtract ? sign : 0);
  }
  if (width == 4) {
    const float x = std::bit_cast<float>(static_cast<std::uint32_t>(a));
    const float y = std::bit_cast<float>(static_cast<std::uint32_t>(b));
    const float z = std::bit_cast<float>(static_cast<std::uint32_t>(c));
    const float r = subtract ? std::fma(-x, y, z) : std::fma(x, y, z);
    return std::isnan(r) ? fp_default_nan(model, 4) : std::bit_cast<std::uint32_t>(r);
  }
  const double x = std::bit_cast<double>(a);
  const double y = std::bit_cast<double>(b);
  const double z = std::bit_cast<double>(c);
  const double r = subtract ? std::fma(-x, y, z) : std::fma(x, y, z);
  return std::isnan(r) ? fp_default_nan(model, 8) : std::bit_cast<std::uint64_t>(r);
}

/// The square root. A negative operand other than -0 is an invalid operation.
std::uint64_t fp_sqrt(std::uint64_t x, std::uint8_t width, IrFloatModel model) {
  if (fp_is_nan(x, width)) {
    return fp_quiet(x, width);
  }
  const double a = fp_as_double(x, width);
  if (a < 0) {
    return fp_default_nan(model, width);
  }
  if (width == 4) {
    return std::bit_cast<std::uint32_t>(std::sqrt(static_cast<float>(a)));
  }
  return std::bit_cast<std::uint64_t>(std::sqrt(a));
}

/// How two floating-point values compare. A NaN makes them unordered.
struct FpOrder {
  bool unordered = false;
  bool less = false;
  bool equal = false;
};

FpOrder fp_order(std::uint64_t x, std::uint64_t y, std::uint8_t width) {
  FpOrder order;
  if (fp_is_nan(x, width) || fp_is_nan(y, width)) {
    order.unordered = true;
    return order;
  }
  const double a = fp_as_double(x, width);
  const double b = fp_as_double(y, width);
  order.less = a < b;
  order.equal = a == b;
  return order;
}

/// The integer of `to` bytes that a float of `from` bytes truncates to. x86
/// cvttsd2si gives the "integer indefinite" (the minimum) for a NaN or an
/// out-of-range value. AArch64 fcvtzs gives 0 for a NaN and saturates otherwise.
std::uint64_t fp_to_int(std::uint64_t bits, std::uint8_t from, std::uint8_t to,
                        IrFloatModel model) {
  const double a = fp_as_double(bits, from);
  const std::uint64_t minimum = to == 8 ? 0x8000000000000000ULL : 0x80000000ULL;
  if (std::isnan(a)) {
    return model == IrFloatModel::X86 ? minimum : 0;
  }
  const double t = std::trunc(a);
  const double limit = to == 8 ? 9223372036854775808.0 : 2147483648.0;  // 2^63 and 2^31
  if (t >= -limit && t < limit) {
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(t)) & mask(to);
  }
  if (model == IrFloatModel::X86) {
    return minimum;
  }
  if (t > 0) {
    return to == 8 ? 0x7FFFFFFFFFFFFFFFULL : 0x7FFFFFFFULL;
  }
  return minimum;
}

/// An integer of `from` bytes as a float (width 4) or double (width 8), rounded to
/// nearest. An unsigned value of 8 bytes at or above 2^63 is halved with its
/// lowest bit kept as a sticky bit, converted, and doubled: one rounding, exact.
std::uint64_t int_to_fp(std::uint64_t value, std::uint8_t from, bool is_signed, std::uint8_t to) {
  const std::uint64_t v = value & mask(from);
  if (is_signed || from < 8 || (v >> 63U) == 0) {
    const std::int64_t s = is_signed ? sign_extend(v, from) : static_cast<std::int64_t>(v);
    return to == 4 ? std::bit_cast<std::uint32_t>(static_cast<float>(s))
                   : std::bit_cast<std::uint64_t>(static_cast<double>(s));
  }
  const auto half = static_cast<std::int64_t>((v >> 1U) | (v & 1U));
  return to == 4 ? std::bit_cast<std::uint32_t>(2.0F * static_cast<float>(half))
                 : std::bit_cast<std::uint64_t>(2.0 * static_cast<double>(half));
}

/// float to double. Exact for every value; a NaN keeps its sign and payload, and is
/// quieted, as both architectures do.
std::uint64_t fp_extend(std::uint64_t bits) {
  if (fp_is_nan(bits, 4)) {
    const std::uint64_t sign = (bits >> 31U) & 1U;
    const std::uint64_t frac = (bits & 0x7FFFFFULL) | 0x400000ULL;
    return (sign << 63U) | (0x7FFULL << 52U) | (frac << 29U);
  }
  return std::bit_cast<std::uint64_t>(fp_as_double(bits, 4));
}

/// double to float, rounded to nearest. A NaN keeps its sign and the top payload
/// bits, and is quieted.
std::uint64_t fp_truncate(std::uint64_t bits) {
  if (fp_is_nan(bits, 8)) {
    const std::uint64_t sign = (bits >> 63U) & 1U;
    const std::uint64_t frac = ((bits & 0xFFFFFFFFFFFFFULL) >> 29U) | 0x400000ULL;
    return (sign << 31U) | (0xFFULL << 23U) | frac;
  }
  return std::bit_cast<std::uint32_t>(static_cast<float>(std::bit_cast<double>(bits)));
}

std::int64_t sign_extend(std::uint64_t value, std::uint8_t width) {
  if (width >= 8) {
    return static_cast<std::int64_t>(value);
  }
  const unsigned bits = width * 8U;
  const std::uint64_t sign = 1ULL << (bits - 1U);
  value &= mask(width);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

/// The bit operations on a `width`-byte value: trailing and leading zero counts
/// (both give the operand width for zero, as tzcnt and lzcnt do), population
/// count, and byte swap.
std::uint64_t bit_operation(IrOp op, std::uint64_t value, std::uint8_t width) {
  const unsigned bits = width * 8U;
  switch (op) {
    case IrOp::CountTrailingZeros: {
      unsigned count = 0;
      while (count < bits && ((value >> count) & 1U) == 0) {
        ++count;
      }
      return count;
    }
    case IrOp::CountLeadingZeros: {
      unsigned count = 0;
      while (count < bits && ((value >> (bits - 1U - count)) & 1U) == 0) {
        ++count;
      }
      return count;
    }
    case IrOp::PopCount: {
      std::uint64_t count = 0;
      for (unsigned bit = 0; bit < bits; ++bit) {
        count += (value >> bit) & 1U;
      }
      return count;
    }
    case IrOp::ByteSwap: {
      std::uint64_t swapped = 0;
      for (unsigned byte = 0; byte < width; ++byte) {
        swapped |= ((value >> (8U * byte)) & 0xffU) << (8U * (width - 1U - byte));
      }
      return swapped;
    }
    default:
      return 0;
  }
}

/// High 64 bits of the unsigned 128-bit product a * b.
std::uint64_t mul_high_unsigned(std::uint64_t a, std::uint64_t b) {
  const std::uint64_t a_lo = a & 0xffffffffULL;
  const std::uint64_t a_hi = a >> 32U;
  const std::uint64_t b_lo = b & 0xffffffffULL;
  const std::uint64_t b_hi = b >> 32U;
  const std::uint64_t low_low = a_lo * b_lo;
  const std::uint64_t low_high = a_lo * b_hi;
  const std::uint64_t high_low = a_hi * b_lo;
  const std::uint64_t high_high = a_hi * b_hi;
  const std::uint64_t middle =
      (low_low >> 32U) + (low_high & 0xffffffffULL) + (high_low & 0xffffffffULL);
  return high_high + (low_high >> 32U) + (high_low >> 32U) + (middle >> 32U);
}

/// High 64 bits of the signed 128-bit product a * b.
std::uint64_t mul_high_signed(std::uint64_t a, std::uint64_t b) {
  std::uint64_t high = mul_high_unsigned(a, b);
  if (static_cast<std::int64_t>(a) < 0) {
    high -= b;
  }
  if (static_cast<std::int64_t>(b) < 0) {
    high -= a;
  }
  return high;
}

/// The high part of the 2w-byte product of two w-byte operands.
std::uint64_t multiply_high(bool is_signed, std::uint64_t a, std::uint64_t b, std::uint8_t width) {
  if (width >= 8) {
    return is_signed ? mul_high_signed(a, b) : mul_high_unsigned(a, b);
  }
  // Operands of at most 4 bytes: the full product fits in 64 bits.
  const unsigned shift = width * 8U;
  if (is_signed) {
    const std::int64_t product = sign_extend(a, width) * sign_extend(b, width);
    return static_cast<std::uint64_t>(product >> shift);
  }
  return ((a & mask(width)) * (b & mask(width))) >> shift;
}

/// Restoring division of hi:lo by d. Requires d != 0 and hi < d, so that the
/// quotient fits in 64 bits.
void divide_unsigned_128(std::uint64_t hi, std::uint64_t lo, std::uint64_t d,
                         std::uint64_t& quotient, std::uint64_t& remainder) {
  std::uint64_t r = hi;
  std::uint64_t q = 0;
  for (int bit = 63; bit >= 0; --bit) {
    const bool shifted_out = (r >> 63U) != 0;  // 2r does not fit in 64 bits
    r = (r << 1U) | ((lo >> static_cast<unsigned>(bit)) & 1ULL);
    q <<= 1U;
    if (shifted_out || r >= d) {
      r -= d;  // wraps correctly when shifted_out: the true value is below d
      q |= 1ULL;
    }
  }
  quotient = q;
  remainder = r;
}

/// The x86 div (unsigned) or idiv (signed) at `width` bytes on the 128-bit
/// dividend hi:lo and the 64-bit divisor d, both already extended to 128 and
/// 64 bits by the caller. Returns false where x86 raises #DE: a zero divisor
/// or a quotient outside the range of `width` bytes.
bool divide_wide(bool is_signed, std::uint8_t width, std::uint64_t hi, std::uint64_t lo,
                 std::uint64_t d, std::uint64_t& quotient, std::uint64_t& remainder) {
  if (!is_signed) {
    if (d == 0 || hi >= d) {  // hi >= d: the quotient needs more than 64 bits
      return false;
    }
    divide_unsigned_128(hi, lo, d, quotient, remainder);
    return quotient <= mask(width);
  }
  const bool negative_dividend = (hi >> 63U) != 0;
  const bool negative_divisor = static_cast<std::int64_t>(d) < 0;
  std::uint64_t dividend_hi = hi;
  std::uint64_t dividend_lo = lo;
  if (negative_dividend) {  // two's complement negation of the 128-bit value
    dividend_lo = ~lo + 1U;
    dividend_hi = ~hi + (lo == 0 ? 1U : 0U);
  }
  const std::uint64_t magnitude = negative_divisor ? ~d + 1U : d;
  if (magnitude == 0 || dividend_hi >= magnitude) {
    return false;
  }
  std::uint64_t magnitude_quotient = 0;
  std::uint64_t magnitude_remainder = 0;
  divide_unsigned_128(dividend_hi, dividend_lo, magnitude, magnitude_quotient, magnitude_remainder);
  const bool negative_quotient = negative_dividend != negative_divisor;
  // Signed results range over [-2^(8w-1), 2^(8w-1) - 1]: the negative bound is reachable.
  const std::uint64_t limit = 1ULL << (width * 8U - 1U);
  if (negative_quotient ? magnitude_quotient > limit : magnitude_quotient >= limit) {
    return false;
  }
  quotient = negative_quotient ? ~magnitude_quotient + 1U : magnitude_quotient;
  remainder = negative_dividend ? ~magnitude_remainder + 1U : magnitude_remainder;
  return true;
}

/// Where a register name lives in the register file (G08-T3 stage 2): a
/// canonical cell holding a whole 128-bit value, of which an 8-byte name may
/// be the low half (`high` false: a general register, `xmm0`, `s0`/`d0` of
/// `v0`) or the high half (`xmm0_hi`, the second 64-bit lane of `xmm0`).
struct Slot {
  std::string canonical;
  unsigned shift = 0;  ///< 8 for ah/bh/ch/dh
  bool zero = false;   ///< xzr / wzr
  bool high = false;   ///< the high 64-bit half of the cell (`<name>_hi`)
};

/// The cell a `<base>_hi` name views, when `base` is a vector register of
/// this architecture (`xmm0` on x86, `v0` on AArch64); empty otherwise. The
/// packed lifter names an XMM register's high lane this way (G08-T1), and no
/// other register name in the IR ends in `_hi`.
std::string high_half_base(const std::string& name, bool aarch64) {
  if (name.size() < 4 || name.compare(name.size() - 3, 3, "_hi") != 0) {
    return {};
  }
  const std::string base = name.substr(0, name.size() - 3);
  const std::string prefix = aarch64 ? "v" : "xmm";
  if (base.rfind(prefix, 0) != 0 || base.size() == prefix.size()) {
    return {};
  }
  for (std::size_t i = prefix.size(); i < base.size(); ++i) {
    if (base[i] < '0' || base[i] > '9') {
      return {};
    }
  }
  return base;
}

Slot x86_slot(const std::string& name) {
  static const std::unordered_map<std::string, Slot> kTable = [] {
    std::unordered_map<std::string, Slot> table;
    const char* legacy[][5] = {{"rax", "eax", "ax", "al", "ah"},
                               {"rbx", "ebx", "bx", "bl", "bh"},
                               {"rcx", "ecx", "cx", "cl", "ch"},
                               {"rdx", "edx", "dx", "dl", "dh"}};
    for (const auto& row : legacy) {
      for (int i = 0; i < 4; ++i) {
        table[row[i]] = Slot{row[0], 0, false};
      }
      table[row[4]] = Slot{row[0], 8, false};
    }
    const char* pointer[][4] = {{"rsi", "esi", "si", "sil"},
                                {"rdi", "edi", "di", "dil"},
                                {"rbp", "ebp", "bp", "bpl"},
                                {"rsp", "esp", "sp", "spl"}};
    for (const auto& row : pointer) {
      for (const char* alias : row) {
        table[alias] = Slot{row[0], 0, false};
      }
    }
    for (int n = 8; n <= 15; ++n) {
      const std::string base = "r" + std::to_string(n);
      for (const char* suffix : {"", "d", "w", "b"}) {
        table[base + suffix] = Slot{base, 0, false};
      }
    }
    return table;
  }();
  if (auto it = kTable.find(name); it != kTable.end()) {
    return it->second;
  }
  if (const std::string base = high_half_base(name, false); !base.empty()) {
    return Slot{base, 0, false, true};  // xmmN_hi is the high half of xmmN
  }
  if (name.size() > 3 && name.rfind("ymm", 0) == 0 &&
      name.find_first_not_of("0123456789", 3) == std::string::npos) {
    return Slot{"xmm" + name.substr(3), 0, false};  // ymmN is the 256-bit view of xmmN
  }
  return Slot{name, 0, false};  // temporaries, flags
}

Slot aarch64_slot(const std::string& name) {
  if (name == "xzr" || name == "wzr") {
    return Slot{"xzr", 0, true};
  }
  if (internal::scalar_fp_width(name) != 0) {
    return Slot{"v" + name.substr(1), 0, false};  // s and d are views of v
  }
  if (const std::string base = high_half_base(name, true); !base.empty()) {
    return Slot{base, 0, false, true};  // vN_hi is the high half of vN
  }
  if (name == "wsp") {
    return Slot{"sp", 0, false};
  }
  if (name == "fp") {
    return Slot{"x29", 0, false};
  }
  if (name == "lr") {
    return Slot{"x30", 0, false};
  }
  if (name.size() >= 2 && name[0] == 'w' &&
      std::all_of(name.begin() + 1, name.end(), [](char c) { return c >= '0' && c <= '9'; })) {
    return Slot{"x" + name.substr(1), 0, false};
  }
  return Slot{name, 0, false};
}

/// The number `text[begin..]` reads as, when it is all decimal digits.
bool decimal_suffix(const std::string& text, std::size_t begin, unsigned& value) {
  if (begin >= text.size()) {
    return false;
  }
  // `r08` or `x01` would be a second name for `r8` or `x1`: a preset writes the
  // name it was given, so a leading zero is refused, not canonicalised.
  if (text.size() - begin > 1 && text[begin] == '0') {
    return false;
  }
  value = 0;
  for (std::size_t i = begin; i < text.size(); ++i) {
    if (text[i] < '0' || text[i] > '9') {
      return false;
    }
    value = value * 10U + static_cast<unsigned>(text[i] - '0');
  }
  return true;
}

/// The canonical register a preset names on x86 (`eax` -> `rax`, `r8d` ->
/// `r8`, `xmm3` -> `xmm3`), or false when the name is no data register of the
/// machine: temporaries, `rip` and unknown names cannot be preset (a start
/// position is G27-T4, not a register input).
bool x86_preset_canonical(const std::string& name, std::string& canonical) {
  static const std::unordered_map<std::string, bool> kNames = [] {
    std::unordered_map<std::string, bool> names;
    const char* all[] = {"rax", "eax", "ax",  "al",  "ah",  "rbx", "ebx", "bx",  "bl",
                         "bh",  "rcx", "ecx", "cx",  "cl",  "ch",  "rdx", "edx", "dx",
                         "dl",  "dh",  "rsi", "esi", "si",  "sil", "rdi", "edi", "di",
                         "dil", "rbp", "ebp", "bp",  "bpl", "rsp", "esp", "sp",  "spl"};
    for (const char* alias : all) {
      names[alias] = true;
    }
    return names;
  }();
  if (kNames.count(name) != 0) {
    canonical = x86_slot(name).canonical;
    return true;
  }
  if (name.size() >= 2 && name[0] == 'r') {
    unsigned index = 0;
    if (decimal_suffix(name, 1, index) && index >= 8 && index <= 15) {
      canonical = "r" + std::to_string(index);
      return true;
    }
    // r8d, r8w, r8b: a digit run followed by one width suffix.
    std::size_t digits = 1;
    while (digits < name.size() && name[digits] >= '0' && name[digits] <= '9') {
      ++digits;
    }
    if (digits > 1 && digits == name.size() - 1 &&
        (name.back() == 'd' || name.back() == 'w' || name.back() == 'b') &&
        decimal_suffix(name.substr(0, digits), 1, index) && index >= 8 && index <= 15) {
      canonical = "r" + std::to_string(index);
      return true;
    }
    return false;
  }
  if (name.rfind("xmm", 0) == 0) {
    unsigned index = 0;
    if (decimal_suffix(name, 3, index) && index <= 15) {
      canonical = name;
      return true;
    }
  }
  return false;
}

/// The canonical register a preset names on AArch64 (`w3` -> `x3`, `s3` and
/// `d3` -> `v3`, `fp` -> `x29`, `lr` -> `x30`). `zero_register` is set for
/// `xzr`/`wzr`, which are known but always read zero, so a preset of one
/// would silently change nothing.
bool aarch64_preset_canonical(const std::string& name, std::string& canonical,
                              bool& zero_register) {
  zero_register = false;
  if (name == "xzr" || name == "wzr") {
    canonical = "xzr";
    zero_register = true;
    return true;
  }
  if (name == "sp" || name == "wsp") {
    canonical = "sp";
    return true;
  }
  if (name == "fp") {
    canonical = "x29";
    return true;
  }
  if (name == "lr") {
    canonical = "x30";
    return true;
  }
  unsigned index = 0;
  if (name.size() >= 2 && (name[0] == 'x' || name[0] == 'w') && decimal_suffix(name, 1, index) &&
      index <= 30) {
    canonical = "x" + std::to_string(index);
    return true;
  }
  if (name.size() >= 2 && (name[0] == 's' || name[0] == 'd' || name[0] == 'v') &&
      decimal_suffix(name, 1, index) && index <= 31) {
    canonical = "v" + std::to_string(index);
    return true;
  }
  return false;
}

/// Validate register presets before anything runs (G27-T1, M1): the width, the
/// name for this architecture, the zero register and the canary are refused,
/// as are two presets of one canonical register. On success `canonicals`
/// holds the canonical name of each preset, in order.
std::optional<Diagnostic> validate_presets(std::span<const IrRegisterValue> presets,
                                           Architecture architecture,
                                           std::vector<std::string>& canonicals) {
  canonicals.clear();
  std::unordered_map<std::string, std::string> seen;
  for (const IrRegisterValue& preset : presets) {
    if (preset.name == "__stack_chk_guard") {
      return Diagnostic::make(Status::InvalidInput, "emulation.invalid_register",
                              "the stack-protector canary cannot be preset; it is given as the "
                              "thread canary instead");
    }
    if (preset.width != 1 && preset.width != 2 && preset.width != 4 && preset.width != 8) {
      return Diagnostic::make(Status::InvalidInput, "emulation.invalid_register_width",
                              "'" + preset.name + "' has width " + std::to_string(preset.width) +
                                  " (expected 1, 2, 4 or 8)");
    }
    std::string canonical;
    bool zero_register = false;
    bool known = false;
    if (architecture == Architecture::AArch64) {
      known = aarch64_preset_canonical(preset.name, canonical, zero_register);
    } else if (architecture == Architecture::X86_64 || architecture == Architecture::X86) {
      known = x86_preset_canonical(preset.name, canonical);
    }
    if (!known) {
      return Diagnostic::make(Status::InvalidInput, "emulation.invalid_register",
                              "'" + preset.name + "' is not a register of this architecture");
    }
    if (zero_register) {
      return Diagnostic::make(Status::InvalidInput, "emulation.invalid_register",
                              "'" + preset.name + "' always reads zero and cannot be preset");
    }
    if (const auto previous = seen.find(canonical); previous != seen.end()) {
      return Diagnostic::make(Status::InvalidInput, "emulation.invalid_register",
                              "register presets '" + previous->second + "' and '" + preset.name +
                                  "' name the same canonical register '" + canonical + "'");
    }
    seen[canonical] = preset.name;
    canonicals.push_back(canonical);
  }
  return std::nullopt;
}

Result<IrEmulationOutcome> run_emulation(
    const IrFunction& function, std::span<const std::uint64_t> arguments, IrEvalMemory& memory,
    const IrEvalOptions& options, std::span<const IrRegisterValue> presets,
    bool caller_provided_stack, bool report_writes, std::optional<IrFlagBits> initial_flags,
    std::optional<std::uint64_t> start_source_address, std::optional<std::size_t> start_block);

class Machine {
 public:
  Machine(const IrFunction& function, IrEvalMemory& memory, const IrEvalOptions& options)
      : f_(function), memory_(memory), options_(options) {
    aarch64_ = options.architecture == Architecture::AArch64;
  }

  std::optional<std::string> error_code;
  std::string error_message;
  /// The outcome of a callee that stopped, so the caller's outcome reports the
  /// stop where it happened (its registers, block and statement) and all steps.
  std::optional<IrEmulationOutcome> nested_stop_;
  /// The whole vector a Return statement handed back, when it returned one
  /// at width 16 or 32 (G08-T3 stage 4).
  std::optional<IrWideValue> wide_return;

  Slot slot(const std::string& name) const {
    return aarch64_ ? aarch64_slot(name) : x86_slot(name);
  }

  std::uint64_t read_register(const std::string& name, std::uint8_t width) {
    if (width > 8) {
      fail("ir.eval_unsupported",
           "a 16-byte register read is only modelled by a wide load, assign or store");
      return 0;
    }
    if (name == "__stack_chk_guard") {
      // The stack-protector canary (G21-T8): the value the compiled code reads from its thread
      // block, given by the caller. With none, the read has no value; zero is never invented.
      if (!options_.thread_canary) {
        fail("ir.eval_unsupported", "the stack-protector canary has no value");
        return 0;
      }
      return *options_.thread_canary & mask(width);
    }
    const Slot s = slot(name);
    if (s.zero) {
      return 0;
    }
    const IrWideValue& cell = registers_[s.canonical];
    const std::uint64_t half = s.high ? cell.high : cell.low;
    return (half >> s.shift) & mask(width);
  }

  void write_register(const std::string& name, std::uint8_t width, std::uint64_t value) {
    if (width > 8) {
      fail("ir.eval_unsupported",
           "a 16-byte register write is only modelled by a wide load, assign or store");
      return;
    }
    const Slot s = slot(name);
    if (s.zero) {
      return;
    }
    // A write at 8 bytes or fewer touches only the named half of the cell
    // (G08-T3 stage 2): writing `xmm0` keeps `xmm0`'s high half, and writing
    // `xmm0_hi` keeps its low half, exactly as the packed lifter's separate
    // lane writes require. The width rules below apply within that half.
    IrWideValue& cell = registers_[s.canonical];
    std::uint64_t& half = s.high ? cell.high : cell.low;
    const bool temporary = s.canonical.rfind("var_", 0) == 0;
    if (width >= 8 || temporary) {
      half = width >= 8 ? value : (value & mask(width));
    } else if (width == 4 && (aarch64_ || options_.architecture == Architecture::X86_64)) {
      half = value & 0xffffffffULL;  // 32-bit writes zero the upper half
    } else {
      const std::uint64_t field = mask(width) << s.shift;
      half = (half & ~field) | ((value << s.shift) & field);
    }
  }

  /// The canonical register file at this moment: sorted by name, `var_*`
  /// temporaries excluded, every value at full width. Registers read but
  /// never written are present with 0, as the machine reads them.
  std::vector<IrRegisterValue> register_snapshot() const {
    std::vector<IrRegisterValue> out;
    for (const auto& entry : registers_) {
      if (entry.first.rfind("var_", 0) == 0) {
        continue;
      }
      // The snapshot is the 8-byte view (G27-T1): a wide cell's low half.
      out.push_back(IrRegisterValue{entry.first, entry.second.low, 8});
    }
    std::sort(out.begin(), out.end(),
              [](const IrRegisterValue& a, const IrRegisterValue& b) { return a.name < b.name; });
    return out;
  }

  std::optional<std::uint64_t> address_of(const IrOperand& operand) {
    std::uint64_t address = operand.constant;
    if (!operand.reg.empty()) {
      address += read_register(operand.reg, 8);
    }
    if (!operand.index.empty()) {
      address += read_register(operand.index, 8) * static_cast<std::uint64_t>(operand.scale);
    }
    if (error_code) {
      return std::nullopt;  // a register read that has no value (the canary with none given)
    }
    if (options_.architecture == Architecture::X86) {
      address &= 0xffffffffULL;
    }
    return address;
  }

  /// The wide value a wide move reads or writes (G08-T3 stages 2 and 4):
  /// the register file holds each cell whole (256 bits), so a width-16 read
  /// or write names the cell's low 128 bits whatever view the operand
  /// spells (`xmm0` and `xmm0_hi` are the same cell; an 8-byte read of
  /// either name sees its half, above) and a width-32 read or write names
  /// the whole cell (`ymm0` is the same cell as `xmm0`). A width-16 write
  /// zeroes the upper 128 bits: that is the VEX.128 rule, and for a legacy
  /// VEX.128 writes zero bits 255:128 (`preserve_upper == false`); legacy SSE
  /// width-16 writes leave bits 255:128 unmodified (`preserve_upper == true`).
  /// A memory operand is one region-checked access of the operand's width.
  IrWideValue read_wide_register(const std::string& name) {
    const Slot s = slot(name);
    if (s.zero) {
      return {};
    }
    return registers_[s.canonical];
  }

  void write_wide_register(const std::string& name, IrWideValue value, std::uint8_t width,
                           bool preserve_upper = false) {
    const Slot s = slot(name);
    if (s.zero) {
      return;
    }
    if (width == 16) {
      if (preserve_upper) {
        const IrWideValue previous = registers_[s.canonical];
        value.upper_low = previous.upper_low;
        value.upper_high = previous.upper_high;
      } else {
        value.upper_low = 0;
        value.upper_high = 0;  // a VEX.128 write zeroes bits 255:128
      }
    }
    registers_[s.canonical] = value;
  }

  std::optional<IrWideValue> value_of_wide(const IrOperand& operand) {
    if (operand.width != 16 && operand.width != 32) {
      fail("ir.eval_unsupported", "a wide move reads a 16- or 32-byte operand");
      return std::nullopt;
    }
    if (operand.kind == IrOperandKind::Register) {
      if (operand.reg == "__stack_chk_guard") {
        fail("ir.eval_unsupported", "the stack-protector canary has no wide value");
        return std::nullopt;
      }
      IrWideValue value = read_wide_register(operand.reg);
      if (operand.width == 16) {
        value.upper_low = 0;
        value.upper_high = 0;
      }
      return value;
    }
    if (operand.kind == IrOperandKind::Memory) {
      const auto address = address_of(operand);
      IrWideValue value;
      const bool read = address && (operand.width == 16 ? memory_.read_wide(*address, value)
                                                        : memory_.read_wide32(*address, value));
      if (!read) {
        fail("ir.eval_memory", "read outside mapped memory");
        return std::nullopt;
      }
      return value;
    }
    fail("ir.eval_operand", "operand has no wide value");
    return std::nullopt;
  }

  bool assign_wide(const IrOperand& dest, IrWideValue value, bool preserve_upper = false) {
    if (dest.width != 16 && dest.width != 32) {
      fail("ir.eval_unsupported", "a wide move writes a 16- or 32-byte operand");
      return false;
    }
    if (dest.kind == IrOperandKind::Register) {
      write_wide_register(dest.reg, value, dest.width, preserve_upper);
      return true;
    }
    if (dest.kind == IrOperandKind::Memory) {
      const auto address = address_of(dest);
      const bool written = address && (dest.width == 16 ? memory_.write_wide(*address, value)
                                                        : memory_.write_wide32(*address, value));
      if (!written) {
        fail("ir.eval_memory", "write outside writable memory");
        return false;
      }
      return true;
    }
    fail("ir.eval_operand", "assignment to a non-location");
    return false;
  }

  std::optional<std::uint64_t> value_of(const IrOperand& operand) {
    if (operand.width > 8) {
      fail("ir.eval_unsupported", "a 16-byte operand is only read by a wide load, assign or store");
      return std::nullopt;
    }
    switch (operand.kind) {
      case IrOperandKind::Constant:
        return operand.constant & mask(operand.width == 0 ? 8 : operand.width);
      case IrOperandKind::Register: {
        const std::uint64_t value =
            read_register(operand.reg, operand.width == 0 ? 8 : operand.width);
        if (error_code) {
          return std::nullopt;  // a read that has no value (the canary with none given)
        }
        return value;
      }
      case IrOperandKind::Memory: {
        const auto address = address_of(operand);
        std::uint64_t value = 0;
        const std::uint8_t width = operand.width == 0 ? 8 : operand.width;
        if (!address || !memory_.read(*address, width, value)) {
          fail("ir.eval_memory", "read outside mapped memory");
          return std::nullopt;
        }
        return value;
      }
      default:
        fail("ir.eval_operand", "operand has no value");
        return std::nullopt;
    }
  }

  bool assign(const IrOperand& dest, std::uint8_t width, std::uint64_t value) {
    if (width > 8 || dest.width > 8) {
      fail("ir.eval_unsupported",
           "a 16-byte assignment is only modelled by a wide load, assign or store");
      return false;
    }
    if (dest.kind == IrOperandKind::Register) {
      write_register(dest.reg, dest.width == 0 ? width : dest.width, value);
      return true;
    }
    if (dest.kind == IrOperandKind::Memory) {
      const auto address = address_of(dest);
      const std::uint8_t w = dest.width == 0 ? width : dest.width;
      if (!address || !memory_.write(*address, w, value & mask(w))) {
        fail("ir.eval_memory", "write outside writable memory");
        return false;
      }
      return true;
    }
    fail("ir.eval_operand", "assignment to a non-location");
    return false;
  }

  void fail(std::string code, std::string message) {
    if (!error_code) {
      error_code = std::move(code);
      error_message = std::move(message);
    }
  }

  /// Conditions over an explicit NZCV value (after a conditional compare). They
  /// follow AArch64: C is the carry, so lo is C clear and hs is C set.
  bool explicit_condition_holds(IrCondition condition) const {
    const bool n = (nzcv_ & 8U) != 0;
    const bool z = (nzcv_ & 4U) != 0;
    const bool c = (nzcv_ & 2U) != 0;
    const bool v = (nzcv_ & 1U) != 0;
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
      // AArch64 has no parity flag; the lifter never asks for one.
      case IrCondition::Parity:
      case IrCondition::NoParity:
        return false;
      case IrCondition::None:
        return false;
    }
    return false;
  }

  /// The x86 condition codes after a ucomis*: ZF, PF and CF as the comparison set
  /// them, with SF and OF clear.
  bool fp_condition_holds(IrCondition condition) const {
    switch (condition) {
      case IrCondition::Equal:
      case IrCondition::Zero:
        return fp_zf_;
      case IrCondition::NotEqual:
      case IrCondition::NonZero:
        return !fp_zf_;
      case IrCondition::UnsignedLess:
      case IrCondition::Carry:
        return fp_cf_;
      case IrCondition::UnsignedGreaterEqual:
      case IrCondition::NoCarry:
        return !fp_cf_;
      case IrCondition::UnsignedGreater:
        return !fp_cf_ && !fp_zf_;
      case IrCondition::UnsignedLessEqual:
        return fp_cf_ || fp_zf_;
      case IrCondition::SignedLess:  // SF != OF, and both are clear
      case IrCondition::Negative:
      case IrCondition::Overflow:
        return false;
      case IrCondition::SignedGreaterEqual:  // SF == OF
      case IrCondition::Positive:
      case IrCondition::NoOverflow:
        return true;
      case IrCondition::SignedGreater:  // ZF clear and SF == OF
        return !fp_zf_;
      case IrCondition::SignedLessEqual:  // ZF set or SF != OF
        return fp_zf_;
      case IrCondition::Parity:
        return fp_pf_;
      case IrCondition::NoParity:
        return !fp_pf_;
      case IrCondition::None:
        return false;
    }
    return false;
  }

  /// Conditions over the preset flag bits (G27-T4): a run that starts
  /// mid-function reads the live target's flags until its first flag-setting
  /// statement. The unsigned conditions follow the architecture, as the
  /// compare path below does: x86 `jb` is CF set, AArch64 `lo` is C clear.
  bool preset_condition_holds(IrCondition condition) const {
    const bool n = preset_.sf;
    const bool z = preset_.zf;
    const bool c = preset_.cf;
    const bool v = preset_.of;
    switch (condition) {
      case IrCondition::Equal:
      case IrCondition::Zero:
        return z;
      case IrCondition::NotEqual:
      case IrCondition::NonZero:
        return !z;
      case IrCondition::UnsignedLess:
        return aarch64_ ? !c : c;
      case IrCondition::UnsignedGreaterEqual:
        return aarch64_ ? c : !c;
      case IrCondition::UnsignedGreater:
        return aarch64_ ? (c && !z) : (!c && !z);
      case IrCondition::UnsignedLessEqual:
        return aarch64_ ? (!c || z) : (c || z);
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
        return !aarch64_ && preset_.pf;
      case IrCondition::NoParity:
        return !aarch64_ && !preset_.pf;
      case IrCondition::None:
        return false;
    }
    return false;
  }

  /// The flag bits the machine currently holds (G27-T4): the preset until a
  /// flag-setting statement replaces it, then that statement's bits in both
  /// representations (`cf` is x86 CF on x86 and the C bit of `nzcv` on
  /// AArch64, as each architecture's own compare sets it).
  IrFlagBits flag_bits() const {
    if (preset_flags_) {
      return preset_;
    }
    IrFlagBits out;
    if (fp_flags_) {
      out.cf = fp_cf_;
      out.zf = fp_zf_;
      out.pf = fp_pf_;
    } else if (explicit_flags_) {
      out.sf = (nzcv_ & 8U) != 0;
      out.zf = (nzcv_ & 4U) != 0;
      out.cf = (nzcv_ & 2U) != 0;
      out.of = (nzcv_ & 1U) != 0;
    } else {
      const std::uint8_t w = flags_width_ == 0 ? 8 : flags_width_;
      const std::uint64_t a = flags_a_ & mask(w);
      const std::uint64_t b = flags_b_ & mask(w);
      if (flags_test_) {
        const std::uint64_t r = a & b;
        out.zf = r == 0;
        out.sf = sign_extend(r, w) < 0;
        out.cf = false;
        out.of = false;
        out.pf = !aarch64_ && std::popcount(static_cast<unsigned>(r & 0xFFU)) % 2 == 0;
      } else {
        const std::uint64_t diff = (a - b) & mask(w);
        const std::int64_t sa = sign_extend(a, w);
        const std::int64_t sb = sign_extend(b, w);
        out.zf = a == b;
        out.sf = sign_extend(diff, w) < 0;
        out.of = ((sa < 0) != (sb < 0)) && ((sign_extend(diff, w) < 0) != (sa < 0));
        out.cf = aarch64_ ? a >= b : a < b;
        out.pf = !aarch64_ && std::popcount(static_cast<unsigned>(diff & 0xFFU)) % 2 == 0;
      }
    }
    out.nzcv = static_cast<std::uint8_t>((out.sf ? 8U : 0U) | (out.zf ? 4U : 0U) |
                                         (out.cf ? 2U : 0U) | (out.of ? 1U : 0U));
    return out;
  }

  /// Preset the flag bits a mid-function start consults (G27-T4), deriving
  /// the representation the caller did not supply: on AArch64 a supplied
  /// `nzcv` wins, on x86 the named bits do.
  void set_preset_flags(const IrFlagBits& preset) {
    preset_ = preset;
    if (aarch64_) {
      if (preset_.nzcv == 0) {
        preset_.nzcv = static_cast<std::uint8_t>((preset_.sf ? 8U : 0U) | (preset_.zf ? 4U : 0U) |
                                                 (preset_.cf ? 2U : 0U) | (preset_.of ? 1U : 0U));
      }
      preset_.sf = (preset_.nzcv & 8U) != 0;
      preset_.zf = (preset_.nzcv & 4U) != 0;
      preset_.cf = (preset_.nzcv & 2U) != 0;
      preset_.of = (preset_.nzcv & 1U) != 0;
    } else {
      const bool any_bits = preset_.cf || preset_.zf || preset_.sf || preset_.of || preset_.pf;
      if (!any_bits && preset_.nzcv != 0) {
        preset_.sf = (preset_.nzcv & 8U) != 0;
        preset_.zf = (preset_.nzcv & 4U) != 0;
        preset_.cf = (preset_.nzcv & 2U) != 0;
        preset_.of = (preset_.nzcv & 1U) != 0;
      }
      preset_.nzcv = static_cast<std::uint8_t>((preset_.sf ? 8U : 0U) | (preset_.zf ? 4U : 0U) |
                                               (preset_.cf ? 2U : 0U) | (preset_.of ? 1U : 0U));
    }
    preset_flags_ = true;
  }

  /// Start execution at a resolved statement boundary (G27-T4), not block 0.
  void set_start(std::size_t block, std::size_t statement) {
    start_block_ = block;
    start_statement_ = statement;
    current_block_ = block;
    current_statement_ = statement;
    if (block < f_.blocks.size() && statement < f_.blocks[block].statements.size()) {
      current_source_address_ = f_.blocks[block].statements[statement].source_address;
    }
  }

  bool condition_holds(IrCondition condition) const {
    if (preset_flags_) {
      return preset_condition_holds(condition);
    }
    if (fp_flags_) {
      return fp_condition_holds(condition);
    }
    if (explicit_flags_) {
      return explicit_condition_holds(condition);
    }
    const std::uint8_t w = flags_width_ == 0 ? 8 : flags_width_;
    const std::uint64_t a = flags_a_ & mask(w);
    const std::uint64_t b = flags_b_ & mask(w);
    if (flags_test_) {
      const std::uint64_t r = a & b;
      const std::int64_t sr = sign_extend(r, w);
      switch (condition) {
        case IrCondition::Equal:
        case IrCondition::Zero:
          return r == 0;
        case IrCondition::NotEqual:
        case IrCondition::NonZero:
          return r != 0;
        // A logical test clears the carry on both ISAs, so the unsigned
        // conditions depend on which ISA's meaning the IR condition has.
        // x86 ja is CF clear and ZF clear; AArch64 hi is C set and Z clear.
        case IrCondition::UnsignedGreater:
          return aarch64_ ? false : r != 0;
        // x86 jbe is CF or ZF; AArch64 ls is C clear or Z set.
        case IrCondition::UnsignedLessEqual:
          return aarch64_ ? true : r == 0;
        case IrCondition::Negative:
        case IrCondition::SignedLess:
          return sr < 0;
        case IrCondition::Positive:
        case IrCondition::SignedGreaterEqual:
          return sr >= 0;
        case IrCondition::SignedLessEqual:
          return sr <= 0;
        case IrCondition::SignedGreater:
          return sr > 0;
        // AArch64 lo is C clear; x86 jb is CF set.
        case IrCondition::UnsignedLess:
          return aarch64_;
        case IrCondition::Carry:
        case IrCondition::Overflow:
          return false;  // logical ops clear carry and overflow
        // x86 PF is set when the low byte of the result has an even number of ones.
        // AArch64 has no parity flag, so the lifter never asks for one there.
        case IrCondition::Parity:
          return !aarch64_ && std::popcount(static_cast<unsigned>(r & 0xFFU)) % 2 == 0;
        case IrCondition::NoParity:
          return !aarch64_ && std::popcount(static_cast<unsigned>(r & 0xFFU)) % 2 != 0;
        // AArch64 hs is C set; x86 jae is CF clear.
        case IrCondition::UnsignedGreaterEqual:
          return !aarch64_;
        case IrCondition::NoCarry:
        case IrCondition::NoOverflow:
          return true;
        case IrCondition::None:
          return false;
      }
      return false;
    }
    const std::int64_t sa = sign_extend(a, w);
    const std::int64_t sb = sign_extend(b, w);
    const std::uint64_t diff = (a - b) & mask(w);
    const bool overflow = ((sa < 0) != (sb < 0)) && ((sign_extend(diff, w) < 0) != (sa < 0));
    const bool borrow = a < b;
    switch (condition) {
      // x86 PF of the subtraction's low byte; AArch64 has no parity flag.
      case IrCondition::Parity:
        return !aarch64_ && std::popcount(static_cast<unsigned>(diff & 0xFFU)) % 2 == 0;
      case IrCondition::NoParity:
        return !aarch64_ && std::popcount(static_cast<unsigned>(diff & 0xFFU)) % 2 != 0;
      case IrCondition::Equal:
      case IrCondition::Zero:
        return a == b;
      case IrCondition::NotEqual:
      case IrCondition::NonZero:
        return a != b;
      case IrCondition::UnsignedLess:
        return a < b;
      case IrCondition::UnsignedGreaterEqual:
        return a >= b;
      case IrCondition::UnsignedGreater:
        return a > b;
      case IrCondition::UnsignedLessEqual:
        return a <= b;
      case IrCondition::SignedLess:
        return sa < sb;
      case IrCondition::SignedGreaterEqual:
        return sa >= sb;
      case IrCondition::SignedGreater:
        return sa > sb;
      case IrCondition::SignedLessEqual:
        return sa <= sb;
      case IrCondition::Negative:
        return sign_extend(diff, w) < 0;
      case IrCondition::Positive:
        return sign_extend(diff, w) >= 0;
      case IrCondition::Overflow:
        return overflow;
      case IrCondition::NoOverflow:
        return !overflow;
      // x86 CF after a subtraction is the borrow; AArch64 C is its inverse.
      case IrCondition::Carry:
        return aarch64_ ? !borrow : borrow;
      case IrCondition::NoCarry:
        return aarch64_ ? borrow : !borrow;
      case IrCondition::None:
        return false;
    }
    return false;
  }

  /// Offer one unresolved call to the import hook (G27-T2, M5), in the order
  /// no-return, library model, callee IR, hook. Returns false when there is
  /// no hook (or an earlier error already stands), so the caller stops with
  /// `ir.eval_call` as it did before hooks existed. Returns true when the
  /// hook answered or the attempt itself stopped the run; `error_code` then
  /// says which. A declined hook (nullopt) returns false and has changed no
  /// register: its memory writes, if any, stand in the shared memory exactly
  /// as a library model's would, and are reported in the outcome diff.
  bool run_import_hook(const IrStatement& s, std::uint8_t w,
                       const std::optional<std::uint64_t>& target_value, std::size_t& steps) {
    if (options_.import_hook == nullptr || !*options_.import_hook || error_code) {
      return false;
    }
    std::uint64_t target = 0;
    if (s.a.kind == IrOperandKind::Constant) {
      target = s.a.constant;
    } else if (s.a.kind == IrOperandKind::Memory && s.a.reg.empty() && s.a.index.empty()) {
      target = s.a.constant;  // the slot a `call *slot` reads
    } else if (target_value) {
      target = *target_value;
    }
    std::string name;
    if (const auto named = f_.call_names.find(target); named != f_.call_names.end()) {
      name = named->second;
    } else if (const auto named_slot = f_.call_names.find(s.a.constant);
               named_slot != f_.call_names.end()) {
      name = named_slot->second;
    }
    std::vector<std::uint64_t> arguments;
    for (const IrOperand& argument : s.call_arguments) {
      const auto v = value_of(argument);
      if (!v) {
        fail("ir.eval_call", "a call argument has no value");
        return true;
      }
      arguments.push_back(*v);
    }
    bool heap_exhausted = false;
    IrImportHookContext context(memory_);
    context.target = target;
    context.name = std::move(name);
    context.imported =
        f_.import_call_targets.contains(target) || f_.import_call_targets.contains(s.a.constant);
    context.arguments = std::move(arguments);
    context.registers = register_snapshot();
    context.steps = steps;
    context.max_steps = options_.max_steps;
    context.allocate = [&heap_exhausted, this](std::size_t size, std::size_t alignment) {
      const bool valid_alignment = alignment != 0 && (alignment & (alignment - 1)) == 0;
      std::optional<std::uint64_t> allocated = memory_.allocate_heap(size, alignment);
      if (!allocated && valid_alignment) {
        heap_exhausted = true;
      }
      return allocated;
    };
    std::optional<IrImportHookResult> result = (*options_.import_hook)(context);
    if (heap_exhausted) {
      fail("emulation.heap_exhausted",
           "the import hook allocated past the end of the emulation heap");
      return true;
    }
    if (!result) {
      return false;
    }
    if (result->steps_used > options_.max_steps - steps) {
      steps_ = options_.max_steps;
      fail("ir.eval_step_limit", "step limit reached");
      return true;
    }
    steps += result->steps_used;
    steps_ = steps;
    // The return value goes to the call's destination, or — for an
    // unresolved call, whose lifter modelled no result register — to the
    // ABI return register the compiled caller reads next (rax on x86-64,
    // eax on x86-32, x0 on AArch64). The hook's explicit register writes
    // apply after it, so they win where they name the same register.
    bool assigned = true;
    if (s.dest.kind == IrOperandKind::None) {
      if (aarch64_) {
        write_register("x0", 8, result->return_value);
      } else if (options_.architecture == Architecture::X86) {
        write_register("eax", 4, result->return_value);
      } else {
        write_register("rax", 8, result->return_value);
      }
    } else {
      assigned = assign(s.dest, w, result->return_value);
    }
    if (!assigned) {
      return true;
    }
    for (const IrRegisterValue& reg : result->registers) {
      write_register(reg.name, reg.width == 0 ? 8 : reg.width, reg.value);
    }
    return true;
  }

  std::optional<std::uint64_t> run() {
    std::size_t block = start_block_;
    std::size_t steps = 0;
    bool at_start = true;  // the first block entered begins at start_statement_
    while (block < f_.blocks.size()) {
      const IrBlock& b = f_.blocks[block];
      std::optional<std::size_t> next_block = block + 1;  // fallthrough
      for (std::size_t statement_index = at_start ? start_statement_ : 0;
           statement_index < b.statements.size(); ++statement_index) {
        const IrStatement& s = b.statements[statement_index];
        current_block_ = block;
        current_statement_ = statement_index;
        current_source_address_ = s.source_address;
        if (++steps > options_.max_steps) {
          fail("ir.eval_step_limit", "step limit reached");
          return std::nullopt;
        }
        steps_ = steps;
        const std::uint8_t w = s.width == 0 ? 8 : s.width;
        // G08-T3 stages 1, 3 and 4: a 16- or 32-byte statement is modelled
        // only as a move (assign, load, store), as packed arithmetic with a
        // lane width, or as a vector return. Computing anything else at 64
        // bits would be a wrong result rather than an honest failure.
        if (w >= 16 && s.op != IrOp::Assign && s.op != IrOp::Load && s.op != IrOp::Store) {
          const bool packed_fp = (s.op == IrOp::FAdd || s.op == IrOp::FSub || s.op == IrOp::FMul ||
                                  s.op == IrOp::FDiv) &&
                                 (s.lane_width == 4 || s.lane_width == 8);
          const bool packed_int =
              (s.op == IrOp::Add || s.op == IrOp::Sub) &&
              (s.lane_width == 1 || s.lane_width == 2 || s.lane_width == 4 || s.lane_width == 8);
          // The G08-T2 remainder slice's packed forms, at the lane widths
          // the verifier admits for them (mirrored here so an unverified
          // wide statement fails rather than truncating to 64 bits).
          const bool packed_remainder =
              ((s.op == IrOp::SaturatingAddSigned || s.op == IrOp::SaturatingAddUnsigned ||
                s.op == IrOp::SaturatingSubSigned || s.op == IrOp::SaturatingSubUnsigned) &&
               (s.lane_width == 1 || s.lane_width == 2)) ||
              (s.op == IrOp::Mul && (s.lane_width == 2 || s.lane_width == 4)) ||
              (s.op == IrOp::MultiplyUnsignedDwords && s.lane_width == 4) ||
              (s.op == IrOp::CompareEqualMask && (s.lane_width == 1 || s.lane_width == 2 ||
                                                  s.lane_width == 4 || s.lane_width == 8)) ||
              (((s.op == IrOp::PackedShiftLeft || s.op == IrOp::PackedShiftRightLogical) &&
                (s.lane_width == 2 || s.lane_width == 4 || s.lane_width == 8)) ||
               (s.op == IrOp::PackedShiftRightArithmetic &&
                (s.lane_width == 2 || s.lane_width == 4)) ||
               ((s.op == IrOp::PackedByteShiftLeft || s.op == IrOp::PackedByteShiftRightLogical) &&
                s.lane_width == 16) ||
               (s.op == IrOp::PackedShuffleBytes && s.lane_width == 1));
          // The VEX integer logicals (G08-T2 remainder): a bitwise And/Or/Xor
          // (or and-not) over the whole value, which the cases below apply
          // quarter by quarter.
          const bool packed_logical = (s.op == IrOp::And || s.op == IrOp::Or || s.op == IrOp::Xor ||
                                       s.op == IrOp::AndNot) &&
                                      s.lane_width == 0;
          // The high multiplies, pmaddwd and the horizontal forms (G08-T2
          // remainder, high-multiply slice) at the lane widths their
          // instructions define.
          const bool packed_high =
              ((s.op == IrOp::MultiplyHighSigned || s.op == IrOp::MultiplyHighUnsigned ||
                s.op == IrOp::MultiplyAddAdjacent) &&
               s.lane_width == 2) ||
              ((s.op == IrOp::PackedHorizontalAdd || s.op == IrOp::PackedHorizontalSub) &&
               (s.lane_width == 2 || s.lane_width == 4));
          const bool packed_shuffle_unpack =
              (w == 16 || w == 32) &&
              ((s.op == IrOp::PackedShuffleDwords && s.lane_width == 4) ||
               ((s.op == IrOp::PackedUnpackLow || s.op == IrOp::PackedUnpackHigh) &&
                (s.lane_width == 1 || s.lane_width == 2 || s.lane_width == 4 ||
                 s.lane_width == 8)) ||
               ((s.op == IrOp::PackedShuffleLowWords || s.op == IrOp::PackedShuffleHighWords) &&
                s.lane_width == 2) ||
               (s.op == IrOp::PackedShuffleTwo && (s.lane_width == 4 || s.lane_width == 8)) ||
               (s.op == IrOp::PackedBroadcast && (s.lane_width == 1 || s.lane_width == 2 ||
                                                  s.lane_width == 4 || s.lane_width == 8)));
          const bool vector_return = s.op == IrOp::Return && s.a.width >= 16;
          if (!packed_fp && !packed_int && !packed_remainder && !packed_logical && !packed_high &&
              !packed_shuffle_unpack && !vector_return) {
            fail("ir.eval_unsupported",
                 "a wide statement other than a move, packed arithmetic with a lane width or "
                 "a vector return is not modelled");
            return std::nullopt;
          }
        }
        auto binary = [&](auto op) -> bool {
          const auto x = value_of(s.a);
          const auto y = value_of(s.b);
          if (!x || !y) {
            return false;
          }
          return assign(s.dest, w, op(*x, *y) & mask(w));
        };
        const unsigned shift_mask = w >= 8 ? 63U : 31U;
        bool ok = true;
        bool jumped = false;
        switch (s.op) {
          case IrOp::Nop:
            break;
          case IrOp::Assign: {
            if (w >= 16) {
              const auto v = value_of_wide(s.a);
              ok = v.has_value() && assign_wide(s.dest, *v, s.preserve_upper_lane);
              break;
            }
            const auto v = value_of(s.a);
            ok = v.has_value() && assign(s.dest, w, *v);
            break;
          }
          case IrOp::Load: {
            if (w >= 16) {
              const auto v = value_of_wide(s.a);
              ok = v.has_value() && assign_wide(s.dest, *v, s.preserve_upper_lane);
              break;
            }
            const auto v = value_of(s.a);
            ok = v.has_value() && assign(s.dest, w, *v);
            break;
          }
          case IrOp::Store: {
            if (w >= 16) {
              const auto v = value_of_wide(s.b);
              ok = v.has_value() && assign_wide(s.a, *v);
              break;
            }
            const auto v = value_of(s.b);
            ok = v.has_value() && assign(s.a, w, *v);
            break;
          }
          case IrOp::Lea: {
            const auto address = address_of(s.a);
            ok = address.has_value() && assign(s.dest, w, *address & mask(w));
            break;
          }
          case IrOp::Add:
          case IrOp::Sub: {
            // A width-16 packed integer add/subtract (G08-T3 stage 3) wraps
            // per lane; both operands are read whole before the write, so a
            // destination that is also a source is snapshotted correctly.
            if (w >= 16) {
              const auto x = value_of_wide(s.a);
              const auto y = value_of_wide(s.b);
              ok = x.has_value() && y.has_value() &&
                   assign_wide(s.dest, packed_int_wide(s.op == IrOp::Add, *x, *y, s.lane_width, w),
                               s.preserve_upper_lane);
            } else {
              ok = binary([add = s.op == IrOp::Add](std::uint64_t x, std::uint64_t y) {
                return add ? x + y : x - y;
              });
            }
            break;
          }
          case IrOp::Mul: {
            // A width-16/32 packed low multiply (pmullw/pmulld, G08-T2
            // remainder) keeps the low bits of each lane product; both
            // operands are read whole before the write.
            if (w >= 16) {
              const auto x = value_of_wide(s.a);
              const auto y = value_of_wide(s.b);
              ok = x.has_value() && y.has_value() &&
                   assign_wide(s.dest, packed_mul_low_wide(*x, *y, s.lane_width, w),
                               s.preserve_upper_lane);
              break;
            }
            ok = binary([](std::uint64_t x, std::uint64_t y) { return x * y; });
            break;
          }
          case IrOp::SaturatingAddSigned:
          case IrOp::SaturatingAddUnsigned:
          case IrOp::SaturatingSubSigned:
          case IrOp::SaturatingSubUnsigned: {
            // Packed saturating arithmetic (G08-T2 remainder) exists only
            // at a wide width (the gate above has refused it elsewhere);
            // both operands are read whole before the write.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest, packed_saturating_wide(s.op, *x, *y, s.lane_width, w),
                             s.preserve_upper_lane);
            break;
          }
          case IrOp::MultiplyUnsignedDwords: {
            // pmuludq (G08-T2 remainder): widening products of the even
            // 32-bit lanes, read whole before the write.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest, packed_muludq_wide(*x, *y, w), s.preserve_upper_lane);
            break;
          }
          case IrOp::CompareEqualMask: {
            // pcmpeqb/w/d (G08-T2 remainder): an all-ones lane per equal
            // lane, read whole before the write.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest, packed_compare_equal_wide(*x, *y, s.lane_width, w),
                             s.preserve_upper_lane);
            break;
          }
          case IrOp::PackedShiftLeft:
          case IrOp::PackedShiftRightLogical:
          case IrOp::PackedShiftRightArithmetic:
          case IrOp::PackedByteShiftLeft:
          case IrOp::PackedByteShiftRightLogical: {
            // Packed shifts (G08-T2 shifts slice): the value operand is
            // read whole and the count is read before the write, so a
            // destination that is its own count source keeps its count.
            // The count is an immediate constant, or the low 64 bits of
            // a 128-bit count operand (a scalar-width count operand is
            // read as a scalar value); it is not masked to the lane
            // width: counts past the lane shift to zero or the sign
            // fill, as the instructions do.
            const auto count_of = [&]() -> std::optional<std::uint64_t> {
              if (s.b.width >= 16) {
                const auto wide = value_of_wide(s.b);
                return wide ? std::optional<std::uint64_t>(wide->low) : std::nullopt;
              }
              return value_of(s.b);
            };
            const auto x = value_of_wide(s.a);
            const auto count = x ? count_of() : std::nullopt;
            ok = x.has_value() && count.has_value();
            if (ok) {
              if (s.op == IrOp::PackedByteShiftLeft || s.op == IrOp::PackedByteShiftRightLogical) {
                ok = assign_wide(
                    s.dest,
                    packed_byte_shift_wide(s.op == IrOp::PackedByteShiftLeft, *x, *count, w),
                    s.preserve_upper_lane);
              } else {
                ok = assign_wide(s.dest, packed_shift_wide(s.op, *x, *count, s.lane_width, w),
                                 s.preserve_upper_lane);
              }
            }
            break;
          }
          case IrOp::PackedShuffleBytes: {
            // pshufb (G08-T2 shifts slice): data and index operands are
            // both read whole before the write.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest, packed_shuffle_bytes_wide(*x, *y, w), s.preserve_upper_lane);
            break;
          }
          case IrOp::PackedShuffleDwords: {
            // pshufd/vpshufd (G08-T2 shuffle slice): source read whole before write.
            if ((w != 16 && w != 32) || s.lane_width != 4 || s.b.kind != IrOperandKind::Constant ||
                s.b.width != 1) {
              fail("ir.eval_unsupported",
                   "packed dword shuffle requires width 16 or 32, lane width 4 and a 1-byte "
                   "immediate");
              return std::nullopt;
            }
            const auto x = value_of_wide(s.a);
            const auto order = x ? value_of(s.b) : std::nullopt;
            ok = x.has_value() && order.has_value() &&
                 assign_wide(s.dest, packed_shuffle_dwords_wide(*x, *order, w),
                             s.preserve_upper_lane);
            break;
          }
          case IrOp::PackedUnpackLow:
          case IrOp::PackedUnpackHigh: {
            // punpck*/vpunpck* (G08-T2 shuffle slice): both operands read
            // whole before write.
            if ((w != 16 && w != 32) || (s.lane_width != 1 && s.lane_width != 2 &&
                                         s.lane_width != 4 && s.lane_width != 8)) {
              fail("ir.eval_unsupported",
                   "packed unpack requires width 16 or 32 and lane width 1, 2, 4 or 8");
              return std::nullopt;
            }
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(
                     s.dest,
                     packed_unpack_wide(s.op == IrOp::PackedUnpackHigh, *x, *y, s.lane_width, w),
                     s.preserve_upper_lane);
            break;
          }
          case IrOp::PackedShuffleLowWords:
          case IrOp::PackedShuffleHighWords: {
            if ((w != 16 && w != 32) || s.lane_width != 2 || s.b.kind != IrOperandKind::Constant ||
                s.b.width != 1) {
              fail("ir.eval_unsupported",
                   "packed word shuffle requires width 16 or 32, lane width 2 and a 1-byte "
                   "immediate");
              return std::nullopt;
            }
            const auto x = value_of_wide(s.a);
            const auto order = x ? value_of(s.b) : std::nullopt;
            ok = x.has_value() && order.has_value() &&
                 assign_wide(
                     s.dest,
                     packed_shuffle_words_wide(s.op == IrOp::PackedShuffleHighWords, *x, *order, w),
                     s.preserve_upper_lane);
            break;
          }
          case IrOp::PackedShuffleTwo: {
            if ((w != 16 && w != 32) || (s.lane_width != 4 && s.lane_width != 8) ||
                s.c.kind != IrOperandKind::Constant || s.c.width != 1) {
              fail("ir.eval_unsupported",
                   "packed two-operand shuffle requires width 16 or 32, lane width 4 or 8 and a "
                   "1-byte immediate");
              return std::nullopt;
            }
            const auto x = value_of_wide(s.a);
            const auto y = x ? value_of_wide(s.b) : std::nullopt;
            const auto order = y ? value_of(s.c) : std::nullopt;
            ok = x.has_value() && y.has_value() && order.has_value() &&
                 assign_wide(s.dest, packed_shuffle_two_wide(*x, *y, *order, s.lane_width, w),
                             s.preserve_upper_lane);
            break;
          }
          case IrOp::PackedBroadcast: {
            const bool lane_ok =
                s.lane_width == 1 || s.lane_width == 2 || s.lane_width == 4 || s.lane_width == 8;
            const bool src_ok =
                s.a.width != 0 && (s.a.kind == IrOperandKind::Constant ? s.a.width <= s.lane_width
                                                                       : s.a.width == s.lane_width);
            if ((w != 16 && w != 32) || !lane_ok || !src_ok) {
              fail("ir.eval_unsupported",
                   "packed broadcast requires width 16 or 32, lane width 1, 2, 4 or 8 and a "
                   "matching scalar source");
              return std::nullopt;
            }
            const auto v = value_of(s.a);
            ok = v.has_value() && assign_wide(s.dest, packed_broadcast_wide(*v, s.lane_width, w),
                                              s.preserve_upper_lane);
            break;
          }
          case IrOp::MultiplyHighSigned:
          case IrOp::MultiplyHighUnsigned: {
            // pmulhw/pmulhuw (G08-T2 remainder, high-multiply slice): the
            // high half of each 16-bit product, read whole before the write.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest,
                             packed_mul_high_wide(*x, *y, s.op == IrOp::MultiplyHighSigned, w),
                             s.preserve_upper_lane);
            break;
          }
          case IrOp::MultiplyAddAdjacent: {
            // pmaddwd: adjacent signed 16-bit products summed per 32-bit
            // lane, wrapping, read whole before the write.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest, packed_madd_wide(*x, *y, w), s.preserve_upper_lane);
            break;
          }
          case IrOp::PackedHorizontalAdd:
          case IrOp::PackedHorizontalSub: {
            // phadd*/phsub*: adjacent lanes paired within each operand's
            // 128-bit lane, read whole before the write.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest,
                             packed_horizontal_wide(s.op == IrOp::PackedHorizontalAdd, *x, *y,
                                                    s.lane_width, w),
                             s.preserve_upper_lane);
            break;
          }
          case IrOp::And:
            // A width-16/32 bitwise operation (G08-T2 remainder, VEX
            // logicals) applies the same per-bit rule over the whole value;
            // both operands are read whole before the write.
            if (w >= 16) {
              const auto x = value_of_wide(s.a);
              const auto y = value_of_wide(s.b);
              ok = x.has_value() && y.has_value() &&
                   assign_wide(s.dest, packed_bitwise_wide(s.op, *x, *y, w), s.preserve_upper_lane);
            } else {
              ok = binary([](std::uint64_t x, std::uint64_t y) { return x & y; });
            }
            break;
          case IrOp::Or:
            if (w >= 16) {
              const auto x = value_of_wide(s.a);
              const auto y = value_of_wide(s.b);
              ok = x.has_value() && y.has_value() &&
                   assign_wide(s.dest, packed_bitwise_wide(s.op, *x, *y, w), s.preserve_upper_lane);
            } else {
              ok = binary([](std::uint64_t x, std::uint64_t y) { return x | y; });
            }
            break;
          case IrOp::Xor:
            if (w >= 16) {
              const auto x = value_of_wide(s.a);
              const auto y = value_of_wide(s.b);
              ok = x.has_value() && y.has_value() &&
                   assign_wide(s.dest, packed_bitwise_wide(s.op, *x, *y, w), s.preserve_upper_lane);
            } else {
              ok = binary([](std::uint64_t x, std::uint64_t y) { return x ^ y; });
            }
            break;
          case IrOp::AndNot: {
            // vpandn/pandn (G08-T2 remainder, high-multiply slice): ~a & b,
            // modelled only as a wide packed form.
            const auto x = value_of_wide(s.a);
            const auto y = value_of_wide(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign_wide(s.dest, packed_bitwise_wide(s.op, *x, *y, w), s.preserve_upper_lane);
            break;
          }
          case IrOp::Shl:
            ok = binary([&](std::uint64_t x, std::uint64_t y) { return x << (y & shift_mask); });
            break;
          case IrOp::Shr:
            ok = binary([&](std::uint64_t x, std::uint64_t y) {
              return (x & mask(w)) >> (y & shift_mask);
            });
            break;
          case IrOp::Sar:
            ok = binary([&](std::uint64_t x, std::uint64_t y) {
              return static_cast<std::uint64_t>(sign_extend(x, w) >>
                                                static_cast<int>(y & shift_mask));
            });
            break;
          case IrOp::ZeroExtend: {
            const auto v = value_of(s.a);
            ok = v.has_value() && assign(s.dest, w, *v & mask(s.a.width == 0 ? 8 : s.a.width));
            break;
          }
          case IrOp::SignExtend: {
            const auto v = value_of(s.a);
            ok =
                v.has_value() &&
                assign(s.dest, w,
                       static_cast<std::uint64_t>(sign_extend(*v, s.a.width == 0 ? 8 : s.a.width)) &
                           mask(w));
            break;
          }
          case IrOp::Compare:
          case IrOp::Test: {
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            ok = x.has_value() && y.has_value();
            if (ok) {
              flags_a_ = *x;
              flags_b_ = *y;
              flags_width_ = s.a.width != 0 ? s.a.width : w;
              flags_test_ = s.op == IrOp::Test;
              explicit_flags_ = false;
              fp_flags_ = false;
              preset_flags_ = false;
            }
            break;
          }
          case IrOp::CondCompare:
          case IrOp::CondCompareAdd: {
            // The condition is read from the flags before this statement.
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            ok = x.has_value() && y.has_value() && s.c.kind == IrOperandKind::Constant;
            if (ok) {
              const std::uint8_t width = s.width == 0 ? 8 : s.width;
              // IrCondition::None means unconditionally.
              const bool holds = s.condition == IrCondition::None || condition_holds(s.condition);
              nzcv_ = holds ? nzcv_of(s.op == IrOp::CondCompareAdd, *x, *y, width)
                            : static_cast<std::uint8_t>(s.c.constant & 0xFU);
              explicit_flags_ = true;
              fp_flags_ = false;
              preset_flags_ = false;
            }
            break;
          }
          case IrOp::CondBranch:
            if (condition_holds(s.condition)) {
              next_block = s.b.block;
              jumped = true;
            }
            break;
          case IrOp::Branch:
            next_block = s.a.block;
            jumped = true;
            break;
          case IrOp::Switch: {
            const auto selector = value_of(s.dest);
            ok = selector.has_value();
            if (ok) {
              next_block = s.a.block;
              for (const IrSwitchCase& c : s.switch_cases) {
                if (c.value == *selector) {
                  next_block = c.target_block;
                }
              }
              jumped = true;
            }
            break;
          }
          case IrOp::Return:
            if (s.a.kind == IrOperandKind::None) {
              return 0;
            }
            if (s.a.width >= 16) {
              // A vector result (G08-T3 stage 4) is read back whole; the
              // scalar result channel carries its low 64 bits.
              const auto wide = value_of_wide(s.a);
              if (!wide) {
                return std::nullopt;
              }
              wide_return = *wide;
              return wide->low;
            }
            return value_of(s.a);
          case IrOp::Call: {
            // A call that does not return (G24-T3) ends the path: the path is not compared, so it
            // can never be counted as agreeing with the compiled code.
            if (s.no_return) {
              fail("ir.eval_no_return", "the path reaches a call that does not return");
              return std::nullopt;
            }
            // A call of a C library function with a model (G21-T7): the model runs on this
            // evaluation's memory and step budget, and its result is the destination.
            if (!s.call_model.empty()) {
              const LibcModel* model = find_libc_model(s.call_model);
              if (model == nullptr) {
                fail("ir.eval_call", "the call names a C function without a model");
                return std::nullopt;
              }
              std::vector<std::uint64_t> args;
              for (const IrOperand& argument : s.call_arguments) {
                const auto v = value_of(argument);
                if (!v) {
                  fail("ir.eval_call", "a call argument has no value");
                  return std::nullopt;
                }
                args.push_back(*v);
              }
              std::size_t used = steps;
              auto result = run_libc_model(*model, args, memory_, used, options_.max_steps);
              steps = used;
              steps_ = steps;
              if (!result) {
                fail(result.diagnostic().code, result.diagnostic().message);
                return std::nullopt;
              }
              ok = s.dest.kind != IrOperandKind::Register || assign(s.dest, w, result.value());
              break;
            }
            // A direct call (G21-T1): the callee's own IR runs with the argument values, on this
            // call's stack, and its result is the destination. Without a callee the call fails.
            constexpr unsigned kMaxCallDepth = 8;
            const auto target = value_of(s.a);
            // A proven indirect target set (G21-T6-S4): the runtime target must be one of the
            // targets the analysis proved. A missing value or an unlisted target fails: the
            // evaluator never picks a target from the static list instead.
            if (!s.indirect_targets.empty() &&
                (!target || std::find(s.indirect_targets.begin(), s.indirect_targets.end(),
                                      *target) == s.indirect_targets.end())) {
              fail("ir.eval_indirect_target",
                   "the indirect call's runtime target is not one of its proven targets");
              return std::nullopt;
            }
            const IrFunction* callee = nullptr;
            if (target && options_.callees != nullptr && *options_.callees &&
                options_.call_depth < kMaxCallDepth) {
              callee = (*options_.callees)(*target);
            }
            if (callee == nullptr || !s.signature_inferred) {
              // No callee IR to run, or (without a modelled signature) no
              // argument or result mapping to run it with: the import hook
              // (G27-T2) is the last mechanism before the stop that always
              // stood. A hook that declines changes no register, and the
              // original diagnostic below is preserved byte for byte.
              const char* unavailable = callee == nullptr ? "the call has no callee IR to run"
                                                          : "the call has no modelled signature";
              if (run_import_hook(s, w, target, steps)) {
                if (error_code) {
                  return std::nullopt;
                }
                ok = true;
                break;
              }
              if (error_code) {
                return std::nullopt;
              }
              fail("ir.eval_call", unavailable);
              return std::nullopt;
            }
            std::vector<std::uint64_t> args;
            for (const IrOperand& argument : s.call_arguments) {
              if (argument.kind == IrOperandKind::Memory) {
                // A stack argument (G21-T3): it already sits at the callee's stack slot in the
                // memory this evaluation shares with the callee (the slot is read there). Passing
                // it as a register argument would put it in a register the callee does not read,
                // and a write of the whole slot could overwrite bytes the callee reads.
                continue;
              }
              const auto v = value_of(argument);
              if (!v) {
                fail("ir.eval_call", "a call argument has no value");
                return std::nullopt;
              }
              args.push_back(*v);
            }
            IrEvalOptions nested = options_;
            nested.call_depth = options_.call_depth + 1;
            // x86-64's call pushes the return address the callee's entry expects; AArch64's bl
            // leaves it in x30, so the callee starts on the caller's sp. A tail call (a jump,
            // lifted as a call followed by a return of the same instruction) pushes nothing:
            // the return address the callee expects is already on the stack.
            const bool tail_call =
                statement_index + 1 < b.statements.size() &&
                b.statements[statement_index + 1].op == IrOp::Return &&
                b.statements[statement_index + 1].source_address == s.source_address;
            nested.call_stack_pointer =
                aarch64_ ? read_register("sp", 8) : read_register("rsp", 8) - (tail_call ? 0 : 8);
            // The callee runs on what is left of this evaluation's step budget, and its steps
            // count as this evaluation's.
            nested.max_steps = options_.max_steps - steps;
            // The callee's stop is kept whole, and its steps count even when it stops.
            auto result = run_emulation(*callee, args, memory_, nested, {}, false, false,
                                        std::nullopt, std::nullopt, std::nullopt);
            if (!result) {
              fail(result.diagnostic().code, result.diagnostic().message);
              return std::nullopt;
            }
            const IrEmulationOutcome& inner = result.value();
            steps += inner.steps;
            steps_ = steps;
            if (!inner.return_value) {
              nested_stop_ = inner;
              fail(inner.code.empty() ? "ir.eval_failed" : inner.code, inner.message);
              return std::nullopt;
            }
            ok = s.dest.kind != IrOperandKind::Register || assign(s.dest, w, *inner.return_value);
            break;
          }
          case IrOp::Unsupported:
            fail("ir.eval_unsupported", "unsupported statement: " + s.text);
            return std::nullopt;
          case IrOp::CondAssign:
            if (condition_holds(s.condition)) {
              const auto v = value_of(s.a);
              ok = v.has_value() && assign(s.dest, w, *v);
            }
            break;
          case IrOp::CountTrailingZeros:
          case IrOp::CountLeadingZeros:
          case IrOp::PopCount:
          case IrOp::ByteSwap: {
            const auto x = value_of(s.a);
            ok = x.has_value() && assign(s.dest, w, bit_operation(s.op, *x & mask(w), w) & mask(w));
            break;
          }
          case IrOp::AddCarry:
          case IrOp::SubBorrow: {
            // The carry (x86 CF, AArch64 C) and the borrow of a subtraction are
            // read through the same flag model that CondAssign uses. On AArch64
            // the subtraction borrow is the inverse of C.
            const bool add = s.op == IrOp::AddCarry;
            const bool in = add || !aarch64_ ? condition_holds(IrCondition::Carry)
                                             : condition_holds(IrCondition::NoCarry);
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            ok = x.has_value() && y.has_value();
            if (ok) {
              const std::uint64_t carry = in ? 1 : 0;
              const std::uint64_t result = add ? *x + *y + carry : *x - *y - carry;
              ok = assign(s.dest, w, result & mask(w));
            }
            break;
          }
          case IrOp::AddCarryFlags: {
            // adcs, and sbcs with the lifter's NOT of b. The carry in is read from
            // the flags before this statement, and the flags after it are NZCV of
            // the addition.
            const bool in = condition_holds(IrCondition::Carry);
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            ok = x.has_value() && y.has_value();
            if (ok) {
              const AddWithCarry sum = add_with_carry(*x, *y, in, w);
              nzcv_ = sum.nzcv;
              explicit_flags_ = true;
              fp_flags_ = false;
              preset_flags_ = false;
              ok = assign(s.dest, w, sum.result);
            }
            break;
          }
          case IrOp::FAdd:
          case IrOp::FSub:
          case IrOp::FMul:
          case IrOp::FDiv: {
            // A width-16 packed FP operation (G08-T3 stage 3) applies the
            // scalar operation lane by lane; both operands are read whole
            // before the write.
            if (w >= 16) {
              const auto x = value_of_wide(s.a);
              const auto y = value_of_wide(s.b);
              ok = x.has_value() && y.has_value() &&
                   assign_wide(s.dest, packed_fp_wide(s.op, *x, *y, s.lane_width, w, s.float_model),
                               s.preserve_upper_lane);
              break;
            }
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign(s.dest, w, fp_binary(s.op, *x, *y, w, s.float_model));
            break;
          }
          case IrOp::FMulAdd:
          case IrOp::FMulSub: {
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            const auto z = value_of(s.c);
            ok = x.has_value() && y.has_value() && z.has_value() &&
                 assign(s.dest, w, fp_fused(s.op, *x, *y, *z, w, s.float_model));
            break;
          }
          case IrOp::FSqrt: {
            const auto x = value_of(s.a);
            ok = x.has_value() && assign(s.dest, w, fp_sqrt(*x, w, s.float_model));
            break;
          }
          case IrOp::FNeg:
          case IrOp::FAbs: {
            const auto x = value_of(s.a);
            const std::uint64_t sign = w == 4 ? 0x80000000ULL : (1ULL << 63U);
            ok = x.has_value() &&
                 assign(s.dest, w, (s.op == IrOp::FNeg ? *x ^ sign : *x & ~sign) & mask(w));
            break;
          }
          case IrOp::FCompare: {
            // ucomis* (x86) sets ZF, PF and CF, and unordered sets all three. fcmp
            // (AArch64) sets NZCV: unordered 0011, equal 0110, less 1000, greater 0010.
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            ok = x.has_value() && y.has_value();
            if (ok) {
              const FpOrder order = fp_order(*x, *y, w);
              preset_flags_ = false;
              if (s.float_model == IrFloatModel::X86) {
                fp_flags_ = true;
                explicit_flags_ = false;
                fp_zf_ = order.unordered || order.equal;
                fp_pf_ = order.unordered;
                fp_cf_ = order.unordered || order.less;
              } else {
                fp_flags_ = false;
                explicit_flags_ = true;
                nzcv_ = order.unordered ? 0x3U : order.equal ? 0x6U : order.less ? 0x8U : 0x2U;
              }
            }
            break;
          }
          case IrOp::IntToFloat:
          case IrOp::UIntToFloat: {
            const auto x = value_of(s.a);
            ok = x.has_value() &&
                 assign(s.dest, w, int_to_fp(*x, s.a.width, s.op == IrOp::IntToFloat, w));
            break;
          }
          case IrOp::FloatToInt: {
            const auto x = value_of(s.a);
            ok = x.has_value() && assign(s.dest, w, fp_to_int(*x, s.a.width, w, s.float_model));
            break;
          }
          case IrOp::FloatExtend: {
            const auto x = value_of(s.a);
            ok = x.has_value() && assign(s.dest, 8, fp_extend(*x));
            break;
          }
          case IrOp::FloatTruncate: {
            const auto x = value_of(s.a);
            ok = x.has_value() && assign(s.dest, 4, fp_truncate(*x));
            break;
          }
          case IrOp::MulHighUnsigned:
          case IrOp::MulHighSigned: {
            const auto x = value_of(s.a);
            const auto y = value_of(s.b);
            ok = x.has_value() && y.has_value() &&
                 assign(s.dest, w, multiply_high(s.op == IrOp::MulHighSigned, *x, *y, w) & mask(w));
            break;
          }
          case IrOp::DivUnsigned:
          case IrOp::DivSigned:
          case IrOp::RemUnsigned:
          case IrOp::RemSigned: {
            const auto high = value_of(s.a);
            const auto low = value_of(s.b);
            const auto divisor = value_of(s.c);
            ok = high.has_value() && low.has_value() && divisor.has_value();
            if (ok) {
              const bool is_signed = s.op == IrOp::DivSigned || s.op == IrOp::RemSigned;
              std::uint64_t hi = *high;
              std::uint64_t lo = *low;
              std::uint64_t d = *divisor;
              if (w < 8) {
                // The 2w-byte dividend and the w-byte divisor are extended into
                // the 128-bit and 64-bit operands that divide_wide takes.
                const std::uint64_t value = ((*high & mask(w)) << (w * 8U)) | (*low & mask(w));
                if (is_signed) {
                  const std::int64_t signed_value =
                      sign_extend(value, static_cast<std::uint8_t>(2 * w));
                  hi = signed_value < 0 ? ~0ULL : 0ULL;
                  lo = static_cast<std::uint64_t>(signed_value);
                  d = static_cast<std::uint64_t>(sign_extend(*divisor, w));
                } else {
                  hi = 0;
                  lo = value;
                  d = *divisor & mask(w);
                }
              }
              std::uint64_t quotient = 0;
              std::uint64_t remainder = 0;
              if (!divide_wide(is_signed, w, hi, lo, d, quotient, remainder)) {
                fail("ir.eval_fault", "divide by zero or quotient overflow");
                ok = false;
                break;
              }
              const bool wants_quotient = s.op == IrOp::DivUnsigned || s.op == IrOp::DivSigned;
              ok = assign(s.dest, w, (wants_quotient ? quotient : remainder) & mask(w));
            }
            break;
          }
        }
        if (!ok) {
          return std::nullopt;
        }
        if (jumped) {
          break;
        }
      }
      at_start = false;
      if (!next_block || *next_block >= f_.blocks.size()) {
        fail("ir.eval_fell_off", "control left the function without a return");
        return std::nullopt;
      }
      block = *next_block;
    }
    fail("ir.eval_fell_off", "control left the function without a return");
    return std::nullopt;
  }

  std::size_t steps_ = 0;
  /// The register file (G08-T3 stages 2 and 4): one whole 256-bit cell per
  /// canonical register. General registers use only the low quarter;
  /// `xmmN`/`ymmN` (one cell) and `vN` cells use more, through their
  /// 8-byte views.
  std::unordered_map<std::string, IrWideValue> registers_;
  /// The statement being executed (or the one a stop stopped at), for the
  /// emulation outcome. Meaningless before the first statement.
  std::size_t current_block_ = 0;
  std::size_t current_statement_ = 0;
  std::uint64_t current_source_address_ = 0;

 private:
  const IrFunction& f_;
  IrEvalMemory& memory_;
  const IrEvalOptions& options_;
  bool aarch64_ = false;
  std::uint64_t flags_a_ = 0;
  std::uint64_t flags_b_ = 0;
  std::uint8_t flags_width_ = 0;
  bool flags_test_ = false;
  // Set by a conditional compare: the flags are then the NZCV value nzcv_, not
  // the operands of a compare.
  bool explicit_flags_ = false;
  /// Set by a floating-point compare on x86 (ucomis*): ZF, PF and CF as it sets them.
  bool fp_flags_ = false;
  bool fp_zf_ = false;
  bool fp_pf_ = false;
  bool fp_cf_ = false;
  std::uint8_t nzcv_ = 0;
  // The preset flag bits (G27-T4) consulted until the first flag-setting
  // statement executes, and the resolved start boundary (block, statement).
  bool preset_flags_ = false;
  IrFlagBits preset_;
  std::size_t start_block_ = 0;
  std::size_t start_statement_ = 0;
};

/// At most this many changed bytes are reported for one run (G27-T1 bounds);
/// more are cut off and the outcome says so.
constexpr std::size_t kMaxReportedWriteBytes = 64 * 1024;

/// A copy of every writable region, in address order: the before-image the
/// run's writes are diffed against.
struct WritableSnapshot {
  std::uint64_t base = 0;
  std::vector<std::uint8_t> bytes;
};

std::vector<WritableSnapshot> snapshot_writable(const IrEvalMemory& memory) {
  std::vector<WritableSnapshot> out;
  for (const IrEvalMemory::RegionInfo& info : memory.regions()) {
    if (!info.writable) {
      continue;
    }
    const std::vector<std::uint8_t>* bytes = memory.region(info.base);
    if (bytes != nullptr) {
      out.push_back(WritableSnapshot{info.base, *bytes});
    }
  }
  std::sort(out.begin(), out.end(),
            [](const WritableSnapshot& a, const WritableSnapshot& b) { return a.base < b.base; });
  return out;
}

/// The changed bytes of the snapshot regions, as contiguous runs in address
/// order, capped at `kMaxReportedWriteBytes` in total.
std::vector<IrMemoryWrite> diff_writable(const std::vector<WritableSnapshot>& before,
                                         const IrEvalMemory& memory, bool& truncated) {
  std::vector<IrMemoryWrite> out;
  truncated = false;
  std::size_t reported = 0;
  for (const WritableSnapshot& region : before) {
    const std::vector<std::uint8_t>* current = memory.region(region.base);
    if (current == nullptr || current->size() != region.bytes.size()) {
      continue;
    }
    std::size_t i = 0;
    while (i < current->size()) {
      if ((*current)[i] == region.bytes[i]) {
        ++i;
        continue;
      }
      std::size_t j = i + 1;
      while (j < current->size() && (*current)[j] != region.bytes[j]) {
        ++j;
      }
      const std::size_t run = j - i;
      if (reported + run > kMaxReportedWriteBytes) {
        const std::size_t allowed = kMaxReportedWriteBytes - reported;
        if (allowed > 0) {
          out.push_back(IrMemoryWrite{
              region.base + i, std::vector<std::uint8_t>(
                                   current->begin() + static_cast<std::ptrdiff_t>(i),
                                   current->begin() + static_cast<std::ptrdiff_t>(i + allowed))});
        }
        truncated = true;
        return out;
      }
      out.push_back(IrMemoryWrite{
          region.base + i,
          std::vector<std::uint8_t>(current->begin() + static_cast<std::ptrdiff_t>(i),
                                    current->begin() + static_cast<std::ptrdiff_t>(j))});
      reported += run;
      i = j;
    }
  }
  return out;
}

IrEmulationStop stop_for_code(const std::string& code) {
  if (code == "ir.eval_step_limit") {
    return IrEmulationStop::StepLimit;
  }
  if (code == "ir.eval_unsupported") {
    return IrEmulationStop::Unsupported;
  }
  if (code == "ir.eval_memory") {
    return IrEmulationStop::Memory;
  }
  if (code == "ir.eval_fault") {
    return IrEmulationStop::Fault;
  }
  if (code == "ir.eval_call") {
    return IrEmulationStop::Call;
  }
  if (code == "ir.eval_no_return") {
    return IrEmulationStop::NoReturn;
  }
  if (code == "ir.eval_fell_off") {
    return IrEmulationStop::FellOff;
  }
  if (code == "ir.eval_stack") {
    return IrEmulationStop::Stack;
  }
  if (code == "ir.eval_operand") {
    return IrEmulationStop::Operand;
  }
  if (code == "emulation.heap_exhausted") {
    return IrEmulationStop::HeapExhausted;
  }
  return IrEmulationStop::Other;
}

/// The IR's floating-point operations round to nearest, and the host arithmetic in this
/// file uses the host's current rounding mode. The mode is set to nearest for one
/// evaluation and the caller's mode is restored afterwards.
class NearestRounding {
 public:
  NearestRounding() : saved_(std::fegetround()) {
    if (saved_ != FE_TONEAREST) {
      std::fesetround(FE_TONEAREST);
    }
  }
  ~NearestRounding() {
    if (saved_ != FE_TONEAREST) {
      std::fesetround(saved_);
    }
  }
  NearestRounding(const NearestRounding&) = delete;
  NearestRounding& operator=(const NearestRounding&) = delete;

 private:
  int saved_;
};

std::string hex_address(std::uint64_t value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "0x%llx", static_cast<unsigned long long>(value));
  return buffer;
}

/// Resolve a mid-function start (G27-T4, M3) to its (block, statement):
/// accepted only at a statement boundary, or at the function's entry, where
/// a folded prologue may leave no statement at the entry address itself (the
/// entry block's first statement is the start then). An address no statement
/// starts at is `emulation.start_not_at_statement_boundary`; one several
/// statements share is `emulation.ambiguous_start`, unless `start_block`
/// names the one block holding the start. `start_block` alone is its block's
/// first statement. Neither given is the function's entry, as before.
Result<std::pair<std::size_t, std::size_t>> resolve_start(
    const IrFunction& function, std::optional<std::uint64_t> source_address,
    std::optional<std::size_t> start_block) {
  using Located = std::pair<std::size_t, std::size_t>;
  const auto not_boundary = [](const std::string& message) {
    return make_error<Located>(Status::InvalidInput, "emulation.start_not_at_statement_boundary",
                               message);
  };
  if (source_address.has_value() && start_block.has_value()) {
    if (*start_block >= function.blocks.size()) {
      return not_boundary("block " + std::to_string(*start_block) + " is not in the function");
    }
    std::vector<std::size_t> in_block;
    const IrBlock& block = function.blocks[*start_block];
    for (std::size_t i = 0; i < block.statements.size(); ++i) {
      if (block.statements[i].source_address == *source_address && *source_address != 0) {
        in_block.push_back(i);
      }
    }
    if (in_block.size() == 1) {
      return Located{*start_block, in_block.front()};
    }
    if (in_block.size() > 1) {
      return make_error<Located>(Status::InvalidInput, "emulation.ambiguous_start",
                                 "address " + hex_address(*source_address) + " starts " +
                                     std::to_string(in_block.size()) + " statements in block " +
                                     std::to_string(*start_block));
    }
    return not_boundary("no statement in block " + std::to_string(*start_block) + " starts at " +
                        hex_address(*source_address));
  }
  if (source_address.has_value()) {
    std::vector<Located> matches;
    for (std::size_t b = 0; b < function.blocks.size(); ++b) {
      for (std::size_t s = 0; s < function.blocks[b].statements.size(); ++s) {
        if (*source_address != 0 &&
            function.blocks[b].statements[s].source_address == *source_address) {
          matches.emplace_back(b, s);
        }
      }
    }
    if (matches.empty()) {
      // A stop at the function's entry: a folded prologue can leave no statement
      // at the entry address itself, and the entry block's first statement is
      // then the right start.
      if (*source_address == function.address && !function.blocks.empty() &&
          !function.blocks.front().statements.empty()) {
        return Located{0, 0};
      }
      return not_boundary("no statement starts at " + hex_address(*source_address) +
                          "; a mid-function start must be at a statement boundary");
    }
    if (matches.size() > 1) {
      return make_error<Located>(Status::InvalidInput, "emulation.ambiguous_start",
                                 "address " + hex_address(*source_address) + " starts " +
                                     std::to_string(matches.size()) +
                                     " statements; name the block to start in one of them");
    }
    return matches.front();
  }
  if (start_block.has_value()) {
    if (*start_block >= function.blocks.size() ||
        function.blocks[*start_block].statements.empty()) {
      return not_boundary("block " + std::to_string(*start_block) +
                          " has no first statement to start at");
    }
    return Located{*start_block, 0};
  }
  return Located{0, 0};
}

/// The one machine both entry points share (G27-T1, M1): `evaluate_ir` is
/// this core with no presets and an evaluator-owned stack, mapping every stop
/// other than `Returned` back to its original error code, so the corpus
/// oracle cannot drift from the user-facing emulation.
Result<IrEmulationOutcome> run_emulation(
    const IrFunction& function, std::span<const std::uint64_t> arguments, IrEvalMemory& memory,
    const IrEvalOptions& options, std::span<const IrRegisterValue> presets,
    bool caller_provided_stack, bool report_writes, std::optional<IrFlagBits> initial_flags,
    std::optional<std::uint64_t> start_source_address, std::optional<std::size_t> start_block) {
  std::vector<std::string> canonicals;
  if (const auto invalid = validate_presets(presets, options.architecture, canonicals)) {
    return Result<IrEmulationOutcome>(*invalid);
  }
  const auto start = resolve_start(function, start_source_address, start_block);
  if (!start) {
    return Result<IrEmulationOutcome>(start.diagnostic());
  }
  const bool caller_stack = caller_provided_stack && options.call_depth == 0;
  const NearestRounding nearest;
  const std::uint64_t stack_base = options.stack_top - options.stack_size;
  // A nested call (call_depth > 0) runs on the stack of its caller, whose region already exists.
  // With a caller-provided stack no region is created either: the caller mapped that memory.
  if (!caller_stack && options.call_depth == 0 &&
      !memory.add_region(stack_base, std::vector<std::uint8_t>(options.stack_size, 0xCC))) {
    return make_error<IrEmulationOutcome>(Status::InvalidInput, "ir.eval_stack",
                                          "the stack region overlaps another region");
  }
  // The stub heap (G27-T2, M4): added once, by the top-level run, before the
  // snapshot the outcome diffs against. A heap the caller already added is
  // kept as it is; nested calls share it through the one memory.
  if (options.call_depth == 0) {
    if (options.heap_size > kMaxEmulationHeapBytes) {
      return make_error<IrEmulationOutcome>(Status::ResourceLimit, "emulation.heap_too_large",
                                            "the emulation heap is " +
                                                std::to_string(options.heap_size) +
                                                " bytes, over the 64 MiB emulation cap");
    }
    if (options.heap_size > 0 && !memory.has_heap()) {
      std::uint64_t heap_base = 0;
      if (!memory.add_heap_region(options.heap_size, heap_base)) {
        return make_error<IrEmulationOutcome>(Status::ResourceLimit, "emulation.no_heap_space",
                                              "no placement fits a " +
                                                  std::to_string(options.heap_size) +
                                                  "-byte emulation heap above the mapped regions");
      }
    }
  }
  // How many arguments the argument registers hold (the placement below).
  const bool named_parameters =
      std::any_of(function.parameters.begin(), function.parameters.end(), [](const IrParameter& p) {
        return p.abi_register.rfind("xmm", 0) == 0 || p.abi_register.rfind("ymm", 0) == 0 ||
               internal::scalar_fp_width(p.abi_register) != 0 ||
               internal::is_simd_register(p.abi_register);
      });
  const bool register_convention = options.convention == IrCallingConvention::SysV64 ||
                                   options.convention == IrCallingConvention::Win64 ||
                                   options.convention == IrCallingConvention::Aapcs64;
  std::size_t register_capacity = 0;
  if (named_parameters && register_convention) {
    register_capacity = function.parameters.size();
  } else
    switch (options.convention) {
      case IrCallingConvention::SysV64:
        register_capacity = 6;
        break;
      case IrCallingConvention::Win64:
        register_capacity = 4;
        break;
      case IrCallingConvention::Aapcs64:
        register_capacity = 8;
        break;
      case IrCallingConvention::Cdecl32:
        register_capacity = 0;
        break;
    }
  if (caller_stack && arguments.size() > register_capacity) {
    return make_error<IrEmulationOutcome>(
        Status::InvalidInput, "emulation.too_many_arguments",
        std::to_string(arguments.size()) + " arguments were given but only " +
            std::to_string(register_capacity) +
            " argument registers exist; with a caller-provided stack no stack argument is placed");
  }
  Machine machine(function, memory, options);
  // Leave room above the entry stack pointer for stack arguments. With a
  // caller-provided stack the pointer is the caller's preset (or reads 0).
  std::uint64_t sp = caller_stack ? 0
                                  : (options.call_depth == 0 ? options.stack_top - 1024
                                                             : options.call_stack_pointer);
  const char* const sysv[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
  const char* const win64[] = {"rcx", "rdx", "r8", "r9"};
  std::size_t in_registers = 0;
  std::uint64_t stack_args = 0;  // address of the first stack argument
  const std::uint8_t pointer = options.architecture == Architecture::X86 ? 4 : 8;
  // Integer arguments go to the argument registers in order. A function with a
  // floating-point parameter takes each argument in the register that parameter was
  // read from: an XMM or SIMD&FP register is not a positional integer register.
  if (named_parameters && register_convention) {
    // A vector parameter is seeded whole (G08-T3 stage 4): it consumes one
    // 64-bit chunk per 8 bytes from `arguments`, in parameter order. A
    // chunk past the end of the span seeds zero, as a missing scalar
    // argument did before.
    std::size_t cursor = 0;
    for (const IrParameter& parameter : function.parameters) {
      const std::uint8_t width = parameter.width == 0 ? 8 : parameter.width;
      const std::size_t chunks = width >= 16 ? width / 8 : 1;
      if (width >= 16) {
        IrWideValue value;
        std::uint64_t* quarters[] = {&value.low, &value.high, &value.upper_low, &value.upper_high};
        for (std::size_t chunk = 0; chunk < chunks && chunk < 4; ++chunk) {
          if (cursor + chunk < arguments.size()) {
            *quarters[chunk] = arguments[cursor + chunk];
          }
        }
        machine.write_wide_register(parameter.abi_register, value, width);
      } else if (cursor < arguments.size()) {
        machine.write_register(parameter.abi_register, width, arguments[cursor]);
      }
      cursor += chunks;
    }
    in_registers = cursor;
    switch (options.convention) {
      case IrCallingConvention::SysV64:
        stack_args = sp + 8;
        break;
      case IrCallingConvention::Win64:
        stack_args = sp + 8 + 32;
        break;
      default:
        stack_args = sp;  // AAPCS64: no return address on the stack
        break;
    }
  } else
    switch (options.convention) {
      case IrCallingConvention::SysV64:
        in_registers = std::min<std::size_t>(arguments.size(), 6);
        for (std::size_t i = 0; i < in_registers; ++i) {
          machine.write_register(sysv[i], 8, arguments[i]);
        }
        stack_args = sp + 8;  // above the return address
        break;
      case IrCallingConvention::Win64:
        in_registers = std::min<std::size_t>(arguments.size(), 4);
        for (std::size_t i = 0; i < in_registers; ++i) {
          machine.write_register(win64[i], 8, arguments[i]);
        }
        stack_args = sp + 8 + 32;  // return address + shadow space
        break;
      case IrCallingConvention::Aapcs64:
        in_registers = std::min<std::size_t>(arguments.size(), 8);
        for (std::size_t i = 0; i < in_registers; ++i) {
          machine.write_register("x" + std::to_string(i), 8, arguments[i]);
        }
        stack_args = sp;  // no return address on the stack
        break;
      case IrCallingConvention::Cdecl32:
        stack_args = sp + 4;
        break;
    }
  for (std::size_t i = in_registers; i < arguments.size(); ++i) {
    const std::uint64_t slot = stack_args + (i - in_registers) * (pointer == 4 ? 4 : 8);
    if (!memory.write(slot, pointer, arguments[i])) {
      return make_error<IrEmulationOutcome>(Status::InternalError, "ir.eval_stack",
                                            "stack arguments do not fit");
    }
  }
  if (!caller_stack) {
    if (options.architecture == Architecture::AArch64) {
      machine.write_register("sp", 8, sp);
      machine.write_register("x30", 8, 0xdead0000ULL);
    } else {
      // The caller's return address.
      (void)memory.write(sp, pointer, 0xdead0000ULL);
      machine.write_register(options.architecture == Architecture::X86 ? "esp" : "rsp", pointer,
                             sp);
    }
  }
  // An explicit register preset wins over the argument placement above.
  for (const IrRegisterValue& preset : presets) {
    machine.write_register(preset.name, preset.width, preset.value);
  }
  machine.set_start(start.value().first, start.value().second);
  if (initial_flags.has_value()) {
    machine.set_preset_flags(*initial_flags);
  }
  // Only the top-level run of emulate_ir reports writes: one baseline, one diff.
  const std::vector<WritableSnapshot> before =
      report_writes ? snapshot_writable(memory) : std::vector<WritableSnapshot>{};
  const auto value = machine.run();
  IrEmulationOutcome outcome;
  outcome.steps = machine.steps_;
  outcome.registers = machine.register_snapshot();
  outcome.block = machine.current_block_;
  outcome.statement = machine.current_statement_;
  outcome.source_address = machine.current_source_address_;
  if (report_writes) {
    outcome.memory_writes = diff_writable(before, memory, outcome.memory_writes_truncated);
  }
  outcome.flags = machine.flag_bits();
  outcome.heap_base = memory.heap_base();
  outcome.heap_size = memory.heap_size();
  outcome.heap_used = memory.heap_used();
  if (machine.wide_return) {
    outcome.wide_return_value = *machine.wide_return;
    outcome.has_wide_return = true;
  }
  if (!value || machine.error_code) {
    if (machine.nested_stop_) {
      // The stop happened in a callee: its registers and location are the run's.
      const IrEmulationOutcome& inner = *machine.nested_stop_;
      outcome.registers = inner.registers;
      outcome.block = inner.block;
      outcome.statement = inner.statement;
      outcome.source_address = inner.source_address;
    }
    outcome.code = machine.error_code.value_or("ir.eval_failed");
    outcome.message = machine.error_message;
    outcome.stop = stop_for_code(outcome.code);
    return outcome;
  }
  outcome.stop = IrEmulationStop::Returned;
  outcome.return_value = *value;
  return outcome;
}

}  // namespace

IrEvalMemory::IrEvalMemory(const BinaryImage& image, std::span<const std::byte> file,
                           bool writable_image) {
  for (const Section& section : image.sections) {
    if (section.virtual_size == 0 || section.virtual_size > 256ULL * 1024ULL * 1024ULL) {
      continue;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(section.virtual_size), 0);
    if (section.has_file_data && section.file_offset < file.size()) {
      const std::uint64_t available = std::min<std::uint64_t>(
          {section.file_size, section.virtual_size, file.size() - section.file_offset});
      std::memcpy(bytes.data(), file.data() + section.file_offset,
                  static_cast<std::size_t>(available));
    }
    // Images are read-only for the oracle by default: a store to .data is
    // reported, so tests of functions with global side effects say so instead
    // of silently diverging from the real process. The opt-in writable image
    // (G27-T2) makes this same flat copy writable; `file` is a const span and
    // its bytes are copied above, never written either way.
    add_region(section.address, std::move(bytes), writable_image);
  }
}

bool IrEvalMemory::add_region(std::uint64_t base, std::vector<std::uint8_t> bytes, bool writable) {
  // A range that runs past the top of the address space has no end to compare: refuse it.
  if (bytes.size() > std::numeric_limits<std::uint64_t>::max() - base) {
    return false;
  }
  const std::uint64_t end = base + bytes.size();
  for (const Region& r : regions_) {
    if (base < r.base + r.bytes.size() && r.base < end) {
      return false;
    }
  }
  regions_.push_back(Region{base, std::move(bytes), writable});
  return true;
}

bool IrEvalMemory::add_heap_region(std::size_t size, std::uint64_t& base) {
  if (size == 0 || has_heap_) {
    return false;
  }
  constexpr std::uint64_t kAlignment = 4096;
  const auto saturating_end = [](std::uint64_t region_base, std::size_t region_size) {
    return region_size > std::numeric_limits<std::uint64_t>::max() - region_base
               ? std::numeric_limits<std::uint64_t>::max()
               : region_base + region_size;
  };
  const auto align_up = [](std::uint64_t value) -> std::optional<std::uint64_t> {
    if (value > std::numeric_limits<std::uint64_t>::max() - (kAlignment - 1)) {
      return std::nullopt;
    }
    return (value + (kAlignment - 1)) & ~(kAlignment - 1);
  };
  // Lowest fit at or after the end of the highest existing region: every
  // existing end is at or below `candidate`, so the search walks upward past
  // any region that still overlaps the candidate range.
  std::uint64_t highest = 0;
  for (const Region& r : regions_) {
    highest = std::max(highest, saturating_end(r.base, r.bytes.size()));
  }
  std::optional<std::uint64_t> candidate = align_up(highest);
  while (candidate.has_value()) {
    if (*candidate > std::numeric_limits<std::uint64_t>::max() - size) {
      return false;
    }
    const std::uint64_t candidate_end = *candidate + size;
    const Region* overlap = nullptr;
    for (const Region& r : regions_) {
      if (*candidate < saturating_end(r.base, r.bytes.size()) && r.base < candidate_end) {
        overlap = &r;
        break;
      }
    }
    if (overlap == nullptr) {
      if (!add_region(*candidate, std::vector<std::uint8_t>(size, 0), true)) {
        return false;
      }
      heap_base_ = *candidate;
      heap_size_ = size;
      heap_used_ = 0;
      heap_exhausted_ = false;
      has_heap_ = true;
      base = *candidate;
      return true;
    }
    candidate = align_up(saturating_end(overlap->base, overlap->bytes.size()));
  }
  return false;
}

std::optional<std::uint64_t> IrEvalMemory::allocate_heap(std::size_t size, std::size_t alignment) {
  if (!has_heap_) {
    heap_exhausted_ = true;
    return std::nullopt;
  }
  if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
    return std::nullopt;
  }
  std::uint64_t address = heap_base_ + heap_used_;
  // Address zero is the null pointer, so it is never handed out.
  if (address == 0) {
    address = alignment;
  }
  if (alignment > 1) {
    const std::uint64_t rem = address % alignment;
    if (rem != 0) {
      const std::uint64_t padding = alignment - rem;
      if (address > std::numeric_limits<std::uint64_t>::max() - padding) {
        heap_exhausted_ = true;
        return std::nullopt;
      }
      address += padding;
    }
  }
  if (address < heap_base_) {
    heap_exhausted_ = true;
    return std::nullopt;
  }
  const std::uint64_t offset = address - heap_base_;
  if (offset > heap_size_ || size > heap_size_ - static_cast<std::size_t>(offset)) {
    heap_exhausted_ = true;
    return std::nullopt;
  }
  heap_used_ = static_cast<std::size_t>(offset) + size;
  return address;
}

bool IrEvalMemory::has_heap() const {
  return has_heap_;
}

std::uint64_t IrEvalMemory::heap_base() const {
  return heap_base_;
}

std::size_t IrEvalMemory::heap_size() const {
  return heap_size_;
}

std::size_t IrEvalMemory::heap_used() const {
  return heap_used_;
}

bool IrEvalMemory::heap_exhausted() const {
  return heap_exhausted_;
}

const IrEvalMemory::Region* IrEvalMemory::find(std::uint64_t address, std::size_t size) const {
  for (const Region& r : regions_) {
    if (address >= r.base && size <= r.bytes.size() && address - r.base <= r.bytes.size() - size) {
      return &r;
    }
  }
  return nullptr;
}

bool IrEvalMemory::read(std::uint64_t address, std::size_t size, std::uint64_t& value) const {
  const Region* r = find(address, size);
  if (r == nullptr || size > 8) {
    return false;
  }
  value = 0;
  for (std::size_t i = 0; i < size; ++i) {
    value |= static_cast<std::uint64_t>(r->bytes[static_cast<std::size_t>(address - r->base) + i])
             << (8U * i);
  }
  return true;
}

bool IrEvalMemory::write(std::uint64_t address, std::size_t size, std::uint64_t value) {
  Region* r = const_cast<Region*>(find(address, size));
  if (r == nullptr || !r->writable || size > 8) {
    return false;
  }
  for (std::size_t i = 0; i < size; ++i) {
    r->bytes[static_cast<std::size_t>(address - r->base) + i] =
        static_cast<std::uint8_t>(value >> (8U * i));
  }
  return true;
}

bool IrEvalMemory::read_wide(std::uint64_t address, IrWideValue& value) const {
  const Region* r = find(address, 16);
  if (r == nullptr) {
    return false;
  }
  value = {};
  for (std::size_t i = 0; i < 16; ++i) {
    const std::uint64_t byte = r->bytes[static_cast<std::size_t>(address - r->base) + i];
    if (i < 8) {
      value.low |= byte << (8U * i);
    } else {
      value.high |= byte << (8U * (i - 8));
    }
  }
  return true;
}

bool IrEvalMemory::write_wide(std::uint64_t address, IrWideValue value) {
  Region* r = const_cast<Region*>(find(address, 16));
  if (r == nullptr || !r->writable) {
    return false;
  }
  for (std::size_t i = 0; i < 16; ++i) {
    const std::uint64_t half = i < 8 ? value.low : value.high;
    r->bytes[static_cast<std::size_t>(address - r->base) + i] =
        static_cast<std::uint8_t>(half >> (8U * (i % 8)));
  }
  return true;
}

bool IrEvalMemory::read_wide32(std::uint64_t address, IrWideValue& value) const {
  const Region* r = find(address, 32);
  if (r == nullptr) {
    return false;
  }
  value = {};
  std::uint64_t* quarters[] = {&value.low, &value.high, &value.upper_low, &value.upper_high};
  for (std::size_t i = 0; i < 32; ++i) {
    const std::uint64_t byte = r->bytes[static_cast<std::size_t>(address - r->base) + i];
    *quarters[i / 8] |= byte << (8U * (i % 8));
  }
  return true;
}

bool IrEvalMemory::write_wide32(std::uint64_t address, IrWideValue value) {
  Region* r = const_cast<Region*>(find(address, 32));
  if (r == nullptr || !r->writable) {
    return false;
  }
  const std::uint64_t quarters[] = {value.low, value.high, value.upper_low, value.upper_high};
  for (std::size_t i = 0; i < 32; ++i) {
    r->bytes[static_cast<std::size_t>(address - r->base) + i] =
        static_cast<std::uint8_t>(quarters[i / 8] >> (8U * (i % 8)));
  }
  return true;
}

const std::vector<std::uint8_t>* IrEvalMemory::region(std::uint64_t base) const {
  for (const Region& r : regions_) {
    if (r.base == base) {
      return &r.bytes;
    }
  }
  return nullptr;
}

std::vector<IrEvalMemory::RegionInfo> IrEvalMemory::regions() const {
  std::vector<RegionInfo> out;
  out.reserve(regions_.size());
  for (const Region& r : regions_) {
    out.push_back(RegionInfo{r.base, r.bytes.size(), r.writable});
  }
  return out;
}

std::size_t IrEvalMemory::mapped_bytes() const {
  std::size_t total = 0;
  for (const Region& r : regions_) {
    total += r.bytes.size();
  }
  return total;
}

Result<IrEvalResult> evaluate_ir(const IrFunction& function,
                                 std::span<const std::uint64_t> arguments, IrEvalMemory& memory,
                                 const IrEvalOptions& options) {
  auto outcome = run_emulation(function, arguments, memory, options, {}, false, false, std::nullopt,
                               std::nullopt, std::nullopt);
  if (!outcome) {
    const Diagnostic& diagnostic = outcome.diagnostic();
    return make_error<IrEvalResult>(diagnostic.status, diagnostic.code, diagnostic.message,
                                    diagnostic.offset);
  }
  const IrEmulationOutcome& result = outcome.value();
  if (!result.return_value) {
    return make_error<IrEvalResult>(
        Status::Unsupported, result.code.empty() ? "ir.eval_failed" : result.code, result.message);
  }
  IrEvalResult eval{*result.return_value, result.steps, {}, false};
  eval.wide_return_value = result.wide_return_value;
  eval.has_wide_return = result.has_wide_return;
  return eval;
}

Result<IrEmulationOutcome> emulate_ir(const IrFunction& function,
                                      std::span<const std::uint64_t> arguments,
                                      IrEvalMemory& memory, const IrEmulationOptions& options) {
  return run_emulation(function, arguments, memory, options.eval, options.initial_registers,
                       options.caller_provided_stack, true, options.initial_flags,
                       options.start_source_address, options.start_block);
}

std::optional<std::string> canonical_emulation_register(Architecture architecture,
                                                        std::string_view name) {
  const std::string text(name);
  std::string canonical;
  bool zero_register = false;
  bool known = false;
  if (architecture == Architecture::AArch64) {
    known = aarch64_preset_canonical(text, canonical, zero_register);
  } else if (architecture == Architecture::X86_64 || architecture == Architecture::X86) {
    known = x86_preset_canonical(text, canonical);
  }
  if (!known || zero_register) {
    return std::nullopt;
  }
  return canonical;
}

VoidResult emulation_memory_bounds(const BinaryImage& image, std::size_t stack_size,
                                   std::size_t mapped_inputs, std::size_t heap_size) {
  constexpr std::uint64_t kMaxSectionBytes = 256ULL * 1024ULL * 1024ULL;
  constexpr std::uint64_t kMaxMappedBytes = 512ULL * 1024ULL * 1024ULL;
  if (heap_size > kMaxEmulationHeapBytes) {
    return make_void_error(Status::ResourceLimit, "emulation.heap_too_large",
                           "the emulation heap is " + std::to_string(heap_size) +
                               " bytes, over the 64 MiB emulation cap");
  }
  // The stack and the mapped inputs are checked against the cap before they are added, so
  // neither sum can wrap, with or without image sections.
  const auto over_cap = [] {
    return make_void_error(Status::ResourceLimit, "emulation.memory_too_large",
                           "the mapped total exceeds the 512 MiB emulation cap");
  };
  if (static_cast<std::uint64_t>(stack_size) > kMaxMappedBytes ||
      static_cast<std::uint64_t>(mapped_inputs) >
          kMaxMappedBytes - static_cast<std::uint64_t>(stack_size)) {
    return over_cap();
  }
  std::uint64_t total = static_cast<std::uint64_t>(stack_size) + mapped_inputs;
  if (heap_size > kMaxMappedBytes - total) {
    return over_cap();
  }
  total += heap_size;
  for (const Section& section : image.sections) {
    if (section.virtual_size > kMaxSectionBytes) {
      return make_void_error(Status::ResourceLimit, "emulation.section_too_large",
                             "section '" + section.name + "' is " +
                                 std::to_string(section.virtual_size) +
                                 " bytes, over the 256 MiB emulation cap");
    }
    if (section.virtual_size > kMaxMappedBytes - total) {
      return over_cap();
    }
    total += section.virtual_size;
  }
  return VoidResult{};
}

const char* ir_emulation_stop_name(IrEmulationStop stop) noexcept {
  switch (stop) {
    case IrEmulationStop::Returned:
      return "returned";
    case IrEmulationStop::StepLimit:
      return "step_limit";
    case IrEmulationStop::Unsupported:
      return "unsupported";
    case IrEmulationStop::Memory:
      return "memory";
    case IrEmulationStop::Fault:
      return "fault";
    case IrEmulationStop::Call:
      return "call";
    case IrEmulationStop::NoReturn:
      return "no_return";
    case IrEmulationStop::FellOff:
      return "fell_off";
    case IrEmulationStop::Stack:
      return "stack";
    case IrEmulationStop::Operand:
      return "operand";
    case IrEmulationStop::HeapExhausted:
      return "heap_exhausted";
    case IrEmulationStop::Other:
      return "other";
  }
  return "other";
}

std::uint8_t ir_preset_width(const std::string& name, Architecture architecture) {
  const auto all_digits = [](const std::string& text, std::size_t begin) {
    return text.size() > begin &&
           std::all_of(text.begin() + static_cast<std::ptrdiff_t>(begin), text.end(),
                       [](char c) { return c >= '0' && c <= '9'; });
  };
  if (architecture == Architecture::AArch64) {
    if (name == "wsp") {
      return 4;
    }
    if (name.size() >= 2 && name[0] == 'w' && all_digits(name, 1)) {
      return 4;
    }
    if (name.size() >= 2 && name[0] == 's' && all_digits(name, 1)) {
      return 4;
    }
    return 8;
  }
  static const std::set<std::string> kOne = {"al", "ah", "bl",  "bh",  "cl",  "ch",
                                             "dl", "dh", "sil", "dil", "bpl", "spl"};
  static const std::set<std::string> kTwo = {"ax", "bx", "cx", "dx", "si", "di", "bp", "sp"};
  static const std::set<std::string> kFour = {"eax", "ebx", "ecx", "edx",
                                              "esi", "edi", "ebp", "esp"};
  if (kOne.count(name) != 0) {
    return 1;
  }
  if (kTwo.count(name) != 0) {
    return 2;
  }
  if (kFour.count(name) != 0) {
    return 4;
  }
  // r8d..r15d, r8w..r15w and r8b..r15b: a digit run and one width suffix. The
  // digit run is checked by the evaluator, which refuses names that are no
  // register at all.
  if (name.size() >= 3 && name[0] == 'r' &&
      std::all_of(name.begin() + 1, name.end() - 1, [](char c) { return c >= '0' && c <= '9'; })) {
    switch (name.back()) {
      case 'd':
        return 4;
      case 'w':
        return 2;
      case 'b':
        return 1;
      default:
        break;
    }
  }
  return 8;
}

}  // namespace donkey
