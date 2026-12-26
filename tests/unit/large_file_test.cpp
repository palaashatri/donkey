// Memory-budget tests for large inputs (M10, A24). A real ELF fixture is
// extended to the target size (sparse where the file system allows it), then
// loaded and analysed. The budget is on anonymous (heap) memory: mapped file
// pages are clean, file-backed and reclaimable, so they are reported but not
// counted against the budget.
//
// Built twice: donkey_unit_tests runs the 100 MiB case; donkey_large_tests
// (Release builds only) also runs 1 GiB, which takes tens of seconds in a
// Debug build.

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#if !defined(DONKEY_LARGE_FILE_TESTS)
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"
#endif

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// clang-format off
#include <psapi.h>
// clang-format on
#elif defined(__APPLE__)
#include <mach/mach.h>
#include <unistd.h>
#else
#include <unistd.h>
#endif

namespace {

/// Bytes of memory this process owns that are not backed by a file: Linux
/// RssAnon, macOS physical footprint, Windows private commit.
std::optional<std::uint64_t> anonymous_bytes() {
#if defined(__linux__)
  std::ifstream status("/proc/self/status");
  std::string key;
  while (status >> key) {
    if (key == "RssAnon:") {
      std::uint64_t kib = 0;
      status >> kib;
      return kib * 1024;
    }
    std::string rest;
    std::getline(status, rest);
  }
  return std::nullopt;
#elif defined(__APPLE__)
  task_vm_info_data_t info{};
  mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
  if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&info), &count) !=
      KERN_SUCCESS) {
    return std::nullopt;
  }
  return info.phys_footprint;
#elif defined(_WIN32)
  PROCESS_MEMORY_COUNTERS_EX counters{};
  if (!GetProcessMemoryInfo(GetCurrentProcess(),
                            reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                            sizeof(counters))) {
    return std::nullopt;
  }
  return counters.PrivateUsage;
#else
  return std::nullopt;
#endif
}

const char* host_name() {
#if defined(__linux__)
  return "Linux";
#elif defined(__APPLE__)
  return "macOS";
#elif defined(_WIN32)
  return "Windows";
#elif defined(__FreeBSD__)
  return "FreeBSD";
#else
  return "unknown";
#endif
}

std::string make_large_image(std::uint64_t size) {
  const auto path =
      (std::filesystem::temp_directory_path() /
       ("donkey-large-" + std::to_string(size) + "-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".elf"))
          .string();
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-elf-x86_64", path,
                             std::filesystem::copy_options::overwrite_existing);
  std::filesystem::resize_file(path, size);
  return path;
}

/// Load and analyse an image of `size` bytes and check the anonymous-memory
/// budget. Prints one measurement record line for the CI log.
void check_budget(std::uint64_t size, std::uint64_t budget) {
  const std::string path = make_large_image(size);
  const auto before = anonymous_bytes();
  if (!before) {
    std::filesystem::remove(path);
    GTEST_SKIP() << "no anonymous-memory counter on " << host_name();
  }
  std::uint64_t peak = *before;
  std::uint64_t progress_done = 0;
  std::uint64_t progress_total = 0;
  const auto started = std::chrono::steady_clock::now();
  {
    donkey::LoadOptions options;
    options.progress = [&](std::uint64_t done, std::uint64_t total) {
      progress_done = done;
      progress_total = total;
      if (auto now = anonymous_bytes()) {
        peak = std::max(peak, *now);
      }
    };
    auto loaded = donkey::load_binary(path, options);
    ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
    EXPECT_TRUE(loaded.value().data.mapped());
    EXPECT_EQ(loaded.value().data.size(), size);
    EXPECT_EQ(loaded.value().image.file_size, size);
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    EXPECT_FALSE(analysis.value().instructions.empty());
    if (auto now = anonymous_bytes()) {
      peak = std::max(peak, *now);
    }
  }
  const double seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
  std::filesystem::remove(path);

  EXPECT_EQ(progress_total, size);
  EXPECT_EQ(progress_done, size);
  const std::uint64_t growth = peak > *before ? peak - *before : 0;
  std::printf(
      "[measurement] host=%s file_bytes=%llu seconds=%.2f anonymous_growth_bytes=%llu "
      "budget_bytes=%llu\n",
      host_name(), static_cast<unsigned long long>(size), seconds,
      static_cast<unsigned long long>(growth), static_cast<unsigned long long>(budget));
  EXPECT_LT(growth, budget) << "loading and analysing a " << size
                            << "-byte file allocated too much";
}

TEST(LargeFile, Mapped100MiBImageStaysWithinMemoryBudget) {
  check_budget(100ULL << 20, 48ULL << 20);
}

#if defined(DONKEY_LARGE_FILE_TESTS)
TEST(LargeFile, Mapped1GiBImageStaysWithinMemoryBudget) {
  check_budget(1ULL << 30, 48ULL << 20);
}
#endif

TEST(LargeFile, SmallFilesAreReadIntoMemory) {
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-elf-x86_64");
  ASSERT_TRUE(loaded.has_value());
  EXPECT_FALSE(loaded.value().data.mapped());
}

TEST(LargeFile, OversizedFilesAreRejectedBeforeAnyAllocation) {
  const std::string path = make_large_image(8ULL << 20);
  donkey::LoadOptions options;
  options.max_file_bytes = 4ULL << 20;
  auto loaded = donkey::load_binary(path, options);
  std::filesystem::remove(path);
  ASSERT_FALSE(loaded.has_value());
  EXPECT_EQ(loaded.diagnostic().code, "io.file_too_large");
}

namespace {

void put_u16_le(std::vector<std::byte>& out, std::size_t at, std::uint16_t value) {
  out[at] = static_cast<std::byte>(value & 0xFFU);
  out[at + 1] = static_cast<std::byte>((value >> 8U) & 0xFFU);
}

void put_u32_le(std::vector<std::byte>& out, std::size_t at, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    out[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xFFU);
  }
}

void put_u64_le(std::vector<std::byte>& out, std::size_t at, std::uint64_t value) {
  for (std::size_t i = 0; i < 8; ++i) {
    out[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xFFU);
  }
}

std::vector<std::byte> make_many_function_elf64(std::size_t function_count) {
  constexpr std::uint64_t kTextVa = 0x401000ULL;
  constexpr std::uint64_t kTextOffset = 0x1000ULL;
  constexpr std::size_t kSlotBytes = 16;

  std::vector<std::byte> bytes(static_cast<std::size_t>(kTextOffset), std::byte{0});
  const std::size_t text_size = function_count * kSlotBytes;
  bytes.resize(static_cast<std::size_t>(kTextOffset) + text_size, std::byte{0x90});

  for (std::size_t i = 0; i < function_count; ++i) {
    const std::size_t base = static_cast<std::size_t>(kTextOffset) + i * kSlotBytes;
    if ((i % 2) == 0 && i + 1 < function_count) {
      // push rbp; mov rbp, rsp; call +7 (next slot); pop rbp; ret
      const std::uint8_t caller[] = {0x55, 0x48, 0x89, 0xe5, 0xe8, 0x07,
                                     0x00, 0x00, 0x00, 0x5d, 0xc3};
      std::memcpy(bytes.data() + base, caller, sizeof(caller));
    } else {
      // push rbp; mov rbp, rsp; mov eax, edi; add eax, 1; pop rbp; ret
      const std::uint8_t leaf[] = {0x55, 0x48, 0x89, 0xe5, 0x89, 0xf8,
                                   0x83, 0xc0, 0x01, 0x5d, 0xc3};
      std::memcpy(bytes.data() + base, leaf, sizeof(leaf));
    }
  }

  std::string strtab(1, '\0');
  std::vector<std::uint32_t> sym_names;
  sym_names.reserve(function_count);
  for (std::size_t i = 0; i < function_count; ++i) {
    sym_names.push_back(static_cast<std::uint32_t>(strtab.size()));
    strtab += "fn_" + std::to_string(i);
    strtab.push_back('\0');
  }

  while ((bytes.size() % 8) != 0) {
    bytes.push_back(std::byte{0});
  }
  const std::uint64_t symtab_offset = bytes.size();
  const std::uint64_t symtab_size = static_cast<std::uint64_t>(function_count + 1) * 24ULL;
  bytes.resize(bytes.size() + static_cast<std::size_t>(symtab_size), std::byte{0});
  for (std::size_t i = 0; i < function_count; ++i) {
    const std::size_t at = static_cast<std::size_t>(symtab_offset) + (i + 1) * 24;
    put_u32_le(bytes, at, sym_names[i]);
    bytes[at + 4] = std::byte{0x12};  // STB_GLOBAL | STT_FUNC
    bytes[at + 5] = std::byte{0};
    put_u16_le(bytes, at + 6, 1);  // .text section index
    put_u64_le(bytes, at + 8, kTextVa + static_cast<std::uint64_t>(i * kSlotBytes));
    put_u64_le(bytes, at + 16, kSlotBytes);
  }

  const std::uint64_t strtab_offset = bytes.size();
  for (const char c : strtab) {
    bytes.push_back(static_cast<std::byte>(c));
  }
  const std::string shstr("\0.text\0.symtab\0.strtab\0.shstrtab\0", 33);
  const std::uint64_t shstr_offset = bytes.size();
  for (const char c : shstr) {
    bytes.push_back(static_cast<std::byte>(c));
  }

  while ((bytes.size() % 8) != 0) {
    bytes.push_back(std::byte{0});
  }
  const std::uint64_t shoff = bytes.size();
  auto append_shdr = [&bytes](std::uint32_t name, std::uint32_t type, std::uint64_t flags,
                              std::uint64_t addr, std::uint64_t offset, std::uint64_t size,
                              std::uint32_t link, std::uint32_t info, std::uint64_t align,
                              std::uint64_t entsize) {
    const std::size_t at = bytes.size();
    bytes.resize(at + 64, std::byte{0});
    put_u32_le(bytes, at + 0, name);
    put_u32_le(bytes, at + 4, type);
    put_u64_le(bytes, at + 8, flags);
    put_u64_le(bytes, at + 16, addr);
    put_u64_le(bytes, at + 24, offset);
    put_u64_le(bytes, at + 32, size);
    put_u32_le(bytes, at + 40, link);
    put_u32_le(bytes, at + 44, info);
    put_u64_le(bytes, at + 48, align);
    put_u64_le(bytes, at + 56, entsize);
  };
  append_shdr(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);                           // null
  append_shdr(1, 1, 6, kTextVa, kTextOffset, text_size, 0, 0, 16, 0);  // .text
  append_shdr(7, 2, 0, 0, symtab_offset, symtab_size, 3, 1, 8, 24);    // .symtab
  append_shdr(15, 3, 0, 0, strtab_offset, strtab.size(), 0, 0, 1, 0);  // .strtab
  append_shdr(23, 3, 0, 0, shstr_offset, shstr.size(), 0, 0, 1, 0);    // .shstrtab

  // ELF64 header
  bytes[0] = std::byte{0x7F};
  bytes[1] = std::byte{'E'};
  bytes[2] = std::byte{'L'};
  bytes[3] = std::byte{'F'};
  bytes[4] = std::byte{2};    // ELFCLASS64
  bytes[5] = std::byte{1};    // ELFDATA2LSB
  bytes[6] = std::byte{1};    // EV_CURRENT
  put_u16_le(bytes, 16, 2);   // ET_EXEC
  put_u16_le(bytes, 18, 62);  // EM_X86_64
  put_u32_le(bytes, 20, 1);   // EV_CURRENT
  put_u64_le(bytes, 24, kTextVa);
  put_u64_le(bytes, 32, 64);  // e_phoff
  put_u64_le(bytes, 40, shoff);
  put_u16_le(bytes, 52, 64);  // e_ehsize
  put_u16_le(bytes, 54, 56);  // e_phentsize
  put_u16_le(bytes, 56, 1);   // e_phnum
  put_u16_le(bytes, 58, 64);  // e_shentsize
  put_u16_le(bytes, 60, 5);   // e_shnum
  put_u16_le(bytes, 62, 4);   // e_shstrndx

  // PT_LOAD covering .text
  put_u32_le(bytes, 64 + 0, 1);  // PT_LOAD
  put_u32_le(bytes, 64 + 4, 5);  // PF_R | PF_X
  put_u64_le(bytes, 64 + 8, kTextOffset);
  put_u64_le(bytes, 64 + 16, kTextVa);
  put_u64_le(bytes, 64 + 24, kTextVa);
  put_u64_le(bytes, 64 + 32, text_size);
  put_u64_le(bytes, 64 + 40, text_size);
  put_u64_le(bytes, 64 + 48, 0x1000ULL);
  return bytes;
}

}  // namespace

TEST(LargeFile, ManyFunctionElfAnalyzeCfgAndDecompileStayWithinBudget) {
  constexpr std::size_t kFunctionCount = 2000;
  constexpr std::uint64_t kMemoryBudget = 64ULL << 20;
  constexpr double kSecondsBudget = 30.0;
  const std::vector<std::byte> elf = make_many_function_elf64(kFunctionCount);

  const auto before = anonymous_bytes();
  const auto started = std::chrono::steady_clock::now();
  auto parsed = donkey::parse_binary(elf, "many-functions.elf");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  auto analysis = donkey::analyze(parsed.value(), elf);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const double analyze_seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();

  EXPECT_GE(analysis.value().functions.size(), kFunctionCount);
  EXPECT_GE(analysis.value().cfg.blocks.size(), kFunctionCount);
  EXPECT_GE(analysis.value().call_graph.edges.size(), kFunctionCount / 2);

  std::size_t decompiled = 0;
  double decompile_seconds = 0.0;
#if !defined(DONKEY_LARGE_FILE_TESTS)
  constexpr std::size_t kDecompileSample = 512;
  const auto dec_started = std::chrono::steady_clock::now();
  donkey::LiftOptions lift_options;
  lift_options.file_bytes = elf;
  lift_options.call_summaries = std::make_shared<donkey::CallSummaryCache>();
  const std::size_t sample = std::min(kDecompileSample, analysis.value().functions.size());
  for (std::size_t i = 0; i < sample; ++i) {
    auto lifted = donkey::lift_function(parsed.value(), analysis.value(),
                                        analysis.value().functions[i], lift_options);
    ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
    auto verified = donkey::verify_ir(lifted.value());
    ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;
    auto text = donkey::format_pseudocode(lifted.value());
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_FALSE(text.value().empty());
    ++decompiled;
  }
  decompile_seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - dec_started).count();
#endif

  const auto after = anonymous_bytes();
  const std::uint64_t growth = (before && after && *after > *before) ? (*after - *before) : 0;
  std::printf(
      "[measurement] host=%s functions=%zu blocks=%zu call_edges=%zu decompiled=%zu "
      "analyze_s=%.3f decompile_s=%.3f anonymous_growth_bytes=%llu budget_bytes=%llu\n",
      host_name(), analysis.value().functions.size(), analysis.value().cfg.blocks.size(),
      analysis.value().call_graph.edges.size(), decompiled, analyze_seconds, decompile_seconds,
      static_cast<unsigned long long>(growth), static_cast<unsigned long long>(kMemoryBudget));
  EXPECT_LT(analyze_seconds + decompile_seconds, kSecondsBudget);
  if (before && after) {
    EXPECT_LT(growth, kMemoryBudget);
  }
}

}  // namespace
