#include "donkey/patch/patch.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>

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

}  // namespace donkey
