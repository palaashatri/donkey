#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/binary/core.h"
#include "donkey/binary/image.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/core/" + name;
}

void put_le16(std::vector<std::byte>& buf, std::size_t at, std::uint16_t v) {
  buf.at(at) = static_cast<std::byte>(v & 0xffU);
  buf.at(at + 1) = static_cast<std::byte>((v >> 8U) & 0xffU);
}

void put_le32(std::vector<std::byte>& buf, std::size_t at, std::uint32_t v) {
  for (std::size_t i = 0; i < 4; ++i) {
    buf.at(at + i) = static_cast<std::byte>((v >> (8U * i)) & 0xffU);
  }
}

void put_le64(std::vector<std::byte>& buf, std::size_t at, std::uint64_t v) {
  for (std::size_t i = 0; i < 8; ++i) {
    buf.at(at + i) = static_cast<std::byte>((v >> (8U * i)) & 0xffU);
  }
}

void put_bytes(std::vector<std::byte>& buf, std::size_t at, std::string_view text) {
  for (std::size_t i = 0; i < text.size(); ++i) {
    buf.at(at + i) = static_cast<std::byte>(static_cast<unsigned char>(text[i]));
  }
}

std::size_t append_note(std::vector<std::byte>& buf, std::size_t at, std::uint32_t type,
                        std::string_view name_with_nul, std::size_t desc_size) {
  const std::size_t name_aligned = (name_with_nul.size() + 3U) & ~std::size_t{3};
  const std::size_t desc_aligned = (desc_size + 3U) & ~std::size_t{3};
  put_le32(buf, at, static_cast<std::uint32_t>(name_with_nul.size()));
  put_le32(buf, at + 4, static_cast<std::uint32_t>(desc_size));
  put_le32(buf, at + 8, type);
  put_bytes(buf, at + 12, name_with_nul);
  return at + 12 + name_aligned + desc_aligned;
}

std::vector<std::byte> make_aarch64_core(std::size_t prstatus_desc_size,
                                         std::uint64_t nt_file_offset_pages,
                                         std::uint64_t nt_file_page_size) {
  std::vector<std::byte> buf(0x800, std::byte{0});
  // ELF64 LE ET_CORE EM_AARCH64.
  buf.at(0) = std::byte{0x7f};
  buf.at(1) = std::byte{'E'};
  buf.at(2) = std::byte{'L'};
  buf.at(3) = std::byte{'F'};
  buf.at(4) = std::byte{2};  // ELFCLASS64
  buf.at(5) = std::byte{1};  // ELFDATA2LSB
  buf.at(6) = std::byte{1};  // EV_CURRENT
  put_le16(buf, 16, 4);      // ET_CORE
  put_le16(buf, 18, 183);    // EM_AARCH64
  put_le32(buf, 20, 1);      // EV_CURRENT
  put_le64(buf, 32, 64);     // e_phoff
  put_le16(buf, 52, 64);     // e_ehsize
  put_le16(buf, 54, 56);     // e_phentsize
  put_le16(buf, 56, 1);      // e_phnum

  constexpr std::size_t kNoteStart = 0x80;
  std::size_t cursor = kNoteStart;

  // NT_PRSTATUS (type 1).
  const std::size_t prstatus_desc = cursor + 12 + 8;
  cursor = append_note(buf, cursor, 1, std::string_view("CORE\0", 5), prstatus_desc_size);
  put_le32(buf, prstatus_desc + 0, 11);     // si_signo = SIGSEGV
  put_le32(buf, prstatus_desc + 32, 4242);  // pr_pid
  if (prstatus_desc_size >= 392) {
    put_le64(buf, prstatus_desc + 112 + 0 * 8, 0x1111ULL);           // x0
    put_le64(buf, prstatus_desc + 112 + 30 * 8, 0x400550ULL);        // x30
    put_le64(buf, prstatus_desc + 112 + 31 * 8, 0xffffe0001000ULL);  // sp
    put_le64(buf, prstatus_desc + 112 + 32 * 8, 0x400400ULL);        // pc
    put_le64(buf, prstatus_desc + 112 + 33 * 8, 0x60000000ULL);      // pstate
  }

  // NT_PRPSINFO (type 3).
  const std::size_t prpsinfo_desc = cursor + 12 + 8;
  cursor = append_note(buf, cursor, 3, std::string_view("CORE\0", 5), 64);
  put_bytes(buf, prpsinfo_desc + 40, std::string_view("arm64app\0", 9));

  // NT_FILE (type 0x46494c45).
  const std::string_view path("/bin/arm64app\0", 14);
  const std::size_t nt_file_desc = cursor + 12 + 8;
  const std::size_t nt_file_size = 16 + 24 + path.size();
  cursor = append_note(buf, cursor, 0x46494c45U, std::string_view("CORE\0", 5), nt_file_size);
  put_le64(buf, nt_file_desc + 0, 1);
  put_le64(buf, nt_file_desc + 8, nt_file_page_size);
  put_le64(buf, nt_file_desc + 16, 0x400000ULL);
  put_le64(buf, nt_file_desc + 24, 0x401000ULL);
  put_le64(buf, nt_file_desc + 32, nt_file_offset_pages);
  put_bytes(buf, nt_file_desc + 40, path);

  // PT_NOTE program header.
  put_le32(buf, 64 + 0, 4);                                                 // PT_NOTE
  put_le64(buf, 64 + 8, kNoteStart);                                        // p_offset
  put_le64(buf, 64 + 32, static_cast<std::uint64_t>(cursor - kNoteStart));  // p_filesz
  return buf;
}

}  // namespace

// The expected values were read from `gdb` on the same core (`info registers`, `info threads`,
// `info proc mappings`); see tests/fixtures/core/PROVENANCE.md.
TEST(Core, ReadsTheThreadAndTheMappingsOfAnX8664Core) {
  auto loaded = donkey::load_binary(fixture("sleeper.core"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto core = donkey::read_elf_core(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(core.has_value()) << core.diagnostic().code;
  const donkey::CoreInfo& info = core.value();

  EXPECT_FALSE(info.partial);
  EXPECT_EQ(info.process_name, "sleeper");

  ASSERT_EQ(info.threads.size(), 1U);
  const donkey::CoreThread& thread = info.threads[0];
  EXPECT_EQ(thread.pid, 8251U);
  EXPECT_EQ(thread.pc, 0x4112f4U);  // pause+20, where the thread was parked
  EXPECT_EQ(thread.sp, 0x7ffc29d24f98ULL);
  bool found_rax = false;
  for (const auto& [name, value] : thread.registers) {
    if (name == "rax") {
      found_rax = true;
      EXPECT_EQ(value, 0xfffffffffffffdfeULL);  // -514, the value gdb printed
    }
  }
  EXPECT_TRUE(found_rax);
  EXPECT_EQ(thread.registers.size(), 27U);

  // gdb lists five file-backed mappings; the first is the program's first page.
  ASSERT_EQ(info.mappings.size(), 5U);
  EXPECT_EQ(info.mappings[0].start, 0x400000U);
  EXPECT_EQ(info.mappings[0].end, 0x401000U);
  EXPECT_EQ(info.mappings[0].file_offset, 0U);
  EXPECT_NE(info.mappings[0].path.find("sleeper"), std::string::npos) << info.mappings[0].path;
  EXPECT_EQ(info.mappings[1].file_offset, 0x1000U);  // offsets are stored in pages
}

TEST(Core, AnExecutableIsNotACore) {
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-elf-x86_64");
  ASSERT_TRUE(loaded.has_value());
  auto core = donkey::read_elf_core(loaded.value().image, loaded.value().data);
  ASSERT_FALSE(core.has_value());
  EXPECT_EQ(core.diagnostic().code, "core.not_a_core");
}

// A core cut off inside its notes keeps what was read and says what was lost: it is partial,
// and no thread or mapping is invented.
TEST(Core, ATruncatedCoreIsPartialAndBounded) {
  auto loaded = donkey::load_binary(fixture("sleeper.core"));
  ASSERT_TRUE(loaded.has_value());
  const auto& data = loaded.value().data;
  // Cut the file just inside the PT_NOTE segment (0x54238, 0x6794 bytes): it then runs past the
  // end.
  const std::span<const std::byte> cut(data.data(), 0x54238 + 0x200);
  auto core = donkey::read_elf_core(loaded.value().image, cut);
  ASSERT_TRUE(core.has_value()) << core.diagnostic().code;
  EXPECT_TRUE(core.value().partial);
  EXPECT_LE(core.value().threads.size(), 1U);
  EXPECT_LE(core.value().mappings.size(), 5U);
}

// The thread and mapping limits hold: nothing past them is read, and the result says so.
TEST(Core, ThreadAndMappingLimitsAreEnforced) {
  auto loaded = donkey::load_binary(fixture("sleeper.core"));
  ASSERT_TRUE(loaded.has_value());
  donkey::CoreOptions options;
  options.max_mappings = 1;
  auto core = donkey::read_elf_core(loaded.value().image, loaded.value().data, options);
  ASSERT_TRUE(core.has_value());
  EXPECT_TRUE(core.value().partial);
  EXPECT_LE(core.value().mappings.size(), 1U);
}

TEST(Core, ReadsAArch64RegistersFromSyntheticCore) {
  const std::vector<std::byte> bytes = make_aarch64_core(392, 2, 4096);
  auto image = donkey::parse_binary(bytes, "arm64.core");
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  auto core = donkey::read_elf_core(image.value(), bytes);
  ASSERT_TRUE(core.has_value()) << core.diagnostic().message;
  const donkey::CoreInfo& info = core.value();
  EXPECT_FALSE(info.partial);
  EXPECT_EQ(info.process_name, "arm64app");
  ASSERT_EQ(info.threads.size(), 1U);
  const donkey::CoreThread& t = info.threads.at(0);
  EXPECT_EQ(t.pid, 4242U);
  EXPECT_EQ(t.signal, 11);
  ASSERT_EQ(t.registers.size(), 34U);
  EXPECT_EQ(t.registers.at(0).first, "x0");
  EXPECT_EQ(t.registers.at(0).second, 0x1111ULL);
  EXPECT_EQ(t.registers.at(30).first, "x30");
  EXPECT_EQ(t.registers.at(30).second, 0x400550ULL);
  EXPECT_EQ(t.registers.at(31).first, "sp");
  EXPECT_EQ(t.registers.at(31).second, 0xffffe0001000ULL);
  EXPECT_EQ(t.registers.at(32).first, "pc");
  EXPECT_EQ(t.registers.at(32).second, 0x400400ULL);
  EXPECT_EQ(t.registers.at(33).first, "pstate");
  EXPECT_EQ(t.registers.at(33).second, 0x60000000ULL);
  EXPECT_EQ(t.sp, 0xffffe0001000ULL);
  EXPECT_EQ(t.pc, 0x400400ULL);
  ASSERT_EQ(info.mappings.size(), 1U);
  EXPECT_EQ(info.mappings.at(0).start, 0x400000ULL);
  EXPECT_EQ(info.mappings.at(0).end, 0x401000ULL);
  EXPECT_EQ(info.mappings.at(0).file_offset, 8192ULL);
  EXPECT_EQ(info.mappings.at(0).path, "/bin/arm64app");
}

TEST(Core, TruncatedAArch64PrstatusIsReportedPartial) {
  const std::vector<std::byte> bytes = make_aarch64_core(391, 0, 4096);
  auto image = donkey::parse_binary(bytes, "arm64-trunc.core");
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  auto core = donkey::read_elf_core(image.value(), bytes);
  ASSERT_TRUE(core.has_value()) << core.diagnostic().message;
  EXPECT_TRUE(core.value().partial);
  EXPECT_TRUE(core.value().threads.empty());
  ASSERT_FALSE(core.value().diagnostics.empty());
  EXPECT_EQ(core.value().diagnostics.at(0).code, "core.prstatus_size");
}

TEST(Core, OverflowingNtFileOffsetIsReportedPartial) {
  const std::vector<std::byte> bytes =
      make_aarch64_core(392, std::numeric_limits<std::uint64_t>::max(), 4096);
  auto image = donkey::parse_binary(bytes, "arm64-overflow.core");
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  auto core = donkey::read_elf_core(image.value(), bytes);
  ASSERT_TRUE(core.has_value()) << core.diagnostic().message;
  EXPECT_TRUE(core.value().partial);
  EXPECT_TRUE(core.value().mappings.empty());
  ASSERT_FALSE(core.value().diagnostics.empty());
  EXPECT_EQ(core.value().diagnostics.at(0).code, "core.file_entry");
}
