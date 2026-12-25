#pragma once

// Headless data-reference graph and relocated data xref builder (#266, #108).
// Connects code references to data (analysis.xrefs), linker-proven relocations
// (ELF .rela.dyn/.rel.dyn, PE .reloc) pointing from data to data or code, and
// optional raw aligned pointer-word edges. Nothing is executed and no image
// bytes are changed.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/cancellation.h"
#include "donkey/core/result.h"

namespace donkey {

/// Classification of a node in a DataRefGraph, chosen by strongest evidence.
enum class DataRefNodeKind : std::uint8_t {
  Data = 0,
  Code,
  Function,
  String,
  ImportSlot,
  SelectorRef,
  Symbol,
};

const char* data_ref_node_kind_name(DataRefNodeKind kind) noexcept;

/// Provenance of a directed edge in a DataRefGraph.
enum class DataRefEdgeKind : std::uint8_t {
  CodeToData = 0,
  RelocationPointer,
  RawWordPointer,
};

const char* data_ref_edge_kind_name(DataRefEdgeKind kind) noexcept;

/// Direction followed during BFS expansion from a root address.
enum class DataRefDirection : std::uint8_t {
  Incoming = 0,
  Outgoing,
  Both,
};

/// One endpoint in a DataRefGraph or DataRefSubgraph.
struct DataRefNode {
  std::uint64_t address = 0;
  DataRefNodeKind kind = DataRefNodeKind::Data;
  std::string name;
  std::string section_name;
  std::size_t incoming_count = 0;
  std::size_t outgoing_count = 0;
};

/// One directed reference edge in a DataRefGraph.
struct DataRefEdge {
  std::uint64_t from = 0;
  /// Owning function entry for CodeToData edges when known, else 0.
  std::uint64_t from_function = 0;
  std::uint64_t to = 0;
  DataRefEdgeKind kind = DataRefEdgeKind::CodeToData;
};

struct DataRefGraphOptions {
  bool include_code_xrefs = true;
  bool include_relocations = true;
  /// Raw pointer-sized words in data sections can produce false positives, so
  /// they are opt-in and never duplicate a RelocationPointer edge for the same
  /// (from, to) pair.
  bool include_raw_word_pointers = false;
  std::size_t max_edges = 65'536;
  CancellationToken cancellation_token = CancellationToken::none();
};

struct DataRefGraph {
  /// Sorted by address.
  std::vector<DataRefNode> nodes;
  /// Sorted by (from, to, kind) and deduplicated.
  std::vector<DataRefEdge> edges;
  /// True when a cap stopped collection or a relocation table could not be read.
  bool partial = false;
  std::vector<Diagnostic> diagnostics;

  [[nodiscard]] const DataRefNode* find_node(std::uint64_t address) const noexcept;
  [[nodiscard]] std::vector<DataRefEdge> incoming_to(std::uint64_t address) const;
  [[nodiscard]] std::vector<DataRefEdge> outgoing_from(std::uint64_t address) const;
};

struct DataRefExpandOptions {
  DataRefDirection direction = DataRefDirection::Both;
  std::size_t max_depth = 2;
  std::size_t max_nodes = 256;
  std::size_t max_edges = 1024;
  CancellationToken cancellation_token = CancellationToken::none();
};

/// A bounded BFS neighborhood extracted from a DataRefGraph. Node
/// `incoming_count` and `outgoing_count` are recomputed against the edges
/// returned inside this subgraph.
struct DataRefSubgraph {
  std::uint64_t root = 0;
  bool root_found = false;
  bool truncated = false;
  /// Sorted by address.
  std::vector<DataRefNode> nodes;
  /// Sorted by (from, to, kind).
  std::vector<DataRefEdge> edges;
};

/// Builds a bounded, deterministic data-reference graph from code xrefs,
/// relocations (data->data and data->code), and optional raw aligned words.
[[nodiscard]] Result<DataRefGraph> build_data_reference_graph(
    const BinaryImage& image, std::span<const std::byte> file, const AnalysisResult& analysis,
    const DataRefGraphOptions& options = {});

/// Extracts a bounded BFS subgraph starting at `root_address`.
[[nodiscard]] Result<DataRefSubgraph> expand_data_references(
    const DataRefGraph& graph, std::uint64_t root_address,
    const DataRefExpandOptions& options = {});

}  // namespace donkey
