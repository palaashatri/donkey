// G08-T2 shuffle slice: legacy SSE2 pshufd and punpckl*/punpckh*.
// Lifts the exact 16-byte machine sequences, verifies and prints their IR, and
// compares evaluate_ir bit-for-bit against both the Intel SDM lane formulas and
// real compiled SSE2 instructions (via <emmintrin.h> on x86-64 hosts).

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64)
#include <emmintrin.h>
#endif

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/ir/abi.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/ir_json.h"
#include "donkey/ir/lift.h"

namespace {

using donkey::Architecture;
using donkey::BinaryImage;
using donkey::IrBlock;
using donkey::IrCallingConvention;
using donkey::IrEvalMemory;
using donkey::IrEvalOptions;
using donkey::IrFunction;
using donkey::IrOp;
using donkey::IrOperand;
using donkey::IrStatement;
using donkey::Section;

using Bytes16 = std::array<std::uint8_t, 16>;

// Distinct bytes in every lane of both inputs so any lane, byte-order,
// operand-order or half-selection mistake fails immediately.
constexpr Bytes16 kPatternA{0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                            0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
constexpr Bytes16 kPatternB{0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef,
                            0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10};

BinaryImage synthetic_image(std::size_t size) {
  BinaryImage image;
  image.path = "<synthetic>";
  image.architecture = Architecture::X86_64;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = size;
  image.entry_point = 0x1000;
  Section section;
  section.id = donkey::SectionId{1};
  section.name = ".text";
  section.type = "synthetic";
  section.file_offset = 0;
  section.file_size = size;
  section.address = 0x1000;
  section.virtual_size = size;
  section.readable = true;
  section.executable = true;
  section.has_file_data = true;
  image.sections.push_back(section);
  return image;
}

IrFunction lift_x86_64(const std::vector<std::byte>& code) {
  const BinaryImage image = synthetic_image(code.size());
  const auto analyzed = donkey::analyze(image, code);
  EXPECT_TRUE(analyzed.has_value());
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return {};
  }
  const auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions[0]);
  EXPECT_TRUE(lifted.has_value());
  return lifted.has_value() ? lifted.value() : IrFunction{};
}

bool has_unsupported(const IrFunction& function) {
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == IrOp::Unsupported) {
        return true;
      }
    }
  }
  return false;
}

Bytes16 run_packed(const std::vector<std::byte>& code, const Bytes16& a, const Bytes16& b) {
  const IrFunction function = lift_x86_64(code);
  const auto verified = donkey::verify_ir(function);
  EXPECT_TRUE(verified.has_value()) << (verified.has_value() ? "" : verified.diagnostic().message);
  EXPECT_FALSE(has_unsupported(function));
  IrEvalMemory memory;
  EXPECT_TRUE(memory.add_region(0x10000, std::vector<std::uint8_t>(a.begin(), a.end())));
  EXPECT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(b.begin(), b.end())));
  EXPECT_TRUE(memory.add_region(0x30000, std::vector<std::uint8_t>(16, 0)));
  IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = IrCallingConvention::SysV64;
  const auto result = donkey::evaluate_ir(
      function, std::vector<std::uint64_t>{0x10000, 0x20000, 0x30000}, memory, options);
  EXPECT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().code);
  const std::vector<std::uint8_t>* out = memory.region(0x30000);
  Bytes16 bytes{};
  if (out != nullptr && out->size() == 16U) {
    std::memcpy(bytes.data(), out->data(), 16U);
  }
  return bytes;
}

// Independent Intel SDM formulas.
Bytes16 sdm_pshufd(const Bytes16& src, std::uint8_t order) {
  Bytes16 out{};
  for (std::size_t lane = 0; lane < 4U; ++lane) {
    const std::size_t src_lane = (order >> (lane * 2U)) & 0x3U;
    std::memcpy(out.data() + lane * 4U, src.data() + src_lane * 4U, 4U);
  }
  return out;
}

Bytes16 sdm_punpck(bool high, const Bytes16& dst, const Bytes16& src, std::size_t lane_width) {
  Bytes16 out{};
  const std::size_t half = 8U / lane_width;
  const std::size_t base = high ? half : 0U;
  for (std::size_t pair = 0; pair < half; ++pair) {
    std::memcpy(out.data() + (2U * pair) * lane_width, dst.data() + (base + pair) * lane_width,
                lane_width);
    std::memcpy(out.data() + (2U * pair + 1U) * lane_width, src.data() + (base + pair) * lane_width,
                lane_width);
  }
  return out;
}

#if defined(__x86_64__) || defined(_M_X64)
__m128i load_xmm(const Bytes16& bytes) {
  __m128i v;
  std::memcpy(&v, bytes.data(), sizeof(v));
  return v;
}

Bytes16 store_xmm(__m128i v) {
  Bytes16 bytes{};
  std::memcpy(bytes.data(), &v, sizeof(bytes));
  return bytes;
}

template <int Imm>
Bytes16 native_pshufd(const Bytes16& src) {
  return store_xmm(_mm_shuffle_epi32(load_xmm(src), Imm));
}

Bytes16 native_pshufd_dispatch(const Bytes16& src, std::uint8_t imm) {
  switch (imm) {
    case 0x00:
      return native_pshufd<0x00>(src);
    case 0xff:
      return native_pshufd<0xff>(src);
    case 0x1b:
      return native_pshufd<0x1b>(src);
    case 0xe4:
      return native_pshufd<0xe4>(src);
    case 0x4e:
      return native_pshufd<0x4e>(src);
    case 0x55:
      return native_pshufd<0x55>(src);
    case 0xaa:
      return native_pshufd<0xaa>(src);
    case 0x39:
      return native_pshufd<0x39>(src);
    case 0x93:
      return native_pshufd<0x93>(src);
    case 0xb1:
      return native_pshufd<0xb1>(src);
    case 0xd8:
      return native_pshufd<0xd8>(src);
    case 0x72:
      return native_pshufd<0x72>(src);
    default:
      ADD_FAILURE() << "missing native_pshufd immediate case: 0x" << std::hex << int{imm};
      return {};
  }
}

Bytes16 native_punpck(bool high, const Bytes16& dst, const Bytes16& src, std::size_t lane_width) {
  const __m128i a = load_xmm(dst);
  const __m128i b = load_xmm(src);
  if (!high) {
    switch (lane_width) {
      case 1:
        return store_xmm(_mm_unpacklo_epi8(a, b));
      case 2:
        return store_xmm(_mm_unpacklo_epi16(a, b));
      case 4:
        return store_xmm(_mm_unpacklo_epi32(a, b));
      case 8:
        return store_xmm(_mm_unpacklo_epi64(a, b));
      default:
        break;
    }
  } else {
    switch (lane_width) {
      case 1:
        return store_xmm(_mm_unpackhi_epi8(a, b));
      case 2:
        return store_xmm(_mm_unpackhi_epi16(a, b));
      case 4:
        return store_xmm(_mm_unpackhi_epi32(a, b));
      case 8:
        return store_xmm(_mm_unpackhi_epi64(a, b));
      default:
        break;
    }
  }
  ADD_FAILURE() << "invalid punpck lane width: " << lane_width;
  return {};
}
#endif

IrFunction one_statement_function(IrStatement statement) {
  IrFunction function;
  function.name = "test";
  function.address = 0x1000;
  IrBlock block;
  block.address = 0x1000;
  block.statements.push_back(std::move(statement));
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  return function;
}

TEST(SimdShuffle, PshufdMatchesNativeAndSdmAcrossFormsAndImmediates) {
  constexpr std::uint8_t kImmediates[] = {0x00, 0xff, 0x1b, 0xe4, 0x4e, 0x55,
                                          0xaa, 0x39, 0x93, 0xb1, 0xd8, 0x72};
  for (std::uint8_t imm : kImmediates) {
    SCOPED_TRACE(std::string("imm=0x") + std::to_string(imm));
    const Bytes16 expected_from_b = sdm_pshufd(kPatternB, imm);
    const Bytes16 expected_from_a = sdm_pshufd(kPatternA, imm);
#if defined(__x86_64__) || defined(_M_X64)
    EXPECT_EQ(native_pshufd_dispatch(kPatternB, imm), expected_from_b);
    EXPECT_EQ(native_pshufd_dispatch(kPatternA, imm), expected_from_a);
#endif
    // movdqu xmm0, [rdi]; movdqu xmm1, [rsi]; pshufd xmm0, xmm1, imm; movdqu [rdx], xmm0; ret
    // Initializing xmm0 with kPatternA confirms pshufd overwrites xmm0 completely from xmm1.
    const std::vector<std::byte> reg_code{
        std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
        std::byte{0x0f}, std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
        std::byte{0x70}, std::byte{0xc1}, std::byte{imm},  std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
    const IrFunction reg_fn = lift_x86_64(reg_code);
    EXPECT_FALSE(has_unsupported(reg_fn));
    EXPECT_FALSE(reg_fn.partial);
    EXPECT_EQ(run_packed(reg_code, kPatternA, kPatternB), expected_from_b);
    const auto text = donkey::format_pseudocode(reg_fn);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_NE(text.value().find("v_shuffle_epi32("), std::string::npos) << text.value();
    const auto json = donkey::ir_to_json(reg_fn);
    ASSERT_TRUE(json.has_value()) << json.diagnostic().message;
    EXPECT_NE(json.value().find("\"packed_shuffle_dwords\""), std::string::npos);

    // movdqu xmm0, [rdi]; pshufd xmm0, xmm0, imm; movdqu [rdx], xmm0; ret (src == dst)
    const std::vector<std::byte> self_code{
        std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{0x70}, std::byte{0xc0}, std::byte{imm},  std::byte{0xf3},
        std::byte{0x0f}, std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
    EXPECT_FALSE(lift_x86_64(self_code).partial);
    EXPECT_EQ(run_packed(self_code, kPatternA, kPatternB), expected_from_a);

    // movdqu xmm0, [rdi]; pshufd xmm0, [rsi], imm; movdqu [rdx], xmm0; ret (memory source)
    const std::vector<std::byte> mem_code{
        std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{0x70}, std::byte{0x06}, std::byte{imm},  std::byte{0xf3},
        std::byte{0x0f}, std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
    EXPECT_FALSE(lift_x86_64(mem_code).partial);
    EXPECT_EQ(run_packed(mem_code, kPatternA, kPatternB), expected_from_b);
  }

  // Non-zero register pair: movdqu xmm3, [rsi]; pshufd xmm2, xmm3, 0x1b; movdqu [rdx], xmm2; ret
  const std::vector<std::byte> high_reg_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x1e}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0x70}, std::byte{0xd3}, std::byte{0x1b}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x7f}, std::byte{0x12}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(high_reg_code, kPatternA, kPatternB), sdm_pshufd(kPatternB, 0x1b));
}

TEST(SimdShuffle, PshufdUnmappedMemoryFailsWithEvalMemoryAndPreservesFlags) {
  // pshufd xmm0, [rsi], 0x4e; movdqu [rdx], xmm0; ret — with rsi unmapped.
  const std::vector<std::byte> mem_code{
      std::byte{0x66}, std::byte{0x0f}, std::byte{0x70}, std::byte{0x06}, std::byte{0x4e},
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  const IrFunction fn = lift_x86_64(mem_code);
  ASSERT_TRUE(donkey::verify_ir(fn).has_value());
  IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(0x30000, std::vector<std::uint8_t>(16, 0)));
  IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = IrCallingConvention::SysV64;
  const auto result = donkey::evaluate_ir(fn, std::vector<std::uint64_t>{0x10000, 0x90000, 0x30000},
                                          memory, options);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_memory");

  // Partially mapped memory source (only 8 bytes mapped at [rsi], not 16) must also fail.
  IrEvalMemory short_memory;
  ASSERT_TRUE(short_memory.add_region(0x30000, std::vector<std::uint8_t>(16, 0)));
  ASSERT_TRUE(short_memory.add_region(0x40000, std::vector<std::uint8_t>(8, 0xaa)));
  const auto short_result = donkey::evaluate_ir(
      fn, std::vector<std::uint64_t>{0x10000, 0x40000, 0x30000}, short_memory, options);
  ASSERT_FALSE(short_result.has_value());
  EXPECT_EQ(short_result.diagnostic().code, "ir.eval_memory");

  // movdqu xmm0, [rdx]; cmp edi, esi; pshufd xmm0, xmm0, 0x1b; je +6; mov eax, 0; ret;
  // movq rax, xmm0; ret
  const std::vector<std::byte> flags_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x02}, std::byte{0x39},
      std::byte{0xf7}, std::byte{0x66}, std::byte{0x0f}, std::byte{0x70}, std::byte{0xc0},
      std::byte{0x1b}, std::byte{0x74}, std::byte{0x06}, std::byte{0xb8}, std::byte{0x00},
      std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0xc3}, std::byte{0x66},
      std::byte{0x48}, std::byte{0x0f}, std::byte{0x7e}, std::byte{0xc0}, std::byte{0xc3}};
  const IrFunction flags_fn = lift_x86_64(flags_code);
  EXPECT_FALSE(has_unsupported(flags_fn));
  ASSERT_TRUE(donkey::verify_ir(flags_fn).has_value());
  // Verify the shuffle actually survived the default lift pipeline.
  bool saw_shuffle = false;
  for (const IrBlock& block : flags_fn.blocks) {
    for (const IrStatement& stmt : block.statements) {
      if (stmt.op == IrOp::PackedShuffleDwords) {
        saw_shuffle = true;
      }
    }
  }
  EXPECT_TRUE(saw_shuffle);
  std::vector<std::uint8_t> flag_in = {0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
                                       0x03, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00};
  IrEvalMemory mem_eq;
  ASSERT_TRUE(mem_eq.add_region(0x50000, flag_in));
  const auto eq =
      donkey::evaluate_ir(flags_fn, std::vector<std::uint64_t>{7, 7, 0x50000}, mem_eq, options);
  ASSERT_TRUE(eq.has_value()) << eq.diagnostic().code;
  // order 0x1b = {3, 2, 1, 0} -> low qword is dwords {3, 2}.
  EXPECT_EQ(eq.value().return_value, 0x0000000300000004ULL);
  IrEvalMemory mem_ne;
  ASSERT_TRUE(mem_ne.add_region(0x50000, flag_in));
  const auto ne =
      donkey::evaluate_ir(flags_fn, std::vector<std::uint64_t>{7, 8, 0x50000}, mem_ne, options);
  ASSERT_TRUE(ne.has_value()) << ne.diagnostic().code;
  EXPECT_EQ(ne.value().return_value, 0ULL);
}

TEST(SimdShuffle, PunpckMatchesNativeAndSdmAcrossAllForms) {
  struct Case {
    const char* name;
    std::uint8_t opcode;
    bool high;
    std::size_t lane_width;
    const char* intrinsic;
    const char* op_name;
  };
  constexpr Case kCases[] = {
      {"punpcklbw", 0x60, false, 1, "v_unpacklo_epi8(", "packed_unpack_low"},
      {"punpcklwd", 0x61, false, 2, "v_unpacklo_epi16(", "packed_unpack_low"},
      {"punpckldq", 0x62, false, 4, "v_unpacklo_epi32(", "packed_unpack_low"},
      {"punpcklqdq", 0x6c, false, 8, "v_unpacklo_epi64(", "packed_unpack_low"},
      {"punpckhbw", 0x68, true, 1, "v_unpackhi_epi8(", "packed_unpack_high"},
      {"punpckhwd", 0x69, true, 2, "v_unpackhi_epi16(", "packed_unpack_high"},
      {"punpckhdq", 0x6a, true, 4, "v_unpackhi_epi32(", "packed_unpack_high"},
      {"punpckhqdq", 0x6d, true, 8, "v_unpackhi_epi64(", "packed_unpack_high"},
  };
  for (const Case& c : kCases) {
    SCOPED_TRACE(c.name);
    const Bytes16 expected = sdm_punpck(c.high, kPatternA, kPatternB, c.lane_width);
    const Bytes16 expected_self = sdm_punpck(c.high, kPatternA, kPatternA, c.lane_width);
#if defined(__x86_64__) || defined(_M_X64)
    EXPECT_EQ(native_punpck(c.high, kPatternA, kPatternB, c.lane_width), expected);
    EXPECT_EQ(native_punpck(c.high, kPatternA, kPatternA, c.lane_width), expected_self);
#endif
    // movdqu xmm0, [rdi]; movdqu xmm1, [rsi]; punpck* xmm0, xmm1; movdqu [rdx], xmm0; ret
    const std::vector<std::byte> reg_code{
        std::byte{0xf3},     std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
        std::byte{0x0f},     std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
        std::byte{c.opcode}, std::byte{0xc1}, std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f},
        std::byte{0x02},     std::byte{0xc3}};
    const IrFunction reg_fn = lift_x86_64(reg_code);
    EXPECT_FALSE(has_unsupported(reg_fn));
    EXPECT_FALSE(reg_fn.partial);
    EXPECT_EQ(run_packed(reg_code, kPatternA, kPatternB), expected);
    const auto text = donkey::format_pseudocode(reg_fn);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_NE(text.value().find(c.intrinsic), std::string::npos) << text.value();
    const auto json = donkey::ir_to_json(reg_fn);
    ASSERT_TRUE(json.has_value()) << json.diagnostic().message;
    EXPECT_NE(json.value().find(std::string("\"") + c.op_name + "\""), std::string::npos);

    // movdqu xmm0, [rdi]; punpck* xmm0, xmm0; movdqu [rdx], xmm0; ret (src == dst)
    const std::vector<std::byte> self_code{
        std::byte{0xf3}, std::byte{0x0f},     std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0xc0}, std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02},     std::byte{0xc3}};
    EXPECT_FALSE(lift_x86_64(self_code).partial);
    EXPECT_EQ(run_packed(self_code, kPatternA, kPatternB), expected_self);

    // movdqu xmm0, [rdi]; punpck* xmm0, [rsi]; movdqu [rdx], xmm0; ret (memory source)
    const std::vector<std::byte> mem_code{
        std::byte{0xf3}, std::byte{0x0f},     std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0x06}, std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02},     std::byte{0xc3}};
    EXPECT_FALSE(lift_x86_64(mem_code).partial);
    EXPECT_EQ(run_packed(mem_code, kPatternA, kPatternB), expected);
  }
}

TEST(SimdShuffle, VerifierAndEvaluatorRejectInvalidWidthsAndOperands) {
  auto make_stmt = [](IrOp op, std::uint8_t width, std::uint8_t lane_width, IrOperand a,
                      IrOperand b) {
    IrStatement s;
    s.op = op;
    s.dest = IrOperand::register_ref(width == 32 ? "ymm0" : "xmm0", width);
    s.a = std::move(a);
    s.b = std::move(b);
    s.width = width;
    s.lane_width = lane_width;
    return s;
  };
  const IrOperand xmm0 = IrOperand::register_ref("xmm0", 16);
  const IrOperand xmm1 = IrOperand::register_ref("xmm1", 16);
  const IrOperand ymm1 = IrOperand::register_ref("ymm1", 32);
  const IrOperand imm1 = IrOperand::constant_value(0x1b, 1);

  const IrFunction bad_verify[] = {
      one_statement_function(
          make_stmt(IrOp::PackedShuffleDwords, 8, 4, IrOperand::register_ref("xmm0", 8), imm1)),
      one_statement_function(make_stmt(IrOp::PackedShuffleDwords, 32, 4, ymm1, imm1)),
      one_statement_function(make_stmt(IrOp::PackedShuffleDwords, 16, 2, xmm1, imm1)),
      one_statement_function(make_stmt(IrOp::PackedShuffleDwords, 16, 8, xmm1, imm1)),
      one_statement_function(make_stmt(IrOp::PackedShuffleDwords, 16, 4, xmm1, xmm0)),
      one_statement_function(
          make_stmt(IrOp::PackedShuffleDwords, 16, 4, xmm1, IrOperand::constant_value(0x1b, 4))),
      one_statement_function(
          make_stmt(IrOp::PackedShuffleDwords, 16, 4, IrOperand::constant_value(0, 8), imm1)),
      one_statement_function(make_stmt(IrOp::PackedUnpackLow, 8, 1,
                                       IrOperand::register_ref("xmm0", 8),
                                       IrOperand::register_ref("xmm1", 8))),
      one_statement_function(make_stmt(IrOp::PackedUnpackLow, 32, 4, ymm1, ymm1)),
      one_statement_function(make_stmt(IrOp::PackedUnpackHigh, 32, 8, ymm1, ymm1)),
      one_statement_function(make_stmt(IrOp::PackedUnpackLow, 16, 0, xmm0, xmm1)),
      one_statement_function(make_stmt(IrOp::PackedUnpackLow, 16, 3, xmm0, xmm1)),
      one_statement_function(make_stmt(IrOp::PackedUnpackHigh, 16, 16, xmm0, xmm1)),
      one_statement_function(make_stmt(IrOp::PackedUnpackHigh, 16, 4, xmm0, imm1)),
  };
  for (std::size_t i = 0; i < std::size(bad_verify); ++i) {
    SCOPED_TRACE(i);
    EXPECT_FALSE(donkey::verify_ir(bad_verify[i]).has_value());
    IrEvalMemory memory;
    IrEvalOptions options;
    options.architecture = Architecture::X86_64;
    options.convention = IrCallingConvention::SysV64;
    const auto eval = donkey::evaluate_ir(bad_verify[i], {}, memory, options);
    EXPECT_FALSE(eval.has_value());
  }

  // Valid statements verify.
  EXPECT_TRUE(donkey::verify_ir(
                  one_statement_function(make_stmt(IrOp::PackedShuffleDwords, 16, 4, xmm1, imm1)))
                  .has_value());
  for (std::uint8_t lane : {std::uint8_t{1}, std::uint8_t{2}, std::uint8_t{4}, std::uint8_t{8}}) {
    EXPECT_TRUE(donkey::verify_ir(
                    one_statement_function(make_stmt(IrOp::PackedUnpackLow, 16, lane, xmm0, xmm1)))
                    .has_value());
    EXPECT_TRUE(donkey::verify_ir(
                    one_statement_function(make_stmt(IrOp::PackedUnpackHigh, 16, lane, xmm0, xmm1)))
                    .has_value());
  }
}

TEST(SimdShuffle, MmxAndVexShuffleUnpackFormsStayUnsupported) {
  const std::vector<std::byte> unsupported[] = {
      // punpcklbw mm0, mm1; ret
      {std::byte{0x0f}, std::byte{0x60}, std::byte{0xc1}, std::byte{0xc3}},
      // punpckhbw mm0, mm1; ret
      {std::byte{0x0f}, std::byte{0x68}, std::byte{0xc1}, std::byte{0xc3}},
      // vpshufd xmm0, xmm1, 0x1b; ret
      {std::byte{0xc5}, std::byte{0xf9}, std::byte{0x70}, std::byte{0xc1}, std::byte{0x1b},
       std::byte{0xc3}},
      // vpshufd ymm0, ymm1, 0x1b; ret
      {std::byte{0xc5}, std::byte{0xfd}, std::byte{0x70}, std::byte{0xc1}, std::byte{0x1b},
       std::byte{0xc3}},
      // vpunpcklbw xmm0, xmm1, xmm2; ret
      {std::byte{0xc5}, std::byte{0xf1}, std::byte{0x60}, std::byte{0xc2}, std::byte{0xc3}},
      // vpunpckhbw ymm0, ymm1, ymm2; ret
      {std::byte{0xc5}, std::byte{0xf5}, std::byte{0x68}, std::byte{0xc2}, std::byte{0xc3}},
  };
  for (const auto& code : unsupported) {
    const IrFunction fn = lift_x86_64(code);
    EXPECT_TRUE(fn.partial);
    EXPECT_TRUE(has_unsupported(fn));
  }
}

}  // namespace
