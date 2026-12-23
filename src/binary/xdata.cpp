// PE x64 exception data (G23-T5): the UNWIND_INFO records of .pdata/.xdata, the unwind codes,
// chained records, handler flags, and the language-specific data of __C_specific_handler (SEH
// scope tables), __CxxFrameHandler3 (C++ FuncInfo, try blocks, catches and their RTTI type
// descriptors), and __CxxFrameHandler4 (compressed FuncInfo4, try blocks, handler maps, and
// contiguous or separated IP-to-state maps, decoded only when the handler name proves FH4).
// The data is read, never executed: no handler runs, and the handler semantics are not modelled.
//
// Layouts (Microsoft's x64 exception handling and MSVC C++ EH documentation):
//   UNWIND_INFO: Version:3 Flags:5, SizeOfProlog, CountOfCodes, FrameRegister:4 FrameOffset:4,
//                UNWIND_CODE[CountOfCodes] (padded to an even count),
//                then, if Flags & (EHANDLER|UHANDLER): ExceptionHandler (RVA) followed by the
//                handler's data inline;
//                if Flags & CHAININFO: a RUNTIME_FUNCTION (begin, end, unwind info).
//   SCOPE_TABLE: Count, then Count records of { BeginAddress, EndAddress, HandlerAddress,
//                JumpTarget }, all RVAs.
//   FuncInfo:    magic (0x19930520/21/22), maxState, dispUnwindMap, nTryBlocks,
//                dispTryBlockMap, nIPMapEntries, dispIPToStateMap, then for magic >= 0x19930522
//                dispUnwindHelp, dispESTypeList, EHFlags (magic 0x19930521 has only
//                dispESTypeList). TryBlockMapEntry: tryLow, tryHigh, catchHigh, nCatches,
//                dispHandlerArray. HandlerType: adjectives, pType, dispCatchObj,
//                addressOfHandler, dispFrame. IPToStateMapEntry: Ip, State. TypeDescriptor:
//                vftable, spare, then the decorated name.

//   FuncInfo4:   1-byte header (bit0 isCatch, bit1 isSeparated, bit2 BBT, bit3 UnwindMap,
//                bit4 TryBlockMap, bit5 EHs, bit6 NoExcept, bit7 reserved), optional compressed
//                bbtFlags, optional RVA dispUnwindMap, optional RVA dispTryBlockMap, RVA
//                dispIPtoStateMap. Compressed unsigned integers encode byte length 1..5 in the
//                trailing-ones count of the low 4 bits of the first byte. TryBlockMap4 holds
//                compressed count plus { tryLow, tryHigh, catchHigh, RVA handlerArray };
//                HandlerMap4 holds compressed count plus { 1-byte header, optional adjectives,
//                optional RVA typeDescriptor, optional catchObj, RVA handler, 0..2 continuation
//                addresses (RVAs if contIsRVA, else compressed offsets) }. IPtoStateMap4 holds
//                compressed count plus delta-encoded IP and (state + 1); SepIPtoStateMap4 holds
//                compressed count plus { RVA segmentStart, RVA ipMap }.

#include "donkey/binary/xdata.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

#include "donkey/binary/byte_reader.h"
#include "donkey/binary/pdata.h"
#include "donkey/core/checked.h"
#include "parsers.h"

namespace donkey {
namespace {

constexpr std::uint8_t kEhandler = 0x1;   // UNW_FLAG_EHANDLER
constexpr std::uint8_t kUhandler = 0x2;   // UNW_FLAG_UHANDLER
constexpr std::uint8_t kChaininfo = 0x4;  // UNW_FLAG_CHAININFO
constexpr std::size_t kMaxChain = 32;
constexpr std::size_t kMaxScopes = std::size_t{1} << 12;
constexpr std::size_t kMaxTryBlocks = std::size_t{1} << 12;
constexpr std::size_t kMaxCatches = std::size_t{1} << 12;
constexpr std::size_t kMaxSepSegments = std::size_t{1} << 12;
constexpr std::size_t kMaxIpStates = std::size_t{1} << 20;
constexpr std::uint64_t kMaxTypeName = 256;
constexpr std::uint32_t kFuncInfoMagic20 = 0x19930520;
constexpr std::uint32_t kFuncInfoMagic21 = 0x19930521;
constexpr std::uint32_t kFuncInfoMagic22 = 0x19930522;
constexpr std::uint64_t kTypeDescriptorName = 16;
/// Total unwind codes read from one image, across every function and chain: a hostile directory
/// cannot size an allocation without this cap.
constexpr std::size_t kMaxTotalCodes = std::size_t{1} << 22;

/// Caps on the language data read from one image, shared by every handler: a hostile count
/// cannot size an allocation past the cap.
struct ExceptionBudget {
  std::size_t scopes = std::size_t{1} << 16;
  std::size_t try_blocks = std::size_t{1} << 12;
  std::size_t catches = std::size_t{1} << 16;
  std::size_t sep_segments = std::size_t{1} << 16;
  std::size_t ip_states = std::size_t{1} << 20;
};

/// The file-backed bytes at one RVA: where they start and how many follow in the same section.
struct Mapped {
  std::uint64_t offset = 0;
  std::uint64_t remaining = 0;
};

std::optional<Mapped> map_rva(const BinaryImage& image, std::uint64_t rva) {
  if (rva > std::numeric_limits<std::uint64_t>::max() - image.image_base) {
    return std::nullopt;
  }
  const std::optional<FileLocation> location = file_location_of(image, image.image_base + rva);
  if (!location) {
    return std::nullopt;
  }
  return Mapped{location->offset, location->remaining};
}

std::optional<std::uint8_t> u8_at(const ByteReader& reader, const Mapped& mapped,
                                  std::uint64_t at) {
  if (at >= mapped.remaining) {
    return std::nullopt;
  }
  auto value = reader.u8(mapped.offset + at);
  if (!value) {
    return std::nullopt;
  }
  return value.value();
}

std::optional<std::uint16_t> u16_at(const ByteReader& reader, const Mapped& mapped,
                                    std::uint64_t at) {
  if (at > mapped.remaining || mapped.remaining - at < 2) {
    return std::nullopt;
  }
  auto value = reader.u16(mapped.offset + at, Endian::Little);
  if (!value) {
    return std::nullopt;
  }
  return value.value();
}

std::optional<std::uint32_t> u32_at(const ByteReader& reader, const Mapped& mapped,
                                    std::uint64_t at) {
  if (at > mapped.remaining || mapped.remaining - at < 4) {
    return std::nullopt;
  }
  auto value = reader.u32(mapped.offset + at, Endian::Little);
  if (!value) {
    return std::nullopt;
  }
  return value.value();
}

std::optional<std::string_view> cstring_at(const ByteReader& reader, const Mapped& mapped,
                                           std::uint64_t at, std::uint64_t max_length) {
  if (at >= mapped.remaining) {
    return std::nullopt;
  }
  auto text = reader.c_string(mapped.offset + at,
                              std::min<std::uint64_t>(max_length, mapped.remaining - at));
  if (!text) {
    return std::nullopt;
  }
  return text.value();
}

/// True when the address lies in an executable section: a plausible code target.
bool is_code(const BinaryImage& image, std::uint64_t address) {
  const Section* section = image.section_for_va(address);
  return section != nullptr && section->executable;
}

std::uint64_t to_va(const BinaryImage& image, std::uint32_t rva) {
  return image.image_base + rva;
}

/// The slots one UNWIND_CODE occupies after its own: the second slot of a "large" form holds the
/// high half. `std::nullopt` is an operation this reader does not know the length of.
std::optional<std::uint8_t> extra_slots(std::uint8_t operation, std::uint8_t info) {
  switch (operation) {
    case 0:   // UWOP_PUSH_NONVOL
    case 2:   // UWOP_ALLOC_SMALL
    case 3:   // UWOP_SET_FPREG
    case 10:  // UWOP_PUSH_MACHFRAME
      return 0;
    case 1:  // UWOP_ALLOC_LARGE
      if (info > 1) {
        return std::nullopt;
      }
      return info == 0 ? 1 : 2;
    case 4:  // UWOP_SAVE_NONVOL
    case 8:  // UWOP_SAVE_XMM128
      return 1;
    case 5:  // UWOP_SAVE_NONVOL_FAR
    case 9:  // UWOP_SAVE_XMM128_FAR
      return 2;
    case 6:  // the version 2 epilog code: read, not interpreted
      return 0;
    default:  // the version 2 spare codes, which this reader does not interpret
      return std::nullopt;
  }
}

std::uint64_t range_end(std::uint64_t start, std::uint64_t size) {
  return start > std::numeric_limits<std::uint64_t>::max() - size
             ? std::numeric_limits<std::uint64_t>::max()
             : start + size;
}

/// One UNWIND_INFO record's header and codes, before its chain or handler is merged.
struct UnwindRecord {
  std::uint32_t rva = 0;
  std::uint8_t version = 0;
  std::uint8_t flags = 0;
  std::uint8_t prolog_size = 0;
  std::uint8_t frame_register = 0;
  std::uint8_t frame_offset = 0;
  std::vector<UnwindCode> codes;
  std::uint32_t chained_rva = 0;
  std::uint32_t handler_rva = 0;
  std::uint32_t handler_data_rva = 0;
  bool malformed = false;
};

/// Reads one UNWIND_INFO record at `rva`. `std::nullopt` when the record's header or code array
/// cannot be read at all; `malformed` records keep what was read and have no chain or handler.
std::optional<UnwindRecord> read_unwind_record(const BinaryImage& image, const ByteReader& reader,
                                               std::uint32_t rva) {
  const std::optional<Mapped> mapped = map_rva(image, rva);
  if (!mapped) {
    return std::nullopt;
  }
  auto header0 = u8_at(reader, *mapped, 0);
  auto header1 = u8_at(reader, *mapped, 1);
  auto header2 = u8_at(reader, *mapped, 2);
  auto header3 = u8_at(reader, *mapped, 3);
  if (!header0 || !header1 || !header2 || !header3) {
    return std::nullopt;
  }
  UnwindRecord record;
  record.rva = rva;
  record.version = static_cast<std::uint8_t>(header0.value() & 0x7);
  record.flags = static_cast<std::uint8_t>(header0.value() >> 3);
  record.prolog_size = header1.value();
  const std::uint8_t count = header2.value();
  record.frame_register = static_cast<std::uint8_t>(header3.value() & 0xF);
  record.frame_offset = static_cast<std::uint8_t>(header3.value() >> 4);
  if (record.version == 0 || record.version > 2) {
    record.malformed = true;
    return record;
  }
  const std::uint64_t slots = count + (count & 1U);
  if (slots > mapped->remaining || mapped->remaining - slots < 4) {
    record.malformed = true;
    return record;
  }
  record.codes.reserve(count);
  for (std::uint64_t slot = 0; slot < count;) {
    auto offset = u8_at(reader, *mapped, 4 + slot * 2);
    auto operation_info = u8_at(reader, *mapped, 4 + slot * 2 + 1);
    if (!offset || !operation_info) {
      record.malformed = true;
      break;
    }
    const std::uint8_t operation = static_cast<std::uint8_t>(operation_info.value() & 0xF);
    const std::uint8_t info = static_cast<std::uint8_t>(operation_info.value() >> 4);
    const std::optional<std::uint8_t> extra = extra_slots(operation, info);
    if (!extra || slot + *extra >= count) {
      record.malformed = true;
      break;  // the rest of the array cannot be told apart from operands
    }
    UnwindCode code;
    code.prolog_offset = offset.value();
    code.operation = operation;
    code.info = info;
    if (*extra > 0) {
      const auto low = u16_at(reader, *mapped, 4 + (slot + 1) * 2);
      if (!low) {
        record.malformed = true;
        break;
      }
      std::uint64_t operand = low.value();
      if (*extra == 2) {
        const auto high = u16_at(reader, *mapped, 4 + (slot + 2) * 2);
        if (!high) {
          record.malformed = true;
          break;
        }
        operand |= static_cast<std::uint64_t>(high.value()) << 16;
      }
      switch (operation) {
        case 1:  // ALLOC_LARGE: bytes, or bytes * 8 in the small form
          code.operand = info == 0 ? operand * 8 : operand;
          break;
        case 4:  // SAVE_NONVOL: offset * 8
        case 5:
          code.operand = operand * 8;
          break;
        case 8:  // SAVE_XMM128: offset * 16
        case 9:
          code.operand = operand * 16;
          break;
        default:
          code.operand = operand;
          break;
      }
    } else {
      switch (operation) {
        case 0:  // PUSH_NONVOL: the register
          code.operand = info;
          break;
        case 2:  // ALLOC_SMALL: (info + 1) * 8 bytes
          code.operand = (info + 1) * 8;
          break;
        case 3:  // SET_FPREG: the frame offset is info * 16
          code.operand = static_cast<std::uint64_t>(info) * 16;
          break;
        case 10:  // PUSH_MACHFRAME
          code.operand = info;
          break;
        default:
          break;
      }
    }
    record.codes.push_back(code);
    slot += *extra + 1;
  }
  const std::uint64_t after_codes = 4 + slots * 2;
  if ((record.flags & kChaininfo) != 0) {
    const auto begin = u32_at(reader, *mapped, after_codes);
    const auto end = u32_at(reader, *mapped, after_codes + 4);
    const auto unwind = u32_at(reader, *mapped, after_codes + 8);
    if (!begin || !end || !unwind) {
      record.malformed = true;
      return record;
    }
    record.chained_rva = unwind.value();
  } else if ((record.flags & (kEhandler | kUhandler)) != 0) {
    const auto handler = u32_at(reader, *mapped, after_codes);
    if (!handler) {
      record.malformed = true;
      return record;
    }
    record.handler_rva = handler.value();
    if (after_codes + 4 > std::numeric_limits<std::uint32_t>::max() - rva) {
      record.malformed = true;
      return record;
    }
    record.handler_data_rva = rva + static_cast<std::uint32_t>(after_codes + 4);
  }
  return record;
}

/// The name of the function a handler RVA names: a symbol at the address, or the import a short
/// jump thunk there jumps through (`jmp [rip+disp]`, `jmp rel32`). Empty when unknown.
std::string handler_name(const BinaryImage& image, const ByteReader& reader,
                         const std::unordered_map<std::uint64_t, std::string>& symbol_names,
                         std::uint32_t handler_rva) {
  std::uint64_t rva = handler_rva;
  for (int hop = 0; hop < 4; ++hop) {
    if (rva > std::numeric_limits<std::uint64_t>::max() - image.image_base) {
      break;
    }
    if (const auto named = symbol_names.find(image.image_base + rva); named != symbol_names.end()) {
      return named->second;
    }
    const std::optional<Mapped> mapped = map_rva(image, rva);
    if (!mapped) {
      break;
    }
    const auto b0 = u8_at(reader, *mapped, 0);
    const auto b1 = u8_at(reader, *mapped, 1);
    if (!b0 || !b1) {
      break;
    }
    std::uint64_t next = 0;
    if (b0.value() == 0xFF && b1.value() == 0x25) {
      const auto disp = u32_at(reader, *mapped, 2);
      if (!disp) {
        break;
      }
      next = rva + 6 + static_cast<std::int32_t>(disp.value());
    } else if (b0.value() == 0xE9) {
      const auto disp = u32_at(reader, *mapped, 1);
      if (!disp) {
        break;
      }
      next = rva + 5 + static_cast<std::int32_t>(disp.value());
    } else {
      break;
    }
    if (const auto named = symbol_names.find(image.image_base + next);
        named != symbol_names.end()) {
      return named->second;
    }
    rva = next;
  }
  return {};
}

/// The decorated name of a TypeDescriptor at `rva`, empty when unreadable.
std::string type_descriptor_name(const BinaryImage& image, const ByteReader& reader,
                                 std::uint32_t rva) {
  const std::uint64_t name_rva = std::uint64_t{rva} + kTypeDescriptorName;
  const std::optional<Mapped> mapped = map_rva(image, name_rva);
  if (!mapped) {
    return {};
  }
  const auto text = cstring_at(reader, *mapped, 0, kMaxTypeName);
  if (!text) {
    return {};
  }
  return std::string(text.value());
}

/// Reads a SEH scope table at `data_rva`, inline after the handler RVA.
void read_scope_table(const BinaryImage& image, const ByteReader& reader, std::uint32_t data_rva,
                      std::uint64_t function_start, std::uint64_t function_end,
                      ExceptionData& exception, ExceptionBudget& budget) {
  exception.kind = ExceptionData::Kind::SehScopeTable;
  const std::optional<Mapped> mapped = map_rva(image, data_rva);
  if (!mapped) {
    exception.incomplete = true;
    return;
  }
  const auto count = u32_at(reader, *mapped, 0);
  if (!count) {
    exception.incomplete = true;
    return;
  }
  const std::uint64_t available = (mapped->remaining - 4) / 16;
  const std::uint64_t records =
      std::min<std::uint64_t>({count.value(), available, kMaxScopes, budget.scopes});
  budget.scopes -= static_cast<std::size_t>(records);
  if (count.value() > records) {
    exception.incomplete = true;
  }
  for (std::uint64_t index = 0; index < records; ++index) {
    const std::uint64_t at = 4 + index * 16;
    const auto begin = u32_at(reader, *mapped, at);
    const auto end = u32_at(reader, *mapped, at + 4);
    const auto handler = u32_at(reader, *mapped, at + 8);
    const auto jump = u32_at(reader, *mapped, at + 12);
    if (!begin || !end || !handler || !jump) {
      exception.incomplete = true;
      break;
    }
    const std::uint64_t begin_va = to_va(image, begin.value());
    const std::uint64_t end_va = to_va(image, end.value());
    const std::uint64_t handler_va = to_va(image, handler.value());
    const std::uint64_t jump_va = to_va(image, jump.value());
    if (begin_va >= end_va || begin_va < function_start || end_va > function_end ||
        !is_code(image, handler_va) || !is_code(image, jump_va)) {
      ++exception.invalid_records;
      continue;
    }
    exception.seh_scopes.push_back(SehScope{begin_va, end_va, handler_va, jump_va});
  }
}

/// Reads a __CxxFrameHandler3 FuncInfo at `func_info_rva`. The handler data field holds a
/// pointer to it (one FuncInfo is shared by a function and its catch funclets), unlike a SEH
/// scope table, which is inline.
void read_func_info(const BinaryImage& image, const ByteReader& reader, std::uint32_t func_info_rva,
                    ExceptionData& exception, ExceptionBudget& budget) {
  const std::optional<Mapped> mapped = map_rva(image, func_info_rva);
  if (!mapped) {
    exception.incomplete = true;
    return;
  }
  exception.rva = func_info_rva;
  const auto magic = u32_at(reader, *mapped, 0);
  if (!magic) {
    exception.incomplete = true;
    return;
  }
  exception.func_info_magic = magic.value();
  if (magic.value() != kFuncInfoMagic20 && magic.value() != kFuncInfoMagic21 &&
      magic.value() != kFuncInfoMagic22) {
    exception.kind = ExceptionData::Kind::Unknown;
    return;
  }
  exception.kind = ExceptionData::Kind::CxxFrameInfo3;
  const auto n_try_blocks = u32_at(reader, *mapped, 12);
  const auto try_block_map = u32_at(reader, *mapped, 16);
  const auto n_ip_states = u32_at(reader, *mapped, 20);
  const auto ip_state_map = u32_at(reader, *mapped, 24);
  if (!n_try_blocks || !try_block_map || !n_ip_states || !ip_state_map) {
    exception.incomplete = true;
    return;
  }
  const std::uint64_t ip_count = std::min<std::uint64_t>(n_ip_states.value(), budget.ip_states);
  budget.ip_states -= static_cast<std::size_t>(ip_count);
  if (n_ip_states.value() > kMaxIpStates || ip_count < n_ip_states.value()) {
    exception.incomplete = true;
  }
  if (ip_count > 0) {
    const std::optional<Mapped> ips = map_rva(image, ip_state_map.value());
    if (!ips || ip_count * 8 > ips->remaining) {
      exception.incomplete = true;
    } else {
      exception.ip_states.reserve(static_cast<std::size_t>(ip_count));
      for (std::uint64_t index = 0; index < ip_count; ++index) {
        const auto ip = u32_at(reader, *ips, index * 8);
        const auto state = u32_at(reader, *ips, index * 8 + 4);
        if (!ip || !state) {
          exception.incomplete = true;
          break;
        }
        exception.ip_states.push_back(
            CxxIpState{to_va(image, ip.value()), static_cast<std::int32_t>(state.value())});
      }
    }
  }
  // Sorted here, before the early returns below, so `ip_states` is sorted by ip on every path.
  std::sort(exception.ip_states.begin(), exception.ip_states.end(),
            [](const CxxIpState& a, const CxxIpState& b) { return a.ip < b.ip; });
  if (n_try_blocks.value() > kMaxTryBlocks) {
    exception.incomplete = true;
    return;
  }
  const std::optional<Mapped> tries = map_rva(image, try_block_map.value());
  if (n_try_blocks.value() > 0 &&
      (!tries || static_cast<std::uint64_t>(n_try_blocks.value()) * 20 > tries->remaining)) {
    exception.incomplete = true;
    return;
  }
  for (std::uint32_t index = 0; index < n_try_blocks.value(); ++index) {
    const std::uint64_t at = std::uint64_t{index} * 20;
    const auto try_low = u32_at(reader, *tries, at);
    const auto try_high = u32_at(reader, *tries, at + 4);
    const auto catch_high = u32_at(reader, *tries, at + 8);
    const auto n_catches = u32_at(reader, *tries, at + 12);
    const auto handler_array = u32_at(reader, *tries, at + 16);
    if (!try_low || !try_high || !catch_high || !n_catches || !handler_array) {
      exception.incomplete = true;
      break;
    }
    CxxTryBlock block;
    block.try_low = try_low.value();
    block.try_high = try_high.value();
    block.catch_high = catch_high.value();
    const std::uint64_t catch_count = std::min<std::uint64_t>(n_catches.value(), budget.catches);
    budget.catches -= static_cast<std::size_t>(catch_count);
    if (n_catches.value() > kMaxCatches || catch_count < n_catches.value()) {
      exception.incomplete = true;
    }
    const std::optional<Mapped> handlers = map_rva(image, handler_array.value());
    if (catch_count > 0 && (!handlers || catch_count * 20 > handlers->remaining)) {
      exception.incomplete = true;
      exception.try_blocks.push_back(std::move(block));
      continue;
    }
    for (std::uint64_t clause = 0; clause < catch_count; ++clause) {
      const std::uint64_t clause_at = std::uint64_t{clause} * 20;
      const auto adjectives = u32_at(reader, *handlers, clause_at);
      const auto type = u32_at(reader, *handlers, clause_at + 4);
      const auto catch_object = u32_at(reader, *handlers, clause_at + 8);
      const auto address = u32_at(reader, *handlers, clause_at + 12);
      const auto frame = u32_at(reader, *handlers, clause_at + 16);
      if (!adjectives || !type || !catch_object || !address || !frame) {
        exception.incomplete = true;
        break;
      }
      CxxCatch clause_data;
      clause_data.adjectives = adjectives.value();
      if (type.value() != 0) {
        clause_data.type_descriptor = to_va(image, type.value());
        clause_data.type_name = type_descriptor_name(image, reader, type.value());
      }
      clause_data.catch_object_offset = catch_object.value();
      clause_data.handler = to_va(image, address.value());
      clause_data.frame_offset = frame.value();
      if (!is_code(image, clause_data.handler)) {
        ++exception.invalid_records;
        continue;
      }
      block.catches.push_back(std::move(clause_data));
    }
    exception.try_blocks.push_back(std::move(block));
  }
}

/// Reads a variable-length FH4 compressed unsigned integer (1..5 bytes) within `mapped`,
/// advancing `pos`. Byte count equals 1 + the number of trailing 1-bits in the low nibble.
std::optional<std::uint32_t> read_fh4_unsigned(const ByteReader& reader, const Mapped& mapped,
                                               std::uint64_t& pos) {
  const auto b0 = u8_at(reader, mapped, pos);
  if (!b0) {
    return std::nullopt;
  }
  const std::uint8_t low = static_cast<std::uint8_t>(*b0 & 0x0FU);
  std::uint64_t length = 0;
  std::uint32_t shift = 0;
  if ((low & 0x01U) == 0U) {
    length = 1;
    shift = 1;
  } else if ((low & 0x03U) == 0x01U) {
    length = 2;
    shift = 2;
  } else if ((low & 0x07U) == 0x03U) {
    length = 3;
    shift = 3;
  } else if (low == 0x07U) {
    length = 4;
    shift = 4;
  } else {
    length = 5;
  }
  if (!checked::in_range(pos, length, mapped.remaining)) {
    return std::nullopt;
  }
  std::uint32_t value = 0;
  if (length == 5) {
    const auto raw = u32_at(reader, mapped, pos + 1);
    if (!raw) {
      return std::nullopt;
    }
    value = *raw;
  } else {
    std::uint32_t packed = 0;
    for (std::uint64_t i = 0; i < length; ++i) {
      const auto byte = u8_at(reader, mapped, pos + i);
      if (!byte) {
        return std::nullopt;
      }
      packed |= static_cast<std::uint32_t>(*byte) << (8U * i);
    }
    value = packed >> shift;
  }
  pos += length;
  return value;
}

/// Reads an FH4 delta-encoded IP-to-state map at `ip_map_rva`, starting from `base_va`.
void read_fh4_ip_map(const BinaryImage& image, const ByteReader& reader, std::uint32_t ip_map_rva,
                     std::uint64_t base_va, bool require_in_function, std::uint64_t function_start,
                     std::uint64_t function_end, ExceptionData& exception,
                     ExceptionBudget& budget) {
  if (ip_map_rva == 0) {
    exception.incomplete = true;
    return;
  }
  const std::optional<Mapped> mapped = map_rva(image, ip_map_rva);
  if (!mapped) {
    exception.incomplete = true;
    return;
  }
  std::uint64_t pos = 0;
  const auto count = read_fh4_unsigned(reader, *mapped, pos);
  if (!count) {
    exception.incomplete = true;
    return;
  }
  const std::uint64_t capped = std::min<std::uint64_t>({*count, kMaxIpStates, budget.ip_states});
  budget.ip_states -= static_cast<std::size_t>(capped);
  if (*count > capped) {
    exception.incomplete = true;
  }
  constexpr std::uint32_t kMaxEncodedState =
      static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()) + 1U;
  std::uint64_t current_ip = base_va;
  for (std::uint64_t index = 0; index < capped; ++index) {
    const auto delta = read_fh4_unsigned(reader, *mapped, pos);
    const auto state_plus_one = read_fh4_unsigned(reader, *mapped, pos);
    if (!delta || !state_plus_one || checked::add_overflow(current_ip, *delta, current_ip) ||
        *state_plus_one > kMaxEncodedState) {
      exception.incomplete = true;
      break;
    }
    const bool valid_ip = require_in_function
                              ? (current_ip >= function_start && current_ip < function_end)
                              : is_code(image, current_ip);
    if (!valid_ip) {
      ++exception.invalid_records;
      continue;
    }
    const auto state = static_cast<std::int32_t>(static_cast<std::int64_t>(*state_plus_one) - 1);
    exception.ip_states.push_back(CxxIpState{current_ip, state});
  }
}

/// Reads a __CxxFrameHandler4 FuncInfo4 at `func_info_rva`. Only called when the handler name
/// proves `__CxxFrameHandler4`, never from magic sniffing.
void read_func_info4(const BinaryImage& image, const ByteReader& reader,
                     std::uint32_t func_info_rva, std::uint64_t function_start,
                     std::uint64_t function_end, ExceptionData& exception,
                     ExceptionBudget& budget) {
  exception.kind = ExceptionData::Kind::CxxFrameInfo4;
  exception.rva = func_info_rva;
  const std::optional<Mapped> mapped = map_rva(image, func_info_rva);
  if (!mapped) {
    exception.incomplete = true;
    return;
  }
  std::uint64_t pos = 0;
  const auto header = u8_at(reader, *mapped, pos);
  if (!header) {
    exception.incomplete = true;
    return;
  }
  ++pos;
  // Bit 7 is reserved in the FH4 header: refuse to guess the layout of a future revision.
  if ((*header & 0x80U) != 0U) {
    exception.incomplete = true;
    return;
  }
  const bool is_catch = (*header & 0x01U) != 0U;
  const bool is_separated = (*header & 0x02U) != 0U;
  const bool has_bbt = (*header & 0x04U) != 0U;
  const bool has_unwind_map = (*header & 0x08U) != 0U;
  const bool has_try_block_map = (*header & 0x10U) != 0U;
  if (has_bbt) {
    if (!read_fh4_unsigned(reader, *mapped, pos)) {
      exception.incomplete = true;
      return;
    }
  }
  if (has_unwind_map) {
    const auto unwind_map_rva = u32_at(reader, *mapped, pos);
    if (!unwind_map_rva) {
      exception.incomplete = true;
      return;
    }
    pos += 4;
    if (*unwind_map_rva != 0 && !map_rva(image, *unwind_map_rva)) {
      exception.incomplete = true;
    }
  }
  std::uint32_t try_block_map_rva = 0;
  if (has_try_block_map) {
    const auto tb_rva = u32_at(reader, *mapped, pos);
    if (!tb_rva) {
      exception.incomplete = true;
      return;
    }
    try_block_map_rva = *tb_rva;
    pos += 4;
  }
  const auto ip_state_map_rva = u32_at(reader, *mapped, pos);
  if (!ip_state_map_rva || *ip_state_map_rva == 0) {
    exception.incomplete = true;
    return;
  }
  pos += 4;
  if (is_catch) {
    if (!read_fh4_unsigned(reader, *mapped, pos)) {
      exception.incomplete = true;
      return;
    }
  }

  if (is_separated) {
    const std::optional<Mapped> sep = map_rva(image, *ip_state_map_rva);
    if (!sep) {
      exception.incomplete = true;
    } else {
      std::uint64_t sep_pos = 0;
      const auto seg_count = read_fh4_unsigned(reader, *sep, sep_pos);
      if (!seg_count || *seg_count > kMaxSepSegments) {
        exception.incomplete = true;
      } else {
        for (std::uint32_t seg = 0; seg < *seg_count; ++seg) {
          if (budget.sep_segments == 0) {
            exception.incomplete = true;
            break;
          }
          --budget.sep_segments;
          const auto seg_start_rva = u32_at(reader, *sep, sep_pos);
          const auto seg_map_rva = u32_at(reader, *sep, sep_pos + 4);
          if (!seg_start_rva || !seg_map_rva || *seg_start_rva == 0 || *seg_map_rva == 0) {
            exception.incomplete = true;
            break;
          }
          sep_pos += 8;
          std::uint64_t seg_start_va = 0;
          if (checked::add_overflow(image.image_base, *seg_start_rva, seg_start_va) ||
              !is_code(image, seg_start_va)) {
            ++exception.invalid_records;
            continue;
          }
          if (seg_start_va != function_start) {
            continue;
          }
          read_fh4_ip_map(image, reader, *seg_map_rva, seg_start_va,
                          /*require_in_function=*/false, function_start, function_end, exception,
                          budget);
          break;
        }
      }
    }
  } else {
    read_fh4_ip_map(image, reader, *ip_state_map_rva, function_start,
                    /*require_in_function=*/true, function_start, function_end, exception, budget);
  }
  std::sort(exception.ip_states.begin(), exception.ip_states.end(),
            [](const CxxIpState& a, const CxxIpState& b) { return a.ip < b.ip; });

  if (!has_try_block_map) {
    return;
  }
  if (try_block_map_rva == 0) {
    exception.incomplete = true;
    return;
  }
  const std::optional<Mapped> tries = map_rva(image, try_block_map_rva);
  if (!tries) {
    exception.incomplete = true;
    return;
  }
  std::uint64_t try_pos = 0;
  const auto n_try_blocks = read_fh4_unsigned(reader, *tries, try_pos);
  if (!n_try_blocks || *n_try_blocks > kMaxTryBlocks) {
    exception.incomplete = true;
    return;
  }
  constexpr std::uint32_t kMaxState =
      static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
  for (std::uint32_t index = 0; index < *n_try_blocks; ++index) {
    if (budget.try_blocks == 0) {
      exception.incomplete = true;
      break;
    }
    --budget.try_blocks;
    const auto try_low = read_fh4_unsigned(reader, *tries, try_pos);
    const auto try_high = read_fh4_unsigned(reader, *tries, try_pos);
    const auto catch_high = read_fh4_unsigned(reader, *tries, try_pos);
    const auto handler_array_rva = u32_at(reader, *tries, try_pos);
    if (!try_low || !try_high || !catch_high || !handler_array_rva) {
      exception.incomplete = true;
      break;
    }
    try_pos += 4;
    if (*try_low > kMaxState || *try_high > kMaxState || *try_low > *try_high ||
        *handler_array_rva == 0) {
      ++exception.invalid_records;
      continue;
    }
    CxxTryBlock block;
    block.try_low = *try_low;
    block.try_high = *try_high;
    block.catch_high = *catch_high;
    const std::optional<Mapped> handlers = map_rva(image, *handler_array_rva);
    if (!handlers) {
      exception.incomplete = true;
      exception.try_blocks.push_back(std::move(block));
      continue;
    }
    std::uint64_t handler_pos = 0;
    const auto n_catches = read_fh4_unsigned(reader, *handlers, handler_pos);
    if (!n_catches) {
      exception.incomplete = true;
      exception.try_blocks.push_back(std::move(block));
      continue;
    }
    const std::uint64_t catch_count =
        std::min<std::uint64_t>({*n_catches, kMaxCatches, budget.catches});
    budget.catches -= static_cast<std::size_t>(catch_count);
    if (*n_catches > catch_count) {
      exception.incomplete = true;
    }
    for (std::uint64_t clause = 0; clause < catch_count; ++clause) {
      const auto hh = u8_at(reader, *handlers, handler_pos);
      if (!hh) {
        exception.incomplete = true;
        break;
      }
      ++handler_pos;
      CxxCatch clause_data;
      if ((*hh & 0x01U) != 0U) {
        const auto adjectives = read_fh4_unsigned(reader, *handlers, handler_pos);
        if (!adjectives) {
          exception.incomplete = true;
          break;
        }
        clause_data.adjectives = *adjectives;
      }
      if ((*hh & 0x02U) != 0U) {
        const auto type_rva = u32_at(reader, *handlers, handler_pos);
        if (!type_rva) {
          exception.incomplete = true;
          break;
        }
        handler_pos += 4;
        if (*type_rva != 0) {
          std::uint64_t type_va = 0;
          if (checked::add_overflow(image.image_base, *type_rva, type_va)) {
            exception.incomplete = true;
            break;
          }
          clause_data.type_descriptor = type_va;
          clause_data.type_name = type_descriptor_name(image, reader, *type_rva);
        }
      }
      if ((*hh & 0x04U) != 0U) {
        const auto catch_object = read_fh4_unsigned(reader, *handlers, handler_pos);
        if (!catch_object) {
          exception.incomplete = true;
          break;
        }
        clause_data.catch_object_offset = *catch_object;
      }
      const auto handler_rva = u32_at(reader, *handlers, handler_pos);
      if (!handler_rva) {
        exception.incomplete = true;
        break;
      }
      handler_pos += 4;
      const bool cont_is_rva = (*hh & 0x08U) != 0U;
      const std::uint8_t cont_mode = static_cast<std::uint8_t>((*hh >> 4U) & 0x03U);
      if (cont_mode == 3) {
        // Reserved continuation mode: length is unspecified, so stop safely.
        exception.incomplete = true;
        break;
      }
      bool cont_ok = true;
      for (std::uint8_t cont = 0; cont < cont_mode; ++cont) {
        if (cont_is_rva) {
          if (!u32_at(reader, *handlers, handler_pos)) {
            cont_ok = false;
            break;
          }
          handler_pos += 4;
        } else if (!read_fh4_unsigned(reader, *handlers, handler_pos)) {
          cont_ok = false;
          break;
        }
      }
      if (!cont_ok) {
        exception.incomplete = true;
        break;
      }
      std::uint64_t handler_va = 0;
      if (*handler_rva == 0 || checked::add_overflow(image.image_base, *handler_rva, handler_va) ||
          !is_code(image, handler_va)) {
        ++exception.invalid_records;
        continue;
      }
      clause_data.handler = handler_va;
      block.catches.push_back(std::move(clause_data));
    }
    exception.try_blocks.push_back(std::move(block));
  }
}

/// First dword at `data_rva`, for sniffing a handler's data when its name is not known.
std::optional<std::uint32_t> first_dword(const BinaryImage& image, const ByteReader& reader,
                                         std::uint32_t data_rva) {
  const std::optional<Mapped> mapped = map_rva(image, data_rva);
  if (!mapped) {
    return std::nullopt;
  }
  return u32_at(reader, *mapped, 0);
}

/// Whether a scope table's first record looks like one: a plausible count and in-function code.
bool looks_like_scope_table(const BinaryImage& image, const ByteReader& reader,
                            std::uint32_t data_rva, std::uint64_t function_start,
                            std::uint64_t function_end) {
  const std::optional<Mapped> mapped = map_rva(image, data_rva);
  if (!mapped) {
    return false;
  }
  const auto count = u32_at(reader, *mapped, 0);
  if (!count || count.value() == 0 || count.value() > kMaxScopes ||
      std::uint64_t{count.value()} * 16 > mapped->remaining - 4) {
    return false;
  }
  const auto begin = u32_at(reader, *mapped, 4);
  const auto end = u32_at(reader, *mapped, 8);
  const auto handler = u32_at(reader, *mapped, 12);
  const auto jump = u32_at(reader, *mapped, 16);
  if (!begin || !end || !handler || !jump) {
    return false;
  }
  const std::uint64_t begin_va = to_va(image, begin.value());
  const std::uint64_t end_va = to_va(image, end.value());
  return begin_va < end_va && begin_va >= function_start && end_va <= function_end &&
         is_code(image, to_va(image, handler.value())) &&
         is_code(image, to_va(image, jump.value()));
}

void read_exception_data(const BinaryImage& image, const ByteReader& reader,
                         const std::unordered_map<std::uint64_t, std::string>& symbol_names,
                         std::uint32_t handler_rva, std::uint32_t data_rva,
                         std::uint64_t function_start, std::uint64_t function_end,
                         ExceptionData& exception, ExceptionBudget& budget) {
  exception.rva = data_rva;
  exception.handler_name = handler_name(image, reader, symbol_names, handler_rva);
  const std::string& name = exception.handler_name;
  const bool seh_named = name.find("C_specific_handler") != std::string::npos;
  const bool fh3_named = name.find("CxxFrameHandler3") != std::string::npos;
  const bool fh4_named = name.find("CxxFrameHandler4") != std::string::npos;
  if (seh_named) {
    read_scope_table(image, reader, data_rva, function_start, function_end, exception, budget);
    return;
  }
  if (fh4_named) {
    exception.kind = ExceptionData::Kind::CxxFrameInfo4;
    const auto func_info = first_dword(image, reader, data_rva);
    if (func_info && func_info.value() != 0) {
      read_func_info4(image, reader, func_info.value(), function_start, function_end, exception,
                      budget);
    } else {
      exception.incomplete = true;
    }
    return;
  }
  if (fh3_named) {
    const auto func_info = first_dword(image, reader, data_rva);
    if (func_info && func_info.value() != 0) {
      read_func_info(image, reader, func_info.value(), exception, budget);
    } else {
      exception.incomplete = true;
    }
    return;
  }
  // No name: the data itself says what it is. A FuncInfo is named by its magic, either at the
  // handler data field (inline) or at the address the field points to (the usual C++ form); a
  // scope table starts with a count and records that name code inside this function. Magics
  // 0x19930520/21 belong to __CxxFrameHandler3 alone, so a magic-only match still decodes.
  // Magic 0x19930522 is shared by __CxxFrameHandler3 and __CxxFrameHandler4, whose tables are
  // encoded differently: a handler known only by that magic (a stripped or statically linked
  // FH4, say) is recognised but not decoded, so it yields no try blocks and no edges.
  const auto is_fh3_magic = [](std::uint32_t value) {
    return value == kFuncInfoMagic20 || value == kFuncInfoMagic21;
  };
  const auto is_shared_magic = [](std::uint32_t value) { return value == kFuncInfoMagic22; };
  const auto first = first_dword(image, reader, data_rva);
  if (first && is_fh3_magic(first.value())) {
    read_func_info(image, reader, data_rva, exception, budget);
    return;
  }
  if (first && is_shared_magic(first.value())) {
    exception.kind = ExceptionData::Kind::Unknown;
    exception.func_info_magic = first.value();
    return;
  }
  if (first) {
    const auto pointed = first_dword(image, reader, first.value());
    if (pointed && is_fh3_magic(pointed.value())) {
      read_func_info(image, reader, first.value(), exception, budget);
      return;
    }
    if (pointed && is_shared_magic(pointed.value())) {
      exception.kind = ExceptionData::Kind::Unknown;
      exception.func_info_magic = pointed.value();
      exception.rva = first.value();
      return;
    }
  }
  if (looks_like_scope_table(image, reader, data_rva, function_start, function_end)) {
    read_scope_table(image, reader, data_rva, function_start, function_end, exception, budget);
    return;
  }
  exception.kind = ExceptionData::Kind::Unknown;
}

}  // namespace

std::vector<std::uint64_t> handler_targets(const XdataFunction& function) {
  std::vector<std::uint64_t> targets;
  std::unordered_set<std::uint64_t> seen;
  const auto add = [&](std::uint64_t address) {
    if (address != 0 && seen.insert(address).second) {
      targets.push_back(address);
    }
  };
  for (const SehScope& scope : function.exception.seh_scopes) {
    add(scope.handler);
    add(scope.jump_target);
  }
  for (const CxxTryBlock& block : function.exception.try_blocks) {
    for (const CxxCatch& clause : block.catches) {
      add(clause.handler);
    }
  }
  return targets;
}

Result<XdataReadResult> read_xdata_of_image(const BinaryImage& image,
                                            std::span<const std::byte> file,
                                            std::size_t max_entries) {
  XdataReadResult result;
  if (image.format != BinaryFormat::Pe || image.architecture != Architecture::X86_64) {
    return result;
  }
  auto pdata = read_pdata_of_image(image, file, max_entries);
  if (!pdata) {
    return pdata.diagnostic();
  }
  result.entries = pdata.value().entries;
  result.truncated = pdata.value().truncated;
  const ByteReader reader(file);
  std::unordered_map<std::uint64_t, std::string> symbol_names;
  symbol_names.reserve(image.symbols.size());
  for (const Symbol& symbol : image.symbols) {
    if (!symbol.name.empty()) {
      symbol_names.emplace(symbol.address, symbol.name);
    }
  }
  ExceptionBudget budget;
  std::size_t total_codes = 0;
  for (const PdataEntry& entry : pdata.value().directory) {
    if (entry.unwind_rva == 0) {
      ++result.malformed;  // no UNWIND_INFO to read
      continue;
    }
    XdataFunction function;
    function.start = entry.start;
    function.size = entry.size;
    std::unordered_set<std::uint32_t> seen;
    std::uint32_t rva = entry.unwind_rva;
    bool malformed = false;
    while (rva != 0) {
      if (seen.size() >= kMaxChain || !seen.insert(rva).second) {
        malformed = true;  // a chain that loops or is too long
        break;
      }
      const std::optional<UnwindRecord> record = read_unwind_record(image, reader, rva);
      if (!record) {
        malformed = true;
        break;
      }
      if (seen.size() == 1) {
        function.unwind_rva = rva;
        function.version = record->version;
        function.flags = record->flags;
        function.prolog_size = record->prolog_size;
        function.frame_register = record->frame_register;
        function.frame_offset = record->frame_offset;
        if ((record->flags & kChaininfo) != 0) {
          ++result.chained;
        }
      } else {
        function.chained_rvas.push_back(rva);
      }
      function.codes.insert(function.codes.end(), record->codes.begin(), record->codes.end());
      total_codes += record->codes.size();
      if (total_codes > kMaxTotalCodes) {
        result.truncated = true;
        return result;
      }
      malformed = malformed || record->malformed;
      if (record->handler_rva != 0 && function.handler_rva == 0) {
        function.handler_rva = record->handler_rva;
        read_exception_data(image, reader, symbol_names, record->handler_rva,
                            record->handler_data_rva, entry.start,
                            range_end(entry.start, entry.size), function.exception, budget);
      }
      rva = record->chained_rva;
    }
    if (malformed) {
      ++result.malformed;
      continue;
    }
    if (function.handler_rva != 0) {
      ++result.handlers;
      // Counted once per handler: decoded only when a recognised form was read in full; an
      // incomplete (truncated) structure is undecoded, not both.
      if ((function.exception.kind == ExceptionData::Kind::SehScopeTable ||
           function.exception.kind == ExceptionData::Kind::CxxFrameInfo3 ||
           function.exception.kind == ExceptionData::Kind::CxxFrameInfo4) &&
          !function.exception.incomplete) {
        ++result.exception_data;
      } else {
        ++result.undecoded_handlers;
      }
    }
    result.functions.push_back(std::move(function));
  }
  return result;
}

}  // namespace donkey
