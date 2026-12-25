#include "hex_inspector.h"

#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <string>

namespace donkey::ui {
namespace {

std::uint64_t read_uint_le(std::span<const std::uint8_t> bytes, std::size_t width) noexcept {
  std::uint64_t v = 0;
  for (std::size_t i = 0; i < width; ++i) {
    v |= static_cast<std::uint64_t>(bytes[i]) << (8U * i);
  }
  return v;
}

std::uint64_t read_uint_be(std::span<const std::uint8_t> bytes, std::size_t width) noexcept {
  std::uint64_t v = 0;
  for (std::size_t i = 0; i < width; ++i) {
    v = (v << 8U) | static_cast<std::uint64_t>(bytes[i]);
  }
  return v;
}

std::uint64_t read_uint(std::span<const std::uint8_t> bytes, std::size_t width,
                        Endian endian) noexcept {
  return endian == Endian::Big ? read_uint_be(bytes, width) : read_uint_le(bytes, width);
}

std::string format_hex(std::uint64_t value, std::size_t width) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "0x%0*" PRIx64, static_cast<int>(width * 2U), value);
  return buf;
}

std::string decode_uleb128(std::span<const std::uint8_t> bytes, bool& ok) {
  if (bytes.empty()) {
    ok = false;
    return "-";
  }
  std::uint64_t result = 0;
  unsigned shift = 0;
  for (std::size_t i = 0; i < bytes.size() && i < 10U; ++i) {
    const std::uint8_t byte = bytes[i];
    if (i == 9U && (byte > 1U)) {
      ok = false;
      return "(overflow)";
    }
    result |= static_cast<std::uint64_t>(byte & 0x7FU) << shift;
    if ((byte & 0x80U) == 0) {
      ok = true;
      char buf[64];
      std::snprintf(buf, sizeof(buf), "%" PRIu64 " (0x%" PRIx64 ")", result, result);
      return buf;
    }
    shift += 7U;
  }
  ok = false;
  return bytes.size() >= 10U ? "(overflow)" : "(truncated)";
}

std::string decode_sleb128(std::span<const std::uint8_t> bytes, bool& ok) {
  if (bytes.empty()) {
    ok = false;
    return "-";
  }
  std::uint64_t result = 0;
  unsigned shift = 0;
  std::uint8_t byte = 0;
  for (std::size_t i = 0; i < bytes.size() && i < 10U; ++i) {
    byte = bytes[i];
    if (i == 9U) {
      if ((byte & 0x80U) != 0 || (byte != 0x00U && byte != 0x7FU)) {
        ok = false;
        return "(overflow)";
      }
    }
    result |= static_cast<std::uint64_t>(byte & 0x7FU) << shift;
    shift += 7U;
    if ((byte & 0x80U) == 0) {
      if (shift < 64U && (byte & 0x40U) != 0) {
        result |= (~std::uint64_t{0}) << shift;
      }
      std::int64_t signed_val = 0;
      std::memcpy(&signed_val, &result, sizeof(signed_val));
      ok = true;
      char buf[64];
      std::snprintf(buf, sizeof(buf), "%" PRId64 " (0x%" PRIx64 ")", signed_val, result);
      return buf;
    }
  }
  ok = false;
  return bytes.size() >= 10U ? "(overflow)" : "(truncated)";
}

std::string format_ascii_preview(std::span<const std::uint8_t> bytes) {
  constexpr std::size_t kMaxBytes = 64;
  const std::size_t limit = bytes.size() < kMaxBytes ? bytes.size() : kMaxBytes;
  std::string out;
  for (std::size_t i = 0; i < limit; ++i) {
    const std::uint8_t b = bytes[i];
    if (b == 0) {
      break;
    }
    if (b >= 0x20U && b <= 0x7EU) {
      out.push_back(static_cast<char>(b));
    } else if (b == '\t') {
      out += "\\t";
    } else if (b == '\n') {
      out += "\\n";
    } else if (b == '\r') {
      out += "\\r";
    } else {
      char esc[8];
      std::snprintf(esc, sizeof(esc), "\\x%02x", static_cast<unsigned int>(b));
      out += esc;
    }
  }
  return out.empty() ? "\"\"" : ("\"" + out + "\"");
}

std::string format_utf16_preview(std::span<const std::uint8_t> bytes, Endian endian) {
  constexpr std::size_t kMaxUnits = 32;
  const std::size_t units = (bytes.size() / 2U) < kMaxUnits ? (bytes.size() / 2U) : kMaxUnits;
  std::string out;
  for (std::size_t i = 0; i < units; ++i) {
    const auto u = static_cast<std::uint16_t>(read_uint(bytes.subspan(i * 2U, 2U), 2U, endian));
    if (u == 0) {
      break;
    }
    if (u >= 0x20U && u <= 0x7EU) {
      out.push_back(static_cast<char>(u));
    } else {
      char esc[8];
      std::snprintf(esc, sizeof(esc), "\\u%04x", static_cast<unsigned int>(u));
      out += esc;
    }
  }
  return out.empty() ? "u\"\"" : ("u\"" + out + "\"");
}

}  // namespace

HexInspectorSnapshot inspect_hex_bytes(std::span<const std::uint8_t> bytes, Endian endian) {
  HexInspectorSnapshot snap;
  snap.endian = endian;
  snap.bytes_available = bytes.size();
  snap.rows.reserve(14);

  auto add_int = [&](const char* type_name, std::size_t width, bool is_signed) {
    if (bytes.size() < width) {
      snap.rows.push_back({type_name, "-", false});
      return;
    }
    const std::uint64_t raw = read_uint(bytes, width, endian);
    char buf[96];
    if (is_signed) {
      std::uint64_t ext = raw;
      const unsigned bits = static_cast<unsigned>(width * 8U);
      if (bits < 64U && (raw & (std::uint64_t{1} << (bits - 1U))) != 0) {
        ext |= (~std::uint64_t{0}) << bits;
      }
      std::int64_t sval = 0;
      std::memcpy(&sval, &ext, sizeof(sval));
      std::snprintf(buf, sizeof(buf), "%" PRId64 " (%s)", sval, format_hex(raw, width).c_str());
    } else {
      std::snprintf(buf, sizeof(buf), "%" PRIu64 " (%s)", raw, format_hex(raw, width).c_str());
    }
    snap.rows.push_back({type_name, buf, true});
  };

  add_int("int8", 1, true);
  add_int("uint8", 1, false);
  add_int("int16", 2, true);
  add_int("uint16", 2, false);
  add_int("int32", 4, true);
  add_int("uint32", 4, false);
  add_int("int64", 8, true);
  add_int("uint64", 8, false);

  if (bytes.size() >= 4U) {
    const auto bits = static_cast<std::uint32_t>(read_uint(bytes, 4U, endian));
    float f = 0.0f;
    std::memcpy(&f, &bits, sizeof(f));
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.6g", static_cast<double>(f));
    snap.rows.push_back({"float32", buf, true});
  } else {
    snap.rows.push_back({"float32", "-", false});
  }

  if (bytes.size() >= 8U) {
    const std::uint64_t bits = read_uint(bytes, 8U, endian);
    double d = 0.0;
    std::memcpy(&d, &bits, sizeof(d));
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.10g", d);
    snap.rows.push_back({"float64", buf, true});
  } else {
    snap.rows.push_back({"float64", "-", false});
  }

  bool uleb_ok = false;
  std::string uleb = decode_uleb128(bytes, uleb_ok);
  snap.rows.push_back({"ULEB128", std::move(uleb), uleb_ok});

  bool sleb_ok = false;
  std::string sleb = decode_sleb128(bytes, sleb_ok);
  snap.rows.push_back({"SLEB128", std::move(sleb), sleb_ok});

  if (!bytes.empty()) {
    snap.rows.push_back({"ASCII / UTF-8", format_ascii_preview(bytes), true});
  } else {
    snap.rows.push_back({"ASCII / UTF-8", "-", false});
  }

  if (bytes.size() >= 2U) {
    snap.rows.push_back({endian == Endian::Big ? "UTF-16BE" : "UTF-16LE",
                         format_utf16_preview(bytes, endian), true});
  } else {
    snap.rows.push_back({endian == Endian::Big ? "UTF-16BE" : "UTF-16LE", "-", false});
  }

  return snap;
}

}  // namespace donkey::ui
