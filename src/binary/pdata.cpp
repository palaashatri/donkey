#include "donkey/binary/pdata.h"

#include "donkey/binary/byte_reader.h"
#include "donkey/core/checked.h"
#include "parsers.h"

namespace donkey {
namespace {

constexpr std::uint64_t kExceptionDirectory = 3;
constexpr std::uint64_t kX64RuntimeFunctionSize = 12;   // Begin, End, UnwindInfo (RVAs)
constexpr std::uint64_t kArm64RuntimeFunctionSize = 8;  // Begin, UnwindData
constexpr std::uint8_t kUnwindChainInfo = 0x4;          // UNW_FLAG_CHAININFO, in the flags bits

bool is_contiguous_rva_range(const BinaryImage& image, std::uint64_t start_rva,
                             std::uint64_t length, std::uint64_t& out_offset) {
  auto first = binary::detail::rva_to_file_offset(image, start_rva);
  if (!first) {
    return false;
  }
  for (std::uint64_t byte = 1; byte < length; ++byte) {
    auto mapped = binary::detail::rva_to_file_offset(image, start_rva + byte);
    if (!mapped || mapped.value() != first.value() + byte) {
      return false;
    }
  }
  out_offset = first.value();
  return true;
}

}  // namespace

Result<PdataReadResult> read_pdata_of_image(const BinaryImage& image,
                                            std::span<const std::byte> file,
                                            std::size_t max_entries) {
  PdataReadResult result;
  if (image.format != BinaryFormat::Pe ||
      (image.architecture != Architecture::X86_64 && image.architecture != Architecture::AArch64)) {
    return result;
  }
  const bool is_arm64 = image.architecture == Architecture::AArch64;
  const std::uint64_t entry_size = is_arm64 ? kArm64RuntimeFunctionSize : kX64RuntimeFunctionSize;
  const ByteReader reader(file);
  auto lfanew = reader.u32(0x3c, Endian::Little);
  if (!lfanew) {
    return lfanew.diagnostic();
  }
  const std::uint64_t optional = std::uint64_t{lfanew.value()} + 4 + 20;  // after "PE\0\0" and COFF
  auto magic = reader.u16(optional, Endian::Little);
  if (!magic) {
    return magic.diagnostic();
  }
  if (magic.value() != 0x20b) {  // PE32+ only: the x64 exception directory has this layout
    return result;
  }
  auto directory_count = reader.u32(optional + 108, Endian::Little);
  if (!directory_count) {
    return directory_count.diagnostic();
  }
  if (directory_count.value() <= kExceptionDirectory) {
    return result;
  }
  const std::uint64_t entry = optional + 112 + kExceptionDirectory * 8;
  auto rva = reader.u32(entry, Endian::Little);
  auto size = reader.u32(entry + 4, Endian::Little);
  if (!rva || !size) {
    return rva ? size.diagnostic() : rva.diagnostic();
  }
  if (rva.value() == 0 || size.value() == 0) {
    return result;
  }
  auto offset = binary::detail::rva_to_file_offset(image, rva.value());
  if (!offset) {
    return offset.diagnostic();
  }
  result.entries = size.value() / entry_size;
  if (result.entries > max_entries) {
    result.entries = max_entries;
    result.truncated = true;
  }
  for (std::size_t i = 0; i < result.entries; ++i) {
    // Each entry is mapped by its own RVA, byte by byte: the directory need not lie in one
    // section's file data, and an entry that is not mapped contiguously is not read from
    // unrelated bytes.
    std::uint64_t entry_rva = 0;
    if (checked::add_overflow(std::uint64_t{rva.value()}, i * entry_size, entry_rva)) {
      ++result.malformed;
      continue;
    }
    std::uint64_t at = 0;
    if (!is_contiguous_rva_range(image, entry_rva, entry_size, at)) {
      ++result.malformed;
      continue;
    }
    if (is_arm64) {
      auto begin = reader.u32(at, Endian::Little);
      auto unwind_data = reader.u32(at + 4, Endian::Little);
      if (!begin || !unwind_data || begin.value() == 0 || (begin.value() & 3U) != 0) {
        ++result.malformed;
        continue;
      }
      const std::uint32_t flag = unwind_data.value() & 3U;
      std::uint64_t fn_size = 0;
      std::uint32_t unwind_rva = 0;
      if (flag == 3) {
        // Link record: upper 30 bits hold the RVA of a parent .pdata record, not FunctionLength.
        ++result.malformed;
        continue;
      }
      if (flag != 0) {
        // Packed ARM64 unwind record: FunctionLength is bits [2..12] in 4-byte instructions.
        const std::uint32_t fn_words = (unwind_data.value() >> 2U) & 0x7FFU;
        if (fn_words == 0) {
          ++result.malformed;
          continue;
        }
        fn_size = std::uint64_t{fn_words} * 4U;
      } else {
        // Unpacked ARM64 unwind record: UnwindData is a 4-byte-aligned RVA to .xdata header.
        unwind_rva = unwind_data.value();
        if (unwind_rva == 0 || (unwind_rva & 3U) != 0) {
          ++result.malformed;
          continue;
        }
        std::uint64_t xdata_at = 0;
        if (!is_contiguous_rva_range(image, unwind_rva, 4, xdata_at)) {
          ++result.malformed;
          continue;
        }
        auto header = reader.u32(xdata_at, Endian::Little);
        if (!header) {
          ++result.malformed;
          continue;
        }
        // Only .xdata Vers 0 (bits 18-19) is defined by the ARM64 PE format.
        if (((header.value() >> 18U) & 3U) != 0) {
          ++result.malformed;
          continue;
        }
        const std::uint32_t fn_words = header.value() & 0x3FFFFU;
        if (fn_words == 0) {
          ++result.malformed;
          continue;
        }
        fn_size = std::uint64_t{fn_words} * 4U;
      }
      std::uint64_t start_va = 0;
      std::uint64_t end_va = 0;
      if (checked::add_overflow(image.image_base, std::uint64_t{begin.value()}, start_va) ||
          checked::add_overflow(start_va, fn_size, end_va)) {
        ++result.malformed;
        continue;
      }
      // Flag 2 describes a packed fragment without a prolog/epilog: keep it in `directory`,
      // but do not add it to `functions` so `analyze()` never seeds it as a function start.
      const bool is_fragment = (flag == 2);
      result.directory.push_back(PdataEntry{start_va, fn_size, unwind_rva, is_fragment});
      if (!is_fragment) {
        result.functions.push_back(PdataFunction{start_va, fn_size});
      }
      continue;
    }
    auto begin = reader.u32(at, Endian::Little);
    auto end = reader.u32(at + 4, Endian::Little);
    auto unwind = reader.u32(at + 8, Endian::Little);
    if (!begin || !end || !unwind) {
      ++result.malformed;
      continue;
    }
    if (begin.value() == 0 || end.value() <= begin.value()) {
      ++result.malformed;
      continue;
    }
    std::uint64_t start_va = 0;
    std::uint64_t end_va = 0;
    if (checked::add_overflow(image.image_base, std::uint64_t{begin.value()}, start_va) ||
        checked::add_overflow(image.image_base, std::uint64_t{end.value()}, end_va)) {
      ++result.malformed;
      continue;
    }
    const std::uint64_t fn_size = end_va - start_va;
    // The first byte of UNWIND_INFO holds the version (low 3 bits) and the flags (high 5 bits).
    auto unwind_offset = binary::detail::rva_to_file_offset(image, unwind.value());
    auto flags = unwind_offset ? reader.u8(unwind_offset.value())
                               : Result<std::uint8_t>(unwind_offset.diagnostic());
    if (!flags) {
      ++result.malformed;
      continue;
    }
    const bool chained = ((flags.value() >> 3U) & kUnwindChainInfo) != 0;
    result.directory.push_back(PdataEntry{start_va, fn_size, unwind.value(), chained});
    if (chained) {
      ++result.chained;
      continue;
    }
    result.functions.push_back(PdataFunction{start_va, fn_size});
  }
  return result;
}

}  // namespace donkey
