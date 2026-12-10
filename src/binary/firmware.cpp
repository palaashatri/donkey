#include "donkey/binary/firmware.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <unordered_set>
#include <utility>

#include "donkey/binary/image.h"
#include "donkey/core/checked.h"
#include "donkey/core/sha256.h"
#include "parsers.h"

namespace donkey {
namespace {

constexpr std::uint64_t kMaxVectorWords = 1024;

std::string line_prefix(std::uint32_t line, const std::string& message) {
  if (line == 0) {
    return message;
  }
  return "line " + std::to_string(line) + ": " + message;
}

Diagnostic fw_error(Status status, const char* code, std::uint32_t line,
                    const std::string& message) {
  return Diagnostic::make(status, code, line_prefix(line, message));
}

bool parse_number(std::string_view token, std::uint64_t& out) noexcept {
  if (token.empty()) {
    return false;
  }
  int base = 10;
  if (token.size() > 2 && token[0] == '0' && (token[1] == 'x' || token[1] == 'X')) {
    base = 16;
    token.remove_prefix(2);
  }
  if (token.empty()) {
    return false;
  }
  const char* begin = token.data();
  const char* end = token.data() + token.size();
  const auto parsed = std::from_chars(begin, end, out, base);
  return parsed.ec == std::errc() && parsed.ptr == end;
}

bool number_token(std::string_view token, std::uint64_t& out, std::uint32_t line, const char* what,
                  Diagnostic& error) {
  if (!parse_number(token, out)) {
    error = fw_error(
        Status::InvalidInput, "fwmap.bad_number", line,
        std::string(what) + " '" + std::string(token) + "' is not a decimal or 0x-hex number");
    return false;
  }
  return true;
}

bool valid_name_first(char c) noexcept {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
bool valid_name_char(char c) noexcept {
  return valid_name_first(c) || (c >= '0' && c <= '9') || c == '.' || c == '-';
}

/// Parses a permissions token: either the 3-position form (`r-x`, `rw-`,
/// `---`) or a short subset (`r`, `rw`, `rwx`) in any order without repeats.
bool parse_perms(std::string_view token, bool& readable, bool& writable, bool& executable) {
  readable = writable = executable = false;
  if (token.size() == 3 && token.find('-') != std::string_view::npos) {
    const char expected[3] = {'r', 'w', 'x'};
    bool* flags[3] = {&readable, &writable, &executable};
    for (std::size_t i = 0; i < 3; ++i) {
      if (token[i] == expected[i]) {
        *flags[i] = true;
      } else if (token[i] != '-') {
        return false;
      }
    }
    return true;
  }
  if (token.empty() || token.size() > 3) {
    return false;
  }
  for (const char c : token) {
    bool* flag = c == 'r' ? &readable : c == 'w' ? &writable : c == 'x' ? &executable : nullptr;
    if (flag == nullptr || *flag) {
      return false;
    }
    *flag = true;
  }
  return true;
}

std::vector<std::string_view> tokens_of(std::string_view line) {
  std::vector<std::string_view> tokens;
  std::size_t pos = 0;
  while (pos < line.size()) {
    while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t' || line[pos] == '\r')) {
      ++pos;
    }
    if (pos >= line.size()) {
      break;
    }
    const std::size_t start = pos;
    while (pos < line.size() && line[pos] != ' ' && line[pos] != '\t' && line[pos] != '\r') {
      ++pos;
    }
    tokens.push_back(line.substr(start, pos - start));
  }
  return tokens;
}

bool range_wraps(std::uint64_t address, std::uint64_t size) noexcept {
  std::uint64_t end = 0;
  return checked::add_overflow(address, size, end);
}

/// Resolves slice region assignments and checks every cross-line rule. When
/// `file_size` is set, slices must also lie inside that many file bytes.
/// Returns the diagnostic on failure, nothing on success.
std::optional<Diagnostic> validate_map(MemoryMap& map, std::optional<std::uint64_t> file_size,
                                       const MemoryMapOptions& options) {
  const auto fail = [](Status status, const char* code, std::uint32_t line,
                       const std::string& message) {
    return fw_error(status, code, line, message);
  };
  if (map.regions.empty()) {
    return fail(Status::InvalidInput, "fwmap.no_regions", 0, "the memory map declares no region");
  }
  std::unordered_set<std::string> names;
  for (const FirmwareRegion& region : map.regions) {
    if (region.size == 0) {
      return fail(Status::InvalidInput, "fwmap.zero_size", region.line,
                  "region '" + region.name + "' has zero size");
    }
    if (range_wraps(region.address, region.size)) {
      return fail(Status::InvalidInput, "fwmap.wrapping_range", region.line,
                  "region '" + region.name + "' address range wraps around");
    }
    if (!names.insert(region.name).second) {
      return fail(Status::InvalidInput, "fwmap.duplicate_name", region.line,
                  "region name '" + region.name + "' is used twice");
    }
  }

  std::vector<std::size_t> by_address(map.regions.size());
  for (std::size_t i = 0; i < by_address.size(); ++i) {
    by_address[i] = i;
  }
  std::sort(by_address.begin(), by_address.end(), [&map](std::size_t a, std::size_t b) {
    return map.regions[a].address < map.regions[b].address;
  });
  std::uint64_t total = 0;
  std::uint64_t previous_end = 0;
  for (std::size_t k = 0; k < by_address.size(); ++k) {
    const FirmwareRegion& region = map.regions[by_address[k]];
    if (k > 0 && region.address < previous_end) {
      return fail(Status::InvalidInput, "fwmap.overlapping_regions", region.line,
                  "region '" + region.name + "' overlaps the preceding region");
    }
    std::uint64_t next_total = 0;
    if (checked::add_overflow(total, region.size, next_total)) {
      return fail(Status::ResourceLimit, "fwmap.too_large", region.line,
                  "the regions cover more address space than the limit");
    }
    total = next_total;
    if (total > options.max_mapped_bytes) {
      return fail(Status::ResourceLimit, "fwmap.too_large", region.line,
                  "the regions cover more address space than the limit");
    }
    previous_end = region.address + region.size;
  }

  if (map.file_slices.empty()) {
    return fail(Status::InvalidInput, "fwmap.no_file_slices", 0,
                "the memory map declares no file slice");
  }
  for (FirmwareFileSlice& slice : map.file_slices) {
    if (slice.size == 0) {
      return fail(Status::InvalidInput, "fwmap.zero_size", slice.line,
                  "a file slice has zero size");
    }
    if (range_wraps(slice.address, slice.size) || range_wraps(slice.file_offset, slice.size)) {
      return fail(Status::InvalidInput, "fwmap.wrapping_range", slice.line,
                  "a file slice range wraps around");
    }
    if (file_size.has_value() && !checked::in_range(slice.file_offset, slice.size, *file_size)) {
      return fail(Status::InvalidInput, "fwmap.slice_past_end_of_file", slice.line,
                  "a file slice lies past the end of the firmware file");
    }
    std::size_t found = static_cast<std::size_t>(-1);
    std::size_t count = 0;
    const std::uint64_t slice_end = slice.address + slice.size;
    for (std::size_t i = 0; i < map.regions.size(); ++i) {
      const FirmwareRegion& region = map.regions[i];
      const std::uint64_t region_end = region.address + region.size;
      if (slice.address >= region.address && slice_end <= region_end) {
        found = i;
        ++count;
      }
    }
    if (count != 1) {
      return fail(Status::InvalidInput, "fwmap.slice_outside_region", slice.line,
                  "a file slice is not inside exactly one region");
    }
    slice.region_index = found;
  }

  std::vector<std::size_t> slices_by_address(map.file_slices.size());
  for (std::size_t i = 0; i < slices_by_address.size(); ++i) {
    slices_by_address[i] = i;
  }
  std::sort(slices_by_address.begin(), slices_by_address.end(),
            [&map](std::size_t a, std::size_t b) {
              return map.file_slices[a].address < map.file_slices[b].address;
            });
  std::uint64_t previous_slice_end = 0;
  for (std::size_t k = 0; k < slices_by_address.size(); ++k) {
    const FirmwareFileSlice& slice = map.file_slices[slices_by_address[k]];
    if (k > 0 && slice.address < previous_slice_end) {
      return fail(Status::InvalidInput, "fwmap.overlapping_slices", slice.line,
                  "two file slices overlap in address space");
    }
    previous_slice_end = slice.address + slice.size;
  }
  std::sort(slices_by_address.begin(), slices_by_address.end(),
            [&map](std::size_t a, std::size_t b) {
              return map.file_slices[a].file_offset < map.file_slices[b].file_offset;
            });
  std::uint64_t previous_file_end = 0;
  for (std::size_t k = 0; k < slices_by_address.size(); ++k) {
    const FirmwareFileSlice& slice = map.file_slices[slices_by_address[k]];
    if (k > 0 && slice.file_offset < previous_file_end) {
      return fail(Status::InvalidInput, "fwmap.overlapping_slices", slice.line,
                  "two file slices overlap in the file");
    }
    previous_file_end = slice.file_offset + slice.size;
  }
  return std::nullopt;
}

unsigned default_bits(Architecture architecture) noexcept {
  switch (architecture) {
    case Architecture::X86_64:
    case Architecture::AArch64:
    case Architecture::RiscV64:
    case Architecture::Mips64:
    case Architecture::Ppc64:
      return 64;
    case Architecture::X86:
    case Architecture::Arm:
    case Architecture::Mips32:
    case Architecture::Ppc32:
      return 32;
    case Architecture::Unknown:
      return 0;
  }
  return 0;
}

const FirmwareFileSlice* slice_containing(const MemoryMap& map, std::uint64_t address,
                                          std::uint64_t length) noexcept {
  for (const FirmwareFileSlice& slice : map.file_slices) {
    std::uint64_t end = 0;
    if (checked::add_overflow(slice.address, slice.size, end)) {
      continue;
    }
    std::uint64_t wanted_end = 0;
    if (checked::add_overflow(address, length, wanted_end)) {
      return nullptr;
    }
    if (address >= slice.address && wanted_end <= end) {
      return &slice;
    }
  }
  return nullptr;
}

bool executable_slice_at(const MemoryMap& map, std::uint64_t address) noexcept {
  const FirmwareFileSlice* slice = slice_containing(map, address, 1);
  return slice != nullptr && slice->region_index < map.regions.size() &&
         map.regions[slice->region_index].executable;
}

std::uint32_t word_at(const ByteReader& reader, std::uint64_t file_offset, Endian endian) {
  const auto word = reader.u32(file_offset, endian);
  return word ? static_cast<std::uint32_t>(word.value()) : 0;
}

const SvdInterrupt* svd_interrupt_for_index(const SvdIndex* svd, std::uint64_t index) noexcept {
  if (svd == nullptr || index < 16) {
    return nullptr;
  }
  const std::uint64_t irq = index - 16;
  for (const SvdInterrupt& interrupt : svd->interrupts) {
    if (interrupt.value == irq) {
      return &interrupt;
    }
  }
  return nullptr;
}

}  // namespace

Result<MemoryMap> parse_memory_map(std::string_view text, const MemoryMapOptions& options) {
  MemoryMap map;
  bool seen_arch = false;
  bool seen_bits = false;
  bool seen_endian = false;
  bool seen_vector_table = false;
  bool seen_entry = false;

  std::size_t start = 0;
  std::size_t line_number = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    const std::size_t line_end = end == std::string_view::npos ? text.size() : end;
    std::string_view line = text.substr(start, line_end - start);
    start = end == std::string_view::npos ? text.size() : end + 1;
    ++line_number;
    const auto line32 = static_cast<std::uint32_t>(line_number);
    if (line_number > options.max_lines) {
      return make_error<MemoryMap>(Status::ResourceLimit, "fwmap.too_many_lines",
                                   line_prefix(line32, "the memory map has too many lines"));
    }

    const std::size_t comment = line.find('#');
    if (comment != std::string_view::npos) {
      line = line.substr(0, comment);
    }
    const std::vector<std::string_view> tokens = tokens_of(line);
    if (tokens.empty()) {
      continue;
    }
    const std::string_view directive = tokens[0];
    const auto need_tokens = [&](std::size_t count, const char* form) -> std::optional<Diagnostic> {
      if (tokens.size() != count) {
        return fw_error(Status::InvalidInput, "fwmap.syntax", line32,
                        std::string("expected '") + form + "'");
      }
      return std::nullopt;
    };
    const auto duplicate = [&](const char* name) {
      return make_error<MemoryMap>(
          Status::InvalidInput, "fwmap.duplicate_directive",
          line_prefix(line32, std::string("directive '") + name + "' appears more than once"));
    };

    if (directive == "arch") {
      if (auto bad = need_tokens(2, "arch <name>")) {
        return *bad;
      }
      if (seen_arch) {
        return duplicate("arch");
      }
      seen_arch = true;
      const auto arch = parse_architecture(tokens[1]);
      if (!arch.has_value()) {
        return make_error<MemoryMap>(
            Status::InvalidInput, "fwmap.bad_arch",
            line_prefix(line32, "unknown architecture '" + std::string(tokens[1]) + "'"));
      }
      map.architecture = arch.value();
      map.has_architecture = true;
      continue;
    }
    if (directive == "bits") {
      if (auto bad = need_tokens(2, "bits <32|64>")) {
        return *bad;
      }
      if (seen_bits) {
        return duplicate("bits");
      }
      seen_bits = true;
      std::uint64_t value = 0;
      Diagnostic bad;
      if (!number_token(tokens[1], value, line32, "bits value", bad)) {
        return bad;
      }
      if (value != 16 && value != 32 && value != 64) {
        return make_error<MemoryMap>(Status::InvalidInput, "fwmap.bad_bits",
                                     line_prefix(line32, "bits must be 16, 32 or 64"));
      }
      map.bits = static_cast<unsigned>(value);
      map.has_bits = true;
      continue;
    }
    if (directive == "endian") {
      if (auto bad = need_tokens(2, "endian <little|big>")) {
        return *bad;
      }
      if (seen_endian) {
        return duplicate("endian");
      }
      seen_endian = true;
      if (tokens[1] == "little") {
        map.endian = Endian::Little;
      } else if (tokens[1] == "big") {
        map.endian = Endian::Big;
      } else {
        return make_error<MemoryMap>(Status::InvalidInput, "fwmap.bad_endian",
                                     line_prefix(line32, "endian must be little or big"));
      }
      map.has_endian = true;
      continue;
    }
    if (directive == "region") {
      if (auto bad = need_tokens(5, "region <name> <address> <size> <perms>")) {
        return *bad;
      }
      if (map.regions.size() >= options.max_regions) {
        return make_error<MemoryMap>(
            Status::ResourceLimit, "fwmap.too_many_regions",
            line_prefix(line32, "the memory map declares too many regions"));
      }
      const std::string_view name = tokens[1];
      if (name.size() > options.max_name_bytes) {
        return make_error<MemoryMap>(Status::ResourceLimit, "fwmap.name_too_long",
                                     line_prefix(line32, "a region name exceeds the length limit"));
      }
      bool name_ok = !name.empty() && valid_name_first(name.front());
      for (const char c : name) {
        name_ok = name_ok && valid_name_char(c);
      }
      if (!name_ok) {
        return make_error<MemoryMap>(
            Status::InvalidInput, "fwmap.bad_name",
            line_prefix(line32, "region name '" + std::string(name) + "' is not a plain name"));
      }
      for (const FirmwareRegion& existing : map.regions) {
        if (existing.name == name) {
          return make_error<MemoryMap>(
              Status::InvalidInput, "fwmap.duplicate_name",
              line_prefix(line32, "region name '" + std::string(name) + "' is used twice"));
        }
      }
      FirmwareRegion region;
      region.name = std::string(name);
      region.line = line32;
      Diagnostic bad;
      if (!number_token(tokens[2], region.address, line32, "region address", bad) ||
          !number_token(tokens[3], region.size, line32, "region size", bad)) {
        return bad;
      }
      if (region.size == 0) {
        return make_error<MemoryMap>(
            Status::InvalidInput, "fwmap.zero_size",
            line_prefix(line32, "region '" + region.name + "' has zero size"));
      }
      if (range_wraps(region.address, region.size)) {
        return make_error<MemoryMap>(
            Status::InvalidInput, "fwmap.wrapping_range",
            line_prefix(line32, "region '" + region.name + "' address range wraps around"));
      }
      if (!parse_perms(tokens[4], region.readable, region.writable, region.executable)) {
        return make_error<MemoryMap>(Status::InvalidInput, "fwmap.bad_perms",
                                     line_prefix(line32, "permissions '" + std::string(tokens[4]) +
                                                             "' are not an rwx subset"));
      }
      map.regions.push_back(std::move(region));
      continue;
    }
    if (directive == "file") {
      if (auto bad = need_tokens(4, "file <file-offset> <address> <size>")) {
        return *bad;
      }
      if (map.file_slices.size() >= options.max_file_slices) {
        return make_error<MemoryMap>(
            Status::ResourceLimit, "fwmap.too_many_slices",
            line_prefix(line32, "the memory map declares too many file slices"));
      }
      FirmwareFileSlice slice;
      slice.line = line32;
      Diagnostic bad;
      if (!number_token(tokens[1], slice.file_offset, line32, "file offset", bad) ||
          !number_token(tokens[2], slice.address, line32, "file slice address", bad) ||
          !number_token(tokens[3], slice.size, line32, "file slice size", bad)) {
        return bad;
      }
      if (slice.size == 0) {
        return make_error<MemoryMap>(Status::InvalidInput, "fwmap.zero_size",
                                     line_prefix(line32, "a file slice has zero size"));
      }
      if (range_wraps(slice.address, slice.size) || range_wraps(slice.file_offset, slice.size)) {
        return make_error<MemoryMap>(Status::InvalidInput, "fwmap.wrapping_range",
                                     line_prefix(line32, "a file slice range wraps around"));
      }
      map.file_slices.push_back(slice);
      continue;
    }
    if (directive == "vector-table" || directive == "entry") {
      if (auto bad = need_tokens(2, "vector-table <address>")) {
        return *bad;
      }
      bool& seen = directive == "vector-table" ? seen_vector_table : seen_entry;
      if (seen) {
        return duplicate(directive == "vector-table" ? "vector-table" : "entry");
      }
      seen = true;
      std::uint64_t value = 0;
      Diagnostic bad;
      if (!number_token(tokens[1], value, line32, "address", bad)) {
        return bad;
      }
      if (directive == "vector-table") {
        map.vector_table = value;
      } else {
        map.entry = value;
      }
      continue;
    }
    return make_error<MemoryMap>(
        Status::InvalidInput, "fwmap.unknown_directive",
        line_prefix(line32, "unknown directive '" + std::string(directive) + "'"));
  }

  if (auto bad = validate_map(map, std::nullopt, options)) {
    return *bad;
  }
  return map;
}

Result<MemoryMap> parse_memory_map(std::span<const std::byte> text,
                                   const MemoryMapOptions& options) {
  return parse_memory_map(std::string_view(reinterpret_cast<const char*>(text.data()), text.size()),
                          options);
}

Result<CortexMVectorTable> read_cortex_m_vector_table(std::span<const std::byte> data,
                                                      const MemoryMap& map) {
  const auto bad_table = [](const std::string& message) {
    return make_error<CortexMVectorTable>(Status::InvalidInput, "fw.bad_vector_table", message);
  };
  MemoryMap validated = map;
  if (auto bad = validate_map(validated, data.size(), MemoryMapOptions{})) {
    return *bad;
  }
  if (!validated.vector_table.has_value()) {
    return bad_table("no vector table is declared in the memory map");
  }
  const std::uint64_t table_address = validated.vector_table.value();
  const FirmwareFileSlice* slice = slice_containing(validated, table_address, 64);
  if (slice == nullptr) {
    return bad_table(
        "vector table word 0: the first 16 words do not lie inside one "
        "file-backed slice");
  }
  const Endian endian = validated.has_endian ? validated.endian : Endian::Little;
  const ByteReader reader(data);
  const std::uint64_t slice_end = slice->address + slice->size;
  const std::uint64_t words_available = (slice_end - table_address) / 4;
  const auto word = [&](std::uint64_t index) {
    return word_at(reader, slice->file_offset + (table_address - slice->address) + index * 4,
                   endian);
  };

  CortexMVectorTable table;
  table.address = table_address;

  const std::uint32_t stack_pointer = word(0);
  table.initial_stack_pointer = stack_pointer;
  if (stack_pointer == 0) {
    return bad_table("vector table word 0: the initial stack pointer is zero");
  }
  if (stack_pointer % 8 != 0) {
    return bad_table("vector table word 0: the initial stack pointer is not 8-byte aligned");
  }
  bool in_writable = false;
  for (const FirmwareRegion& region : validated.regions) {
    const std::uint64_t region_end = region.address + region.size;
    if (region.writable && stack_pointer >= region.address && stack_pointer <= region_end) {
      in_writable = true;
      break;
    }
  }
  if (!in_writable) {
    return bad_table(
        "vector table word 0: the initial stack pointer is not inside a writable region");
  }

  const std::uint32_t reset_raw = word(1);
  if ((reset_raw & 1U) == 0) {
    return bad_table("vector table word 1: the reset handler has no Thumb bit set");
  }
  const std::uint64_t reset = reset_raw & ~std::uint32_t{1};
  if (!executable_slice_at(validated, reset)) {
    return bad_table(
        "vector table word 1: the reset handler is not inside an executable "
        "file-backed region");
  }
  table.reset_handler = reset;

  const std::uint64_t scan_words = std::min<std::uint64_t>(words_available, kMaxVectorWords);
  for (std::uint64_t index = 2; index < scan_words; ++index) {
    const std::uint32_t raw = word(index);
    if (raw == 0 || (raw & 1U) == 0) {
      continue;  // an unused slot, not an error
    }
    const std::uint64_t handler = raw & ~std::uint32_t{1};
    if (!executable_slice_at(validated, handler)) {
      continue;  // unused/out-of-range slot
    }
    table.handlers.push_back(CortexMHandler{static_cast<std::uint32_t>(index), handler, raw});
  }
  return table;
}

void apply_svd_names(BinaryImage& image, const SvdIndex& svd) {
  const bool firmware = image.format_detail.find("firmware (user memory map)") != std::string::npos;
  for (Symbol& symbol : image.symbols) {
    if (!firmware || symbol.kind != SymbolKind::Function || !symbol.module.empty() ||
        !symbol.name.starts_with("handler_")) {
      continue;
    }
    std::uint64_t index = 0;
    const std::string_view digits(symbol.name.data() + 8, symbol.name.size() - 8);
    const char* begin = digits.data();
    const char* end = digits.data() + digits.size();
    const auto parsed = std::from_chars(begin, end, index);
    if (parsed.ec != std::errc() || parsed.ptr != end) {
      continue;
    }
    if (const SvdInterrupt* interrupt = svd_interrupt_for_index(&svd, index)) {
      symbol.name = interrupt->name;
      symbol.module = interrupt->peripheral;
    }
  }

  for (const SvdPeripheral& peripheral : svd.peripherals) {
    std::uint64_t base = 0;
    if (!svd.effective_base_address(peripheral, base)) {
      continue;
    }
    const SvdPeripheral* source = svd.effective_registers_source(peripheral);
    if (source == nullptr) {
      continue;
    }
    for (const SvdRegister& reg : source->registers) {
      std::uint64_t address = 0;
      if (checked::add_overflow(base, reg.address_offset, address)) {
        continue;
      }
      bool exists = false;
      for (const Symbol& symbol : image.symbols) {
        if (symbol.kind == SymbolKind::Object && symbol.name == reg.name &&
            symbol.module == peripheral.name && symbol.address == address) {
          exists = true;
          break;
        }
      }
      if (exists) {
        continue;
      }
      Symbol symbol;
      symbol.name = reg.name;
      symbol.module = peripheral.name;
      symbol.address = address;
      symbol.kind = SymbolKind::Object;
      symbol.binding = SymbolBinding::Local;
      image.symbols.push_back(std::move(symbol));
    }
  }

  constexpr std::string_view kMarker = "user-supplied SVD";
  if (image.format_detail.find(kMarker) == std::string::npos) {
    image.format_detail += " [names from user-supplied SVD file]";
  }
}

namespace binary::detail {

Result<void> parse_firmware_image(ByteReader reader, BinaryImage& image, const MemoryMap& map,
                                  const SvdIndex* svd) {
  MemoryMap validated = map;
  // A map parsed by parse_memory_map already satisfies the caps; re-validate
  // (now against the file span) so a hand-built map cannot bypass them.
  if (auto bad = validate_map(validated, reader.size(), MemoryMapOptions{})) {
    return *bad;
  }

  image.format = BinaryFormat::Raw;
  image.architecture = validated.has_architecture ? validated.architecture : image.architecture;
  image.endian = validated.has_endian ? validated.endian : image.endian;
  image.bits = validated.has_bits ? validated.bits : default_bits(image.architecture);
  image.format_detail = "firmware (user memory map)";

  // Segments and sections, sorted by address at the end.
  std::vector<Segment> segments;
  std::vector<Section> sections;
  std::vector<const FirmwareFileSlice*> slices;
  std::unordered_set<std::size_t> regions_with_slices;
  for (const FirmwareFileSlice& slice : validated.file_slices) {
    slices.push_back(&slice);
    regions_with_slices.insert(slice.region_index);
  }
  std::sort(slices.begin(), slices.end(),
            [](const FirmwareFileSlice* a, const FirmwareFileSlice* b) {
              return a->address < b->address;
            });
  for (const FirmwareFileSlice* slice : slices) {
    const FirmwareRegion& region = validated.regions[slice->region_index];
    Segment segment;
    segment.name = region.name;
    segment.file_offset = slice->file_offset;
    segment.file_size = slice->size;
    segment.virtual_address = slice->address;
    segment.virtual_size = slice->size;
    segment.readable = region.readable;
    segment.writable = region.writable;
    segment.executable = region.executable;
    segments.push_back(std::move(segment));

    Section section;
    section.name = region.name;
    section.type = "firmware";
    section.file_offset = slice->file_offset;
    section.file_size = slice->size;
    section.address = slice->address;
    section.virtual_size = slice->size;
    section.readable = region.readable;
    section.writable = region.writable;
    section.executable = region.executable;
    section.has_file_data = true;
    sections.push_back(std::move(section));
  }
  for (std::size_t i = 0; i < validated.regions.size(); ++i) {
    if (regions_with_slices.contains(i)) {
      continue;
    }
    const FirmwareRegion& region = validated.regions[i];
    Segment segment;
    segment.name = region.name;
    segment.file_offset = 0;
    segment.file_size = 0;
    segment.virtual_address = region.address;
    segment.virtual_size = region.size;
    segment.readable = region.readable;
    segment.writable = region.writable;
    segment.executable = region.executable;
    segments.push_back(std::move(segment));
  }
  std::sort(segments.begin(), segments.end(), [](const Segment& a, const Segment& b) {
    return a.virtual_address < b.virtual_address;
  });
  for (std::size_t i = 0; i < segments.size(); ++i) {
    segments[i].index = static_cast<std::uint32_t>(i);
  }
  image.segments = std::move(segments);
  image.sections = std::move(sections);

  image.image_base = validated.regions.front().address;
  for (const FirmwareRegion& region : validated.regions) {
    image.image_base = std::min(image.image_base, region.address);
  }

  std::optional<CortexMVectorTable> table;
  if (validated.vector_table.has_value()) {
    const auto file_bytes = reader.slice(0, reader.size());
    if (!file_bytes) {
      return file_bytes.diagnostic();
    }
    auto read = read_cortex_m_vector_table(file_bytes.value(), validated);
    if (!read) {
      return read.diagnostic();
    }
    table = std::move(read.value());
  }

  if (validated.entry.has_value()) {
    image.entry_point = validated.entry.value();
  } else if (table.has_value()) {
    image.entry_point = table->reset_handler;
  } else {
    image.entry_point = slices.front()->address;
  }

  if (table.has_value()) {
    // One symbol per handler address; an SVD-named slot wins over a plain
    // handler_<index> slot pointing at the same address.
    std::vector<CortexMHandler> chosen;
    for (const CortexMHandler& handler : table->handlers) {
      CortexMHandler* slot = nullptr;
      for (CortexMHandler& existing : chosen) {
        if (existing.address == handler.address) {
          slot = &existing;
          break;
        }
      }
      if (slot == nullptr) {
        chosen.push_back(handler);
        continue;
      }
      const bool existing_named = svd_interrupt_for_index(svd, slot->index) != nullptr;
      const bool new_named = svd_interrupt_for_index(svd, handler.index) != nullptr;
      if ((new_named && !existing_named) ||
          (new_named == existing_named && handler.index < slot->index)) {
        *slot = handler;
      }
    }
    std::sort(chosen.begin(), chosen.end(), [](const CortexMHandler& a, const CortexMHandler& b) {
      return a.address < b.address;
    });
    for (const CortexMHandler& handler : chosen) {
      Symbol symbol;
      symbol.name = "handler_" + std::to_string(handler.index);
      symbol.address = handler.address;
      symbol.kind = SymbolKind::Function;
      symbol.binding = SymbolBinding::Local;
      image.symbols.push_back(std::move(symbol));
    }
  }

  if (svd != nullptr) {
    apply_svd_names(image, *svd);
  }
  return {};
}

}  // namespace binary::detail

Result<BinaryImage> parse_firmware(std::span<const std::byte> data, std::string path,
                                   const MemoryMap& map, const SvdIndex* svd) {
  BinaryImage image;
  image.path = std::move(path);
  image.file_size = static_cast<std::uint64_t>(data.size());
  {
    Sha256 hasher;
    hasher.update(data);
    image.sha256 = Sha256::hex(hasher.finish());
  }
  if (auto parsed = binary::detail::parse_firmware_image(ByteReader(data), image, map, svd);
      !parsed) {
    return parsed.diagnostic();
  }
  for (std::size_t i = 0; i < image.sections.size(); ++i) {
    image.sections[i].id = SectionId{i + 1};
  }
  for (std::size_t i = 0; i < image.symbols.size(); ++i) {
    image.symbols[i].id = SymbolId{i + 1};
  }
  return image;
}

}  // namespace donkey
