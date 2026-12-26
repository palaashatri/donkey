#include "donkey/patch/patch.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/sha256.h"

namespace donkey {

Result<uint64_t> PatchManager::stage_patch(uint64_t file_offset, std::span<const uint8_t> original,
                                           std::span<const uint8_t> replacement,
                                           std::string comment, std::string author,
                                           std::optional<uint64_t> va) {
  if (original.empty()) {
    return Diagnostic::make(Status::InvalidInput, "patch.empty_original",
                            "Patch original bytes cannot be empty", file_offset);
  }

  if (replacement.empty()) {
    return Diagnostic::make(Status::InvalidInput, "patch.empty_replacement",
                            "Patch replacement bytes cannot be empty", file_offset);
  }

  if (original.size() != replacement.size()) {
    return Diagnostic::make(Status::InvalidInput, "patch.size_mismatch",
                            "Original bytes size (" + std::to_string(original.size()) +
                                ") must equal replacement bytes size (" +
                                std::to_string(replacement.size()) + ")",
                            file_offset);
  }

  // Safe overflow check: file_offset + replacement.size()
  if (replacement.size() > std::numeric_limits<uint64_t>::max() - file_offset) {
    return Diagnostic::make(Status::InvalidInput, "patch.offset_overflow",
                            "Patch offset and size cause integer overflow", file_offset);
  }

  // Detect overlapping patches
  const uint64_t patch_start = file_offset;
  const uint64_t patch_end = file_offset + replacement.size();
  for (const auto& existing : history_) {
    if (existing.reverted) {
      continue;
    }
    const uint64_t exist_start = existing.file_offset;
    const uint64_t exist_end = existing.file_offset + existing.replacement_bytes.size();
    if (patch_start < exist_end && exist_start < patch_end) {
      return Diagnostic::make(
          Status::InvalidInput, "patch.overlap",
          "Patch range overlaps with existing patch ID " + std::to_string(existing.id),
          file_offset);
    }
  }

  uint64_t id = next_id_++;
  auto now = std::chrono::duration_cast<std::chrono::seconds>(
                 std::chrono::system_clock::now().time_since_epoch())
                 .count();

  PatchEntry entry{
      .id = id,
      .file_offset = file_offset,
      .virtual_address = va,
      .original_bytes = {original.begin(), original.end()},
      .replacement_bytes = {replacement.begin(), replacement.end()},
      .comment = std::move(comment),
      .author = std::move(author),
      .timestamp = static_cast<uint64_t>(now),
      .applied = false,
      .reverted = false,
  };

  if (!entry.virtual_address && image_) {
    auto va_res = image_->file_offset_to_va(file_offset);
    if (va_res) {
      entry.virtual_address = va_res.value();
    }
  }

  history_.push_back(std::move(entry));
  return id;
}

const PatchEntry* PatchManager::find_patch(uint64_t patch_id) const noexcept {
  for (const auto& p : history_) {
    if (p.id == patch_id) {
      return &p;
    }
  }
  return nullptr;
}

Result<void> PatchManager::apply_patch(uint64_t patch_id, std::span<uint8_t> file_bytes) {
  auto* it = const_cast<PatchEntry*>(find_patch(patch_id));
  if (!it) {
    return Diagnostic::make(Status::InvalidInput, "patch.not_found",
                            "Patch ID " + std::to_string(patch_id) + " not found");
  }

  if (it->applied) {
    return Result<void>{};
  }

  if (it->reverted) {
    return Diagnostic::make(
        Status::InvalidInput, "patch.retired",
        "Patch ID " + std::to_string(patch_id) + " has been reverted and cannot be reapplied",
        it->file_offset);
  }

  // Safe overflow and range check
  if (it->file_offset > file_bytes.size() ||
      it->replacement_bytes.size() > file_bytes.size() - it->file_offset) {
    return Diagnostic::make(Status::InvalidInput, "patch.out_of_bounds",
                            "Patch offset is out of bounds of the file buffer", it->file_offset);
  }

  if (std::memcmp(file_bytes.data() + it->file_offset, it->original_bytes.data(),
                  it->original_bytes.size()) != 0) {
    return Diagnostic::make(Status::InvalidInput, "patch.original_bytes_mismatch",
                            "Original bytes at target offset do not match expected patch bytes",
                            it->file_offset);
  }

  std::memcpy(file_bytes.data() + it->file_offset, it->replacement_bytes.data(),
              it->replacement_bytes.size());
  it->applied = true;

  if (invalidation_callback_) {
    invalidation_callback_(it->file_offset, it->replacement_bytes.size());
  }

  return Result<void>{};
}

Result<void> PatchManager::revert_patch(uint64_t patch_id, std::span<uint8_t> file_bytes) {
  auto* it = const_cast<PatchEntry*>(find_patch(patch_id));
  if (!it) {
    return Diagnostic::make(Status::InvalidInput, "patch.not_found",
                            "Patch ID " + std::to_string(patch_id) + " not found");
  }

  if (!it->applied) {
    return Result<void>{};
  }

  // Safe overflow and range check
  if (it->file_offset > file_bytes.size() ||
      it->replacement_bytes.size() > file_bytes.size() - it->file_offset) {
    return Diagnostic::make(Status::InvalidInput, "patch.out_of_bounds",
                            "Patch offset is out of bounds of the file buffer", it->file_offset);
  }

  if (std::memcmp(file_bytes.data() + it->file_offset, it->replacement_bytes.data(),
                  it->replacement_bytes.size()) != 0) {
    return Diagnostic::make(Status::InvalidInput, "patch.replacement_bytes_mismatch",
                            "Buffer bytes at target offset do not match applied replacement bytes",
                            it->file_offset);
  }

  std::memcpy(file_bytes.data() + it->file_offset, it->original_bytes.data(),
              it->original_bytes.size());
  it->applied = false;
  it->reverted = true;

  if (invalidation_callback_) {
    invalidation_callback_(it->file_offset, it->original_bytes.size());
  }

  return Result<void>{};
}

std::vector<PatchDiff> PatchManager::preview() const {
  std::vector<PatchDiff> diffs;
  for (const auto& p : history_) {
    if (p.applied) {
      diffs.push_back(PatchDiff{
          .file_offset = p.file_offset,
          .virtual_address = p.virtual_address,
          .before_bytes = p.original_bytes,
          .after_bytes = p.replacement_bytes,
          .comment = p.comment,
      });
    }
  }
  return diffs;
}

static uint16_t read_u16_le(std::span<const uint8_t> bytes, size_t offset) noexcept {
  return static_cast<uint16_t>(bytes[offset]) |
         static_cast<uint16_t>(static_cast<uint16_t>(bytes[offset + 1]) << 8U);
}

static uint32_t read_u32_le(std::span<const uint8_t> bytes, size_t offset) noexcept {
  return static_cast<uint32_t>(bytes[offset]) | (static_cast<uint32_t>(bytes[offset + 1]) << 8U) |
         (static_cast<uint32_t>(bytes[offset + 2]) << 16U) |
         (static_cast<uint32_t>(bytes[offset + 3]) << 24U);
}

static uint32_t read_u32_be(std::span<const uint8_t> bytes, size_t offset) noexcept {
  return (static_cast<uint32_t>(bytes[offset]) << 24U) |
         (static_cast<uint32_t>(bytes[offset + 1]) << 16U) |
         (static_cast<uint32_t>(bytes[offset + 2]) << 8U) |
         static_cast<uint32_t>(bytes[offset + 3]);
}

static uint32_t read_u32_endian(std::span<const uint8_t> bytes, size_t offset,
                                bool big_endian) noexcept {
  return big_endian ? read_u32_be(bytes, offset) : read_u32_le(bytes, offset);
}

static bool detect_macho_code_signature(std::span<const uint8_t> bytes) {
  if (bytes.size() < 32) return false;
  const uint32_t magic_le = read_u32_le(bytes, 0);
  bool is_64 = false;
  bool big_endian = false;
  if (magic_le == 0xfeedfacfU) {
    is_64 = true;
  } else if (magic_le == 0xfeedfaceU) {
    is_64 = false;
  } else if (magic_le == 0xcffaedfeU) {
    is_64 = true;
    big_endian = true;
  } else if (magic_le == 0xcefaedfeU) {
    is_64 = false;
    big_endian = true;
  } else {
    return false;
  }

  const size_t header_size = is_64 ? 32 : 28;
  if (bytes.size() < header_size) return false;

  const uint32_t ncmds = read_u32_endian(bytes, 16, big_endian);
  size_t offset = header_size;
  for (uint32_t i = 0; i < ncmds; ++i) {
    if (offset > bytes.size() || bytes.size() - offset < 8) break;
    const uint32_t cmd = read_u32_endian(bytes, offset, big_endian);
    const uint32_t cmdsize = read_u32_endian(bytes, offset + 4, big_endian);
    if (cmdsize < 8) break;
    if (cmd == 0x1dU) {  // LC_CODE_SIGNATURE
      return true;
    }
    const size_t cmdsize_st = static_cast<size_t>(cmdsize);
    if (bytes.size() - offset < cmdsize_st) break;
    offset += cmdsize_st;
  }
  return false;
}

static bool detect_pe_signature(std::span<const uint8_t> bytes) {
  if (bytes.size() < 64) return false;
  if (bytes[0] != 'M' || bytes[1] != 'Z') return false;

  const size_t pe_offset = static_cast<size_t>(read_u32_le(bytes, 0x3c));
  // Use subtraction-based bounds guards before every access.
  if (pe_offset > bytes.size() || bytes.size() - pe_offset < 24) return false;
  if (std::memcmp(bytes.data() + pe_offset, "PE\0\0", 4) != 0) return false;

  const uint16_t size_of_opt = read_u16_le(bytes, pe_offset + 20);
  const size_t opt_offset = pe_offset + 24;
  if (opt_offset > bytes.size() || bytes.size() - opt_offset < 2) return false;

  const uint16_t magic = read_u16_le(bytes, opt_offset);
  if (magic != 0x10bU && magic != 0x20bU) return false;
  const bool pe32plus = (magic == 0x20bU);

  const size_t num_rva_offset_within_opt = pe32plus ? 108 : 92;
  const size_t dir_base_offset = pe32plus ? 112 : 96;
  const size_t cert_entry_offset = 4 * 8;  // Entry 4: IMAGE_DIRECTORY_ENTRY_SECURITY
  const size_t sec_dir_offset_within_opt = dir_base_offset + cert_entry_offset;

  if (size_of_opt < sec_dir_offset_within_opt + 8) return false;
  if (bytes.size() - opt_offset < sec_dir_offset_within_opt + 8) return false;

  const uint32_t num_rva_and_sizes = read_u32_le(bytes, opt_offset + num_rva_offset_within_opt);
  if (num_rva_and_sizes <= 4U) return false;

  const uint32_t sec_size = read_u32_le(bytes, opt_offset + sec_dir_offset_within_opt + 4);
  return sec_size > 0;
}

Result<ExportResult> PatchManager::export_patched_binary(const std::string& source_path,
                                                         const std::string& destination_path,
                                                         bool force_overwrite) const {
  std::error_code ec_src;
  std::error_code ec_dst;
  const auto src_canon = std::filesystem::weakly_canonical(source_path, ec_src);
  const auto dst_canon = std::filesystem::weakly_canonical(destination_path, ec_dst);
  const bool same_path =
      source_path == destination_path || ec_src || ec_dst || src_canon == dst_canon;

  if (!force_overwrite && same_path) {
    return Diagnostic::make(Status::InvalidInput, "patch.refuse_overwrite_source",
                            (ec_src || ec_dst)
                                ? "ExportPatchedBinary cannot verify source and destination are "
                                  "distinct without force_overwrite = true"
                                : "ExportPatchedBinary refuses to overwrite source binary without "
                                  "force_overwrite = true");
  }

  std::error_code ec_type;
  const auto src_status = std::filesystem::status(source_path, ec_type);
  if (!ec_type && std::filesystem::is_directory(src_status)) {
    return Diagnostic::make(Status::InternalError, "patch.source_read_failed",
                            "Source path is a directory: " + source_path);
  }

  constexpr std::uint64_t kMaxPatchFileBytes = 1ULL << 31;
  std::error_code ec_size;
  const std::uint64_t file_bytes = std::filesystem::file_size(source_path, ec_size);
  if (!ec_size && file_bytes > kMaxPatchFileBytes) {
    return Diagnostic::make(Status::ResourceLimit, "patch.source_too_large",
                            "Source binary exceeds maximum patchable file size");
  }

  std::ifstream in(source_path, std::ios::binary);
  if (!in.is_open()) {
    return Diagnostic::make(Status::InvalidInput, "patch.source_open_failed",
                            "Failed to open source binary: " + source_path);
  }

  std::vector<uint8_t> buffer;
  if (!ec_size && file_bytes > 0) {
    constexpr std::uint64_t kMaxInitialReserve = 64ULL << 20;
    buffer.reserve(static_cast<std::size_t>(std::min(file_bytes, kMaxInitialReserve)));
  }
  std::array<char, 65536> chunk{};
  while (true) {
    in.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
    const std::streamsize got = in.gcount();
    if (in.bad()) {
      return Diagnostic::make(Status::InternalError, "patch.source_read_failed",
                              "Failed while reading source binary: " + source_path);
    }
    if (got > 0) {
      if (static_cast<std::uint64_t>(got) > kMaxPatchFileBytes - buffer.size()) {
        return Diagnostic::make(Status::ResourceLimit, "patch.source_too_large",
                                "Source binary exceeds maximum patchable file size");
      }
      const auto* bytes = reinterpret_cast<const uint8_t*>(chunk.data());
      buffer.insert(buffer.end(), bytes, bytes + got);
    }
    if (in.eof() || got == 0) {
      break;
    }
  }
  in.close();

  bool signature_invalidated = false;
  std::vector<std::string> warnings;
  if (detect_macho_code_signature(buffer)) {
    signature_invalidated = true;
    warnings.push_back(
        "Binary contains Mach-O LC_CODE_SIGNATURE; patching invalidates the existing signature.");
  } else if (detect_pe_signature(buffer)) {
    signature_invalidated = true;
    warnings.push_back(
        "Binary contains PE Certificate Directory; patching invalidates the existing signature.");
  }

  // Validate and apply all patches marked applied
  for (const auto& p : history_) {
    if (!p.applied) continue;

    if (p.file_offset > buffer.size() || p.original_bytes.size() > buffer.size() - p.file_offset ||
        p.replacement_bytes.size() > buffer.size() - p.file_offset) {
      return Diagnostic::make(Status::InternalError, "patch.export_out_of_bounds",
                              "Patch is out of bounds for source binary size", p.file_offset);
    }

    if (!p.original_bytes.empty()) {
      if (std::memcmp(buffer.data() + p.file_offset, p.original_bytes.data(),
                      p.original_bytes.size()) != 0) {
        return Diagnostic::make(Status::InternalError, "patch.original_bytes_mismatch",
                                "Original bytes in source binary do not match expected patch bytes",
                                p.file_offset);
      }
    }

    std::memcpy(buffer.data() + p.file_offset, p.replacement_bytes.data(),
                p.replacement_bytes.size());
  }

  std::string sha256 = Sha256::hex(std::as_bytes(std::span(buffer)));

  // Write to a temporary file with the source's permissions, then rename it
  // into place so the destination is never partially written. Avoid reusing
  // source_path or an existing file as the temporary path.
  std::string temp_dest;
  for (int attempt = 0; attempt < 64; ++attempt) {
    const std::string candidate = attempt == 0
                                      ? destination_path + ".tmp"
                                      : destination_path + ".donkey-tmp-" + std::to_string(attempt);
    if (candidate == source_path) {
      continue;
    }
    std::error_code ec_tmp;
    const auto tmp_canon = std::filesystem::weakly_canonical(candidate, ec_tmp);
    if (ec_tmp || ec_src || tmp_canon == src_canon) {
      continue;
    }
    std::error_code ec_exists;
    const bool exists = std::filesystem::exists(candidate, ec_exists);
    if (!ec_exists && !exists) {
      temp_dest = candidate;
      break;
    }
  }
  if (temp_dest.empty()) {
    return Diagnostic::make(
        Status::InternalError, "patch.dest_open_failed",
        "Failed to choose a non-colliding temporary output file for: " + destination_path);
  }
  auto discard_temp = [&]() {
    std::error_code ignored;
    std::filesystem::remove(temp_dest, ignored);
  };
  {
    std::ofstream out(temp_dest, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
      return Diagnostic::make(Status::InternalError, "patch.dest_open_failed",
                              "Failed to create temporary output file: " + temp_dest);
    }
    out.write(reinterpret_cast<const char*>(buffer.data()),
              static_cast<std::streamsize>(buffer.size()));
    out.flush();
    if (!out.good()) {
      out.close();
      discard_temp();
      return Diagnostic::make(Status::InternalError, "patch.write_failed",
                              "Failed to write patched bytes to temporary output file");
    }
  }

  std::error_code ec;
  auto perms = std::filesystem::status(source_path, ec).permissions();
  if (!ec) {
    std::filesystem::permissions(temp_dest, perms, ec);
  }

  ec.clear();
  std::filesystem::rename(temp_dest, destination_path, ec);
  if (ec) {
    discard_temp();
    return Diagnostic::make(Status::InternalError, "patch.rename_failed",
                            "Failed to rename temporary file to destination: " + ec.message());
  }

  return ExportResult{
      .path = destination_path,
      .sha256 = std::move(sha256),
      .bytes_written = buffer.size(),
      .signature_invalidated = signature_invalidated,
      .warnings = std::move(warnings),
  };
}

namespace {

constexpr size_t kMaxAssembleInputBytes = 4096;
constexpr size_t kMaxAssembleOutputBytes = 4096;
constexpr size_t kMaxAssembleInstructions = 128;

std::string_view trim_sv(std::string_view sv) noexcept {
  while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front())) != 0) {
    sv.remove_prefix(1);
  }
  while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back())) != 0) {
    sv.remove_suffix(1);
  }
  return sv;
}

std::string to_lower_ascii(std::string_view sv) {
  std::string out;
  out.reserve(sv.size());
  for (char c : sv) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  return out;
}

Diagnostic asm_error(Status status, const char* code, std::string message, uint64_t address) {
  return Diagnostic::make(status, code, std::move(message), address);
}

struct ParsedInt {
  bool negative = false;
  uint64_t magnitude =
      0;  ///< Exact magnitude (0..UINT64_MAX) when !negative; (0..2^63) when negative.

  [[nodiscard]] bool fits_signed_i64(int64_t& out) const noexcept {
    constexpr uint64_t kMaxPos = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
    if (!negative) {
      if (magnitude > kMaxPos) return false;
      out = static_cast<int64_t>(magnitude);
      return true;
    }
    if (magnitude > kMaxPos + 1ULL) return false;
    if (magnitude == kMaxPos + 1ULL) {
      out = std::numeric_limits<int64_t>::min();
    } else {
      out = -static_cast<int64_t>(magnitude);
    }
    return true;
  }

  [[nodiscard]] bool fits_signed_range(int64_t lo, int64_t hi, int64_t& out) const noexcept {
    if (!fits_signed_i64(out)) return false;
    return out >= lo && out <= hi;
  }

  [[nodiscard]] bool fits_unsigned_max(uint64_t hi, uint64_t& out) const noexcept {
    if (negative) return false;
    if (magnitude > hi) return false;
    out = magnitude;
    return true;
  }

  [[nodiscard]] bool as_u64_bits(uint64_t& out) const noexcept {
    if (!negative) {
      out = magnitude;
      return true;
    }
    int64_t s = 0;
    if (!fits_signed_i64(s)) return false;
    out = static_cast<uint64_t>(s);
    return true;
  }

  [[nodiscard]] bool fits_i8(int8_t& out) const noexcept {
    int64_t v = 0;
    if (!fits_signed_range(-128, 127, v)) return false;
    out = static_cast<int8_t>(v);
    return true;
  }

  [[nodiscard]] bool fits_i32(int32_t& out) const noexcept {
    int64_t v = 0;
    if (!fits_signed_range(std::numeric_limits<int32_t>::min(), std::numeric_limits<int32_t>::max(),
                           v)) {
      return false;
    }
    out = static_cast<int32_t>(v);
    return true;
  }
};

bool parse_int_literal(std::string_view text, bool allow_hash, ParsedInt& out) noexcept {
  text = trim_sv(text);
  if (allow_hash && !text.empty() && text.front() == '#') {
    text.remove_prefix(1);
    text = trim_sv(text);
  }
  if (text.empty()) return false;

  bool negative = false;
  if (text.front() == '-') {
    negative = true;
    text.remove_prefix(1);
  } else if (text.front() == '+') {
    text.remove_prefix(1);
  }
  if (text.empty()) return false;

  uint64_t base = 10;
  if (text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    text.remove_prefix(2);
  }
  if (text.empty()) return false;

  uint64_t mag = 0;
  for (char c : text) {
    uint64_t digit = 0;
    if (c >= '0' && c <= '9') {
      digit = static_cast<uint64_t>(c - '0');
    } else if (base == 16 && c >= 'a' && c <= 'f') {
      digit = static_cast<uint64_t>(10 + (c - 'a'));
    } else if (base == 16 && c >= 'A' && c <= 'F') {
      digit = static_cast<uint64_t>(10 + (c - 'A'));
    } else {
      return false;
    }
    if (mag > (std::numeric_limits<uint64_t>::max() - digit) / base) {
      return false;
    }
    mag = mag * base + digit;
  }
  constexpr uint64_t kMaxNegMag = static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1ULL;
  if (negative && mag > kMaxNegMag) return false;
  if (negative && mag == 0) negative = false;
  out = ParsedInt{.negative = negative, .magnitude = mag};
  return true;
}

bool compute_signed_delta(uint64_t target, uint64_t base, int64_t& out) noexcept {
  constexpr uint64_t kMaxPos = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
  if (target >= base) {
    const uint64_t diff = target - base;
    if (diff > kMaxPos) return false;
    out = static_cast<int64_t>(diff);
    return true;
  }
  const uint64_t diff = base - target;
  if (diff > kMaxPos + 1ULL) return false;
  if (diff == kMaxPos + 1ULL) {
    out = std::numeric_limits<int64_t>::min();
  } else {
    out = -static_cast<int64_t>(diff);
  }
  return true;
}

void emit_u16_le(std::vector<uint8_t>& out, uint16_t v) {
  out.push_back(static_cast<uint8_t>(v & 0xFFU));
  out.push_back(static_cast<uint8_t>((v >> 8U) & 0xFFU));
}

void emit_u32_le(std::vector<uint8_t>& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>(v & 0xFFU));
  out.push_back(static_cast<uint8_t>((v >> 8U) & 0xFFU));
  out.push_back(static_cast<uint8_t>((v >> 16U) & 0xFFU));
  out.push_back(static_cast<uint8_t>((v >> 24U) & 0xFFU));
}

void emit_u64_le(std::vector<uint8_t>& out, uint64_t v) {
  for (unsigned shift = 0; shift < 64; shift += 8) {
    out.push_back(static_cast<uint8_t>((v >> shift) & 0xFFU));
  }
}

uint8_t modrm(uint8_t mod, uint8_t reg, uint8_t rm) noexcept {
  return static_cast<uint8_t>(((mod & 3U) << 6U) | ((reg & 7U) << 3U) | (rm & 7U));
}

std::vector<std::string_view> split_operands(std::string_view rest, bool& bad_syntax) {
  bad_syntax = false;
  std::vector<std::string_view> ops;
  rest = trim_sv(rest);
  if (rest.empty()) return ops;

  int bracket_depth = 0;
  size_t start = 0;
  for (size_t i = 0; i < rest.size(); ++i) {
    const char c = rest[i];
    if (c == '[') {
      ++bracket_depth;
    } else if (c == ']') {
      --bracket_depth;
      if (bracket_depth < 0) {
        bad_syntax = true;
        return {};
      }
    } else if (c == ',' && bracket_depth == 0) {
      std::string_view piece = trim_sv(rest.substr(start, i - start));
      if (piece.empty()) {
        bad_syntax = true;
        return {};
      }
      ops.push_back(piece);
      start = i + 1;
    }
  }
  if (bracket_depth != 0) {
    bad_syntax = true;
    return {};
  }
  std::string_view tail = trim_sv(rest.substr(start));
  if (tail.empty()) {
    bad_syntax = true;
    return {};
  }
  ops.push_back(tail);
  return ops;
}

bool split_mnemonic(std::string_view line, std::string& mnemonic, std::string_view& rest) {
  line = trim_sv(line);
  if (line.empty()) return false;
  size_t i = 0;
  while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i])) == 0) {
    ++i;
  }
  mnemonic = to_lower_ascii(line.substr(0, i));
  rest = trim_sv(line.substr(i));
  return true;
}

// ---- x86 / x86-64 assembler ----

struct X86Reg {
  uint8_t code = 0;
  uint8_t bits = 0;
  bool is_rip = false;
};

std::optional<X86Reg> parse_x86_reg(std::string_view text, bool is_64) {
  const std::string lower = to_lower_ascii(trim_sv(text));
  if (lower == "rip") {
    if (!is_64) return std::nullopt;
    return X86Reg{.code = 0, .bits = 64, .is_rip = true};
  }
  static constexpr std::array<const char*, 16> kRegs64 = {
      "rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi",
      "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15",
  };
  static constexpr std::array<const char*, 16> kRegs32 = {
      "eax", "ecx", "edx",  "ebx",  "esp",  "ebp",  "esi",  "edi",
      "r8d", "r9d", "r10d", "r11d", "r12d", "r13d", "r14d", "r15d",
  };
  for (size_t i = 0; i < 16; ++i) {
    if (lower == kRegs64[i]) {
      if (!is_64) return std::nullopt;
      return X86Reg{.code = static_cast<uint8_t>(i), .bits = 64, .is_rip = false};
    }
    if (lower == kRegs32[i]) {
      if (!is_64 && i >= 8) return std::nullopt;
      return X86Reg{.code = static_cast<uint8_t>(i), .bits = 32, .is_rip = false};
    }
  }
  return std::nullopt;
}

std::optional<uint8_t> parse_x86_cc(std::string_view mnemonic) {
  if (mnemonic == "jo") return 0x0U;
  if (mnemonic == "jno") return 0x1U;
  if (mnemonic == "jb" || mnemonic == "jc" || mnemonic == "jnae") return 0x2U;
  if (mnemonic == "jae" || mnemonic == "jnb" || mnemonic == "jnc") return 0x3U;
  if (mnemonic == "je" || mnemonic == "jz") return 0x4U;
  if (mnemonic == "jne" || mnemonic == "jnz") return 0x5U;
  if (mnemonic == "jbe" || mnemonic == "jna") return 0x6U;
  if (mnemonic == "ja" || mnemonic == "jnbe") return 0x7U;
  if (mnemonic == "js") return 0x8U;
  if (mnemonic == "jns") return 0x9U;
  if (mnemonic == "jp" || mnemonic == "jpe") return 0xAU;
  if (mnemonic == "jnp" || mnemonic == "jpo") return 0xBU;
  if (mnemonic == "jl" || mnemonic == "jnge") return 0xCU;
  if (mnemonic == "jge" || mnemonic == "jnl") return 0xDU;
  if (mnemonic == "jle" || mnemonic == "jng") return 0xEU;
  if (mnemonic == "jg" || mnemonic == "jnle") return 0xFU;
  return std::nullopt;
}

struct X86Mem {
  X86Reg base{};
  int32_t disp = 0;
  uint8_t size_bits = 0;  ///< 0 when unspecified, else 32 or 64.
};

Result<X86Mem> parse_x86_mem(std::string_view text, bool is_64, uint64_t address) {
  std::string lower = to_lower_ascii(trim_sv(text));
  uint8_t size_bits = 0;
  if (lower.starts_with("qword ptr ")) {
    if (!is_64) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "qword ptr is not valid on x86-32", address);
    }
    size_bits = 64;
    lower.erase(0, 10);
  } else if (lower.starts_with("dword ptr ")) {
    size_bits = 32;
    lower.erase(0, 10);
  } else if (lower.starts_with("byte ptr ") || lower.starts_with("word ptr ")) {
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "only dword ptr and qword ptr memory operands are supported", address);
  }
  const std::string_view trimmed = trim_sv(lower);
  if (trimmed.size() < 3 || trimmed.front() != '[' || trimmed.back() != ']') {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid", "malformed x86 memory operand",
                     address);
  }
  const std::string_view inner = trim_sv(trimmed.substr(1, trimmed.size() - 2));
  if (inner.empty() || inner.find('*') != std::string_view::npos) {
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "indexed or empty memory operands are not supported", address);
  }

  size_t sep = std::string_view::npos;
  bool subtract = false;
  for (size_t i = 0; i < inner.size(); ++i) {
    if (inner[i] == '+' || inner[i] == '-') {
      sep = i;
      subtract = (inner[i] == '-');
      break;
    }
  }
  const std::string_view base_sv =
      sep == std::string_view::npos ? inner : trim_sv(inner.substr(0, sep));
  const auto base = parse_x86_reg(base_sv, is_64);
  if (!base.has_value()) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "invalid base register in memory operand", address);
  }
  const uint8_t expected_base_bits = is_64 ? 64 : 32;
  if (base->bits != expected_base_bits) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "memory base register width does not match architecture mode", address);
  }

  int32_t disp = 0;
  if (sep != std::string_view::npos) {
    const std::string_view disp_sv = trim_sv(inner.substr(sep + 1));
    ParsedInt parsed;
    if (!parse_int_literal(disp_sv, false, parsed)) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "invalid displacement in memory operand", address);
    }
    if (parsed.negative) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "invalid double sign in memory displacement", address);
    }
    if (subtract) {
      parsed.negative = (parsed.magnitude != 0);
    }
    if (!parsed.fits_i32(disp)) {
      return asm_error(Status::InvalidInput, "patch.assemble_range",
                       "memory displacement exceeds 32-bit signed range", address);
    }
  }
  return X86Mem{.base = *base, .disp = disp, .size_bits = size_bits};
}

void emit_x86_mem_modrm(std::vector<uint8_t>& out, uint8_t reg_low, const X86Mem& mem) {
  if (mem.base.is_rip) {
    out.push_back(modrm(0, reg_low, 5));
    emit_u32_le(out, static_cast<uint32_t>(mem.disp));
    return;
  }
  const uint8_t base_low = static_cast<uint8_t>(mem.base.code & 7U);
  uint8_t mod = 0;
  if (mem.disp == 0 && base_low != 5) {
    mod = 0;
  } else if (mem.disp >= -128 && mem.disp <= 127) {
    mod = 1;
  } else {
    mod = 2;
  }
  out.push_back(modrm(mod, reg_low, base_low));
  if (base_low == 4) {
    out.push_back(0x24U);
  }
  if (mod == 1) {
    out.push_back(static_cast<uint8_t>(static_cast<int8_t>(mem.disp)));
  } else if (mod == 2) {
    emit_u32_le(out, static_cast<uint32_t>(mem.disp));
  }
}

void maybe_emit_rex(std::vector<uint8_t>& out, bool w, bool r, bool b) {
  const uint8_t rex =
      static_cast<uint8_t>(0x40U | (w ? 0x08U : 0U) | (r ? 0x04U : 0U) | (b ? 0x01U : 0U));
  if (rex != 0x40U) {
    out.push_back(rex);
  }
}

Result<std::vector<uint8_t>> assemble_x86_one(std::string_view line, bool is_64, uint64_t address) {
  std::string mnemonic;
  std::string_view rest;
  if (!split_mnemonic(line, mnemonic, rest)) {
    return asm_error(Status::InvalidInput, "patch.assemble_empty", "empty instruction", address);
  }
  bool bad_syntax = false;
  const std::vector<std::string_view> ops = split_operands(rest, bad_syntax);
  if (bad_syntax) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "malformed operand syntax in '" + mnemonic + "'", address);
  }

  std::vector<uint8_t> out;
  const auto check_x86_target = [&](uint64_t target) -> Result<void> {
    if (!is_64 && (address > 0xFFFFFFFFULL || target > 0xFFFFFFFFULL)) {
      return asm_error(Status::InvalidInput, "patch.assemble_range",
                       "branch target or address exceeds 32-bit x86 range", address);
    }
    return Result<void>{};
  };

  // Fixed zero-operand instructions.
  if (ops.empty()) {
    if (mnemonic == "nop") return std::vector<uint8_t>{0x90U};
    if (mnemonic == "ret") return std::vector<uint8_t>{0xC3U};
    if (mnemonic == "int3") return std::vector<uint8_t>{0xCCU};
    if (mnemonic == "ud2") return std::vector<uint8_t>{0x0FU, 0x0BU};
    if (mnemonic == "leave") return std::vector<uint8_t>{0xC9U};
    if (mnemonic == "hlt") return std::vector<uint8_t>{0xF4U};
    if (mnemonic == "cdq") return std::vector<uint8_t>{0x99U};
    if (mnemonic == "cld") return std::vector<uint8_t>{0xFCU};
    if (mnemonic == "std") return std::vector<uint8_t>{0xFDU};
    if (mnemonic == "clc") return std::vector<uint8_t>{0xF8U};
    if (mnemonic == "stc") return std::vector<uint8_t>{0xF9U};
    if (mnemonic == "cqo") {
      if (!is_64) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "cqo is only valid in x86-64 mode", address);
      }
      return std::vector<uint8_t>{0x48U, 0x99U};
    }
    if (mnemonic == "syscall") {
      if (!is_64) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "syscall is only valid in x86-64 mode", address);
      }
      return std::vector<uint8_t>{0x0FU, 0x05U};
    }
    if (mnemonic == "endbr64") {
      if (!is_64) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "endbr64 is only valid in x86-64 mode", address);
      }
      return std::vector<uint8_t>{0xF3U, 0x0FU, 0x1EU, 0xFAU};
    }
    if (mnemonic == "endbr32") {
      if (is_64) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "endbr32 is only valid in x86-32 mode", address);
      }
      return std::vector<uint8_t>{0xF3U, 0x0FU, 0x1EU, 0xFBU};
    }
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "unsupported instruction '" + mnemonic + "'", address);
  }

  // Single-operand instructions.
  if (ops.size() == 1) {
    if (mnemonic == "ret") {
      ParsedInt imm;
      uint64_t val = 0;
      if (!parse_int_literal(ops[0], false, imm) || !imm.fits_unsigned_max(0xFFFFULL, val)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "ret immediate must be in 0..0xffff", address);
      }
      out.push_back(0xC2U);
      emit_u16_le(out, static_cast<uint16_t>(val));
      return out;
    }
    if (mnemonic == "jmp" || mnemonic == "call") {
      if (const auto reg = parse_x86_reg(ops[0], is_64)) {
        if (reg->is_rip || reg->bits != (is_64 ? 64 : 32)) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           "indirect " + mnemonic + " requires a full-width GPR", address);
        }
        maybe_emit_rex(out, false, false, reg->code >= 8);
        out.push_back(0xFFU);
        out.push_back(modrm(3, mnemonic == "call" ? 2U : 4U, static_cast<uint8_t>(reg->code & 7U)));
        return out;
      }
      ParsedInt target_lit;
      uint64_t target = 0;
      if (!parse_int_literal(ops[0], false, target_lit) ||
          !target_lit.fits_unsigned_max(std::numeric_limits<uint64_t>::max(), target)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid target for " + mnemonic, address);
      }
      if (auto ok = check_x86_target(target); !ok) return ok.diagnostic();
      if (mnemonic == "jmp" && address <= std::numeric_limits<uint64_t>::max() - 2ULL) {
        int64_t d8 = 0;
        if (compute_signed_delta(target, address + 2ULL, d8) && d8 >= -128 && d8 <= 127) {
          out.push_back(0xEBU);
          out.push_back(static_cast<uint8_t>(static_cast<int8_t>(d8)));
          return out;
        }
      }
      if (address > std::numeric_limits<uint64_t>::max() - 5ULL) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "branch instruction wraps past address space", address);
      }
      int64_t d32 = 0;
      if (!compute_signed_delta(target, address + 5ULL, d32) ||
          d32 < std::numeric_limits<int32_t>::min() || d32 > std::numeric_limits<int32_t>::max()) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target is out of 32-bit relative range", address);
      }
      out.push_back(mnemonic == "call" ? 0xE8U : 0xE9U);
      emit_u32_le(out, static_cast<uint32_t>(static_cast<int32_t>(d32)));
      return out;
    }
    if (const auto cc = parse_x86_cc(mnemonic)) {
      ParsedInt target_lit;
      uint64_t target = 0;
      if (!parse_int_literal(ops[0], false, target_lit) ||
          !target_lit.fits_unsigned_max(std::numeric_limits<uint64_t>::max(), target)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid target for " + mnemonic, address);
      }
      if (auto ok = check_x86_target(target); !ok) return ok.diagnostic();
      if (address <= std::numeric_limits<uint64_t>::max() - 2ULL) {
        int64_t d8 = 0;
        if (compute_signed_delta(target, address + 2ULL, d8) && d8 >= -128 && d8 <= 127) {
          out.push_back(static_cast<uint8_t>(0x70U | *cc));
          out.push_back(static_cast<uint8_t>(static_cast<int8_t>(d8)));
          return out;
        }
      }
      if (address > std::numeric_limits<uint64_t>::max() - 6ULL) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "branch instruction wraps past address space", address);
      }
      int64_t d32 = 0;
      if (!compute_signed_delta(target, address + 6ULL, d32) ||
          d32 < std::numeric_limits<int32_t>::min() || d32 > std::numeric_limits<int32_t>::max()) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target is out of 32-bit relative range", address);
      }
      out.push_back(0x0FU);
      out.push_back(static_cast<uint8_t>(0x80U | *cc));
      emit_u32_le(out, static_cast<uint32_t>(static_cast<int32_t>(d32)));
      return out;
    }
    if (mnemonic == "push" || mnemonic == "pop") {
      if (const auto reg = parse_x86_reg(ops[0], is_64)) {
        if (reg->is_rip || reg->bits != (is_64 ? 64 : 32)) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           mnemonic + " requires a full-width GPR", address);
        }
        maybe_emit_rex(out, false, false, reg->code >= 8);
        out.push_back(
            static_cast<uint8_t>((mnemonic == "push" ? 0x50U : 0x58U) + (reg->code & 7U)));
        return out;
      }
      if (mnemonic == "push") {
        ParsedInt imm;
        if (!parse_int_literal(ops[0], false, imm)) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid", "invalid push immediate",
                           address);
        }
        int8_t i8 = 0;
        if (imm.fits_i8(i8)) {
          out.push_back(0x6AU);
          out.push_back(static_cast<uint8_t>(i8));
          return out;
        }
        int32_t i32 = 0;
        if (imm.fits_i32(i32)) {
          out.push_back(0x68U);
          emit_u32_le(out, static_cast<uint32_t>(i32));
          return out;
        }
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "push immediate exceeds 32-bit signed range", address);
      }
      return asm_error(Status::InvalidInput, "patch.assemble_invalid", "invalid operand for pop",
                       address);
    }
    if (mnemonic == "inc" || mnemonic == "dec" || mnemonic == "not" || mnemonic == "neg") {
      const auto reg = parse_x86_reg(ops[0], is_64);
      if (!reg || reg->is_rip) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         mnemonic + " requires a GPR", address);
      }
      maybe_emit_rex(out, reg->bits == 64, false, reg->code >= 8);
      if (mnemonic == "inc" || mnemonic == "dec") {
        out.push_back(0xFFU);
        out.push_back(modrm(3, mnemonic == "inc" ? 0U : 1U, static_cast<uint8_t>(reg->code & 7U)));
      } else {
        out.push_back(0xF7U);
        out.push_back(modrm(3, mnemonic == "not" ? 2U : 3U, static_cast<uint8_t>(reg->code & 7U)));
      }
      return out;
    }
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "unsupported instruction '" + mnemonic + "'", address);
  }

  // Two-operand instructions.
  if (ops.size() == 2) {
    const auto dst_reg = parse_x86_reg(ops[0], is_64);
    const auto src_reg = parse_x86_reg(ops[1], is_64);
    if (dst_reg && dst_reg->is_rip) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "rip cannot be a destination register", address);
    }
    if (src_reg && src_reg->is_rip) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "rip must appear inside brackets", address);
    }

    // Memory forms for mov and lea.
    if (mnemonic == "mov" || mnemonic == "lea") {
      if (ops[1].find('[') != std::string_view::npos) {
        if (!dst_reg) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           mnemonic + " memory load requires a GPR destination", address);
        }
        auto mem = parse_x86_mem(ops[1], is_64, address);
        if (!mem) return mem.diagnostic();
        if (mem.value().size_bits != 0 && mem.value().size_bits != dst_reg->bits) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           "memory operand size prefix does not match destination register width",
                           address);
        }
        const bool rex_b = !mem.value().base.is_rip && mem.value().base.code >= 8;
        maybe_emit_rex(out, dst_reg->bits == 64, dst_reg->code >= 8, rex_b);
        out.push_back(mnemonic == "lea" ? 0x8DU : 0x8BU);
        emit_x86_mem_modrm(out, static_cast<uint8_t>(dst_reg->code & 7U), mem.value());
        return out;
      }
      if (ops[0].find('[') != std::string_view::npos) {
        if (mnemonic == "lea" || !src_reg) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           "invalid memory destination form for " + mnemonic, address);
        }
        auto mem = parse_x86_mem(ops[0], is_64, address);
        if (!mem) return mem.diagnostic();
        if (mem.value().size_bits != 0 && mem.value().size_bits != src_reg->bits) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           "memory operand size prefix does not match source register width",
                           address);
        }
        const bool rex_b = !mem.value().base.is_rip && mem.value().base.code >= 8;
        maybe_emit_rex(out, src_reg->bits == 64, src_reg->code >= 8, rex_b);
        out.push_back(0x89U);
        emit_x86_mem_modrm(out, static_cast<uint8_t>(src_reg->code & 7U), mem.value());
        return out;
      }
    }

    if (!dst_reg) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "unsupported destination operand for '" + mnemonic + "'", address);
    }

    // Reg-reg binary ops.
    if (src_reg) {
      if (dst_reg->bits != src_reg->bits) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "register width mismatch in '" + mnemonic + "'", address);
      }
      std::optional<uint8_t> opcode;
      if (mnemonic == "mov")
        opcode = 0x89U;
      else if (mnemonic == "add")
        opcode = 0x01U;
      else if (mnemonic == "or")
        opcode = 0x09U;
      else if (mnemonic == "and")
        opcode = 0x21U;
      else if (mnemonic == "sub")
        opcode = 0x29U;
      else if (mnemonic == "xor")
        opcode = 0x31U;
      else if (mnemonic == "cmp")
        opcode = 0x39U;
      else if (mnemonic == "test")
        opcode = 0x85U;
      if (!opcode) {
        return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                         "unsupported instruction '" + mnemonic + "'", address);
      }
      maybe_emit_rex(out, dst_reg->bits == 64, src_reg->code >= 8, dst_reg->code >= 8);
      out.push_back(*opcode);
      out.push_back(modrm(3, static_cast<uint8_t>(src_reg->code & 7U),
                          static_cast<uint8_t>(dst_reg->code & 7U)));
      return out;
    }

    // Reg-imm ops.
    ParsedInt imm;
    if (!parse_int_literal(ops[1], false, imm)) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "invalid immediate operand for '" + mnemonic + "'", address);
    }
    if (mnemonic == "mov") {
      if (dst_reg->bits == 32) {
        int32_t s32 = 0;
        uint64_t u32 = 0;
        uint32_t encoded = 0;
        if (imm.fits_i32(s32)) {
          encoded = static_cast<uint32_t>(s32);
        } else if (imm.fits_unsigned_max(0xFFFFFFFFULL, u32)) {
          encoded = static_cast<uint32_t>(u32);
        } else {
          return asm_error(Status::InvalidInput, "patch.assemble_range",
                           "immediate exceeds 32-bit range", address);
        }
        maybe_emit_rex(out, false, false, dst_reg->code >= 8);
        out.push_back(static_cast<uint8_t>(0xB8U + (dst_reg->code & 7U)));
        emit_u32_le(out, encoded);
        return out;
      }
      int32_t s32 = 0;
      if (imm.fits_i32(s32)) {
        maybe_emit_rex(out, true, false, dst_reg->code >= 8);
        out.push_back(0xC7U);
        out.push_back(modrm(3, 0, static_cast<uint8_t>(dst_reg->code & 7U)));
        emit_u32_le(out, static_cast<uint32_t>(s32));
        return out;
      }
      uint64_t bits64 = 0;
      if (!imm.as_u64_bits(bits64)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "immediate exceeds 64-bit range", address);
      }
      maybe_emit_rex(out, true, false, dst_reg->code >= 8);
      out.push_back(static_cast<uint8_t>(0xB8U + (dst_reg->code & 7U)));
      emit_u64_le(out, bits64);
      return out;
    }

    std::optional<uint8_t> ext;
    if (mnemonic == "add")
      ext = 0U;
    else if (mnemonic == "or")
      ext = 1U;
    else if (mnemonic == "and")
      ext = 4U;
    else if (mnemonic == "sub")
      ext = 5U;
    else if (mnemonic == "xor")
      ext = 6U;
    else if (mnemonic == "cmp")
      ext = 7U;
    if (!ext) {
      return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                       "unsupported immediate instruction '" + mnemonic + "'", address);
    }
    int8_t i8 = 0;
    if (imm.fits_i8(i8)) {
      maybe_emit_rex(out, dst_reg->bits == 64, false, dst_reg->code >= 8);
      out.push_back(0x83U);
      out.push_back(modrm(3, *ext, static_cast<uint8_t>(dst_reg->code & 7U)));
      out.push_back(static_cast<uint8_t>(i8));
      return out;
    }
    int32_t s32 = 0;
    uint64_t u32 = 0;
    uint32_t encoded = 0;
    if (imm.fits_i32(s32)) {
      encoded = static_cast<uint32_t>(s32);
    } else if (dst_reg->bits == 32 && imm.fits_unsigned_max(0xFFFFFFFFULL, u32)) {
      encoded = static_cast<uint32_t>(u32);
    } else {
      return asm_error(Status::InvalidInput, "patch.assemble_range",
                       mnemonic + " immediate exceeds 32-bit range", address);
    }
    maybe_emit_rex(out, dst_reg->bits == 64, false, dst_reg->code >= 8);
    out.push_back(0x81U);
    out.push_back(modrm(3, *ext, static_cast<uint8_t>(dst_reg->code & 7U)));
    emit_u32_le(out, encoded);
    return out;
  }

  return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                   "unsupported operand count for '" + mnemonic + "'", address);
}

// ---- AArch64 assembler ----

struct A64Reg {
  uint8_t code = 0;
  uint8_t bits = 0;  ///< 32 or 64.
  bool is_sp = false;
  bool is_zr = false;
};

std::optional<A64Reg> parse_a64_reg(std::string_view text) {
  const std::string lower = to_lower_ascii(trim_sv(text));
  if (lower == "sp") return A64Reg{.code = 31, .bits = 64, .is_sp = true, .is_zr = false};
  if (lower == "wsp") return A64Reg{.code = 31, .bits = 32, .is_sp = true, .is_zr = false};
  if (lower == "xzr") return A64Reg{.code = 31, .bits = 64, .is_sp = false, .is_zr = true};
  if (lower == "wzr") return A64Reg{.code = 31, .bits = 32, .is_sp = false, .is_zr = true};
  if (lower.size() < 2 || lower.size() > 3) return std::nullopt;
  if (lower[0] != 'x' && lower[0] != 'w') return std::nullopt;
  unsigned idx = 0;
  for (size_t i = 1; i < lower.size(); ++i) {
    if (lower[i] < '0' || lower[i] > '9') return std::nullopt;
    idx = idx * 10U + static_cast<unsigned>(lower[i] - '0');
  }
  if (idx > 30U || (lower.size() == 3 && lower[1] == '0')) return std::nullopt;
  return A64Reg{
      .code = static_cast<uint8_t>(idx),
      .bits = static_cast<uint8_t>(lower[0] == 'x' ? 64 : 32),
      .is_sp = false,
      .is_zr = false,
  };
}

std::optional<uint32_t> parse_a64_cond(std::string_view cond) {
  if (cond == "eq") return 0U;
  if (cond == "ne") return 1U;
  if (cond == "cs" || cond == "hs") return 2U;
  if (cond == "cc" || cond == "lo") return 3U;
  if (cond == "mi") return 4U;
  if (cond == "pl") return 5U;
  if (cond == "vs") return 6U;
  if (cond == "vc") return 7U;
  if (cond == "hi") return 8U;
  if (cond == "ls") return 9U;
  if (cond == "ge") return 10U;
  if (cond == "lt") return 11U;
  if (cond == "gt") return 12U;
  if (cond == "le") return 13U;
  if (cond == "al") return 14U;
  return std::nullopt;
}

bool parse_a64_lsl(std::string_view text, uint64_t& shift_out) {
  const std::string lower = to_lower_ascii(trim_sv(text));
  if (!lower.starts_with("lsl")) return false;
  std::string_view rest = trim_sv(std::string_view(lower).substr(3));
  if (rest.empty()) return false;
  ParsedInt parsed;
  if (!parse_int_literal(rest, true, parsed)) return false;
  return parsed.fits_unsigned_max(63ULL, shift_out);
}

std::vector<uint8_t> word_bytes(uint32_t word) {
  std::vector<uint8_t> out;
  out.reserve(4);
  emit_u32_le(out, word);
  return out;
}

Result<std::vector<uint8_t>> encode_a64_addsub_imm(uint32_t base, bool set_flags, const A64Reg& rd,
                                                   const A64Reg& rn, std::string_view imm_sv,
                                                   std::optional<std::string_view> shift_sv,
                                                   uint64_t address) {
  if (rd.bits != rn.bits) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "AArch64 register width mismatch", address);
  }
  if (rn.is_zr) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "zero register is not allowed as base operand of add/sub immediate", address);
  }
  if (!set_flags && rd.is_zr) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "zero register is not allowed as destination of non-flag-setting add/sub",
                     address);
  }
  if (set_flags && rd.is_sp) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "stack pointer is not allowed as destination of flag-setting add/sub",
                     address);
  }
  ParsedInt parsed;
  uint64_t imm12 = 0;
  if (!parse_int_literal(imm_sv, true, parsed) || !parsed.fits_unsigned_max(0xFFFULL, imm12)) {
    return asm_error(Status::InvalidInput, "patch.assemble_range",
                     "AArch64 add/sub immediate must be in 0..0xfff", address);
  }
  uint32_t sh = 0;
  if (shift_sv.has_value()) {
    uint64_t shift = 0;
    if (!parse_a64_lsl(*shift_sv, shift) || (shift != 0 && shift != 12)) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "AArch64 add/sub immediate shift must be lsl #0 or lsl #12", address);
    }
    sh = shift == 12 ? 1U : 0U;
  }
  const uint32_t sf = rd.bits == 64 ? 1U : 0U;
  return word_bytes((sf << 31U) | base | (sh << 22U) | (static_cast<uint32_t>(imm12) << 10U) |
                    (static_cast<uint32_t>(rn.code) << 5U) | static_cast<uint32_t>(rd.code));
}

Result<std::vector<uint8_t>> assemble_a64_one(std::string_view line, uint64_t address) {
  if ((address & 3ULL) != 0) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "AArch64 instruction address must be 4-byte aligned", address);
  }
  std::string mnemonic;
  std::string_view rest;
  if (!split_mnemonic(line, mnemonic, rest)) {
    return asm_error(Status::InvalidInput, "patch.assemble_empty", "empty instruction", address);
  }
  bool bad_syntax = false;
  const std::vector<std::string_view> ops = split_operands(rest, bad_syntax);
  if (bad_syntax) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "malformed operand syntax in '" + mnemonic + "'", address);
  }

  // Zero-operand instructions.
  if (ops.empty()) {
    if (mnemonic == "nop") return word_bytes(0xD503201FU);
    if (mnemonic == "bti") return word_bytes(0xD503241FU);
    if (mnemonic == "ret") return word_bytes(0xD65F03C0U);
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "unsupported AArch64 instruction '" + mnemonic + "'", address);
  }

  // Single-operand instructions.
  if (ops.size() == 1) {
    if (mnemonic == "ret" || mnemonic == "br" || mnemonic == "blr") {
      const auto rn = parse_a64_reg(ops[0]);
      if (!rn || rn->bits != 64 || rn->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         mnemonic + " requires a 64-bit general register (not sp)", address);
      }
      const uint32_t base = mnemonic == "ret"   ? 0xD65F0000U
                            : mnemonic == "blr" ? 0xD63F0000U
                                                : 0xD61F0000U;
      return word_bytes(base | (static_cast<uint32_t>(rn->code) << 5U));
    }
    if (mnemonic == "brk" || mnemonic == "svc" || mnemonic == "udf") {
      ParsedInt imm;
      uint64_t val = 0;
      if (!parse_int_literal(ops[0], true, imm) || !imm.fits_unsigned_max(0xFFFFULL, val)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " immediate must be in 0..0xffff", address);
      }
      if (mnemonic == "udf") return word_bytes(static_cast<uint32_t>(val));
      const uint32_t base = mnemonic == "brk" ? 0xD4200000U : 0xD4000001U;
      return word_bytes(base | (static_cast<uint32_t>(val) << 5U));
    }
    if (mnemonic == "b" || mnemonic == "bl") {
      ParsedInt tgt_lit;
      uint64_t target = 0;
      if (!parse_int_literal(ops[0], true, tgt_lit) ||
          !tgt_lit.fits_unsigned_max(std::numeric_limits<uint64_t>::max(), target)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid target for " + mnemonic, address);
      }
      if ((target & 3ULL) != 0) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "AArch64 branch target must be 4-byte aligned", address);
      }
      int64_t delta = 0;
      if (!compute_signed_delta(target, address, delta)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target is out of range", address);
      }
      const int64_t imm26 = delta / 4;
      if (imm26 < -(1LL << 25) || imm26 >= (1LL << 25)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target exceeds +/-128 MiB range", address);
      }
      const uint32_t base = mnemonic == "bl" ? 0x94000000U : 0x14000000U;
      return word_bytes(base | (static_cast<uint32_t>(imm26) & 0x03FFFFFFU));
    }
    if (mnemonic.starts_with("b.")) {
      const auto cond = parse_a64_cond(std::string_view(mnemonic).substr(2));
      if (!cond) {
        return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                         "unsupported condition in '" + mnemonic + "'", address);
      }
      ParsedInt tgt_lit;
      uint64_t target = 0;
      if (!parse_int_literal(ops[0], true, tgt_lit) ||
          !tgt_lit.fits_unsigned_max(std::numeric_limits<uint64_t>::max(), target)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid target for " + mnemonic, address);
      }
      if ((target & 3ULL) != 0) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "AArch64 branch target must be 4-byte aligned", address);
      }
      int64_t delta = 0;
      if (!compute_signed_delta(target, address, delta)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target is out of range", address);
      }
      const int64_t imm19 = delta / 4;
      if (imm19 < -(1LL << 18) || imm19 >= (1LL << 18)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target exceeds +/-1 MiB range", address);
      }
      return word_bytes(0x54000000U | ((static_cast<uint32_t>(imm19) & 0x7FFFFU) << 5U) | *cond);
    }
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "unsupported AArch64 instruction '" + mnemonic + "'", address);
  }

  // Two-operand instructions.
  if (ops.size() == 2) {
    if (mnemonic == "cbz" || mnemonic == "cbnz") {
      const auto rt = parse_a64_reg(ops[0]);
      if (!rt || rt->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         mnemonic + " requires a non-sp register", address);
      }
      ParsedInt tgt_lit;
      uint64_t target = 0;
      if (!parse_int_literal(ops[1], true, tgt_lit) ||
          !tgt_lit.fits_unsigned_max(std::numeric_limits<uint64_t>::max(), target)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid target for " + mnemonic, address);
      }
      if ((target & 3ULL) != 0) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "AArch64 branch target must be 4-byte aligned", address);
      }
      int64_t delta = 0;
      if (!compute_signed_delta(target, address, delta)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target is out of range", address);
      }
      const int64_t imm19 = delta / 4;
      if (imm19 < -(1LL << 18) || imm19 >= (1LL << 18)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " target exceeds +/-1 MiB range", address);
      }
      const uint32_t sf = rt->bits == 64 ? 1U : 0U;
      const uint32_t nz = mnemonic == "cbnz" ? 1U : 0U;
      return word_bytes((sf << 31U) | 0x34000000U | (nz << 24U) |
                        ((static_cast<uint32_t>(imm19) & 0x7FFFFU) << 5U) |
                        static_cast<uint32_t>(rt->code));
    }
    if (mnemonic == "adr") {
      const auto rd = parse_a64_reg(ops[0]);
      if (!rd || rd->bits != 64 || rd->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "adr requires a 64-bit non-sp destination register", address);
      }
      ParsedInt tgt_lit;
      uint64_t target = 0;
      if (!parse_int_literal(ops[1], true, tgt_lit) ||
          !tgt_lit.fits_unsigned_max(std::numeric_limits<uint64_t>::max(), target)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid", "invalid target for adr",
                         address);
      }
      int64_t delta = 0;
      if (!compute_signed_delta(target, address, delta) || delta < -(1LL << 20) ||
          delta >= (1LL << 20)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "adr target exceeds +/-1 MiB range", address);
      }
      const uint32_t uimm21 = static_cast<uint32_t>(delta) & 0x1FFFFFU;
      const uint32_t immlo = uimm21 & 3U;
      const uint32_t immhi = (uimm21 >> 2U) & 0x7FFFFU;
      return word_bytes(0x10000000U | (immlo << 29U) | (immhi << 5U) |
                        static_cast<uint32_t>(rd->code));
    }
    if (mnemonic == "mov") {
      const auto rd = parse_a64_reg(ops[0]);
      if (!rd) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid destination register for mov", address);
      }
      if (const auto rm = parse_a64_reg(ops[1])) {
        if (rd->bits != rm->bits) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           "AArch64 mov register width mismatch", address);
        }
        const uint32_t sf = rd->bits == 64 ? 1U : 0U;
        if (rd->is_sp || rm->is_sp) {
          if (rd->is_zr || rm->is_zr) {
            return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                             "cannot move between sp and zr", address);
          }
          return word_bytes((sf << 31U) | 0x11000000U | (static_cast<uint32_t>(rm->code) << 5U) |
                            static_cast<uint32_t>(rd->code));
        }
        return word_bytes((sf << 31U) | 0x2A000000U | (static_cast<uint32_t>(rm->code) << 16U) |
                          (31U << 5U) | static_cast<uint32_t>(rd->code));
      }
      if (rd->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "mov immediate cannot target sp", address);
      }
      ParsedInt imm;
      if (!parse_int_literal(ops[1], true, imm)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid immediate operand for mov", address);
      }
      const uint32_t sf = rd->bits == 64 ? 1U : 0U;
      uint64_t u16 = 0;
      if (imm.fits_unsigned_max(0xFFFFULL, u16)) {
        return word_bytes((sf << 31U) | (2U << 29U) | 0x12800000U |
                          (static_cast<uint32_t>(u16) << 5U) | static_cast<uint32_t>(rd->code));
      }
      uint64_t raw = 0;
      if (!imm.as_u64_bits(raw)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "mov immediate exceeds 64-bit range", address);
      }
      if (rd->bits == 32) {
        int32_t s32 = 0;
        uint64_t u32 = 0;
        if (!imm.fits_i32(s32) && !imm.fits_unsigned_max(0xFFFFFFFFULL, u32)) {
          return asm_error(Status::InvalidInput, "patch.assemble_range",
                           "mov immediate exceeds 32-bit range", address);
        }
      }
      const uint64_t mask = sf != 0 ? ~0ULL : 0xFFFFFFFFULL;
      const uint64_t inv = (~raw) & mask;
      if (inv <= 0xFFFFULL) {
        return word_bytes((sf << 31U) | 0x12800000U | (static_cast<uint32_t>(inv) << 5U) |
                          static_cast<uint32_t>(rd->code));
      }
      return asm_error(Status::InvalidInput, "patch.assemble_range",
                       "mov immediate does not fit movz/movn; use movz + movk", address);
    }
    if (mnemonic == "movz" || mnemonic == "movk" || mnemonic == "movn") {
      const auto rd = parse_a64_reg(ops[0]);
      if (!rd || rd->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         mnemonic + " requires a non-sp register", address);
      }
      ParsedInt imm;
      uint64_t imm16 = 0;
      if (!parse_int_literal(ops[1], true, imm) || !imm.fits_unsigned_max(0xFFFFULL, imm16)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " immediate must be in 0..0xffff", address);
      }
      const uint32_t sf = rd->bits == 64 ? 1U : 0U;
      const uint32_t opc = mnemonic == "movn" ? 0U : mnemonic == "movz" ? 2U : 3U;
      return word_bytes((sf << 31U) | (opc << 29U) | 0x12800000U |
                        (static_cast<uint32_t>(imm16) << 5U) | static_cast<uint32_t>(rd->code));
    }
    if (mnemonic == "cmp" || mnemonic == "cmn") {
      const auto rn = parse_a64_reg(ops[0]);
      if (!rn) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid register for " + mnemonic, address);
      }
      const A64Reg zr{.code = 31, .bits = rn->bits, .is_sp = false, .is_zr = true};
      if (const auto rm = parse_a64_reg(ops[1])) {
        if (rn->bits != rm->bits || rn->is_sp || rm->is_sp) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           mnemonic + " register form requires matching non-sp registers", address);
        }
        const uint32_t sf = rn->bits == 64 ? 1U : 0U;
        const uint32_t base = mnemonic == "cmn" ? 0x2B000000U : 0x6B000000U;
        return word_bytes((sf << 31U) | base | (static_cast<uint32_t>(rm->code) << 16U) |
                          (static_cast<uint32_t>(rn->code) << 5U) | 31U);
      }
      const uint32_t base = mnemonic == "cmn" ? 0x31000000U : 0x71000000U;
      return encode_a64_addsub_imm(base, true, zr, *rn, ops[1], std::nullopt, address);
    }
    if (mnemonic == "ldr" || mnemonic == "str") {
      const auto rt = parse_a64_reg(ops[0]);
      if (!rt || rt->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         mnemonic + " requires a non-sp target register", address);
      }
      std::string_view mem_sv = trim_sv(ops[1]);
      if (mem_sv.size() < 3 || mem_sv.front() != '[' || mem_sv.back() != ']') {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "malformed AArch64 memory operand", address);
      }
      const std::string_view inner = trim_sv(mem_sv.substr(1, mem_sv.size() - 2));
      const size_t comma = inner.find(',');
      const std::string_view base_sv =
          comma == std::string_view::npos ? inner : trim_sv(inner.substr(0, comma));
      const auto rn = parse_a64_reg(base_sv);
      if (!rn || rn->bits != 64 || rn->is_zr) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "AArch64 load/store base must be a 64-bit register or sp", address);
      }
      uint64_t uimm = 0;
      if (comma != std::string_view::npos) {
        const std::string_view off_sv = trim_sv(inner.substr(comma + 1));
        ParsedInt parsed;
        if (!parse_int_literal(off_sv, true, parsed) ||
            !parsed.fits_unsigned_max(std::numeric_limits<uint64_t>::max(), uimm)) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           "invalid unsigned offset in AArch64 load/store", address);
        }
      }
      const uint64_t scale = rt->bits == 64 ? 8ULL : 4ULL;
      if ((uimm % scale) != 0 || (uimm / scale) > 0xFFFULL) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "AArch64 load/store offset must be scaled and fit in 12 bits", address);
      }
      const uint32_t size = rt->bits == 64 ? 3U : 2U;
      const uint32_t opc = mnemonic == "ldr" ? 1U : 0U;
      return word_bytes((size << 30U) | 0x39000000U | (opc << 22U) |
                        (static_cast<uint32_t>(uimm / scale) << 10U) |
                        (static_cast<uint32_t>(rn->code) << 5U) | static_cast<uint32_t>(rt->code));
    }
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "unsupported AArch64 instruction '" + mnemonic + "'", address);
  }

  // Three-operand instructions.
  if (ops.size() == 3) {
    if (mnemonic == "movz" || mnemonic == "movk" || mnemonic == "movn") {
      const auto rd = parse_a64_reg(ops[0]);
      if (!rd || rd->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         mnemonic + " requires a non-sp register", address);
      }
      ParsedInt imm;
      uint64_t imm16 = 0;
      if (!parse_int_literal(ops[1], true, imm) || !imm.fits_unsigned_max(0xFFFFULL, imm16)) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         mnemonic + " immediate must be in 0..0xffff", address);
      }
      uint64_t shift = 0;
      if (!parse_a64_lsl(ops[2], shift) || (shift % 16ULL) != 0 ||
          (rd->bits == 32 && shift > 16ULL) || (rd->bits == 64 && shift > 48ULL)) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid lsl shift for " + mnemonic, address);
      }
      const uint32_t sf = rd->bits == 64 ? 1U : 0U;
      const uint32_t opc = mnemonic == "movn" ? 0U : mnemonic == "movz" ? 2U : 3U;
      const uint32_t hw = static_cast<uint32_t>(shift / 16ULL);
      return word_bytes((sf << 31U) | (opc << 29U) | 0x12800000U | (hw << 21U) |
                        (static_cast<uint32_t>(imm16) << 5U) | static_cast<uint32_t>(rd->code));
    }
    if (mnemonic == "cmp" || mnemonic == "cmn") {
      const auto rn = parse_a64_reg(ops[0]);
      if (!rn) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid register for " + mnemonic, address);
      }
      const A64Reg zr{.code = 31, .bits = rn->bits, .is_sp = false, .is_zr = true};
      const uint32_t base = mnemonic == "cmn" ? 0x31000000U : 0x71000000U;
      return encode_a64_addsub_imm(base, true, zr, *rn, ops[1], ops[2], address);
    }
    if (mnemonic == "add" || mnemonic == "adds" || mnemonic == "sub" || mnemonic == "subs") {
      const auto rd = parse_a64_reg(ops[0]);
      const auto rn = parse_a64_reg(ops[1]);
      if (!rd || !rn || rd->bits != rn->bits) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         "invalid or mismatched registers for " + mnemonic, address);
      }
      const bool set_flags = mnemonic == "adds" || mnemonic == "subs";
      if (const auto rm = parse_a64_reg(ops[2])) {
        if (rm->bits != rd->bits || rd->is_sp || rn->is_sp || rm->is_sp) {
          return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                           mnemonic + " register form requires matching non-sp registers", address);
        }
        const uint32_t sf = rd->bits == 64 ? 1U : 0U;
        const uint32_t base = mnemonic == "add"    ? 0x0B000000U
                              : mnemonic == "adds" ? 0x2B000000U
                              : mnemonic == "sub"  ? 0x4B000000U
                                                   : 0x6B000000U;
        return word_bytes((sf << 31U) | base | (static_cast<uint32_t>(rm->code) << 16U) |
                          (static_cast<uint32_t>(rn->code) << 5U) |
                          static_cast<uint32_t>(rd->code));
      }
      const uint32_t base = mnemonic == "add"    ? 0x11000000U
                            : mnemonic == "adds" ? 0x31000000U
                            : mnemonic == "sub"  ? 0x51000000U
                                                 : 0x71000000U;
      return encode_a64_addsub_imm(base, set_flags, *rd, *rn, ops[2], std::nullopt, address);
    }
    if (mnemonic == "and" || mnemonic == "orr" || mnemonic == "eor") {
      const auto rd = parse_a64_reg(ops[0]);
      const auto rn = parse_a64_reg(ops[1]);
      const auto rm = parse_a64_reg(ops[2]);
      if (!rd || !rn || !rm || rd->bits != rn->bits || rd->bits != rm->bits || rd->is_sp ||
          rn->is_sp || rm->is_sp) {
        return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                         mnemonic + " requires three matching non-sp registers", address);
      }
      const uint32_t sf = rd->bits == 64 ? 1U : 0U;
      const uint32_t base = mnemonic == "and"   ? 0x0A000000U
                            : mnemonic == "orr" ? 0x2A000000U
                                                : 0x4A000000U;
      return word_bytes((sf << 31U) | base | (static_cast<uint32_t>(rm->code) << 16U) |
                        (static_cast<uint32_t>(rn->code) << 5U) | static_cast<uint32_t>(rd->code));
    }
    return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                     "unsupported AArch64 instruction '" + mnemonic + "'", address);
  }

  // Four-operand instructions: add/adds/sub/subs rd, rn, #imm12, lsl #12.
  if (ops.size() == 4 &&
      (mnemonic == "add" || mnemonic == "adds" || mnemonic == "sub" || mnemonic == "subs")) {
    const auto rd = parse_a64_reg(ops[0]);
    const auto rn = parse_a64_reg(ops[1]);
    if (!rd || !rn) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "invalid register for " + mnemonic, address);
    }
    const bool set_flags = mnemonic == "adds" || mnemonic == "subs";
    const uint32_t base = mnemonic == "add"    ? 0x11000000U
                          : mnemonic == "adds" ? 0x31000000U
                          : mnemonic == "sub"  ? 0x51000000U
                                               : 0x71000000U;
    return encode_a64_addsub_imm(base, set_flags, *rd, *rn, ops[2], ops[3], address);
  }

  return asm_error(Status::Unsupported, "patch.assemble_unsupported",
                   "unsupported operand count for AArch64 instruction '" + mnemonic + "'", address);
}

std::string_view strip_line_comment(std::string_view line) noexcept {
  const size_t pos = line.find("//");
  return pos == std::string_view::npos ? line : line.substr(0, pos);
}

Result<void> apply_nop_padding(AssembleResult& result, const AssembleOptions& options) {
  if (!options.pad_with_nops) return Result<void>{};
  if (options.target_size > kMaxAssembleOutputBytes) {
    return asm_error(Status::InvalidInput, "patch.assemble_limit",
                     "target_size exceeds maximum output size", options.address);
  }
  if (options.target_size < result.instruction_bytes) {
    return asm_error(Status::InvalidInput, "patch.assemble_range",
                     "assembled size (" + std::to_string(result.instruction_bytes) +
                         ") exceeds target_size (" + std::to_string(options.target_size) + ")",
                     options.address);
  }
  const size_t pad = options.target_size - result.instruction_bytes;
  if (options.architecture == Architecture::AArch64) {
    if ((pad % 4U) != 0 || (options.target_size % 4U) != 0) {
      return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                       "AArch64 NOP padding size must be a multiple of 4 bytes", options.address);
    }
    for (size_t i = 0; i < pad; i += 4) {
      emit_u32_le(result.bytes, 0xD503201FU);
    }
  } else {
    result.bytes.insert(result.bytes.end(), pad, 0x90U);
  }
  result.nop_padding_bytes = pad;
  return Result<void>{};
}

Result<std::vector<uint8_t>> assemble_one_dispatch(std::string_view line,
                                                   const AssembleOptions& options,
                                                   uint64_t address) {
  switch (options.architecture) {
    case Architecture::X86_64:
      return assemble_x86_one(line, true, address);
    case Architecture::X86:
      return assemble_x86_one(line, false, address);
    case Architecture::AArch64:
      return assemble_a64_one(line, address);
    default:
      return asm_error(Status::Unsupported, "patch.assemble_arch_unsupported",
                       "assembler supports X86_64, X86, and AArch64 only", address);
  }
}

std::vector<std::string_view> collect_statements(std::string_view text) {
  std::vector<std::string_view> statements;
  size_t line_start = 0;
  while (line_start <= text.size()) {
    size_t line_end = text.find('\n', line_start);
    const bool done = (line_end == std::string_view::npos);
    if (done) line_end = text.size();
    std::string_view line = strip_line_comment(text.substr(line_start, line_end - line_start));
    size_t stmt_start = 0;
    while (stmt_start <= line.size()) {
      size_t semi = line.find(';', stmt_start);
      const bool line_done = (semi == std::string_view::npos);
      if (line_done) semi = line.size();
      std::string_view stmt = trim_sv(line.substr(stmt_start, semi - stmt_start));
      if (!stmt.empty()) {
        statements.push_back(stmt);
      }
      if (line_done) break;
      stmt_start = semi + 1;
    }
    if (done) break;
    line_start = line_end + 1;
  }
  return statements;
}

}  // namespace

Result<AssembleResult> assemble_instruction(std::string_view text, const AssembleOptions& options) {
  if (options.architecture != Architecture::X86_64 && options.architecture != Architecture::X86 &&
      options.architecture != Architecture::AArch64) {
    return asm_error(Status::Unsupported, "patch.assemble_arch_unsupported",
                     "assembler supports X86_64, X86, and AArch64 only", options.address);
  }
  if (text.size() > kMaxAssembleInputBytes) {
    return asm_error(Status::InvalidInput, "patch.assemble_limit",
                     "assembly input exceeds maximum length", options.address);
  }
  const std::vector<std::string_view> statements = collect_statements(text);
  if (statements.empty()) {
    return asm_error(Status::InvalidInput, "patch.assemble_empty", "assembly input is empty",
                     options.address);
  }
  if (statements.size() > 1) {
    return asm_error(Status::InvalidInput, "patch.assemble_invalid",
                     "assemble_instruction accepts a single instruction", options.address);
  }
  auto encoded = assemble_one_dispatch(statements[0], options, options.address);
  if (!encoded) return encoded.diagnostic();
  AssembleResult result;
  result.instruction_bytes = encoded.value().size();
  result.bytes = std::move(encoded.value());
  if (auto padded = apply_nop_padding(result, options); !padded) return padded.diagnostic();
  return result;
}

Result<AssembleResult> assemble_instructions(std::string_view text,
                                             const AssembleOptions& options) {
  if (options.architecture != Architecture::X86_64 && options.architecture != Architecture::X86 &&
      options.architecture != Architecture::AArch64) {
    return asm_error(Status::Unsupported, "patch.assemble_arch_unsupported",
                     "assembler supports X86_64, X86, and AArch64 only", options.address);
  }
  if (text.size() > kMaxAssembleInputBytes) {
    return asm_error(Status::InvalidInput, "patch.assemble_limit",
                     "assembly input exceeds maximum length", options.address);
  }
  const std::vector<std::string_view> statements = collect_statements(text);
  if (statements.empty()) {
    return asm_error(Status::InvalidInput, "patch.assemble_empty", "assembly input is empty",
                     options.address);
  }
  if (statements.size() > kMaxAssembleInstructions) {
    return asm_error(Status::InvalidInput, "patch.assemble_limit",
                     "assembly input exceeds maximum instruction count", options.address);
  }

  AssembleResult result;
  uint64_t current_addr = options.address;
  for (size_t i = 0; i < statements.size(); ++i) {
    auto encoded = assemble_one_dispatch(statements[i], options, current_addr);
    if (!encoded) return encoded.diagnostic();
    const size_t len = encoded.value().size();
    result.bytes.insert(result.bytes.end(), encoded.value().begin(), encoded.value().end());
    if (i + 1 < statements.size()) {
      if (len > std::numeric_limits<uint64_t>::max() - current_addr) {
        return asm_error(Status::InvalidInput, "patch.assemble_range",
                         "instruction sequence wraps past address space", current_addr);
      }
      current_addr += len;
    }
  }
  result.instruction_bytes = result.bytes.size();
  if (auto padded = apply_nop_padding(result, options); !padded) return padded.diagnostic();
  return result;
}

Result<uint64_t> PatchManager::stage_assembly_patch(uint64_t file_offset,
                                                    std::span<const uint8_t> original,
                                                    std::string_view assembly,
                                                    const AssembleOptions& options,
                                                    std::string comment, std::string author,
                                                    std::optional<uint64_t> va) {
  AssembleOptions effective = options;
  if (effective.pad_with_nops && effective.target_size == 0) {
    effective.target_size = original.size();
  }
  auto assembled = assemble_instructions(assembly, effective);
  if (!assembled) return assembled.diagnostic();
  return stage_patch(file_offset, original, assembled.value().bytes, std::move(comment),
                     std::move(author), va);
}

}  // namespace donkey
