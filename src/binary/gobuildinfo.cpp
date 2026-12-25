#include "donkey/binary/gobuildinfo.h"

#include <limits>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::string_view kMagic = "\xff Go buildinf:";
constexpr std::uint64_t kFlagEndianBig = 0x1;
constexpr std::uint64_t kFlagInline = 0x2;

Diagnostic go_error(Status status, std::string code, std::string message,
                    std::optional<std::uint64_t> offset) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

Diagnostic bad_header(std::string message, std::uint64_t offset) {
  return go_error(Status::InvalidInput, "gobuildinfo.bad_header", std::move(message), offset);
}

Diagnostic truncated_blob(std::string message, std::uint64_t offset) {
  return go_error(Status::InvalidInput, "gobuildinfo.truncated", std::move(message), offset);
}

Diagnostic bad_modinfo(std::string message) {
  return go_error(Status::InvalidInput, "gobuildinfo.bad_modinfo", std::move(message),
                  std::nullopt);
}

Diagnostic bad_pointer(std::string message, std::uint64_t address) {
  return go_error(Status::InvalidInput, "gobuildinfo.bad_pointer", std::move(message), address);
}

struct Header {
  unsigned pointer_size = 0;
  std::uint8_t flags = 0;
  bool inline_form = false;
};

std::uint8_t byte_at(std::span<const std::byte> section, std::size_t offset) {
  return static_cast<std::uint8_t>(section[offset]);
}

Result<Header> parse_header(std::span<const std::byte> section, unsigned pointer_size,
                            Endian endian) {
  if (pointer_size != 4 && pointer_size != 8) {
    return bad_header("a Go buildinfo pointer size is 4 or 8 bytes", 14);
  }
  if (section.size() < kGoBuildInfoHeaderSize) {
    return truncated_blob("the Go buildinfo header runs past its section", 0);
  }
  for (std::size_t i = 0; i < kMagic.size(); ++i) {
    if (section[i] != static_cast<std::byte>(static_cast<unsigned char>(kMagic[i]))) {
      return go_error(Status::Unsupported, "gobuildinfo.bad_magic",
                      "the build-info section does not start with the Go buildinfo magic", 0);
    }
  }
  if (byte_at(section, 14) != pointer_size) {
    return bad_header("the Go buildinfo pointer size does not match the image", 14);
  }
  const std::uint8_t flags = byte_at(section, 15);
  if ((flags & ~0x3U) != 0) {
    return go_error(Status::Unsupported, "gobuildinfo.unknown_flags",
                    "the Go buildinfo flags name a form this reader does not know", 15);
  }
  const Endian header_endian = (flags & kFlagEndianBig) != 0 ? Endian::Big : Endian::Little;
  if (header_endian != endian) {
    return bad_header("the Go buildinfo endian bit does not match the image", 15);
  }
  return Header{pointer_size, flags, (flags & kFlagInline) != 0};
}

struct DecodedString {
  std::string text;
  std::size_t next = 0;
};

Result<DecodedString> decode_inline_string(std::span<const std::byte> section, std::size_t at,
                                           std::size_t max_length, const char* what) {
  std::uint64_t length = 0;
  std::size_t pos = at;
  bool terminated = false;
  for (int count = 0; count < 10; ++count) {
    if (pos >= section.size()) {
      return truncated_blob(
          std::string("the Go buildinfo ") + what + " length runs past its section", at);
    }
    const std::uint8_t byte = byte_at(section, pos);
    ++pos;
    if (count == 9 && byte > 1) {
      return bad_header(std::string("the Go buildinfo ") + what + " length overflows 64 bits", at);
    }
    length |= static_cast<std::uint64_t>(byte & 0x7FU) << (7 * count);
    if ((byte & 0x80U) == 0) {
      terminated = true;
      break;
    }
  }
  if (!terminated) {
    return bad_header(std::string("the Go buildinfo ") + what + " length overflows 64 bits", at);
  }
  if (length > max_length) {
    return bad_header(std::string("the Go buildinfo ") + what + " is longer than the limit", at);
  }
  if (length > section.size() - pos) {
    return truncated_blob(std::string("the Go buildinfo ") + what + " runs past its section", at);
  }
  DecodedString decoded;
  decoded.text.assign(reinterpret_cast<const char*>(section.data() + pos),
                      static_cast<std::size_t>(length));
  decoded.next = pos + static_cast<std::size_t>(length);
  return decoded;
}

/// A field's bytes: no control bytes (a tab inside a setting value, the one
/// place a quoted value may decode to a tab, is allowed by the caller), no DEL.
/// Bytes at or above 0x80 pass through as opaque string bytes.
bool field_text_ok(std::string_view text, bool allow_tab) {
  for (const char ch : text) {
    const auto byte = static_cast<unsigned char>(ch);
    if (byte == 0x7FU || (byte < 0x20U && !(allow_tab && byte == '\t'))) {
      return false;
    }
  }
  return true;
}

int hex_value(char ch) {
  if (ch >= '0' && ch <= '9') {
    return ch - '0';
  }
  if (ch >= 'a' && ch <= 'f') {
    return ch - 'a' + 10;
  }
  if (ch >= 'A' && ch <= 'F') {
    return ch - 'A' + 10;
  }
  return -1;
}

bool read_hex(std::string_view text, std::size_t at, std::size_t digits, std::uint32_t& value) {
  if (at + digits > text.size()) {
    return false;
  }
  value = 0;
  for (std::size_t i = 0; i < digits; ++i) {
    const int digit = hex_value(text[at + i]);
    if (digit < 0) {
      return false;
    }
    value = value * 16U + static_cast<std::uint32_t>(digit);
  }
  return true;
}

void append_utf8(std::string& out, std::uint32_t codepoint) {
  if (codepoint <= 0x7FU) {
    out.push_back(static_cast<char>(codepoint));
  } else if (codepoint <= 0x7FFU) {
    out.push_back(static_cast<char>(0xC0U | (codepoint >> 6U)));
    out.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
  } else if (codepoint <= 0xFFFFU) {
    out.push_back(static_cast<char>(0xE0U | (codepoint >> 12U)));
    out.push_back(static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
  } else {
    out.push_back(static_cast<char>(0xF0U | (codepoint >> 18U)));
    out.push_back(static_cast<char>(0x80U | ((codepoint >> 12U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
  }
}

/// Decodes one Go-quoted string prefix (backtick raw or double-quoted with
/// escapes) at the start of `text`, mirroring the part of Go's `strconv` that
/// `runtime/debug.ParseBuildInfo` relies on. On success `consumed` is the
/// length of the quoted token.
bool decode_go_quoted(std::string_view text, std::string& out, std::size_t& consumed) {
  out.clear();
  if (text.empty()) {
    return false;
  }
  if (text.front() == '`') {
    const std::size_t end = text.find('`', 1);
    if (end == std::string_view::npos) {
      return false;
    }
    for (std::size_t i = 1; i < end; ++i) {
      if (text[i] != '\r') {  // Go raw strings drop carriage returns
        out.push_back(text[i]);
      }
    }
    consumed = end + 1;
    return true;
  }
  if (text.front() != '"') {
    return false;
  }
  std::size_t i = 1;
  while (i < text.size()) {
    const char ch = text[i];
    if (ch == '"') {
      consumed = i + 1;
      return true;
    }
    if (ch == '\n' || ch == '\r') {
      return false;
    }
    if (ch != '\\') {
      out.push_back(ch);
      ++i;
      continue;
    }
    ++i;
    if (i >= text.size()) {
      return false;
    }
    const char escape = text[i++];
    switch (escape) {
      case 'a':
        out.push_back('\a');
        break;
      case 'b':
        out.push_back('\b');
        break;
      case 'f':
        out.push_back('\f');
        break;
      case 'n':
        out.push_back('\n');
        break;
      case 'r':
        out.push_back('\r');
        break;
      case 't':
        out.push_back('\t');
        break;
      case 'v':
        out.push_back('\v');
        break;
      case '\\':
        out.push_back('\\');
        break;
      case '\'':
        out.push_back('\'');
        break;
      case '"':
        out.push_back('"');
        break;
      case 'x': {
        std::uint32_t value = 0;
        if (!read_hex(text, i, 2, value)) {
          return false;
        }
        out.push_back(static_cast<char>(value));
        i += 2;
        break;
      }
      case 'u': {
        std::uint32_t value = 0;
        if (!read_hex(text, i, 4, value) || (value >= 0xD800U && value <= 0xDFFFU)) {
          return false;
        }
        append_utf8(out, value);
        i += 4;
        break;
      }
      case 'U': {
        std::uint32_t value = 0;
        if (!read_hex(text, i, 8, value) || value > 0x10FFFFU ||
            (value >= 0xD800U && value <= 0xDFFFU)) {
          return false;
        }
        append_utf8(out, value);
        i += 8;
        break;
      }
      default: {
        if (escape < '0' || escape > '7') {
          return false;
        }
        std::uint32_t value = static_cast<std::uint32_t>(escape - '0');
        for (int digit = 0; digit < 2; ++digit) {
          if (i >= text.size() || text[i] < '0' || text[i] > '7') {
            return false;
          }
          value = value * 8U + static_cast<std::uint32_t>(text[i++] - '0');
        }
        if (value > 0xFFU) {
          return false;
        }
        out.push_back(static_cast<char>(value));
        break;
      }
    }
  }
  return false;
}

bool needs_quoting(std::string_view text) {
  return text.find_first_of(" \t\r\n\"`") != std::string_view::npos;
}

bool parse_setting_value(std::string_view raw, std::string& value) {
  if (!raw.empty() && (raw.front() == '`' || raw.front() == '"')) {
    std::size_t consumed = 0;
    return decode_go_quoted(raw, value, consumed) && consumed == raw.size();
  }
  if (needs_quoting(raw)) {
    return false;
  }
  value = std::string(raw);
  return true;
}

/// Parses "<key>=<value>" with Go's quoting rules (runtime/debug.ParseBuildInfo).
bool parse_build_setting(std::string_view line, GoBuildSetting& setting) {
  if (line.empty() || line.front() == '=') {
    return false;
  }
  std::string_view raw_value;
  if (line.front() == '`' || line.front() == '"') {
    std::size_t consumed = 0;
    if (!decode_go_quoted(line, setting.key, consumed) || consumed >= line.size() ||
        line[consumed] != '=') {
      return false;
    }
    raw_value = line.substr(consumed + 1);
  } else {
    const std::size_t equal = line.find('=');
    if (equal == std::string_view::npos) {
      return false;
    }
    const std::string_view key = line.substr(0, equal);
    if (key.empty() || key.find_first_of("= \t\r\n\"`") != std::string_view::npos) {
      return false;
    }
    setting.key = std::string(key);
    raw_value = line.substr(equal + 1);
  }
  return parse_setting_value(raw_value, setting.value);
}

bool parse_module_columns(std::string_view rest, std::string& path, std::string& version,
                          std::string& sum) {
  std::vector<std::string_view> fields;
  std::size_t field_at = 0;
  while (true) {
    const std::size_t tab = rest.find('\t', field_at);
    fields.push_back(rest.substr(
        field_at, tab == std::string_view::npos ? std::string_view::npos : tab - field_at));
    if (tab == std::string_view::npos) {
      break;
    }
    field_at = tab + 1;
  }
  if (fields.size() != 2 && fields.size() != 3) {
    return false;
  }
  if (fields[0].empty() || !field_text_ok(fields[0], false) || !field_text_ok(fields[1], false) ||
      (fields.size() == 3 && !field_text_ok(fields[2], false))) {
    return false;
  }
  path = std::string(fields[0]);
  version = std::string(fields[1]);
  sum = fields.size() == 3 ? std::string(fields[2]) : std::string();
  return true;
}

Result<GoBuildInfo> finish(std::string version, const std::string& modinfo) {
  if (version.empty()) {
    return bad_header("the Go buildinfo version string is empty", 16);
  }
  if (version.size() > kGoBuildInfoMaxVersionLength || !field_text_ok(version, false)) {
    return bad_header("the Go buildinfo version string is not printable text within the limit", 16);
  }
  GoBuildInfo info;
  info.present = true;
  info.go_version = std::move(version);

  // Strip the sentinel framing exactly as Go's debug/buildinfo does: an
  // unframed module string carries no module information, not an error.
  std::string_view inner;
  const std::string_view mod(modinfo);
  if (mod.size() >= 33 && mod[mod.size() - 17] == '\n') {
    inner = mod.substr(16, mod.size() - 32);
  }
  enum class LastModule { None, Main, Dep };
  LastModule last = LastModule::None;
  std::size_t at = 0;
  while (at < inner.size()) {
    const std::size_t newline = inner.find('\n', at);
    const std::string_view line =
        newline == std::string_view::npos ? inner.substr(at) : inner.substr(at, newline - at);
    at = newline == std::string_view::npos ? inner.size() : newline + 1;

    if (line.starts_with("path\t")) {
      const std::string_view value = line.substr(5);
      if (!field_text_ok(value, false)) {
        return bad_modinfo("a Go buildinfo path line carries a control byte");
      }
      info.path = std::string(value);
    } else if (line.starts_with("mod\t")) {
      if (!parse_module_columns(line.substr(4), info.main_module_path, info.main_module_version,
                                info.main_module_sum)) {
        return bad_modinfo("a Go buildinfo mod line does not have valid columns");
      }
      info.main_module_replace.reset();
      last = LastModule::Main;
    } else if (line.starts_with("dep\t")) {
      if (info.dependencies.size() >= kGoBuildInfoMaxDeps) {
        return bad_modinfo("the Go buildinfo names more dependencies than the limit");
      }
      GoModule dep;
      if (!parse_module_columns(line.substr(4), dep.path, dep.version, dep.sum)) {
        return bad_modinfo("a Go buildinfo dep line does not have valid columns");
      }
      info.dependencies.push_back(std::move(dep));
      last = LastModule::Dep;
    } else if (line.starts_with("=>\t")) {
      if (last == LastModule::None) {
        return bad_modinfo("a Go buildinfo replace line has no preceding mod or dep line");
      }
      GoModuleReplacement replace;
      if (!parse_module_columns(line.substr(3), replace.path, replace.version, replace.sum)) {
        return bad_modinfo("a Go buildinfo replace line does not have valid columns");
      }
      if (last == LastModule::Main) {
        if (info.main_module_replace.has_value()) {
          return bad_modinfo("the Go buildinfo main module already has a replacement");
        }
        info.main_module_replace = std::move(replace);
      } else {
        if (info.dependencies.back().replace.has_value()) {
          return bad_modinfo("a Go buildinfo dependency already has a replacement");
        }
        info.dependencies.back().replace = std::move(replace);
      }
    } else if (line.starts_with("build\t")) {
      if (info.settings.size() >= kGoBuildInfoMaxSettings) {
        return bad_modinfo("the Go buildinfo names more build settings than the limit");
      }
      GoBuildSetting setting;
      if (!parse_build_setting(line.substr(6), setting) || setting.key.empty() ||
          !field_text_ok(setting.key, false) || !field_text_ok(setting.value, true)) {
        return bad_modinfo("a Go buildinfo build line does not parse");
      }
      info.settings.push_back(std::move(setting));
    }
    // Any future line kind is ignored.
  }
  return info;
}

std::uint64_t word_at(std::span<const std::byte> bytes, std::uint64_t offset, unsigned pointer_size,
                      Endian endian) {
  const ByteReader reader(bytes);
  if (pointer_size == 4) {
    const auto value = reader.u32(offset, endian);
    return value ? value.value() : 0;
  }
  const auto value = reader.u64(offset, endian);
  return value ? value.value() : 0;
}

Result<std::string> read_go_string(const BinaryImage& image, std::span<const std::byte> file,
                                   std::uint64_t address, std::size_t max_length,
                                   unsigned pointer_size, Endian endian, const char* what) {
  const auto header = file_location_of(image, address);
  const std::uint64_t header_bytes = 2ULL * pointer_size;
  if (!header || header->remaining < header_bytes ||
      !checked::in_range(header->offset, header_bytes, file.size())) {
    return bad_pointer(std::string("the Go buildinfo ") + what +
                           " string header lies outside every file-backed section",
                       address);
  }
  const std::uint64_t data_address = word_at(file, header->offset, pointer_size, endian);
  const std::uint64_t data_length =
      word_at(file, header->offset + pointer_size, pointer_size, endian);
  if (data_length > max_length) {
    return bad_header(std::string("the Go buildinfo ") + what + " is longer than the limit",
                      address);
  }
  if (data_length == 0) {
    return std::string();
  }
  const auto data = file_location_of(image, data_address);
  if (!data || data->remaining < data_length ||
      !checked::in_range(data->offset, data_length, file.size())) {
    return bad_pointer(
        std::string("the Go buildinfo ") + what + " string lies outside every file-backed section",
        data_address);
  }
  const auto bytes =
      file.subspan(static_cast<std::size_t>(data->offset), static_cast<std::size_t>(data_length));
  return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
}

}  // namespace

Result<GoBuildInfo> read_gobuildinfo(std::span<const std::byte> section, unsigned pointer_size,
                                     Endian endian) {
  const auto header = parse_header(section, pointer_size, endian);
  if (!header) {
    return header.diagnostic();
  }
  if (!header.value().inline_form) {
    return go_error(Status::Unsupported, "gobuildinfo.pointer_mode",
                    "the pre-1.18 pointer form of Go buildinfo needs the image to resolve its "
                    "pointers; use read_gobuildinfo_of_image",
                    15);
  }
  auto version = decode_inline_string(section, kGoBuildInfoHeaderSize, kGoBuildInfoMaxVersionLength,
                                      "version");
  if (!version) {
    return version.diagnostic();
  }
  const auto modinfo =
      decode_inline_string(section, version.value().next, kGoBuildInfoMaxModinfoLength, "module");
  if (!modinfo) {
    return modinfo.diagnostic();
  }
  return finish(std::move(version.value().text), modinfo.value().text);
}

Result<GoBuildInfo> read_gobuildinfo_of_image(const BinaryImage& image,
                                              std::span<const std::byte> file) {
  if (image.format == BinaryFormat::Pe) {
    return GoBuildInfo{};  // a PE image has no named section for the blob
  }
  if (image.format != BinaryFormat::Elf && image.format != BinaryFormat::MachO) {
    return GoBuildInfo{};
  }
  const Section* found = nullptr;
  for (const Section& section : image.sections) {
    if (!section.has_file_data) {
      continue;
    }
    // The loader names Mach-O sections "<segment>,<section>". Go's linker puts
    // __go_buildinfo in __DATA (the G25-T1 darwin/arm64 fixture, Go 1.23), so
    // the section component is what is matched, as for the pclntab.
    const bool matches =
        (image.format == BinaryFormat::Elf && section.name == ".go.buildinfo") ||
        (image.format == BinaryFormat::MachO &&
         (section.name == "__go_buildinfo" || section.name.ends_with(",__go_buildinfo")));
    if (matches) {
      found = &section;
      break;
    }
  }
  if (found == nullptr) {
    return GoBuildInfo{};
  }
  if (!checked::in_range(found->file_offset, found->file_size, file.size())) {
    return go_error(Status::InvalidInput, "gobuildinfo.outside_file",
                    "the Go buildinfo section lies outside the file", found->file_offset);
  }
  const auto bytes = file.subspan(static_cast<std::size_t>(found->file_offset),
                                  static_cast<std::size_t>(found->file_size));
  const unsigned pointer_size = image.bits == 32 ? 4U : 8U;
  const auto header = parse_header(bytes, pointer_size, image.endian);
  if (!header) {
    return header.diagnostic();
  }
  if (header.value().inline_form) {
    return read_gobuildinfo(bytes, pointer_size, image.endian);
  }
  const std::uint64_t version_address = word_at(bytes, 16, pointer_size, image.endian);
  const std::uint64_t modinfo_address =
      word_at(bytes, 16 + pointer_size, pointer_size, image.endian);
  auto version = read_go_string(image, file, version_address, kGoBuildInfoMaxVersionLength,
                                pointer_size, image.endian, "version");
  if (!version) {
    return version.diagnostic();
  }
  const auto modinfo = read_go_string(image, file, modinfo_address, kGoBuildInfoMaxModinfoLength,
                                      pointer_size, image.endian, "module");
  if (!modinfo) {
    return modinfo.diagnostic();
  }
  return finish(std::move(version.value()), modinfo.value());
}

}  // namespace donkey
