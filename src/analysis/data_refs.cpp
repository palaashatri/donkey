#include "donkey/analysis/data_refs.h"

#include <algorithm>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "donkey/binary/byte_reader.h"
#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::size_t kCancelCheckMask = 0xffU;
constexpr std::uint64_t kMaxRelocationEntries = std::uint64_t{1} << 20;
constexpr std::uint64_t kElf64SymbolEntrySize = 24;
constexpr std::uint64_t kElf32SymbolEntrySize = 16;
constexpr std::size_t kMaxNodeStringLength = 64;

bool is_cancelled(const CancellationToken& token) {
  return token.is_cancelled();
}

Result<DataRefGraph> cancelled_graph() {
  return make_error<DataRefGraph>(Status::Cancelled, "analysis.data_refs_cancelled",
                                  "data-reference graph build cancelled");
}

Result<DataRefSubgraph> cancelled_subgraph() {
  return make_error<DataRefSubgraph>(Status::Cancelled, "analysis.data_refs_cancelled",
                                     "data-reference expansion cancelled");
}

std::optional<std::uint64_t> word_at_file(const BinaryImage& image, std::span<const std::byte> file,
                                          std::uint64_t offset, unsigned width) {
  const ByteReader reader(file);
  if (width == 8U) {
    auto value = reader.u64(offset, image.endian);
    return value ? std::optional<std::uint64_t>(value.value()) : std::nullopt;
  }
  if (width == 4U) {
    auto value = reader.u32(offset, image.endian);
    return value ? std::optional<std::uint64_t>(value.value()) : std::nullopt;
  }
  return std::nullopt;
}

std::optional<std::uint64_t> pointer_at(const BinaryImage& image, std::span<const std::byte> file,
                                        std::uint64_t address, unsigned width) {
  if (width != 4U && width != 8U) {
    return std::nullopt;
  }
  if (address > std::numeric_limits<std::uint64_t>::max() - (width - 1U)) {
    return std::nullopt;
  }
  auto offset = image.va_to_file_offset(address);
  if (!offset) {
    return std::nullopt;
  }
  for (unsigned byte = 1U; byte < width; ++byte) {
    auto mapped = image.va_to_file_offset(address + byte);
    if (!mapped || mapped.value() != offset.value() + byte) {
      return std::nullopt;
    }
  }
  return word_at_file(image, file, offset.value(), width);
}

const Section* data_section_at(const BinaryImage& image, std::uint64_t address) {
  const Section* section = image.section_for_va(address);
  if (section == nullptr || section->executable || !section->has_file_data) {
    return nullptr;
  }
  return section;
}

bool metadata_section(std::string_view name) {
  const auto starts = [&](std::string_view prefix) { return name.rfind(prefix, 0) == 0; };
  return starts(".rel") || starts(".dyn") || starts(".gnu.") || starts(".hash") ||
         starts(".symtab") || starts(".strtab") || starts(".shstrtab") || starts(".note") ||
         starts(".debug") || starts(".comment") || starts(".eh_frame") ||
         starts(".gcc_except_table") || starts(".ARM.exidx") || starts(".ARM.extab") ||
         name == ".interp" || name == ".reloc" || name == ".idata" || name == ".edata" ||
         name == ".pdata" || name == ".xdata" || name == ".rsrc" || starts("__unwind") ||
         starts("__eh_frame") || starts("__gcc_except_tab");
}

struct SymbolValue {
  std::uint64_t value = 0;
  bool defined = false;
};

SymbolValue elf_dynsym_value(const BinaryImage& image, std::span<const std::byte> file,
                             std::uint64_t index, unsigned pointer) {
  SymbolValue out;
  const Section* symbols = nullptr;
  for (const Section& section : image.sections) {
    if (section.name == ".dynsym") {
      symbols = &section;
      break;
    }
  }
  if (symbols == nullptr || !symbols->has_file_data) {
    return out;
  }
  const std::uint64_t entry_size = pointer == 8U ? kElf64SymbolEntrySize : kElf32SymbolEntrySize;
  if (index >= symbols->file_size / entry_size) {
    return out;
  }
  const std::uint64_t at = symbols->file_offset + index * entry_size;
  const ByteReader reader(file);
  auto section_index = reader.u16(at + (pointer == 8U ? 6U : 14U), image.endian);
  auto value = word_at_file(image, file, at + (pointer == 8U ? 8U : 4U), pointer);
  if (!section_index || !value) {
    return out;
  }
  out.value = value.value();
  out.defined = section_index.value() != 0U;
  return out;
}

void elf_relocation_types(Architecture arch, std::uint32_t& relative, std::uint32_t& irelative,
                          std::uint32_t& absolute, std::uint32_t& glob_dat) {
  relative = 0;
  irelative = 0;
  absolute = 0;
  glob_dat = 0;
  switch (arch) {
    case Architecture::X86_64:
      relative = 8;    // R_X86_64_RELATIVE
      irelative = 37;  // R_X86_64_IRELATIVE
      absolute = 1;    // R_X86_64_64
      glob_dat = 6;    // R_X86_64_GLOB_DAT
      break;
    case Architecture::X86:
      relative = 8;    // R_386_RELATIVE
      irelative = 42;  // R_386_IRELATIVE
      absolute = 1;    // R_386_32
      glob_dat = 6;    // R_386_GLOB_DAT
      break;
    case Architecture::AArch64:
      relative = 1027;   // R_AARCH64_RELATIVE
      irelative = 1032;  // R_AARCH64_IRELATIVE
      absolute = 257;    // R_AARCH64_ABS64
      glob_dat = 1025;   // R_AARCH64_GLOB_DAT
      break;
    case Architecture::Arm:
      relative = 23;    // R_ARM_RELATIVE
      irelative = 160;  // R_ARM_IRELATIVE
      absolute = 2;     // R_ARM_ABS32
      glob_dat = 21;    // R_ARM_GLOB_DAT
      break;
    default:
      break;
  }
}

struct BlockInterval {
  std::uint64_t start = 0;
  std::uint64_t end = 0;
  std::uint64_t function_address = 0;
};

struct EdgeKey {
  std::uint64_t from = 0;
  std::uint64_t to = 0;
  std::uint8_t kind = 0;

  bool operator==(const EdgeKey& other) const noexcept {
    return from == other.from && to == other.to && kind == other.kind;
  }
};

struct EdgeKeyHash {
  std::size_t operator()(const EdgeKey& key) const noexcept {
    std::size_t h = std::hash<std::uint64_t>{}(key.from);
    h ^= std::hash<std::uint64_t>{}(key.to) + 0x9e3779b97f4a7c15ULL + (h << 6U) + (h >> 2U);
    h ^= std::hash<std::uint8_t>{}(key.kind) + 0x9e3779b97f4a7c15ULL + (h << 6U) + (h >> 2U);
    return h;
  }
};

struct PairKey {
  std::uint64_t from = 0;
  std::uint64_t to = 0;

  bool operator==(const PairKey& other) const noexcept {
    return from == other.from && to == other.to;
  }
};

struct PairKeyHash {
  std::size_t operator()(const PairKey& key) const noexcept {
    std::size_t h = std::hash<std::uint64_t>{}(key.from);
    h ^= std::hash<std::uint64_t>{}(key.to) + 0x9e3779b97f4a7c15ULL + (h << 6U) + (h >> 2U);
    return h;
  }
};

class EdgeCollector {
 public:
  explicit EdgeCollector(DataRefGraph& graph, std::size_t max_edges)
      : graph_(graph), max_edges_(max_edges) {}

  /// Returns false when `max_edges` prevented inserting a new unique edge.
  bool add(std::uint64_t from, std::uint64_t from_function, std::uint64_t to,
           DataRefEdgeKind kind) {
    if (limit_hit_) {
      return false;
    }
    const EdgeKey key{from, to, static_cast<std::uint8_t>(kind)};
    if (seen_.count(key) != 0U) {
      return true;
    }
    if (graph_.edges.size() >= max_edges_) {
      limit_hit_ = true;
      graph_.partial = true;
      graph_.diagnostics.push_back(
          Diagnostic::make(Status::ResourceLimit, "analysis.data_refs_limit",
                           "data-reference graph reached its edge limit", from));
      return false;
    }
    seen_.insert(key);
    if (kind == DataRefEdgeKind::RelocationPointer) {
      relocation_pairs_.insert(PairKey{from, to});
    }
    graph_.edges.push_back(DataRefEdge{from, from_function, to, kind});
    return true;
  }

  [[nodiscard]] bool has_relocation(std::uint64_t from, std::uint64_t to) const {
    return relocation_pairs_.count(PairKey{from, to}) != 0U;
  }

  void mark_unreadable(std::uint64_t address, std::string message) {
    if (unreadable_reported_) {
      return;
    }
    unreadable_reported_ = true;
    graph_.partial = true;
    graph_.diagnostics.push_back(Diagnostic::make(Status::Partial, "analysis.data_refs_unreadable",
                                                  std::move(message), address));
  }

  [[nodiscard]] bool limit_hit() const noexcept { return limit_hit_; }

 private:
  DataRefGraph& graph_;
  std::size_t max_edges_;
  bool limit_hit_ = false;
  bool unreadable_reported_ = false;
  std::unordered_set<EdgeKey, EdgeKeyHash> seen_;
  std::unordered_set<PairKey, PairKeyHash> relocation_pairs_;
};

bool collect_elf_relocations(EdgeCollector& collector, const BinaryImage& image,
                             std::span<const std::byte> file, const CancellationToken& token) {
  const unsigned pointer = image.bits == 32 ? 4U : 8U;
  std::uint32_t relative = 0;
  std::uint32_t irelative = 0;
  std::uint32_t absolute = 0;
  std::uint32_t glob_dat = 0;
  elf_relocation_types(image.architecture, relative, irelative, absolute, glob_dat);
  if (relative == 0U && absolute == 0U) {
    return true;
  }
  std::uint64_t processed = 0;
  for (const Section& section : image.sections) {
    const bool rela = section.name == ".rela.dyn";
    const bool rel = section.name == ".rel.dyn";
    if ((!rela && !rel) || !section.has_file_data) {
      continue;
    }
    if (collector.limit_hit()) {
      return true;
    }
    if (!checked::in_range(section.file_offset, section.file_size, file.size())) {
      collector.mark_unreadable(section.address, "ELF relocation section lies outside the file");
      return true;
    }
    const std::uint64_t entry_size = pointer * (rela ? 3U : 2U);
    const std::uint64_t count = section.file_size / entry_size;
    for (std::uint64_t i = 0; i < count; ++i) {
      if ((i & kCancelCheckMask) == 0U && is_cancelled(token)) {
        return false;
      }
      if (processed >= kMaxRelocationEntries) {
        collector.mark_unreadable(section.address,
                                  "ELF relocation scan hit the entry limit before finishing");
        return true;
      }
      ++processed;
      const std::uint64_t at = section.file_offset + i * entry_size;
      const auto place = word_at_file(image, file, at, pointer);
      const auto info = word_at_file(image, file, at + pointer, pointer);
      if (!place || !info) {
        collector.mark_unreadable(section.address, "ELF relocation entry could not be read");
        return true;
      }
      const std::uint32_t type =
          static_cast<std::uint32_t>(pointer == 8U ? (*info & 0xffffffffU) : (*info & 0xffU));
      const std::uint64_t symbol_index = pointer == 8U ? (*info >> 32U) : (*info >> 8U);
      if (type == 0U || data_section_at(image, *place) == nullptr) {
        continue;
      }
      std::optional<std::uint64_t> target;
      if (type == relative || type == irelative) {
        target = rela ? word_at_file(image, file, at + 2U * pointer, pointer)
                      : pointer_at(image, file, *place, pointer);
      } else if ((type == absolute || type == glob_dat) && symbol_index != 0U) {
        const SymbolValue symbol = elf_dynsym_value(image, file, symbol_index, pointer);
        // The x86 psABIs define GLOB_DAT as S; AArch64 and every absolute type are S + A.
        const bool symbol_only =
            type == glob_dat && type != absolute &&
            (image.architecture == Architecture::X86 || image.architecture == Architecture::X86_64);
        const auto addend = symbol_only ? std::optional<std::uint64_t>(0U)
                            : rela      ? word_at_file(image, file, at + 2U * pointer, pointer)
                                        : pointer_at(image, file, *place, pointer);
        if (symbol.defined && addend.has_value()) {
          // A signed addend is two's complement at the pointer width, so the sum wraps there.
          target = (symbol.value + *addend) & (pointer == 4U ? 0xffffffffULL : ~0ULL);
        }
      }
      if (target.has_value() && *target != 0U && image.section_for_va(*target) != nullptr) {
        if (!collector.add(*place, 0, *target, DataRefEdgeKind::RelocationPointer)) {
          return true;
        }
      }
    }
    if (section.file_size % entry_size != 0U) {
      collector.mark_unreadable(section.address,
                                "ELF relocation section ends with a partial entry");
    }
  }
  return true;
}

/// The base relocation data directory, read from the headers; nothing for a file without them.
std::optional<std::pair<std::uint32_t, std::uint32_t>> pe_relocation_directory(
    std::span<const std::byte> file) {
  const ByteReader reader(file);
  const auto mz = reader.u16(0, Endian::Little);
  const auto lfanew = reader.u32(0x3c, Endian::Little);
  if (!mz || mz.value() != 0x5a4dU || !lfanew) {
    return std::nullopt;
  }
  const std::uint64_t optional_header = std::uint64_t{lfanew.value()} + 24U;
  const auto magic = reader.u16(optional_header, Endian::Little);
  if (!magic || (magic.value() != 0x10bU && magic.value() != 0x20bU)) {
    return std::nullopt;
  }
  const std::uint64_t counts = optional_header + (magic.value() == 0x20bU ? 108U : 92U);
  const auto count = reader.u32(counts, Endian::Little);
  const auto rva = reader.u32(counts + 4U + 5U * 8U, Endian::Little);
  const auto size = reader.u32(counts + 8U + 5U * 8U, Endian::Little);
  if (!count || count.value() < 6U || !rva || !size) {
    return std::nullopt;
  }
  return std::make_pair(rva.value(), size.value());
}

bool collect_pe_relocations(EdgeCollector& collector, const BinaryImage& image,
                            std::span<const std::byte> file, const CancellationToken& token) {
  const Section* table = nullptr;
  for (const Section& section : image.sections) {
    if (section.name == ".reloc") {
      table = &section;
      break;
    }
  }
  if (table == nullptr || !table->has_file_data || table->file_size == 0U) {
    return true;
  }
  // The section is padded to the file alignment; the directory gives the table's real span.
  std::uint64_t table_offset = table->file_offset;
  std::uint64_t table_size = table->file_size;
  if (const auto directory = pe_relocation_directory(file);
      directory && table->address >= image.image_base) {
    const std::uint64_t section_rva = table->address - image.image_base;
    if (directory->first >= section_rva && directory->first - section_rva < table->file_size) {
      const std::uint64_t skip = directory->first - section_rva;
      table_offset += skip;
      table_size = std::min<std::uint64_t>(directory->second, table->file_size - skip);
    }
  }
  if (!checked::in_range(table_offset, table_size, file.size())) {
    collector.mark_unreadable(table->address, "PE .reloc section lies outside the file");
    return true;
  }
  const ByteReader reader(file);
  std::uint64_t processed = 0;
  std::uint64_t cursor = 0;
  while (cursor + 8U <= table_size) {
    auto page = reader.u32(table_offset + cursor, Endian::Little);
    auto block = reader.u32(table_offset + cursor + 4U, Endian::Little);
    if (!page || !block || block.value() < 8U || block.value() > table_size - cursor) {
      collector.mark_unreadable(table->address, "PE .reloc block header is invalid or truncated");
      return true;
    }
    std::uint64_t step = 0;
    for (std::uint64_t entry = cursor + 8U; entry + 2U <= cursor + block.value(); entry += 2U) {
      if ((step & kCancelCheckMask) == 0U && is_cancelled(token)) {
        return false;
      }
      ++step;
      if (processed >= kMaxRelocationEntries) {
        collector.mark_unreadable(table->address,
                                  "PE .reloc scan hit the entry limit before finishing");
        return true;
      }
      ++processed;
      auto raw = reader.u16(table_offset + entry, Endian::Little);
      if (!raw) {
        collector.mark_unreadable(table->address, "PE .reloc entry could not be read");
        return true;
      }
      const std::uint16_t type = raw.value() >> 12U;
      const std::uint16_t offset = raw.value() & 0xfffU;
      const unsigned width = type == 10U ? 8U : type == 3U ? 4U : 0U;
      if (width == 0U) {
        continue;
      }
      std::uint64_t place = 0;
      if (checked::add_overflow(image.image_base, page.value(), place) ||
          checked::add_overflow(place, offset, place)) {
        continue;
      }
      if (data_section_at(image, place) == nullptr) {
        continue;
      }
      const auto value = pointer_at(image, file, place, width);
      if (value.has_value() && *value != 0U && image.section_for_va(*value) != nullptr) {
        if (!collector.add(place, 0, *value, DataRefEdgeKind::RelocationPointer)) {
          return true;
        }
      }
    }
    if ((block.value() - 8U) % 2U != 0U) {
      collector.mark_unreadable(table->address, "PE .reloc block ends with a partial entry");
    }
    cursor += block.value();
  }
  if (cursor != table_size) {
    collector.mark_unreadable(table->address, "PE .reloc section ends with a partial block");
  }
  return true;
}

bool collect_raw_words(EdgeCollector& collector, const BinaryImage& image,
                       std::span<const std::byte> file, const CancellationToken& token) {
  const unsigned pointer = image.bits == 32 ? 4U : 8U;
  for (const Section& section : image.sections) {
    if (collector.limit_hit()) {
      return true;
    }
    if (!section.readable || section.executable || !section.has_file_data ||
        section.address == 0U || section.file_size == 0U || metadata_section(section.name)) {
      continue;
    }
    if (!checked::in_range(section.file_offset, section.file_size, file.size())) {
      continue;
    }
    const std::uint64_t count = section.file_size / pointer;
    for (std::uint64_t i = 0; i < count; ++i) {
      if ((i & kCancelCheckMask) == 0U && is_cancelled(token)) {
        return false;
      }
      const std::uint64_t offset = section.file_offset + i * pointer;
      const auto word = word_at_file(image, file, offset, pointer);
      if (!word || *word == 0U) {
        continue;
      }
      if (image.section_for_va(*word) == nullptr) {
        continue;
      }
      std::uint64_t place = 0;
      if (checked::add_overflow(section.address, i * pointer, place)) {
        continue;
      }
      if (collector.has_relocation(place, *word)) {
        continue;
      }
      if (!collector.add(place, 0, *word, DataRefEdgeKind::RawWordPointer)) {
        return true;
      }
    }
  }
  return true;
}

std::string clamp_string(std::string_view text) {
  if (text.size() <= kMaxNodeStringLength) {
    return std::string(text);
  }
  return std::string(text.substr(0, kMaxNodeStringLength));
}

bool edge_less(const DataRefEdge& lhs, const DataRefEdge& rhs) noexcept {
  return std::tie(lhs.from, lhs.to, lhs.kind) < std::tie(rhs.from, rhs.to, rhs.kind);
}

bool edge_equal(const DataRefEdge& lhs, const DataRefEdge& rhs) noexcept {
  return lhs.from == rhs.from && lhs.to == rhs.to && lhs.kind == rhs.kind;
}

void recompute_counts(std::vector<DataRefNode>& nodes, const std::vector<DataRefEdge>& edges) {
  std::unordered_map<std::uint64_t, std::size_t> index_by_addr;
  index_by_addr.reserve(nodes.size());
  for (std::size_t i = 0; i < nodes.size(); ++i) {
    nodes[i].incoming_count = 0;
    nodes[i].outgoing_count = 0;
    index_by_addr.emplace(nodes[i].address, i);
  }
  for (const DataRefEdge& edge : edges) {
    if (const auto from_it = index_by_addr.find(edge.from); from_it != index_by_addr.end()) {
      ++nodes[from_it->second].outgoing_count;
    }
    if (const auto to_it = index_by_addr.find(edge.to); to_it != index_by_addr.end()) {
      ++nodes[to_it->second].incoming_count;
    }
  }
}

}  // namespace

const char* data_ref_node_kind_name(DataRefNodeKind kind) noexcept {
  switch (kind) {
    case DataRefNodeKind::Data:
      return "data";
    case DataRefNodeKind::Code:
      return "code";
    case DataRefNodeKind::Function:
      return "function";
    case DataRefNodeKind::String:
      return "string";
    case DataRefNodeKind::ImportSlot:
      return "import_slot";
    case DataRefNodeKind::SelectorRef:
      return "selector_ref";
    case DataRefNodeKind::Symbol:
      return "symbol";
  }
  return "data";
}

const char* data_ref_edge_kind_name(DataRefEdgeKind kind) noexcept {
  switch (kind) {
    case DataRefEdgeKind::CodeToData:
      return "code_to_data";
    case DataRefEdgeKind::RelocationPointer:
      return "relocation_pointer";
    case DataRefEdgeKind::RawWordPointer:
      return "raw_word_pointer";
  }
  return "code_to_data";
}

const DataRefNode* DataRefGraph::find_node(std::uint64_t address) const noexcept {
  const auto it = std::lower_bound(
      nodes.begin(), nodes.end(), address,
      [](const DataRefNode& node, std::uint64_t value) { return node.address < value; });
  if (it == nodes.end() || it->address != address) {
    return nullptr;
  }
  return &*it;
}

std::vector<DataRefEdge> DataRefGraph::incoming_to(std::uint64_t address) const {
  std::vector<DataRefEdge> result;
  for (const DataRefEdge& edge : edges) {
    if (edge.to == address) {
      result.push_back(edge);
    }
  }
  return result;
}

std::vector<DataRefEdge> DataRefGraph::outgoing_from(std::uint64_t address) const {
  std::vector<DataRefEdge> result;
  for (const DataRefEdge& edge : edges) {
    if (edge.from == address) {
      result.push_back(edge);
    }
  }
  return result;
}

Result<DataRefGraph> build_data_reference_graph(const BinaryImage& image,
                                                std::span<const std::byte> file,
                                                const AnalysisResult& analysis,
                                                const DataRefGraphOptions& options) {
  if (is_cancelled(options.cancellation_token)) {
    return cancelled_graph();
  }

  DataRefGraph graph;
  EdgeCollector collector(graph, options.max_edges);

  if (options.include_code_xrefs) {
    std::unordered_map<std::uint64_t, std::uint64_t> fn_addr_by_id;
    fn_addr_by_id.reserve(analysis.cfg.functions.size());
    for (const Function& fn : analysis.cfg.functions) {
      fn_addr_by_id.emplace(fn.id.value(), fn.address);
    }
    std::vector<BlockInterval> blocks;
    blocks.reserve(analysis.cfg.blocks.size());
    for (std::size_t i = 0; i < analysis.cfg.blocks.size(); ++i) {
      if ((i & kCancelCheckMask) == 0U && is_cancelled(options.cancellation_token)) {
        return cancelled_graph();
      }
      const BasicBlock& block = analysis.cfg.blocks[i];
      const auto it = fn_addr_by_id.find(block.function.value());
      const std::uint64_t owner = it != fn_addr_by_id.end() ? it->second : 0;
      blocks.push_back(BlockInterval{block.address, block.end_address, owner});
    }
    std::sort(blocks.begin(), blocks.end(), [](const BlockInterval& a, const BlockInterval& b) {
      return std::tie(a.start, a.end) < std::tie(b.start, b.end);
    });
    const auto owner_of = [&blocks](std::uint64_t address) -> std::uint64_t {
      const auto it = std::upper_bound(
          blocks.begin(), blocks.end(), address,
          [](std::uint64_t value, const BlockInterval& block) { return value < block.start; });
      if (it == blocks.begin()) {
        return 0;
      }
      const BlockInterval& candidate = *(it - 1);
      return address < candidate.end ? candidate.function_address : 0;
    };

    for (std::size_t i = 0; i < analysis.xrefs.size(); ++i) {
      if ((i & kCancelCheckMask) == 0U && is_cancelled(options.cancellation_token)) {
        return cancelled_graph();
      }
      const Xref& xref = analysis.xrefs[i];
      if (xref.kind != XrefKind::Data) {
        continue;
      }
      if (image.section_for_va(xref.to) == nullptr) {
        continue;
      }
      if (!collector.add(xref.from, owner_of(xref.from), xref.to, DataRefEdgeKind::CodeToData)) {
        break;
      }
    }
  }

  if (options.include_relocations && !collector.limit_hit()) {
    bool ok = true;
    if (image.format == BinaryFormat::Elf) {
      ok = collect_elf_relocations(collector, image, file, options.cancellation_token);
    } else if (image.format == BinaryFormat::Pe) {
      ok = collect_pe_relocations(collector, image, file, options.cancellation_token);
    }
    if (!ok) {
      return cancelled_graph();
    }
  }

  if (options.include_raw_word_pointers && !collector.limit_hit()) {
    if (!collect_raw_words(collector, image, file, options.cancellation_token)) {
      return cancelled_graph();
    }
  }

  std::sort(graph.edges.begin(), graph.edges.end(), edge_less);
  graph.edges.erase(std::unique(graph.edges.begin(), graph.edges.end(), edge_equal),
                    graph.edges.end());

  std::set<std::uint64_t> addresses;
  for (std::size_t i = 0; i < graph.edges.size(); ++i) {
    if ((i & kCancelCheckMask) == 0U && is_cancelled(options.cancellation_token)) {
      return cancelled_graph();
    }
    addresses.insert(graph.edges[i].from);
    addresses.insert(graph.edges[i].to);
  }

  std::unordered_map<std::uint64_t, std::string> fn_names;
  for (const Function& fn : analysis.functions) {
    fn_names.emplace(fn.address, fn.name);
  }
  std::unordered_map<std::uint64_t, std::string> string_names;
  for (const StringLiteral& str : analysis.strings) {
    if (str.mapped) {
      string_names.emplace(str.address, clamp_string(str.text));
    }
  }
  std::unordered_map<std::uint64_t, std::string> symbol_names;
  for (const Symbol& symbol : image.symbols) {
    if (symbol.address != 0U && !symbol.name.empty()) {
      symbol_names.emplace(symbol.address, symbol.name);
    }
  }

  graph.nodes.reserve(addresses.size());
  std::size_t node_step = 0;
  for (const std::uint64_t addr : addresses) {
    if ((node_step & kCancelCheckMask) == 0U && is_cancelled(options.cancellation_token)) {
      return cancelled_graph();
    }
    ++node_step;
    DataRefNode node;
    node.address = addr;
    const Section* section = image.section_for_va(addr);
    if (section != nullptr) {
      node.section_name = section->name;
    }
    if (const auto it = fn_names.find(addr); it != fn_names.end()) {
      node.kind = DataRefNodeKind::Function;
      node.name = it->second;
    } else if (const auto slot = analysis.import_slots.find(addr);
               slot != analysis.import_slots.end()) {
      node.kind = DataRefNodeKind::ImportSlot;
      node.name = slot->second;
    } else if (const auto sel = analysis.selector_refs.find(addr);
               sel != analysis.selector_refs.end()) {
      node.kind = DataRefNodeKind::SelectorRef;
      node.name = sel->second;
    } else if (const auto str = string_names.find(addr); str != string_names.end()) {
      node.kind = DataRefNodeKind::String;
      node.name = str->second;
    } else if (const auto sym = symbol_names.find(addr); sym != symbol_names.end()) {
      node.kind = DataRefNodeKind::Symbol;
      node.name = sym->second;
    } else if (section != nullptr && section->executable) {
      node.kind = DataRefNodeKind::Code;
    } else {
      node.kind = DataRefNodeKind::Data;
    }
    graph.nodes.push_back(std::move(node));
  }
  recompute_counts(graph.nodes, graph.edges);
  return graph;
}

Result<DataRefSubgraph> expand_data_references(const DataRefGraph& graph,
                                               std::uint64_t root_address,
                                               const DataRefExpandOptions& options) {
  if (is_cancelled(options.cancellation_token)) {
    return cancelled_subgraph();
  }
  DataRefSubgraph subgraph;
  subgraph.root = root_address;
  const DataRefNode* root_node = graph.find_node(root_address);
  if (root_node == nullptr) {
    return subgraph;
  }
  subgraph.root_found = true;
  if (options.max_nodes == 0U) {
    subgraph.truncated = true;
    return subgraph;
  }

  std::unordered_map<std::uint64_t, std::vector<std::size_t>> incoming;
  std::unordered_map<std::uint64_t, std::vector<std::size_t>> outgoing;
  for (std::size_t i = 0; i < graph.edges.size(); ++i) {
    if ((i & kCancelCheckMask) == 0U && is_cancelled(options.cancellation_token)) {
      return cancelled_subgraph();
    }
    incoming[graph.edges[i].to].push_back(i);
    outgoing[graph.edges[i].from].push_back(i);
  }

  std::set<std::uint64_t> visited_nodes{root_address};
  std::set<std::size_t> selected_edges;
  std::queue<std::pair<std::uint64_t, std::size_t>> frontier;
  frontier.push({root_address, 0U});

  const bool follow_in = options.direction == DataRefDirection::Incoming ||
                         options.direction == DataRefDirection::Both;
  const bool follow_out = options.direction == DataRefDirection::Outgoing ||
                          options.direction == DataRefDirection::Both;

  std::size_t steps = 0;
  auto visit_edge = [&](std::size_t edge_index, std::uint64_t neighbor, std::size_t depth) {
    if (selected_edges.count(edge_index) == 0U) {
      if (selected_edges.size() >= options.max_edges) {
        subgraph.truncated = true;
        return;
      }
    }
    if (visited_nodes.count(neighbor) == 0U) {
      if (visited_nodes.size() >= options.max_nodes) {
        subgraph.truncated = true;
        return;
      }
      visited_nodes.insert(neighbor);
      frontier.push({neighbor, depth + 1U});
    }
    selected_edges.insert(edge_index);
  };

  while (!frontier.empty()) {
    const auto [current, depth] = frontier.front();
    frontier.pop();
    if (depth >= options.max_depth) {
      continue;
    }
    if (follow_out) {
      if (const auto it = outgoing.find(current); it != outgoing.end()) {
        for (const std::size_t edge_index : it->second) {
          if ((steps & kCancelCheckMask) == 0U && is_cancelled(options.cancellation_token)) {
            return cancelled_subgraph();
          }
          ++steps;
          visit_edge(edge_index, graph.edges[edge_index].to, depth);
        }
      }
    }
    if (follow_in) {
      if (const auto it = incoming.find(current); it != incoming.end()) {
        for (const std::size_t edge_index : it->second) {
          if ((steps & kCancelCheckMask) == 0U && is_cancelled(options.cancellation_token)) {
            return cancelled_subgraph();
          }
          ++steps;
          visit_edge(edge_index, graph.edges[edge_index].from, depth);
        }
      }
    }
  }

  subgraph.nodes.reserve(visited_nodes.size());
  for (const std::uint64_t addr : visited_nodes) {
    if (const DataRefNode* node = graph.find_node(addr); node != nullptr) {
      subgraph.nodes.push_back(*node);
    }
  }
  subgraph.edges.reserve(selected_edges.size());
  for (const std::size_t edge_index : selected_edges) {
    subgraph.edges.push_back(graph.edges[edge_index]);
  }
  std::sort(subgraph.edges.begin(), subgraph.edges.end(), edge_less);
  recompute_counts(subgraph.nodes, subgraph.edges);
  return subgraph;
}

}  // namespace donkey
