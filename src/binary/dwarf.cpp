// Bounded DWARF 2-5 reader: functions, parameters, global variables and
// types from .debug_info, with source files from .debug_line headers.
//
// Every read goes through Cursor, which never reads outside its section;
// a malformed unit records a diagnostic and stops that unit only.

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string_view>
#include <tuple>
#include <unordered_map>

#include "donkey/binary/byte_reader.h"
#include "donkey/binary/debug_info.h"
#include "donkey/binary/inflate.h"
#include "donkey/binary/zstd.h"
#include "donkey/core/checked.h"

namespace donkey {
namespace {

// ---- tags, attributes and forms used here ------------------------------

constexpr std::uint16_t kTagArrayType = 0x01;
constexpr std::uint16_t kTagClassType = 0x02;
constexpr std::uint16_t kTagEnumerationType = 0x04;
constexpr std::uint16_t kTagFormalParameter = 0x05;
constexpr std::uint16_t kTagMember = 0x0d;
constexpr std::uint16_t kTagPointerType = 0x0f;
constexpr std::uint16_t kTagReferenceType = 0x10;
constexpr std::uint16_t kTagStructureType = 0x13;
constexpr std::uint16_t kTagSubroutineType = 0x15;
constexpr std::uint16_t kTagTypedef = 0x16;
constexpr std::uint16_t kTagUnionType = 0x17;
constexpr std::uint16_t kTagUnspecifiedParameters = 0x18;
constexpr std::uint16_t kTagSubrangeType = 0x21;
constexpr std::uint16_t kTagBaseType = 0x24;
constexpr std::uint16_t kTagConstType = 0x26;
constexpr std::uint16_t kTagSubprogram = 0x2e;
constexpr std::uint16_t kTagVariable = 0x34;
constexpr std::uint16_t kTagVolatileType = 0x35;
constexpr std::uint16_t kTagRestrictType = 0x37;
constexpr std::uint16_t kTagUnspecifiedType = 0x3b;
constexpr std::uint16_t kTagRvalueReferenceType = 0x42;

constexpr std::uint16_t kAtLocation = 0x02;
constexpr std::uint16_t kAtName = 0x03;
constexpr std::uint16_t kAtFrameBase = 0x40;
constexpr std::uint16_t kAtByteSize = 0x0b;
constexpr std::uint16_t kAtStmtList = 0x10;
constexpr std::uint16_t kAtLowPc = 0x11;
constexpr std::uint16_t kAtHighPc = 0x12;
constexpr std::uint16_t kAtProducer = 0x25;
constexpr std::uint16_t kAtUpperBound = 0x2f;
constexpr std::uint16_t kAtAbstractOrigin = 0x31;
constexpr std::uint16_t kAtCount = 0x37;
constexpr std::uint16_t kAtDataMemberLocation = 0x38;
constexpr std::uint16_t kAtBitOffset = 0x0c;
constexpr std::uint16_t kAtBitSize = 0x0d;
constexpr std::uint16_t kAtDataBitOffset = 0x6b;
constexpr std::uint16_t kAtDeclFile = 0x3a;
constexpr std::uint16_t kAtEncoding = 0x3e;
constexpr std::uint16_t kAtDeclLine = 0x3b;
constexpr std::uint16_t kAtDeclaration = 0x3c;
constexpr std::uint16_t kAtRanges = 0x55;
constexpr std::uint16_t kAtExternal = 0x3f;
constexpr std::uint16_t kAtSpecification = 0x47;
constexpr std::uint16_t kAtType = 0x49;
constexpr std::uint16_t kAtLinkageName = 0x6e;
constexpr std::uint16_t kAtStrOffsetsBase = 0x72;
constexpr std::uint16_t kAtAddrBase = 0x73;
constexpr std::uint16_t kAtRnglistsBase = 0x74;
constexpr std::uint16_t kAtMipsLinkageName = 0x2007;
constexpr std::size_t kMaxRangeEntries = 4096;
/// Range-list entries decoded over a whole file: many functions may name one long list.
constexpr std::size_t kMaxRangeWork = 4'000'000;

enum Form : std::uint16_t {
  kFormAddr = 0x01,
  kFormBlock2 = 0x03,
  kFormBlock4 = 0x04,
  kFormData2 = 0x05,
  kFormData4 = 0x06,
  kFormData8 = 0x07,
  kFormString = 0x08,
  kFormBlock = 0x09,
  kFormBlock1 = 0x0a,
  kFormData1 = 0x0b,
  kFormFlag = 0x0c,
  kFormSdata = 0x0d,
  kFormStrp = 0x0e,
  kFormUdata = 0x0f,
  kFormRefAddr = 0x10,
  kFormRef1 = 0x11,
  kFormRef2 = 0x12,
  kFormRef4 = 0x13,
  kFormRef8 = 0x14,
  kFormRefUdata = 0x15,
  kFormIndirect = 0x16,
  kFormSecOffset = 0x17,
  kFormExprloc = 0x18,
  kFormFlagPresent = 0x19,
  kFormStrx = 0x1a,
  kFormAddrx = 0x1b,
  kFormRefSup4 = 0x1c,
  kFormStrpSup = 0x1d,
  kFormData16 = 0x1e,
  kFormLineStrp = 0x1f,
  kFormRefSig8 = 0x20,
  kFormImplicitConst = 0x21,
  kFormLoclistx = 0x22,
  kFormRnglistx = 0x23,
  kFormRefSup8 = 0x24,
  kFormStrx1 = 0x25,
  kFormStrx2 = 0x26,
  kFormStrx3 = 0x27,
  kFormStrx4 = 0x28,
  kFormAddrx1 = 0x29,
  kFormAddrx2 = 0x2a,
  kFormAddrx3 = 0x2b,
  kFormAddrx4 = 0x2c,
  kFormGnuAddrIndex = 0x1f01,
  kFormGnuStrIndex = 0x1f02,
  kFormGnuRefAlt = 0x1f20,
  kFormGnuStrpAlt = 0x1f21,
};

constexpr std::size_t kMaxDepth = 256;
constexpr std::size_t kMaxAttributesPerAbbrev = 256;
constexpr std::size_t kMaxAbbrevsPerTable = 200000;
constexpr std::size_t kMaxNameLength = 1024;
constexpr std::size_t kMaxFilesPerLineTable = 100000;

using Bytes = std::span<const std::byte>;

/// Bounded little/big-endian reader over one section.
class Cursor {
 public:
  Cursor() = default;
  Cursor(Bytes bytes, bool big_endian) : bytes_(bytes), big_(big_endian) {}

  [[nodiscard]] bool ok() const noexcept { return ok_; }
  [[nodiscard]] std::uint64_t offset() const noexcept { return offset_; }
  [[nodiscard]] std::uint64_t size() const noexcept { return bytes_.size(); }
  [[nodiscard]] bool at_end() const noexcept { return !ok_ || offset_ >= bytes_.size(); }
  void seek(std::uint64_t offset) {
    if (offset > bytes_.size()) {
      ok_ = false;
      return;
    }
    offset_ = offset;
  }
  void skip(std::uint64_t count) {
    if (!ok_ || count > bytes_.size() - offset_) {
      ok_ = false;
      return;
    }
    offset_ += count;
  }
  std::uint64_t unsigned_bytes(std::size_t count) {
    if (!ok_ || count > 8 || count > bytes_.size() - offset_) {
      ok_ = false;
      return 0;
    }
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < count; ++i) {
      const auto byte = static_cast<std::uint64_t>(bytes_[offset_ + i]);
      if (big_) {
        value = (value << 8U) | byte;
      } else {
        value |= byte << (8U * i);
      }
    }
    offset_ += count;
    return value;
  }
  std::uint8_t u8() { return static_cast<std::uint8_t>(unsigned_bytes(1)); }
  std::uint16_t u16() { return static_cast<std::uint16_t>(unsigned_bytes(2)); }
  std::uint32_t u32() { return static_cast<std::uint32_t>(unsigned_bytes(4)); }
  std::uint64_t u64() { return unsigned_bytes(8); }
  std::uint64_t uleb() {
    std::uint64_t value = 0;
    unsigned shift = 0;
    while (ok_) {
      const std::uint8_t byte = u8();
      const auto payload = static_cast<std::uint64_t>(byte & 0x7FU);
      if ((shift >= 64 && payload != 0) || (shift == 63 && payload > 1)) {
        ok_ = false;  // bits beyond 64 would be lost
        return 0;
      }
      if (shift < 64) {
        value |= payload << shift;
      }
      if ((byte & 0x80U) == 0) {
        return value;
      }
      shift += 7;
      if (shift >= 64) {  // the tenth byte is the last a 64-bit value has
        ok_ = false;
      }
    }
    return 0;
  }
  std::int64_t sleb() {
    std::int64_t value = 0;
    unsigned shift = 0;
    std::uint8_t byte = 0;
    do {
      byte = u8();
      if (!ok_) {
        return 0;
      }
      if (shift < 64) {
        value |= static_cast<std::int64_t>(static_cast<std::uint64_t>(byte & 0x7FU) << shift);
      }
      shift += 7;
      if (shift > 70) {
        ok_ = false;
        return 0;
      }
    } while ((byte & 0x80U) != 0);
    if (shift < 64 && (byte & 0x40U) != 0) {
      value |= static_cast<std::int64_t>(~0ULL << shift);
    }
    return value;
  }
  std::string_view cstr() {
    if (!ok_) {
      return {};
    }
    const std::uint64_t start = offset_;
    while (offset_ < bytes_.size() && bytes_[offset_] != std::byte{0}) {
      ++offset_;
    }
    if (offset_ >= bytes_.size()) {
      ok_ = false;
      return {};
    }
    const std::string_view text(reinterpret_cast<const char*>(bytes_.data() + start),
                                static_cast<std::size_t>(offset_ - start));
    ++offset_;  // NUL
    return text;
  }
  Bytes block(std::uint64_t length) {
    if (!ok_ || length > bytes_.size() - offset_) {
      ok_ = false;
      return {};
    }
    const Bytes out =
        bytes_.subspan(static_cast<std::size_t>(offset_), static_cast<std::size_t>(length));
    offset_ += length;
    return out;
  }

 private:
  Bytes bytes_;
  std::uint64_t offset_ = 0;
  bool big_ = false;
  bool ok_ = true;
};

std::string bounded_name(std::string_view text) {
  std::string out(text.substr(0, kMaxNameLength));
  for (char& c : out) {
    if (static_cast<unsigned char>(c) < 0x20) {
      c = '?';  // control characters never reach a UI or a JSON writer raw
    }
  }
  return out;
}

struct AbbrevAttr {
  std::uint16_t attribute = 0;
  std::uint16_t form = 0;
  std::int64_t implicit_const = 0;
};

struct Abbrev {
  std::uint16_t tag = 0;
  bool has_children = false;
  std::vector<AbbrevAttr> attributes;
};

using AbbrevTable = std::unordered_map<std::uint64_t, Abbrev>;

/// A decoded attribute value; strings and addresses given by index are
/// resolved later through the unit's bases.
struct Value {
  std::uint16_t form = 0;
  std::uint64_t u = 0;
  std::int64_t s = 0;
  std::string_view str;
  Bytes block;
  bool is_ref = false;  ///< u is a .debug_info offset (already made absolute)
};

struct Sections {
  Bytes info, abbrev, str, line_str, str_offsets, addr, line, ranges, rnglists;
  bool big_endian = false;
};

struct Unit {
  std::uint64_t offset = 0;
  std::uint16_t version = 0;
  std::uint8_t address_size = 8;
  std::uint8_t offset_size = 4;
  std::uint64_t base_address = 0;
  std::uint64_t str_offsets_base = 0;
  bool has_str_offsets_base = false;
  std::uint64_t addr_base = 0;
  bool has_addr_base = false;
  std::uint64_t rnglists_base = 0;
  bool has_rnglists_base = false;
  std::vector<std::string> files;  ///< from the line table header
};

class Reader {
 public:
  Reader(const Sections& sections, const DebugInfoOptions& options, DebugInfo& out)
      : s_(sections), options_(options), out_(out) {}

  void run() {
    Cursor info(s_.info, s_.big_endian);
    while (!info.at_end()) {
      if (options_.cancellation_token.is_cancelled()) {
        break;
      }
      // PE sections are padded with zeros to the file alignment.
      if (only_zeros_from(info.offset())) {
        break;
      }
      if (!read_unit(info)) {
        break;
      }
    }
    if (options_.cancellation_token.is_cancelled()) {
      diag(Status::Cancelled, "dwarf.cancelled", "reading debug information was cancelled",
           info.offset());
    }
    if (range_work_ > kMaxRangeWork) {
      diag(Status::ResourceLimit, "dwarf.range_limit",
           "too many address range entries; some functions were not read", first_ranged_function_);
    }
    if (ranged_functions_ != 0) {
      diag(Status::Partial, "dwarf.ranges_unsupported",
           std::to_string(ranged_functions_) +
               " function(s) described by DW_AT_ranges were not read",
           first_ranged_function_);
    }
    // Units read before a stop are kept: resolve and sort them either way.
    resolve_references();
  }

  [[nodiscard]] bool only_zeros_from(std::uint64_t offset) const {
    for (std::uint64_t i = offset; i < s_.info.size(); ++i) {
      if (s_.info[static_cast<std::size_t>(i)] != std::byte{0}) {
        return false;
      }
    }
    return true;
  }

 private:
  void diag(Status status, std::string code, std::string message, std::uint64_t offset) {
    out_.partial = true;
    if (out_.diagnostics.size() < 64) {
      out_.diagnostics.push_back(
          Diagnostic::make(status, std::move(code), std::move(message), offset));
    }
  }

  const AbbrevTable* abbrevs_at(std::uint64_t offset) {
    if (auto it = abbrev_cache_.find(offset); it != abbrev_cache_.end()) {
      return &it->second;
    }
    Cursor c(s_.abbrev, s_.big_endian);
    c.seek(offset);
    AbbrevTable table;
    while (c.ok() && !c.at_end()) {
      const std::uint64_t code = c.uleb();
      if (code == 0 || !c.ok()) {
        break;
      }
      Abbrev abbrev;
      abbrev.tag = static_cast<std::uint16_t>(c.uleb());
      abbrev.has_children = c.u8() != 0;
      while (c.ok()) {
        AbbrevAttr attr;
        attr.attribute = static_cast<std::uint16_t>(c.uleb());
        attr.form = static_cast<std::uint16_t>(c.uleb());
        if (attr.attribute == 0 && attr.form == 0) {
          break;
        }
        if (attr.form == kFormImplicitConst) {
          attr.implicit_const = c.sleb();
        }
        if (abbrev.attributes.size() >= kMaxAttributesPerAbbrev) {
          return nullptr;
        }
        abbrev.attributes.push_back(attr);
      }
      if (table.size() >= kMaxAbbrevsPerTable) {
        return nullptr;
      }
      table.emplace(code, std::move(abbrev));
    }
    if (!c.ok()) {
      return nullptr;
    }
    return &abbrev_cache_.emplace(offset, std::move(table)).first->second;
  }

  /// Decode one attribute value. False on a malformed or unknown form.
  bool read_value(Cursor& c, const Unit& unit, std::uint16_t form, std::int64_t implicit, Value& v,
                  int indirection = 0) {
    v = Value{};
    v.form = form;
    switch (form) {
      case kFormAddr:
        v.u = c.unsigned_bytes(unit.address_size);
        break;
      case kFormData1:
      case kFormRef1:
      case kFormFlag:
      case kFormStrx1:
      case kFormAddrx1:
        v.u = c.u8();
        break;
      case kFormData2:
      case kFormRef2:
      case kFormStrx2:
      case kFormAddrx2:
        v.u = c.u16();
        break;
      case kFormStrx3:
      case kFormAddrx3:
        v.u = c.unsigned_bytes(3);
        break;
      case kFormData4:
      case kFormRef4:
      case kFormRefSup4:
      case kFormStrx4:
      case kFormAddrx4:
        v.u = c.u32();
        break;
      case kFormData8:
      case kFormRef8:
      case kFormRefSig8:
      case kFormRefSup8:
        v.u = c.u64();
        break;
      case kFormData16:
        v.block = c.block(16);
        break;
      case kFormSdata:
        v.s = c.sleb();
        v.u = static_cast<std::uint64_t>(v.s);
        break;
      case kFormUdata:
      case kFormRefUdata:
      case kFormStrx:
      case kFormAddrx:
      case kFormLoclistx:
      case kFormRnglistx:
      case kFormGnuAddrIndex:
      case kFormGnuStrIndex:
        v.u = c.uleb();
        break;
      case kFormString:
        v.str = c.cstr();
        break;
      case kFormStrp:
      case kFormLineStrp:
      case kFormSecOffset:
      case kFormStrpSup:
      case kFormGnuRefAlt:
      case kFormGnuStrpAlt:
        v.u = c.unsigned_bytes(unit.offset_size);
        break;
      case kFormRefAddr:
        v.u = c.unsigned_bytes(unit.version <= 2 ? unit.address_size : unit.offset_size);
        break;
      case kFormBlock1:
        v.block = c.block(c.u8());
        break;
      case kFormBlock2:
        v.block = c.block(c.u16());
        break;
      case kFormBlock4:
        v.block = c.block(c.u32());
        break;
      case kFormBlock:
      case kFormExprloc:
        v.block = c.block(c.uleb());
        break;
      case kFormFlagPresent:
        v.u = 1;
        break;
      case kFormImplicitConst:
        v.s = implicit;
        v.u = static_cast<std::uint64_t>(implicit);
        break;
      case kFormIndirect: {
        if (indirection > 0) {
          return false;
        }
        const auto real = static_cast<std::uint16_t>(c.uleb());
        return c.ok() && read_value(c, unit, real, implicit, v, indirection + 1);
      }
      default:
        return false;
    }
    if (form == kFormRef1 || form == kFormRef2 || form == kFormRef4 || form == kFormRef8 ||
        form == kFormRefUdata) {
      v.u += unit.offset;  // unit-relative -> .debug_info offset
      v.is_ref = true;
    } else if (form == kFormRefAddr) {
      v.is_ref = true;
    }
    return c.ok();
  }

  std::string string_of(const Value& v, const Unit& unit) const {
    auto from_section = [](Bytes section, std::uint64_t offset) -> std::string {
      if (offset >= section.size()) {
        return {};
      }
      Cursor c(section, false);
      c.seek(offset);
      return bounded_name(c.cstr());
    };
    switch (v.form) {
      case kFormString:
        return bounded_name(v.str);
      case kFormStrp:
        return from_section(s_.str, v.u);
      case kFormLineStrp:
        return from_section(s_.line_str, v.u);
      case kFormStrx:
      case kFormStrx1:
      case kFormStrx2:
      case kFormStrx3:
      case kFormStrx4:
      case kFormGnuStrIndex: {
        // DWARF 5 default: the table header is 8 (32-bit) or 16 (64-bit) bytes.
        const std::uint64_t base =
            unit.has_str_offsets_base ? unit.str_offsets_base : (unit.offset_size == 8 ? 16U : 8U);
        Cursor c(s_.str_offsets, s_.big_endian);
        if (v.u > (s_.str_offsets.size() / unit.offset_size)) {
          return {};
        }
        c.seek(base + v.u * unit.offset_size);
        const std::uint64_t offset = c.unsigned_bytes(unit.offset_size);
        return c.ok() ? from_section(s_.str, offset) : std::string();
      }
      default:
        return {};
    }
  }

  std::optional<std::uint64_t> addr_at_index(std::uint64_t index, const Unit& unit) const {
    if (unit.address_size == 0 || unit.address_size > 8) {
      return std::nullopt;
    }
    const std::uint64_t base = unit.has_addr_base ? unit.addr_base : 8U;
    std::uint64_t scaled = 0;
    std::uint64_t entry_offset = 0;
    if (checked::mul_overflow(index, static_cast<std::uint64_t>(unit.address_size), scaled) ||
        checked::add_overflow(base, scaled, entry_offset)) {
      return std::nullopt;
    }
    Cursor c(s_.addr, s_.big_endian);
    c.seek(entry_offset);
    const std::uint64_t address = c.unsigned_bytes(unit.address_size);
    if (!c.ok()) {
      return std::nullopt;
    }
    return address;
  }

  std::optional<std::uint64_t> address_of(const Value& v, const Unit& unit) const {
    switch (v.form) {
      case kFormAddr:
        return v.u;
      case kFormAddrx:
      case kFormAddrx1:
      case kFormAddrx2:
      case kFormAddrx3:
      case kFormAddrx4:
      case kFormGnuAddrIndex:
        return addr_at_index(v.u, unit);
      default:
        return std::nullopt;
    }
  }

  bool read_ranges_v4(std::uint64_t offset, const Unit& unit,
                      std::vector<DebugAddressRange>& out) const {
    if (s_.ranges.empty() || (unit.address_size != 4 && unit.address_size != 8)) {
      return false;
    }
    Cursor c(s_.ranges, s_.big_endian);
    c.seek(offset);
    if (!c.ok()) {
      return false;
    }
    const std::uint64_t max_addr =
        unit.address_size == 4 ? 0xffffffffULL : std::numeric_limits<std::uint64_t>::max();
    std::uint64_t base = unit.base_address;
    for (std::size_t i = 0; i < kMaxRangeEntries; ++i) {
      if (++range_work_ > kMaxRangeWork) {
        return false;
      }
      const std::uint64_t begin = c.unsigned_bytes(unit.address_size);
      const std::uint64_t end = c.unsigned_bytes(unit.address_size);
      if (!c.ok()) {
        return false;
      }
      if (begin == 0 && end == 0) {
        return true;
      }
      if (begin == max_addr) {
        base = end;
        continue;
      }
      std::uint64_t start = 0;
      std::uint64_t stop = 0;
      if (checked::add_overflow(base, begin, start) || checked::add_overflow(base, end, stop)) {
        return false;
      }
      if (stop > start) {
        out.push_back(DebugAddressRange{start, stop});
      }
    }
    return false;
  }

  bool read_rnglists_v5(const Value& v, const Unit& unit,
                        std::vector<DebugAddressRange>& out) const {
    if (s_.rnglists.empty() || (unit.address_size != 4 && unit.address_size != 8)) {
      return false;
    }
    std::uint64_t list_offset = 0;
    if (v.form == kFormSecOffset || v.form == kFormData4 || v.form == kFormData8) {
      list_offset = v.u;
    } else if (v.form == kFormRnglistx) {
      std::uint64_t base = 0;
      std::uint8_t offset_size = unit.offset_size;
      std::uint64_t contribution_end = 0;  // one past the last byte of the unit's contribution
      // Reads the length field at `at` and sets the end; false if it leaves the section.
      const auto read_length = [&](Cursor& hdr) {
        std::uint64_t length = hdr.u32();
        offset_size = 4;
        if (length == 0xffffffffULL) {
          length = hdr.u64();
          offset_size = 8;
        }
        return hdr.ok() && !checked::add_overflow(hdr.offset(), length, contribution_end) &&
               contribution_end <= s_.rnglists.size();
      };
      if (unit.has_rnglists_base) {
        // `base` is just past the contribution's header, whose last fields are the version,
        // the address and selector sizes and the offset count the index must be below.
        base = unit.rnglists_base;
        if (base < 8 || base > s_.rnglists.size()) {
          return false;
        }
        // The length field is 4 bytes, or 12 in a 64-bit contribution.
        const std::uint64_t header_size = unit.offset_size == 8 ? 20 : 12;
        if (base < header_size) {
          return false;
        }
        Cursor hdr(s_.rnglists, s_.big_endian);
        hdr.seek(base - header_size);
        if (!read_length(hdr) || offset_size != unit.offset_size) {
          return false;
        }
        const std::uint16_t ver = hdr.u16();
        const std::uint8_t addr_size = hdr.u8();
        const std::uint8_t seg_size = hdr.u8();
        const std::uint32_t offset_count = hdr.u32();
        if (!hdr.ok() || ver != 5 || addr_size != unit.address_size || seg_size != 0 ||
            v.u >= offset_count) {
          return false;
        }
      } else {
        Cursor hdr(s_.rnglists, s_.big_endian);
        if (!read_length(hdr)) {
          return false;
        }
        const std::uint16_t ver = hdr.u16();
        const std::uint8_t addr_size = hdr.u8();
        const std::uint8_t seg_size = hdr.u8();
        const std::uint32_t offset_count = hdr.u32();
        if (!hdr.ok() || ver != 5 || addr_size != unit.address_size || seg_size != 0 ||
            v.u >= offset_count) {
          return false;
        }
        base = hdr.offset();
      }
      std::uint64_t scaled = 0;
      std::uint64_t entry_off = 0;
      if (checked::mul_overflow(v.u, static_cast<std::uint64_t>(offset_size), scaled) ||
          checked::add_overflow(base, scaled, entry_off)) {
        return false;
      }
      Cursor tbl(s_.rnglists, s_.big_endian);
      tbl.seek(entry_off);
      const std::uint64_t rel = tbl.unsigned_bytes(offset_size);
      if (!tbl.ok() || checked::add_overflow(base, rel, list_offset) ||
          list_offset >= contribution_end) {
        return false;
      }
    } else {
      return false;
    }

    Cursor c(s_.rnglists, s_.big_endian);
    c.seek(list_offset);
    if (!c.ok()) {
      return false;
    }
    std::uint64_t base = unit.base_address;
    for (std::size_t i = 0; i < kMaxRangeEntries; ++i) {
      if (++range_work_ > kMaxRangeWork) {
        return false;
      }
      const std::uint8_t kind = c.u8();
      if (!c.ok()) {
        return false;
      }
      switch (kind) {
        case 0x00:  // DW_RLE_end_of_list
          return true;
        case 0x01: {  // DW_RLE_base_addressx
          const auto addr = addr_at_index(c.uleb(), unit);
          if (!c.ok() || !addr) {
            return false;
          }
          base = *addr;
          break;
        }
        case 0x02: {  // DW_RLE_startx_endx
          const auto a = addr_at_index(c.uleb(), unit);
          const auto b = addr_at_index(c.uleb(), unit);
          if (!c.ok() || !a || !b) {
            return false;
          }
          if (*b > *a) {
            out.push_back(DebugAddressRange{*a, *b});
          }
          break;
        }
        case 0x03: {  // DW_RLE_startx_length
          const auto a = addr_at_index(c.uleb(), unit);
          const std::uint64_t len = c.uleb();
          std::uint64_t end = 0;
          if (!c.ok() || !a || checked::add_overflow(*a, len, end)) {
            return false;
          }
          if (len > 0) {
            out.push_back(DebugAddressRange{*a, end});
          }
          break;
        }
        case 0x04: {  // DW_RLE_offset_pair
          const std::uint64_t o1 = c.uleb();
          const std::uint64_t o2 = c.uleb();
          std::uint64_t start = 0;
          std::uint64_t end = 0;
          if (!c.ok() || checked::add_overflow(base, o1, start) ||
              checked::add_overflow(base, o2, end)) {
            return false;
          }
          if (end > start) {
            out.push_back(DebugAddressRange{start, end});
          }
          break;
        }
        case 0x05:  // DW_RLE_base_address
          base = c.unsigned_bytes(unit.address_size);
          if (!c.ok()) {
            return false;
          }
          break;
        case 0x06: {  // DW_RLE_start_end
          const std::uint64_t a = c.unsigned_bytes(unit.address_size);
          const std::uint64_t b = c.unsigned_bytes(unit.address_size);
          if (!c.ok()) {
            return false;
          }
          if (b > a) {
            out.push_back(DebugAddressRange{a, b});
          }
          break;
        }
        case 0x07: {  // DW_RLE_start_length
          const std::uint64_t a = c.unsigned_bytes(unit.address_size);
          const std::uint64_t len = c.uleb();
          std::uint64_t end = 0;
          if (!c.ok() || checked::add_overflow(a, len, end)) {
            return false;
          }
          if (len > 0) {
            out.push_back(DebugAddressRange{a, end});
          }
          break;
        }
        default:
          return false;
      }
    }
    return false;
  }

  static bool is_constant_form(std::uint16_t form) {
    return form == kFormData1 || form == kFormData2 || form == kFormData4 || form == kFormData8 ||
           form == kFormUdata || form == kFormSdata || form == kFormImplicitConst;
  }

  /// DW_OP_fbreg with its signed offset, the whole location expression.
  std::optional<std::int64_t> fbreg_offset(const Value& v) const {
    if (v.block.empty()) {
      return std::nullopt;
    }
    Cursor c(v.block, s_.big_endian);
    if (c.u8() != 0x91) {  // DW_OP_fbreg
      return std::nullopt;
    }
    const std::int64_t offset = c.sleb();
    return c.ok() && c.at_end() ? std::optional<std::int64_t>(offset) : std::nullopt;
  }

  /// DW_OP_addr / DW_OP_addrx at the start of a location expression.
  std::optional<std::uint64_t> static_location(const Value& v, const Unit& unit) const {
    if (v.block.empty()) {
      return std::nullopt;
    }
    Cursor c(v.block, s_.big_endian);
    const std::uint8_t op = c.u8();
    if (op == 0x03) {  // DW_OP_addr
      const std::uint64_t address = c.unsigned_bytes(unit.address_size);
      return c.ok() && c.at_end() ? std::optional<std::uint64_t>(address) : std::nullopt;
    }
    if (op == 0xa1 || op == 0xfb) {  // DW_OP_addrx, DW_OP_GNU_addr_index
      Value index;
      index.form = kFormAddrx;
      index.u = c.uleb();
      return c.ok() && c.at_end() ? address_of(index, unit) : std::nullopt;
    }
    return std::nullopt;
  }

  void read_line_files(Unit& unit, std::uint64_t offset, const std::string& comp_dir,
                       const std::string& unit_name) {
    Cursor c(s_.line, s_.big_endian);
    c.seek(offset);
    std::uint64_t length = c.u32();
    std::uint8_t offset_size = 4;
    if (length == 0xffffffffULL) {
      length = c.u64();
      offset_size = 8;
    }
    const std::uint16_t version = c.u16();
    if (!c.ok() || version < 2 || version > 5) {
      return;
    }
    Unit line_unit = unit;
    line_unit.offset_size = offset_size;
    if (version >= 5) {
      line_unit.address_size = c.u8();
      c.u8();  // segment selector size
    }
    c.unsigned_bytes(offset_size);  // header_length
    c.u8();                         // minimum_instruction_length
    if (version >= 4) {
      c.u8();  // maximum_operations_per_instruction
    }
    c.u8();  // default_is_stmt
    c.u8();  // line_base
    c.u8();  // line_range
    const std::uint8_t opcode_base = c.u8();
    for (int i = 1; i < opcode_base && c.ok(); ++i) {
      c.u8();
    }
    std::vector<std::string> directories;
    std::vector<std::string> files;
    if (version < 5) {
      directories.push_back(comp_dir);
      while (c.ok() && directories.size() < kMaxFilesPerLineTable) {
        const std::string_view dir = c.cstr();
        if (dir.empty()) {
          break;
        }
        directories.emplace_back(bounded_name(dir));
      }
      files.push_back(unit_name);  // index 0 is unused before DWARF 5
      while (c.ok() && files.size() < kMaxFilesPerLineTable) {
        const std::string_view name = c.cstr();
        if (name.empty()) {
          break;
        }
        const std::uint64_t dir = c.uleb();
        c.uleb();  // mtime
        c.uleb();  // length
        std::string path = bounded_name(name);
        if (!path.empty() && path.front() != '/' && dir < directories.size() &&
            !directories[dir].empty()) {
          path = directories[dir] + "/" + path;
        }
        files.push_back(std::move(path));
      }
    } else {
      auto read_entries = [&](std::vector<std::string>& names, std::vector<std::uint64_t>* dirs) {
        const std::uint8_t format_count = c.u8();
        std::vector<std::pair<std::uint64_t, std::uint16_t>> formats;
        for (int i = 0; i < format_count && c.ok(); ++i) {
          const std::uint64_t content = c.uleb();
          const auto form = static_cast<std::uint16_t>(c.uleb());
          formats.emplace_back(content, form);
        }
        const std::uint64_t count = c.uleb();
        if (count > kMaxFilesPerLineTable) {
          return false;
        }
        for (std::uint64_t i = 0; i < count && c.ok(); ++i) {
          std::string path;
          std::uint64_t dir = 0;
          for (const auto& [content, form] : formats) {
            Value v;
            if (!read_value(c, line_unit, form, 0, v)) {
              return false;
            }
            if (content == 1) {  // DW_LNCT_path
              path = string_of(v, unit);
            } else if (content == 2) {  // DW_LNCT_directory_index
              dir = v.u;
            }
          }
          names.push_back(std::move(path));
          if (dirs != nullptr) {
            dirs->push_back(dir);
          }
        }
        return c.ok();
      };
      std::vector<std::uint64_t> file_dirs;
      if (!read_entries(directories, nullptr) || !read_entries(files, &file_dirs)) {
        return;
      }
      for (std::size_t i = 0; i < files.size(); ++i) {
        if (!files[i].empty() && files[i].front() != '/' && file_dirs[i] < directories.size() &&
            !directories[file_dirs[i]].empty()) {
          files[i] = directories[file_dirs[i]] + "/" + files[i];
        }
      }
    }
    (void)length;
    unit.files = std::move(files);
  }

  struct Entry {
    std::uint64_t offset = 0;
    std::uint16_t tag = 0;
    std::string name;
    std::string linkage_name;
    std::optional<std::uint64_t> low_pc;
    std::optional<Value> high_pc;
    std::optional<Value> ranges;
    std::uint64_t type = 0;
    std::uint64_t byte_size = 0;
    std::uint8_t encoding = 0;
    std::uint64_t count = 0;
    bool has_count = false;  ///< DW_AT_count was given (it may be zero)
    std::optional<std::int64_t> upper_bound;
    std::uint64_t member_offset = 0;
    bool bit_field = false;  ///< DW_AT_bit_size or a bit offset was given
    std::optional<std::uint64_t> location;
    /// DW_OP_fbreg: the offset from the frame base, for a variable kept in the frame.
    std::optional<std::int64_t> frame_offset;
    /// DW_AT_frame_base is DW_OP_call_frame_cfa (the subprogram's frame offsets are from the CFA).
    bool frame_base_cfa = false;
    /// DW_AT_frame_base is DW_OP_reg6 (rbp, as Clang emits at -O0): the offsets are from rbp.
    bool frame_base_rbp = false;
    std::uint64_t specification = 0;
    std::uint64_t abstract_origin = 0;
    std::uint64_t decl_file = 0;
    bool has_decl_file = false;
    std::uint32_t decl_line = 0;
    bool external = false;
    bool declaration = false;
    bool has_ranges = false;  // DW_AT_ranges: code in range lists, not low_pc/high_pc
  };

  /// Records a parameter or local of the subprogram at `parent` that the frame holds at a
  /// DW_OP_fbreg offset, when that subprogram's frame base is the CFA.
  void add_stack_slot(std::uint64_t parent, const Entry& e, bool is_parameter) {
    if (!e.frame_offset.has_value() || cfa_subprograms_.count(parent) == 0) {
      return;
    }
    const auto it = function_index_.find(parent);
    if (it == function_index_.end()) {
      return;
    }
    DebugStackSlot slot;
    slot.name = e.name;
    slot.type = e.type;
    // rbp is the CFA minus 16 after the standard `push rbp; mov rbp, rsp` prologue, so an
    // offset from rbp is 16 less than the same offset from the CFA. Only functions whose frame
    // base is rbp are adjusted; a frame base of rbp is a claim about the prologue, not checked.
    slot.cfa_offset = *e.frame_offset - (rbp_subprograms_.count(parent) != 0 ? 16 : 0);
    slot.is_parameter = is_parameter;
    slot.line = e.decl_line;
    out_.functions[it->second].stack_slots.push_back(std::move(slot));
  }

  bool read_unit(Cursor& info) {
    Unit unit;
    unit.offset = info.offset();
    std::uint64_t length = info.u32();
    if (length == 0xffffffffULL) {
      length = info.u64();
      unit.offset_size = 8;
    } else if (length >= 0xfffffff0ULL) {
      diag(Status::InvalidInput, "dwarf.bad_unit_length", "reserved unit length", unit.offset);
      return false;
    }
    const std::uint64_t contents = info.offset();
    if (!info.ok() || length > info.size() - contents) {
      diag(Status::InvalidInput, "dwarf.unit_out_of_bounds",
           "compile unit extends past .debug_info", unit.offset);
      return false;
    }
    const std::uint64_t unit_end = contents + length;
    unit.version = info.u16();
    std::uint64_t abbrev_offset = 0;
    if (unit.version >= 5) {
      const std::uint8_t unit_type = info.u8();
      unit.address_size = info.u8();
      abbrev_offset = info.unsigned_bytes(unit.offset_size);
      if (unit_type == 2 || unit_type == 6) {  // type units: signature + type offset
        info.skip(8 + unit.offset_size);
      } else if (unit_type == 4 || unit_type == 5) {  // skeleton / split: dwo id
        info.skip(8);
        if (unit_type == 4) {
          diag(Status::Unsupported, "dwarf.split_unsupported",
               "split DWARF: the entries are in a .dwo file, which is not read", unit.offset);
        }
      }
    } else if (unit.version >= 2) {
      abbrev_offset = info.unsigned_bytes(unit.offset_size);
      unit.address_size = info.u8();
    }
    if (!info.ok() || unit.version < 2 || unit.version > 5 ||
        (unit.address_size != 4 && unit.address_size != 8 && unit.address_size != 2)) {
      diag(Status::Unsupported, "dwarf.unsupported_unit",
           "unsupported DWARF version or address size", unit.offset);
      info.seek(unit_end);
      return info.ok();
    }
    const AbbrevTable* abbrevs = abbrevs_at(abbrev_offset);
    if (abbrevs == nullptr) {
      diag(Status::InvalidInput, "dwarf.bad_abbrev", "malformed abbreviation table", abbrev_offset);
      info.seek(unit_end);
      return info.ok();
    }
    ++out_.compile_units;
    out_.min_version =
        out_.min_version == 0 ? unit.version : std::min(out_.min_version, unit.version);
    out_.max_version = std::max(out_.max_version, unit.version);

    Cursor c(s_.info.first(static_cast<std::size_t>(unit_end)), s_.big_endian);
    c.seek(info.offset());
    std::vector<std::uint64_t> parents;  // DIE offsets of open entries with children
    std::vector<std::uint16_t> parent_tags;
    std::size_t depth = 0;
    bool first = true;
    std::string comp_dir;
    std::string unit_name;

    while (c.ok() && !c.at_end()) {
      const std::uint64_t die_offset = c.offset();
      const std::uint64_t code = c.uleb();
      if (!c.ok()) {
        break;
      }
      if (code == 0) {
        if (depth > 0) {
          --depth;
          parents.pop_back();
          parent_tags.pop_back();
        }
        continue;
      }
      if (++entries_ > options_.max_entries) {
        diag(Status::ResourceLimit, "dwarf.entry_limit", "too many debugging entries", die_offset);
        return false;
      }
      const auto it = abbrevs->find(code);
      if (it == abbrevs->end()) {
        diag(Status::InvalidInput, "dwarf.unknown_abbrev", "entry uses an undefined abbreviation",
             die_offset);
        break;
      }
      const Abbrev& abbrev = it->second;
      Entry e;
      e.offset = die_offset;
      e.tag = abbrev.tag;
      std::vector<std::pair<AbbrevAttr, Value>> deferred;  // CU strings before their base
      bool bad = false;
      for (const AbbrevAttr& attr : abbrev.attributes) {
        Value v;
        if (!read_value(c, unit, attr.form, attr.implicit_const, v)) {
          bad = true;
          break;
        }
        if (first) {
          deferred.emplace_back(attr, v);
          if (attr.attribute == kAtStrOffsetsBase) {
            unit.str_offsets_base = v.u;
            unit.has_str_offsets_base = true;
          } else if (attr.attribute == kAtAddrBase) {
            unit.addr_base = v.u;
            unit.has_addr_base = true;
          } else if (attr.attribute == kAtRnglistsBase) {
            unit.rnglists_base = v.u;
            unit.has_rnglists_base = true;
          }
          continue;
        }
        apply(e, attr.attribute, v, unit);
      }
      if (bad) {
        diag(Status::InvalidInput, "dwarf.bad_attribute", "malformed or unsupported attribute form",
             die_offset);
        break;
      }
      if (first) {
        first = false;
        std::uint64_t stmt_list = 0;
        bool has_lines = false;
        for (const auto& [attr, v] : deferred) {
          apply(e, attr.attribute, v, unit);
          if (attr.attribute == 0x1b) {  // DW_AT_comp_dir
            comp_dir = string_of(v, unit);
          } else if (attr.attribute == kAtStmtList) {
            stmt_list = v.u;
            has_lines = true;
          } else if (attr.attribute == kAtProducer) {
            const std::string producer = string_of(v, unit);
            if (!producer.empty() && out_.producers.size() < 32 &&
                std::find(out_.producers.begin(), out_.producers.end(), producer) ==
                    out_.producers.end()) {
              out_.producers.push_back(producer);
            }
          }
        }
        unit_name = e.name;
        unit.base_address = e.low_pc.value_or(0);
        if (has_lines) {
          read_line_files(unit, stmt_list, comp_dir, unit_name);
        }
      }

      const std::uint16_t parent_tag = parent_tags.empty() ? 0 : parent_tags.back();
      const std::uint64_t parent = parents.empty() ? 0 : parents.back();
      if ((++entries_read_ % 1024U) == 0U && options_.cancellation_token.is_cancelled()) {
        break;
      }
      record(e, unit, parent_tag, parent);

      if (abbrev.has_children) {
        if (++depth > kMaxDepth) {
          diag(Status::ResourceLimit, "dwarf.too_deep", "entries nested too deeply", die_offset);
          break;
        }
        parents.push_back(die_offset);
        parent_tags.push_back(e.tag);
      }
    }
    if (!c.ok()) {
      diag(Status::InvalidInput, "dwarf.truncated_unit", "compile unit ends inside an entry",
           unit.offset);
    }
    info.seek(unit_end);
    return info.ok();
  }

  void apply(Entry& e, std::uint16_t attribute, const Value& v, const Unit& unit) {
    switch (attribute) {
      case kAtName:
        e.name = string_of(v, unit);
        break;
      case kAtLinkageName:
      case kAtMipsLinkageName:
        e.linkage_name = string_of(v, unit);
        break;
      case kAtLowPc:
        e.low_pc = address_of(v, unit);
        break;
      case kAtHighPc:
        e.high_pc = v;
        break;
      case kAtType:
        if (v.is_ref) {
          e.type = v.u;
        }
        break;
      case kAtByteSize:
        if (is_constant_form(v.form)) {
          e.byte_size = v.u;
        }
        break;
      case kAtEncoding:
        if (is_constant_form(v.form)) {
          e.encoding = static_cast<std::uint8_t>(v.u);
        }
        break;
      case kAtCount:
        if (is_constant_form(v.form)) {
          e.count = v.u;
          e.has_count = true;
        }
        break;
      case kAtUpperBound:
        if (is_constant_form(v.form)) {
          e.upper_bound = v.form == kFormSdata || v.form == kFormImplicitConst
                              ? v.s
                              : static_cast<std::int64_t>(v.u);
        }
        break;
      case kAtBitOffset:
      case kAtBitSize:
      case kAtDataBitOffset:
        e.bit_field = true;
        break;
      case kAtDataMemberLocation:
        if (is_constant_form(v.form)) {
          e.member_offset = v.u;
        } else if (!v.block.empty()) {
          Cursor c(v.block, s_.big_endian);
          if (c.u8() == 0x23) {  // DW_OP_plus_uconst
            e.member_offset = c.uleb();
          }
        }
        break;
      case kAtLocation:
        e.location = static_location(v, unit);
        e.frame_offset = fbreg_offset(v);
        break;
      case kAtFrameBase:
        if (v.block.size() == 1 &&
            static_cast<std::uint8_t>(v.block[0]) == 0x9c) {  // DW_OP_call_frame_cfa
          e.frame_base_cfa = true;
        } else if (v.block.size() == 1 && static_cast<std::uint8_t>(v.block[0]) == 0x56) {
          e.frame_base_rbp = true;  // DW_OP_reg6
        }
        break;
      case kAtSpecification:
        if (v.is_ref) {
          e.specification = v.u;
        }
        break;
      case kAtAbstractOrigin:
        if (v.is_ref) {
          e.abstract_origin = v.u;
        }
        break;
      case kAtDeclFile:
        e.decl_file = v.u;
        e.has_decl_file = true;
        break;
      case kAtDeclLine:
        e.decl_line = static_cast<std::uint32_t>(v.u);
        break;
      case kAtExternal:
        e.external = v.u != 0;
        break;
      case kAtDeclaration:
        e.declaration = v.u != 0;
        break;
      case kAtRanges:
        e.has_ranges = true;
        e.ranges = v;
        break;
      default:
        break;
    }
  }

  DebugProvenance provenance(const Entry& e, const Unit& unit) const {
    return DebugProvenance{"DWARF", unit.version, unit.offset, e.offset};
  }

  void record(const Entry& e, const Unit& unit, std::uint16_t parent_tag, std::uint64_t parent) {
    if (!e.name.empty()) {
      names_[e.offset] = e.name;
    }
    if (!e.linkage_name.empty()) {
      linkage_[e.offset] = e.linkage_name;
    }
    if (e.specification != 0) {
      links_[e.offset] = e.specification;
    } else if (e.abstract_origin != 0) {
      links_[e.offset] = e.abstract_origin;
    }
    if (e.type != 0) {
      die_types_[e.offset] = e.type;
    }
    const std::string file = e.has_decl_file && e.decl_file < unit.files.size()
                                 ? unit.files[e.decl_file]
                                 : std::string();
    if (!file.empty()) {
      sources_[e.offset] = {file, e.decl_line};
    }

    switch (e.tag) {
      case kTagSubprogram: {
        if (e.declaration || (!e.low_pc.has_value() && !e.ranges.has_value())) {
          return;
        }
        // Before the range list is decoded, so the limit also bounds that work.
        if (out_.functions.size() >= options_.max_functions) {
          diag(Status::ResourceLimit, "dwarf.function_limit", "too many functions", e.offset);
          return;
        }
        DebugFunction f;
        if (!e.low_pc.has_value()) {
          if (e.ranges.has_value()) {
            std::vector<DebugAddressRange> resolved_ranges;
            const bool ok = unit.version >= 5 ? read_rnglists_v5(*e.ranges, unit, resolved_ranges)
                                              : read_ranges_v4(e.ranges->u, unit, resolved_ranges);
            if (ok && !resolved_ranges.empty()) {
              f.address = resolved_ranges[0].start;
              f.size = resolved_ranges[0].end - resolved_ranges[0].start;
              // One list is bounded; many functions sharing it are not, so the total is too.
              if (resolved_ranges.size() <= options_.max_ranges - retained_ranges_) {
                retained_ranges_ += resolved_ranges.size();
                f.ranges = std::move(resolved_ranges);
              } else if (!range_limit_reported_) {
                range_limit_reported_ = true;
                diag(Status::ResourceLimit, "dwarf.range_limit",
                     "too many address ranges; later functions keep their first range only",
                     e.offset);
              }
            } else {
              if (ranged_functions_ == 0) {
                first_ranged_function_ = e.offset;
              }
              ++ranged_functions_;
              return;
            }
          } else {
            return;
          }
        } else {
          f.address = *e.low_pc;
          if (e.high_pc.has_value()) {
            if (e.high_pc->form == kFormAddr || e.high_pc->form == kFormAddrx ||
                (e.high_pc->form >= kFormAddrx1 && e.high_pc->form <= kFormAddrx4)) {
              const auto end = address_of(*e.high_pc, unit);
              f.size = end.has_value() && *end > f.address ? *end - f.address : 0;
            } else {
              f.size = e.high_pc->u;
            }
          }
        }
        f.name = e.name;
        f.linkage_name = e.linkage_name;
        f.return_type = e.type;
        f.external = e.external;
        f.file = file;
        f.line = e.decl_line;
        f.provenance = provenance(e, unit);
        function_index_[e.offset] = out_.functions.size();
        if (e.frame_base_rbp) {
          rbp_subprograms_.insert(e.offset);
        }
        if (e.frame_base_cfa || e.frame_base_rbp) {
          cfa_subprograms_.insert(e.offset);
        }
        out_.functions.push_back(std::move(f));
        return;
      }
      case kTagFormalParameter:
        if (parent_tag == kTagSubprogram) {
          if (auto it = function_index_.find(parent); it != function_index_.end()) {
            out_.functions[it->second].parameters.push_back(DebugParameter{e.name, e.type});
            pending_parameters_.emplace_back(
                it->second, out_.functions[it->second].parameters.size() - 1, e.offset);
            add_stack_slot(parent, e, /*is_parameter=*/true);
          }
        } else if (parent_tag == kTagSubroutineType) {
          if (auto it = out_.types.find(parent); it != out_.types.end()) {
            it->second.members.push_back(DebugMember{"", e.type, 0});
          }
        }
        return;
      case kTagUnspecifiedParameters:
        if (parent_tag == kTagSubprogram) {
          if (auto it = function_index_.find(parent); it != function_index_.end()) {
            out_.functions[it->second].variadic = true;
          }
        }
        return;
      case kTagVariable:
        if (e.location.has_value() && !e.declaration) {
          DebugVariable var;
          var.address = *e.location;
          var.name = e.name;
          var.type = e.type;
          var.file = file;
          var.line = e.decl_line;
          var.provenance = provenance(e, unit);
          variable_links_.emplace_back(out_.variables.size(), e.specification);
          out_.variables.push_back(std::move(var));
        } else if (!e.declaration && parent_tag == kTagSubprogram) {
          add_stack_slot(parent, e, /*is_parameter=*/false);
        }
        return;
      case kTagMember:
        if (auto it = out_.types.find(parent); it != out_.types.end()) {
          it->second.members.push_back(DebugMember{e.name, e.type, e.member_offset, e.bit_field});
        }
        return;
      case kTagSubrangeType:
        if (auto it = out_.types.find(parent); it != out_.types.end() &&
                                               it->second.kind == DebugTypeKind::Array &&
                                               it->second.element_count == 0) {
          // A bound of zero (DW_AT_count 0, or DW_AT_upper_bound -1) is a zero-length array; only
          // a subrange with neither attribute is unbounded, which makes a flexible array member.
          if (e.has_count) {
            it->second.element_count = e.count;
          } else if (e.upper_bound.has_value()) {
            if (*e.upper_bound >= 0) {
              it->second.element_count = static_cast<std::uint64_t>(*e.upper_bound) + 1;
            }
          } else {
            it->second.bound_known = false;
          }
        }
        return;
      default:
        break;
    }

    DebugTypeKind kind = DebugTypeKind::Unspecified;
    switch (e.tag) {
      case kTagBaseType:
        kind = DebugTypeKind::Base;
        break;
      case kTagPointerType:
        kind = DebugTypeKind::Pointer;
        break;
      case kTagReferenceType:
      case kTagRvalueReferenceType:
        kind = DebugTypeKind::Reference;
        break;
      case kTagConstType:
        kind = DebugTypeKind::Const;
        break;
      case kTagVolatileType:
        kind = DebugTypeKind::Volatile;
        break;
      case kTagRestrictType:
        kind = DebugTypeKind::Restrict;
        break;
      case kTagTypedef:
        kind = DebugTypeKind::Typedef;
        break;
      case kTagStructureType:
        kind = DebugTypeKind::Struct;
        break;
      case kTagUnionType:
        kind = DebugTypeKind::Union;
        break;
      case kTagClassType:
        kind = DebugTypeKind::Class;
        break;
      case kTagEnumerationType:
        kind = DebugTypeKind::Enum;
        break;
      case kTagArrayType:
        kind = DebugTypeKind::Array;
        break;
      case kTagSubroutineType:
        kind = DebugTypeKind::Function;
        break;
      case kTagUnspecifiedType:
        kind = DebugTypeKind::Unspecified;
        break;
      default:
        return;
    }
    if (out_.types.size() >= options_.max_types) {
      diag(Status::ResourceLimit, "dwarf.type_limit", "too many types", e.offset);
      return;
    }
    DebugType type;
    type.kind = kind;
    type.name = e.name;
    type.byte_size = e.byte_size;
    // DW_AT_byte_size is optional on a pointer or reference, and llvm-mingw leaves it out. Such a
    // pointer is as wide as the addresses of its unit.
    if ((kind == DebugTypeKind::Pointer || kind == DebugTypeKind::Reference) &&
        type.byte_size == 0) {
      type.byte_size = unit.address_size;
    }
    // An eight-byte scalar in a 32-bit unit is aligned to four (the System V i386 rule).
    if (kind == DebugTypeKind::Base && type.byte_size == 8 && unit.address_size == 4) {
      type.alignment = 4;
    }
    type.encoding = e.encoding;
    type.target = e.type;
    type.provenance = provenance(e, unit);
    out_.types.emplace(e.offset, std::move(type));
  }

  /// Follow DW_AT_specification / DW_AT_abstract_origin for names and types
  /// that live on a declaration entry.
  std::string linked_name(std::uint64_t offset, const std::map<std::uint64_t, std::string>& map) {
    for (int hops = 0; hops < 8; ++hops) {
      if (auto it = map.find(offset); it != map.end()) {
        return it->second;
      }
      auto link = links_.find(offset);
      if (link == links_.end()) {
        break;
      }
      offset = link->second;
    }
    return {};
  }
  std::uint64_t linked_type(std::uint64_t offset) {
    for (int hops = 0; hops < 8; ++hops) {
      if (auto it = die_types_.find(offset); it != die_types_.end()) {
        return it->second;
      }
      auto link = links_.find(offset);
      if (link == links_.end()) {
        break;
      }
      offset = link->second;
    }
    return 0;
  }

  void resolve_references() {
    for (DebugFunction& f : out_.functions) {
      const std::uint64_t die = f.provenance.die_offset;
      if (f.name.empty()) {
        f.name = linked_name(die, names_);
      }
      if (f.linkage_name.empty()) {
        f.linkage_name = linked_name(die, linkage_);
      }
      if (f.return_type == 0) {
        f.return_type = linked_type(die);
      }
      if (f.file.empty()) {
        // An out-of-line copy of an inlined function: file and line are on
        // the abstract instance.
        std::uint64_t at = die;
        for (int hops = 0; hops < 8 && f.file.empty(); ++hops) {
          if (auto it = sources_.find(at); it != sources_.end()) {
            f.file = it->second.first;
            f.line = it->second.second;
          }
          auto link = links_.find(at);
          if (link == links_.end()) {
            break;
          }
          at = link->second;
        }
      }
    }
    for (const auto& [function, parameter, die] : pending_parameters_) {
      DebugParameter& p = out_.functions[function].parameters[parameter];
      if (p.name.empty()) {
        p.name = linked_name(die, names_);
      }
      if (p.type == 0) {
        p.type = linked_type(die);
      }
    }
    for (const auto& [index, specification] : variable_links_) {
      DebugVariable& v = out_.variables[index];
      if (v.name.empty() && specification != 0) {
        v.name = linked_name(specification, names_);
      }
      if (v.type == 0 && specification != 0) {
        v.type = linked_type(specification);
      }
    }
    // Inlined-only or unnamed entries carry no information for a reader.
    out_.functions.erase(std::remove_if(out_.functions.begin(), out_.functions.end(),
                                        [](const DebugFunction& f) { return f.name.empty(); }),
                         out_.functions.end());
    // Unnamed variables are string-literal storage and the like.
    out_.variables.erase(std::remove_if(out_.variables.begin(), out_.variables.end(),
                                        [](const DebugVariable& v) { return v.name.empty(); }),
                         out_.variables.end());
    std::stable_sort(
        out_.functions.begin(), out_.functions.end(),
        [](const DebugFunction& a, const DebugFunction& b) { return a.address < b.address; });
    std::stable_sort(
        out_.variables.begin(), out_.variables.end(),
        [](const DebugVariable& a, const DebugVariable& b) { return a.address < b.address; });
  }

  const Sections& s_;
  const DebugInfoOptions& options_;
  DebugInfo& out_;
  std::size_t entries_ = 0;
  std::map<std::uint64_t, AbbrevTable> abbrev_cache_;
  std::map<std::uint64_t, std::string> names_;
  std::uint64_t ranged_functions_ = 0;
  mutable std::size_t range_work_ = 0;
  std::size_t entries_read_ = 0;
  std::size_t retained_ranges_ = 0;
  bool range_limit_reported_ = false;
  std::uint64_t first_ranged_function_ = 0;
  std::map<std::uint64_t, std::string> linkage_;
  std::map<std::uint64_t, std::uint64_t> links_;
  std::map<std::uint64_t, std::uint64_t> die_types_;
  std::map<std::uint64_t, std::pair<std::string, std::uint32_t>> sources_;
  std::unordered_map<std::uint64_t, std::size_t> function_index_;
  /// Subprograms whose frame base is DW_OP_call_frame_cfa, by DIE offset.
  std::set<std::uint64_t> cfa_subprograms_;
  std::set<std::uint64_t> rbp_subprograms_;  // the subset whose frame base is rbp
  std::vector<std::tuple<std::size_t, std::size_t, std::uint64_t>> pending_parameters_;
  std::vector<std::pair<std::size_t, std::uint64_t>> variable_links_;
};

const Section* find_section(const BinaryImage& image, std::string_view elf_name,
                            std::string_view macho_name) {
  for (const Section& section : image.sections) {
    if (section.name == elf_name || section.name == macho_name) {
      return &section;
    }
    // Mach-O sections are listed as "__DWARF,__debug_info" by some readers.
    const auto comma = section.name.find(',');
    if (comma != std::string::npos &&
        std::string_view(section.name).substr(comma + 1) == macho_name) {
      return &section;
    }
  }
  return nullptr;
}

}  // namespace

std::string DebugProvenance::label() const {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%s %u @0x%llx", format.c_str(),
                static_cast<unsigned>(version), static_cast<unsigned long long>(die_offset));
  return buffer;
}

std::string DebugInfo::type_name(std::uint64_t type) const {
  std::string suffix;
  std::string prefix;
  for (int depth = 0; depth < 16; ++depth) {
    if (type == 0) {
      return prefix + "void" + suffix;
    }
    const auto it = types.find(type);
    if (it == types.end()) {
      return prefix + "<unknown type>" + suffix;
    }
    const DebugType& t = it->second;
    switch (t.kind) {
      case DebugTypeKind::Base:
      case DebugTypeKind::Typedef:
      case DebugTypeKind::Unspecified:
        if (!t.name.empty()) {
          return prefix + t.name + suffix;
        }
        if (t.kind == DebugTypeKind::Typedef) {
          type = t.target;
          continue;
        }
        return prefix + "<unnamed>" + suffix;
      case DebugTypeKind::Struct:
        return prefix + "struct " + (t.name.empty() ? "<anonymous>" : t.name) + suffix;
      case DebugTypeKind::Union:
        return prefix + "union " + (t.name.empty() ? "<anonymous>" : t.name) + suffix;
      case DebugTypeKind::Class:
        return prefix + "class " + (t.name.empty() ? "<anonymous>" : t.name) + suffix;
      case DebugTypeKind::Enum:
        return prefix + "enum " + (t.name.empty() ? "<anonymous>" : t.name) + suffix;
      case DebugTypeKind::Pointer:
        // "char **", not "char * *".
        suffix = suffix.rfind(" *", 0) == 0 ? " *" + suffix.substr(1) : " *" + suffix;
        break;
      case DebugTypeKind::Reference:
        suffix = " &" + suffix;
        break;
      case DebugTypeKind::Const:
        prefix += "const ";
        break;
      case DebugTypeKind::Volatile:
        prefix += "volatile ";
        break;
      case DebugTypeKind::Restrict:
        suffix = " restrict" + suffix;
        break;
      case DebugTypeKind::Array:
        suffix += t.element_count != 0 ? "[" + std::to_string(t.element_count) + "]" : "[]";
        break;
      case DebugTypeKind::Function:
        return prefix + "<function>" + suffix;
      case DebugTypeKind::Void:
        return prefix + "void" + suffix;
    }
    type = t.target;
  }
  return prefix + "<type too deep>" + suffix;
}

std::string DebugInfo::prototype(const DebugFunction& function) const {
  std::string text = type_name(function.return_type) + " " + function.name + "(";
  for (std::size_t i = 0; i < function.parameters.size(); ++i) {
    if (i != 0) {
      text += ", ";
    }
    text += type_name(function.parameters[i].type);
    if (!function.parameters[i].name.empty()) {
      text += " " + function.parameters[i].name;
    }
  }
  if (function.variadic) {
    text += function.parameters.empty() ? "..." : ", ...";
  } else if (function.parameters.empty()) {
    text += "void";
  }
  return text + ")";
}

const DebugFunction* DebugInfo::function_containing(std::uint64_t address) const {
  auto it = std::upper_bound(
      functions.begin(), functions.end(), address,
      [](std::uint64_t value, const DebugFunction& f) { return value < f.address; });
  while (it != functions.begin()) {
    --it;
    if (address == it->address || (it->size != 0 && address - it->address < it->size)) {
      return &*it;
    }
    if (it->size != 0) {
      break;
    }
  }
  return nullptr;
}

const DebugFunction* DebugInfo::function_at(std::uint64_t address) const {
  auto it = std::lower_bound(
      functions.begin(), functions.end(), address,
      [](const DebugFunction& f, std::uint64_t value) { return f.address < value; });
  return it != functions.end() && it->address == address ? &*it : nullptr;
}

Result<DebugInfo> read_debug_info(const BinaryImage& image, std::span<const std::byte> data,
                                  const DebugInfoOptions& options) {
  // Decompressed sections are kept here. A deque never moves its elements, so the spans
  // handed out for earlier sections stay valid.
  std::deque<std::vector<std::byte>> decompressed;
  std::optional<Diagnostic> decompression_error;
  auto bytes_of = [&](const Section* section) -> std::optional<Bytes> {
    if (section == nullptr) {
      return Bytes{};
    }
    if (!section->has_file_data || section->file_offset > data.size() ||
        section->file_size > data.size() - section->file_offset) {
      return std::nullopt;
    }
    const Bytes raw = data.subspan(static_cast<std::size_t>(section->file_offset),
                                   static_cast<std::size_t>(section->file_size));
    if (!section->compressed) {
      return raw;
    }
    // SHF_COMPRESSED: an Elf64_Chdr (type, size, alignment) then the stream. zlib
    // (ELFCOMPRESS_ZLIB = 1) and Zstandard (ELFCOMPRESS_ZSTD = 2) are read; the declared size must
    // match the stream's output.
    const std::size_t header = image.is_64_bit() ? 24U : 12U;
    if (raw.size() < header) {
      decompression_error =
          Diagnostic::make(Status::InvalidInput, "dwarf.compressed_header",
                           "a compressed section has no compression header", section->file_offset);
      return std::nullopt;
    }
    const ByteReader chdr(raw.first(header));
    const auto type = chdr.u32(0, image.endian);
    std::uint64_t size = 0;
    if (image.is_64_bit()) {
      if (auto declared = chdr.u64(8, image.endian)) {
        size = declared.value();
      }
    } else if (auto declared = chdr.u32(4, image.endian)) {
      size = declared.value();
    }
    if (!type || (type.value() != 1 && type.value() != 2)) {
      decompression_error = Diagnostic::make(
          Status::Unsupported, "dwarf.compression_type",
          "only zlib and zstd compressed debug sections are read", section->file_offset);
      return std::nullopt;
    }
    auto inflated = type.value() == 1 ? inflate_zlib(raw.subspan(header))
                                      : zstd_decompress(raw.subspan(header));
    if (!inflated) {
      decompression_error = inflated.diagnostic();
      return std::nullopt;
    }
    if (inflated.value().size() != size) {
      decompression_error =
          Diagnostic::make(Status::InvalidInput, "dwarf.compressed_size",
                           "a compressed section is not its declared size", section->file_offset);
      return std::nullopt;
    }
    decompressed.push_back(std::move(inflated.value()));
    return std::span<const std::byte>(decompressed.back());
  };
  const Section* info = find_section(image, ".debug_info", "__debug_info");
  if (info == nullptr) {
    return make_error<DebugInfo>(Status::Unsupported, "dwarf.not_present",
                                 "the image has no .debug_info section");
  }
  const Section* named[] = {
      info,
      find_section(image, ".debug_abbrev", "__debug_abbrev"),
      find_section(image, ".debug_str", "__debug_str"),
      find_section(image, ".debug_line_str", "__debug_line_str"),
      find_section(image, ".debug_str_offsets", "__debug_str_offs"),
      find_section(image, ".debug_addr", "__debug_addr"),
      find_section(image, ".debug_line", "__debug_line"),
      find_section(image, ".debug_ranges", "__debug_ranges"),
      find_section(image, ".debug_rnglists", "__debug_rnglists"),
  };
  Sections sections;
  sections.big_endian = image.endian == Endian::Big;
  Bytes* targets[] = {&sections.info,     &sections.abbrev,      &sections.str,
                      &sections.line_str, &sections.str_offsets, &sections.addr,
                      &sections.line,     &sections.ranges,      &sections.rnglists};
  for (std::size_t i = 0; i < std::size(named); ++i) {
    auto bytes = bytes_of(named[i]);
    if (!bytes.has_value() && decompression_error) {
      return Result<DebugInfo>(*decompression_error);
    }
    if (!bytes.has_value()) {
      return make_error<DebugInfo>(Status::InvalidInput, "dwarf.section_out_of_bounds",
                                   "a debug section lies outside the file");
    }
    *targets[i] = *bytes;
  }
  if (sections.abbrev.empty()) {
    return make_error<DebugInfo>(Status::InvalidInput, "dwarf.no_abbrev",
                                 ".debug_info without .debug_abbrev");
  }
  DebugInfo out;
  Reader reader(sections, options, out);
  reader.run();
  return out;
}

}  // namespace donkey
