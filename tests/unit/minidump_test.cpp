#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "donkey/binary/minidump.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/minidump/" + name;
}

std::vector<std::byte> read_file(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  const std::vector<char> raw((std::istreambuf_iterator<char>(file)),
                              std::istreambuf_iterator<char>());
  std::vector<std::byte> bytes;
  bytes.reserve(raw.size());
  for (const char c : raw) {
    bytes.push_back(static_cast<std::byte>(c));
  }
  return bytes;
}

const std::uint64_t* register_value(const donkey::MinidumpThread& thread, const std::string& name) {
  for (const auto& [register_name, value] : thread.registers) {
    if (register_name == name) {
      return &value;
    }
  }
  return nullptr;
}

void expect_register(const donkey::MinidumpThread& thread, const std::string& name,
                     std::uint64_t expected) {
  const std::uint64_t* value = register_value(thread, name);
  ASSERT_NE(value, nullptr) << name;
  EXPECT_EQ(*value, expected) << name;
}

}  // namespace

// The threads of tests/fixtures/minidump/make_sample_minidump.py: their ids, stacks, and the
// registers their contexts hold. The instruction and stack pointers come from the context.
TEST(MinidumpReader, ReadsTheThreadsAndTheirRegisters) {
  const auto file = read_file(fixture("sample.dmp"));
  auto result = donkey::read_minidump(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::MinidumpInfo& info = result.value();
  EXPECT_FALSE(info.partial);
  EXPECT_EQ(info.processor_architecture, 9U);
  EXPECT_EQ(info.architecture_name(), "x86-64");
  EXPECT_EQ(info.major_version, 10U);
  EXPECT_EQ(info.build_number, 22621U);

  ASSERT_EQ(info.threads.size(), 2U);
  const donkey::MinidumpThread& first = info.threads[0];
  EXPECT_EQ(first.id, 0x1234U);
  EXPECT_EQ(first.stack_start, 0x7FFE00000000U);
  EXPECT_EQ(first.stack_size, 0x1000U);
  EXPECT_EQ(first.pc, 0x140001000U);
  EXPECT_EQ(first.sp, 0x7FFE00000F00U);
  const std::uint64_t* rax = register_value(first, "rax");
  ASSERT_NE(rax, nullptr);
  EXPECT_EQ(*rax, 0x1111U);
  const std::uint64_t* r15 = register_value(first, "r15");
  ASSERT_NE(r15, nullptr);
  EXPECT_EQ(*r15, 0xFEDCBA9876543210U);
  EXPECT_EQ(first.registers.size(), 18U);  // the registers the reader names, in context order

  const donkey::MinidumpThread& second = info.threads[1];
  EXPECT_EQ(second.id, 0x1235U);
  EXPECT_EQ(second.pc, 0x7FF800012340U);
  EXPECT_EQ(second.sp, 0x7FFE00011FF0U);
}

// The modules, with their base, size, timestamp and checksum. The second name is written in
// UTF-16 and is read as UTF-8, so its first letter is two bytes.
TEST(MinidumpReader, ReadsTheModulesAndTheirNames) {
  const auto file = read_file(fixture("sample.dmp"));
  auto result = donkey::read_minidump(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::MinidumpInfo& info = result.value();
  ASSERT_EQ(info.modules.size(), 2U);
  EXPECT_EQ(info.modules[0].name, "C:\\build\\sample.exe");
  EXPECT_EQ(info.modules[0].base, 0x140000000U);
  EXPECT_EQ(info.modules[0].size, 0x4000U);
  EXPECT_EQ(info.modules[0].timestamp, 0x65000000U);
  EXPECT_EQ(info.modules[0].checksum, 0x1A2BU);
  EXPECT_EQ(info.modules[1].name, "\xc3\x9cnicode.dll");
  EXPECT_EQ(info.modules[1].base, 0x7FF800000000U);
  EXPECT_EQ(info.modules[1].size, 0x200000U);
}

// The memory ranges (the 64-bit list), the exception, and the bytes of each range by address.
TEST(MinidumpReader, ReadsTheMemoryRangesTheExceptionAndTheirBytes) {
  const auto file = read_file(fixture("sample.dmp"));
  auto result = donkey::read_minidump(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::MinidumpInfo& info = result.value();
  ASSERT_EQ(info.memory.size(), 2U);
  EXPECT_EQ(info.memory[0].address, 0x140001000U);
  EXPECT_EQ(info.memory[0].size, 256U);
  EXPECT_EQ(info.memory[1].address, 0x7FFE00000F00U);
  EXPECT_EQ(info.memory[1].size, 0x40U);

  ASSERT_TRUE(info.has_exception);
  EXPECT_EQ(info.exception.thread_id, 0x1234U);
  EXPECT_EQ(info.exception.code, 0xC0000005U);
  EXPECT_EQ(info.exception.address, 0x140001010U);

  auto inside = donkey::read_minidump_memory(file, info, 0x140001010, 4);
  ASSERT_TRUE(inside.has_value()) << inside.diagnostic().code;
  ASSERT_EQ(inside.value().size(), 4U);
  EXPECT_EQ(inside.value()[0], std::byte{0x10});
  EXPECT_EQ(inside.value()[3], std::byte{0x13});

  auto stack = donkey::read_minidump_memory(file, info, 0x7FFE00000F00, 0x40);
  ASSERT_TRUE(stack.has_value()) << stack.diagnostic().code;
  for (const std::byte value : stack.value()) {
    EXPECT_EQ(value, std::byte{0xAB});
  }

  // Memory the dump does not hold is absent, and a read that runs past the end of a range is
  // refused too: it is not a shorter read of the bytes that are there.
  auto absent = donkey::read_minidump_memory(file, info, 0x200000, 4);
  ASSERT_FALSE(absent.has_value());
  EXPECT_EQ(absent.diagnostic().code, "minidump.memory_absent");
  auto past_end = donkey::read_minidump_memory(file, info, 0x140001000 + 254, 4);
  ASSERT_FALSE(past_end.has_value());
  EXPECT_EQ(past_end.diagnostic().code, "minidump.memory_absent");
}

TEST(MinidumpReader, ANonMinidumpIsRejectedWithItsCode) {
  const auto file = read_file(fixture("sample.dmp"));
  std::vector<std::byte> not_a_dump = file;
  ASSERT_GE(not_a_dump.size(), 4U);
  not_a_dump[0] = std::byte{'X'};
  EXPECT_FALSE(donkey::is_minidump(not_a_dump));
  auto result = donkey::read_minidump(not_a_dump);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "minidump.not_a_minidump");
}

// A directory that is not inside the file is an error, not a read of whatever bytes are there.
TEST(MinidumpReader, ATruncatedFileHasNoReadableDirectory) {
  const auto file = read_file(fixture("sample.dmp"));
  const std::vector<std::byte> cut(file.begin(), file.begin() + 40);
  auto result = donkey::read_minidump(cut);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "minidump.bad_directory");
}

// A stream whose bytes run past the end of the file is reported and skipped: the other streams
// are still read, and the result is partial rather than wrong.
TEST(MinidumpReader, AStreamPastTheFileIsReportedAndSkipped) {
  const auto file = read_file(fixture("sample.dmp"));
  std::vector<std::byte> damaged = file;
  // The module list is the third directory entry (index 2); its rva is the last word of the entry.
  const std::size_t entry = 32 + 12 * 2;
  const std::uint32_t past = static_cast<std::uint32_t>(file.size() + 100);
  for (int i = 0; i < 4; ++i) {
    damaged[entry + 8 + static_cast<std::size_t>(i)] =
        static_cast<std::byte>((past >> (8 * i)) & 0xffU);
  }
  auto result = donkey::read_minidump(damaged);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  EXPECT_TRUE(result.value().partial);
  EXPECT_TRUE(result.value().modules.empty());
  ASSERT_FALSE(result.value().diagnostics.empty());
  EXPECT_EQ(result.value().diagnostics[0].code, "minidump.stream_out_of_range");
  EXPECT_EQ(result.value().threads.size(), 2U);  // the streams before it are kept
}

namespace {

void put_u16(std::vector<std::byte>& buf, std::size_t off, std::uint16_t val) {
  for (int i = 0; i < 2; ++i) {
    buf.at(off + static_cast<std::size_t>(i)) = static_cast<std::byte>((val >> (8 * i)) & 0xffU);
  }
}

void put_u32(std::vector<std::byte>& buf, std::size_t off, std::uint32_t val) {
  for (int i = 0; i < 4; ++i) {
    buf.at(off + static_cast<std::size_t>(i)) = static_cast<std::byte>((val >> (8 * i)) & 0xffU);
  }
}

void put_u64(std::vector<std::byte>& buf, std::size_t off, std::uint64_t val) {
  for (int i = 0; i < 8; ++i) {
    buf.at(off + static_cast<std::size_t>(i)) = static_cast<std::byte>((val >> (8 * i)) & 0xffU);
  }
}

std::uint32_t get_u32(const std::vector<std::byte>& buf, std::size_t off) {
  std::uint32_t val = 0;
  for (int i = 0; i < 4; ++i) {
    val |= static_cast<std::uint32_t>(
               std::to_integer<std::uint8_t>(buf.at(off + static_cast<std::size_t>(i))))
           << (8 * i);
  }
  return val;
}

std::vector<std::byte> make_synthetic_dump(std::uint16_t arch,
                                           const std::vector<std::byte>& context) {
  // Layout: header (32) | directory (2 * 12 = 24) | sysinfo (24) | threadlist (4 + 48 = 52) | ctx.
  constexpr std::size_t kDirOff = 32;
  constexpr std::size_t kSysOff = kDirOff + 24;
  constexpr std::size_t kThreadsOff = kSysOff + 24;
  constexpr std::size_t kCtxOff = kThreadsOff + 52;
  std::vector<std::byte> dump(kCtxOff, std::byte{0});
  put_u32(dump, 0, 0x504d444dU);  // "MDMP"
  put_u32(dump, 8, 2U);           // stream count
  put_u32(dump, 12, static_cast<std::uint32_t>(kDirOff));
  // Stream 0: SystemInfo (type 7)
  put_u32(dump, kDirOff + 0, 7U);
  put_u32(dump, kDirOff + 4, 24U);
  put_u32(dump, kDirOff + 8, static_cast<std::uint32_t>(kSysOff));
  put_u16(dump, kSysOff + 0, arch);
  // Stream 1: ThreadList (type 3)
  put_u32(dump, kDirOff + 12, 3U);
  put_u32(dump, kDirOff + 16, 52U);
  put_u32(dump, kDirOff + 20, static_cast<std::uint32_t>(kThreadsOff));
  put_u32(dump, kThreadsOff + 0, 1U);     // 1 thread
  put_u32(dump, kThreadsOff + 4, 0x42U);  // thread id
  put_u32(dump, kThreadsOff + 4 + 40, static_cast<std::uint32_t>(context.size()));
  put_u32(dump, kThreadsOff + 4 + 44, static_cast<std::uint32_t>(kCtxOff));
  dump.insert(dump.end(), context.begin(), context.end());
  return dump;
}

}  // namespace

// Regression: EFlags in AMD64 CONTEXT is a 32-bit DWORD at 0x44, immediately followed by Dr0 at
// 0x48; a non-zero Dr0 must not contaminate the upper 32 bits of the decoded eflags value.
TEST(MinidumpReader, Amd64EflagsReads32BitsWithoutDr0Pollution) {
  std::vector<std::byte> file = read_file(fixture("sample.dmp"));
  const std::uint32_t stream_count = get_u32(file, 8);
  const std::uint32_t dir_rva = get_u32(file, 12);
  std::uint32_t thread_list_rva = 0;
  for (std::uint32_t i = 0; i < stream_count; ++i) {
    const std::size_t entry = dir_rva + i * 12U;
    if (get_u32(file, entry) == 3U) {
      thread_list_rva = get_u32(file, entry + 8U);
      break;
    }
  }
  ASSERT_NE(thread_list_rva, 0U);
  const std::uint32_t ctx_rva = get_u32(file, thread_list_rva + 4U + 44U);
  ASSERT_GE(file.size(), ctx_rva + 0x50U);
  put_u64(file, ctx_rva + 0x48U, 0xDEADBEEFCAFEBABEU);  // non-zero Dr0 right after EFlags

  auto result = donkey::read_minidump(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  ASSERT_FALSE(result.value().threads.empty());
  const std::uint64_t* eflags = register_value(result.value().threads[0], "eflags");
  ASSERT_NE(eflags, nullptr);
  EXPECT_EQ(*eflags, 0x246U);
}

TEST(MinidumpReader, ReadsArm64ThreadContextRegistersAndRefusesShortContext) {
  std::vector<std::byte> ctx(0x390, std::byte{0});
  put_u32(ctx, 0x004, 0x60000000U);            // Cpsr
  put_u64(ctx, 0x008, 0x1111222233334444ULL);  // X0
  put_u64(ctx, 0x0e8, 0x2828282828282828ULL);  // X28
  put_u64(ctx, 0x0f0, 0x700000F00ULL);         // Fp
  put_u64(ctx, 0x0f8, 0x140002000ULL);         // Lr
  put_u64(ctx, 0x100, 0x700000E00ULL);         // Sp
  put_u64(ctx, 0x108, 0x140001000ULL);         // Pc
  // Non-zero bytes right after Cpsr (X0 low dword) must not leak into Cpsr.
  auto dump = make_synthetic_dump(12U, ctx);
  auto result = donkey::read_minidump(dump);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  EXPECT_FALSE(result.value().partial);
  EXPECT_EQ(result.value().architecture_name(), "arm64");
  ASSERT_EQ(result.value().threads.size(), 1U);
  const auto& t = result.value().threads[0];
  EXPECT_EQ(t.registers.size(), 34U);
  EXPECT_EQ(t.pc, 0x140001000ULL);
  EXPECT_EQ(t.sp, 0x700000E00ULL);
  expect_register(t, "cpsr", 0x60000000U);
  expect_register(t, "x0", 0x1111222233334444ULL);
  expect_register(t, "x28", 0x2828282828282828ULL);
  expect_register(t, "fp", 0x700000F00ULL);
  expect_register(t, "lr", 0x140002000ULL);

  std::vector<std::byte> short_ctx(0x110, std::byte{0});
  auto short_dump = make_synthetic_dump(12U, short_ctx);
  auto short_res = donkey::read_minidump(short_dump);
  ASSERT_TRUE(short_res.has_value());
  EXPECT_TRUE(short_res.value().partial);
  ASSERT_FALSE(short_res.value().diagnostics.empty());
  EXPECT_EQ(short_res.value().diagnostics[0].code, "minidump.context_short");
  EXPECT_TRUE(short_res.value().threads[0].registers.empty());
}

TEST(MinidumpReader, ReadsX86ThreadContextRegistersAndRefusesShortContext) {
  std::vector<std::byte> ctx(0x2cc, std::byte{0});
  put_u32(ctx, 0x9c, 0x11111111U);  // Edi
  put_u32(ctx, 0xa0, 0x22222222U);  // Esi
  put_u32(ctx, 0xa4, 0x33333333U);  // Ebx
  put_u32(ctx, 0xa8, 0x44444444U);  // Edx
  put_u32(ctx, 0xac, 0x55555555U);  // Ecx
  put_u32(ctx, 0xb0, 0x66666666U);  // Eax
  put_u32(ctx, 0xb4, 0x0019FF00U);  // Ebp
  put_u32(ctx, 0xb8, 0x00401234U);  // Eip
  put_u32(ctx, 0xc0, 0x00000246U);  // EFlags
  put_u32(ctx, 0xc4, 0x0019FEE0U);  // Esp
  auto dump = make_synthetic_dump(0U, ctx);
  auto result = donkey::read_minidump(dump);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  EXPECT_FALSE(result.value().partial);
  EXPECT_EQ(result.value().architecture_name(), "x86");
  ASSERT_EQ(result.value().threads.size(), 1U);
  const auto& t = result.value().threads[0];
  EXPECT_EQ(t.registers.size(), 10U);
  EXPECT_EQ(t.pc, 0x00401234U);
  EXPECT_EQ(t.sp, 0x0019FEE0U);
  expect_register(t, "edi", 0x11111111U);
  expect_register(t, "eax", 0x66666666U);
  expect_register(t, "eflags", 0x00000246U);

  std::vector<std::byte> short_ctx(0x80, std::byte{0});
  auto short_dump = make_synthetic_dump(0U, short_ctx);
  auto short_res = donkey::read_minidump(short_dump);
  ASSERT_TRUE(short_res.has_value());
  EXPECT_TRUE(short_res.value().partial);
  ASSERT_FALSE(short_res.value().diagnostics.empty());
  EXPECT_EQ(short_res.value().diagnostics[0].code, "minidump.context_short");
  EXPECT_TRUE(short_res.value().threads[0].registers.empty());

  // Exact kX86ContextMinSize (0xcc) boundary: 0xcc succeeds, 0xcb is rejected.
  std::vector<std::byte> min_ctx(0xcc, std::byte{0});
  put_u32(min_ctx, 0xb0, 0x66666666U);  // Eax
  put_u32(min_ctx, 0xb8, 0x00401234U);  // Eip
  put_u32(min_ctx, 0xc0, 0x00000246U);  // EFlags
  put_u32(min_ctx, 0xc4, 0x0019FEE0U);  // Esp
  auto min_dump = make_synthetic_dump(0U, min_ctx);
  auto min_res = donkey::read_minidump(min_dump);
  ASSERT_TRUE(min_res.has_value()) << min_res.diagnostic().code;
  EXPECT_FALSE(min_res.value().partial);
  ASSERT_EQ(min_res.value().threads.size(), 1U);
  EXPECT_EQ(min_res.value().threads[0].registers.size(), 10U);
  EXPECT_EQ(min_res.value().threads[0].pc, 0x00401234U);
  EXPECT_EQ(min_res.value().threads[0].sp, 0x0019FEE0U);
  expect_register(min_res.value().threads[0], "eax", 0x66666666U);
  expect_register(min_res.value().threads[0], "eflags", 0x00000246U);

  std::vector<std::byte> just_short(0xcb, std::byte{0});
  auto just_short_dump = make_synthetic_dump(0U, just_short);
  auto just_short_res = donkey::read_minidump(just_short_dump);
  ASSERT_TRUE(just_short_res.has_value());
  EXPECT_TRUE(just_short_res.value().partial);
  ASSERT_FALSE(just_short_res.value().diagnostics.empty());
  EXPECT_EQ(just_short_res.value().diagnostics[0].code, "minidump.context_short");
  EXPECT_TRUE(just_short_res.value().threads[0].registers.empty());
}

namespace {

std::vector<std::byte> make_single_stream_dump(std::uint32_t stream_type,
                                               std::uint32_t declared_size,
                                               const std::vector<std::byte>& payload) {
  constexpr std::size_t kDirOff = 32;
  constexpr std::size_t kStreamOff = kDirOff + 12;
  std::vector<std::byte> dump(kStreamOff, std::byte{0});
  put_u32(dump, 0, 0x504d444dU);  // "MDMP"
  put_u32(dump, 8, 1U);           // stream count
  put_u32(dump, 12, static_cast<std::uint32_t>(kDirOff));
  put_u32(dump, kDirOff + 0, stream_type);
  put_u32(dump, kDirOff + 4, declared_size);
  put_u32(dump, kDirOff + 8, static_cast<std::uint32_t>(kStreamOff));
  dump.insert(dump.end(), payload.begin(), payload.end());
  return dump;
}

bool has_diagnostic(const donkey::MinidumpInfo& info, const char* code) {
  for (const auto& d : info.diagnostics) {
    if (d.code == code) {
      return true;
    }
  }
  return false;
}

}  // namespace

// Regression: stream records and headers must be bounded by the stream's declared size, not just
// the file size, so a short stream cannot read into subsequent bytes or spin on huge counts.
TEST(MinidumpReader, StreamRecordsDoNotReadPastDeclaredStreamSize) {
  // ThreadList (type 3): shorter than 4-byte count header, and count=1 with only 20 bytes left.
  {
    std::vector<std::byte> payload(256, std::byte{0});
    put_u32(payload, 0, 1U);
    auto short_hdr = make_single_stream_dump(3U, 2U, payload);
    auto res_hdr = donkey::read_minidump(short_hdr);
    ASSERT_TRUE(res_hdr.has_value());
    EXPECT_TRUE(res_hdr.value().partial);
    EXPECT_TRUE(res_hdr.value().threads.empty());
    EXPECT_TRUE(has_diagnostic(res_hdr.value(), "minidump.thread_list"));

    auto short_rec = make_single_stream_dump(3U, 24U, payload);
    auto res_rec = donkey::read_minidump(short_rec);
    ASSERT_TRUE(res_rec.has_value());
    EXPECT_TRUE(res_rec.value().partial);
    EXPECT_TRUE(res_rec.value().threads.empty());
    EXPECT_TRUE(has_diagnostic(res_rec.value(), "minidump.thread_list"));
  }

  // ModuleList (type 4): shorter than 4-byte count header, and count=1 with only 10 bytes left.
  {
    std::vector<std::byte> payload(256, std::byte{0});
    put_u32(payload, 0, 1U);
    auto short_hdr = make_single_stream_dump(4U, 2U, payload);
    auto res_hdr = donkey::read_minidump(short_hdr);
    ASSERT_TRUE(res_hdr.has_value());
    EXPECT_TRUE(res_hdr.value().partial);
    EXPECT_TRUE(res_hdr.value().modules.empty());
    EXPECT_TRUE(has_diagnostic(res_hdr.value(), "minidump.module_list"));

    auto short_rec = make_single_stream_dump(4U, 14U, payload);
    auto res_rec = donkey::read_minidump(short_rec);
    ASSERT_TRUE(res_rec.has_value());
    EXPECT_TRUE(res_rec.value().partial);
    EXPECT_TRUE(res_rec.value().modules.empty());
    EXPECT_TRUE(has_diagnostic(res_rec.value(), "minidump.module_list"));
  }

  // Memory64List (type 9): shorter than 16-byte header, and huge count with 0 descriptor bytes.
  {
    std::vector<std::byte> payload(256, std::byte{0});
    put_u64(payload, 0, UINT64_MAX);
    put_u64(payload, 8, 0ULL);
    auto short_hdr = make_single_stream_dump(9U, 8U, payload);
    auto res_hdr = donkey::read_minidump(short_hdr);
    ASSERT_TRUE(res_hdr.has_value());
    EXPECT_TRUE(res_hdr.value().partial);
    EXPECT_TRUE(res_hdr.value().memory.empty());
    EXPECT_TRUE(has_diagnostic(res_hdr.value(), "minidump.memory64"));

    auto short_rec = make_single_stream_dump(9U, 16U, payload);
    auto res_rec = donkey::read_minidump(short_rec);
    ASSERT_TRUE(res_rec.has_value());
    EXPECT_TRUE(res_rec.value().partial);
    EXPECT_TRUE(res_rec.value().memory.empty());
    EXPECT_TRUE(has_diagnostic(res_rec.value(), "minidump.memory64"));
  }

  // MemoryList (type 5): shorter than 4-byte count header, and count=1 with only 8 bytes left.
  {
    std::vector<std::byte> payload(256, std::byte{0});
    put_u32(payload, 0, 1U);
    auto short_hdr = make_single_stream_dump(5U, 2U, payload);
    auto res_hdr = donkey::read_minidump(short_hdr);
    ASSERT_TRUE(res_hdr.has_value());
    EXPECT_TRUE(res_hdr.value().partial);
    EXPECT_TRUE(res_hdr.value().memory.empty());
    EXPECT_TRUE(has_diagnostic(res_hdr.value(), "minidump.memory_list"));

    auto short_rec = make_single_stream_dump(5U, 12U, payload);
    auto res_rec = donkey::read_minidump(short_rec);
    ASSERT_TRUE(res_rec.has_value());
    EXPECT_TRUE(res_rec.value().partial);
    EXPECT_TRUE(res_rec.value().memory.empty());
    EXPECT_TRUE(has_diagnostic(res_rec.value(), "minidump.memory_list"));
  }
}

// Regression: MemoryListStream must bound descriptor iteration by max_memory_ranges before
// reporting out-of-file ranges so crafted dumps cannot amplify diagnostics.
TEST(MinidumpReader, MemoryListCapsIterationOnOutOfRangeDescriptors) {
  constexpr std::uint32_t kCount = 5;
  std::vector<std::byte> payload(4 + kCount * 16, std::byte{0});
  put_u32(payload, 0, kCount);
  for (std::uint32_t i = 0; i < kCount; ++i) {
    const std::size_t at = 4 + i * 16;
    put_u64(payload, at + 0, 0x100000ULL + i * 0x1000ULL);  // start VA
    put_u32(payload, at + 8, 64U);                          // size
    put_u32(payload, at + 12, 0xFFFF0000U);                 // rva past file end
  }
  auto dump = make_single_stream_dump(5U, static_cast<std::uint32_t>(payload.size()), payload);
  donkey::MinidumpLimits limits;
  limits.max_memory_ranges = 2;
  auto res = donkey::read_minidump(dump, limits);
  ASSERT_TRUE(res.has_value());
  EXPECT_TRUE(res.value().partial);
  EXPECT_TRUE(res.value().memory.empty());
  EXPECT_TRUE(has_diagnostic(res.value(), "minidump.memory_limit"));
  EXPECT_LE(res.value().diagnostics.size(), 4U);
}
