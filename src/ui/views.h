#pragma once

#include <memory>

#include "session.h"
#include "workspace.h"

namespace donkey::ui::views {

/// The name a view shows for a function: the user's rename as typed, otherwise the demangled form
/// of its symbol (G10-T4). The raw symbol is what a tooltip shows when the two differ.
[[nodiscard]] std::string shown_function_name(UiState& state, const Function& function);
void overview(const Document& document, UiState& state);
void sections(const Document& document, UiState& state);
void functions(const Document& document, UiState& state);
void disassembly(const Document& document, UiState& state);
void decompiler(const Document& document, UiState& state);
void cfg_graph(const Document& document, UiState& state);
void hex(const Document& document, UiState& state);
void strings(const Document& document, UiState& state);
void xrefs(const Document& document, UiState& state);
void bookmarks(const Document& document, UiState& state);
/// The defined data ranges (G12-T2): arrays, strings and undefined bytes, with Edit and Remove.
void data_ranges(const Document& document, UiState& state);
/// Human-readable summary of one data-range annotation text (shared by Data and Disassembly views).
[[nodiscard]] std::string describe_data_range(const Document& document, std::uint64_t address,
                                              const std::string& text);
/// Bounded hex preview (at most 16 bytes, "..." if longer or clipped) for a data range in the
/// Disassembly listing. Sets `unmapped` when `address` is outside file-backed bytes.
[[nodiscard]] std::string data_bytes_preview(const Document& document, std::uint64_t address,
                                             const std::string& text, bool& unmapped);
void debugger(const std::shared_ptr<const Document>& document, UiState& state);
void diagnostics(const Document& document, UiState& state);
/// Classes from the image's RTTI (G10-T3): name, kind, direct bases, vtable and slot count.
/// Selecting a class navigates to its vtable, or its typeinfo when it has none (G10-T4).
void classes(const Document& document, UiState& state);
/// One node of the cross-reference graph: a function at a call level (0 is the selected one,
/// negative are callers, positive callees), with its raw symbol and the readable name it is drawn
/// with.
struct XrefNode {
  std::uint64_t address = 0;
  int level = 0;
  std::string raw;
  std::string shown;
};
/// A call from one node to another, both in the graph.
struct XrefEdge {
  std::uint64_t from = 0;
  std::uint64_t to = 0;
  bool operator==(const XrefEdge& other) const { return from == other.from && to == other.to; }
};
struct XrefNeighbourhood {
  std::uint64_t center = 0;
  std::vector<XrefNode> nodes;
  std::vector<XrefEdge> edges;
  bool truncated = false;  ///< the node limit stopped the walk
};
/// The call neighbourhood of the function at `center`: callers and callees up to `depth` calls out,
/// at most `max_nodes` functions (G17). Built from the analysis's direct calls only.
[[nodiscard]] XrefNeighbourhood xref_neighbourhood(const Document& document, UiState& state,
                                                   std::uint64_t center, int depth,
                                                   std::size_t max_nodes);
/// The cross-reference graph window (G17).
void xref_graph(const Document& document, UiState& state);
/// The function that contains `address`, by the rule the call graph panel uses (G10-T4), or
/// nullptr.
[[nodiscard]] const Function* function_containing_address(const Document& document,
                                                          std::uint64_t address);
/// The Symbols window (G17): the image's symbols, filtered by the words typed.
void symbols(const Document& document, UiState& state);
/// The symbol indices the Symbols window lists, in symbol order (the filter applied).
[[nodiscard]] std::vector<std::size_t> symbol_listing(const Document& document, UiState& state);
/// The readable name a symbol is shown with (G10-T4); the raw name is the tooltip.
[[nodiscard]] std::string symbol_shown_name(UiState& state, const Symbol& symbol);
/// The Search window (G17): byte, immediate and regular expression searches of the open document.
void search(const Document& document, UiState& state);
/// The Diff window (#122 / G28): compares the open binary with a second image off the render
/// thread using `diff_images`.
void diff(const Document& document, UiState& state);
/// The Types window (G05-T4): the open document's type store, filtered by name, with the
/// selected type's declaration and ABI size and alignment, and "Set type..." for the selected
/// local of the Decompiler. Up and Down move the selection while the window has focus.
void types(const Document& document, UiState& state);
/// The summary line of the Types window for one type: kind, name and provenance, its C
/// declaration, and its ABI size and alignment ("size 8, alignment 4"). The UI test asserts
/// that what it reads is what the panel draws.
[[nodiscard]] std::string type_summary(const TypeTable& table, const TypeDefinition& type);
/// Editable C declaration text for one type (structs/unions expanded with fields, enums with
/// enumerators, typedefs with target), used to pre-fill the Types panel's Edit modal (G05-T4).
[[nodiscard]] std::string type_definition_text(const TypeTable& table, const TypeDefinition& type);
/// The types the Types window lists under `filter`, in store order; an empty filter lists all.
/// An unnamed type is matched by its declaration.
[[nodiscard]] std::vector<TypeDefinition> type_listing(const TypeTable& table,
                                                       const std::string& filter);
/// The Script Console window (G31-T2): one JSON-RPC request per line against
/// the live session, run on the runner's worker thread.
void script_console(UiState& state);
/// Looks up an inline data row at `address` in the Disassembly view's current filtered cache
/// snapshot (G12-T2). Off-screen rows remain queryable.
[[nodiscard]] bool disasm_data_row_summary(const Document& document, const UiState& state,
                                           std::uint64_t address, std::string& summary);

}  // namespace donkey::ui::views
