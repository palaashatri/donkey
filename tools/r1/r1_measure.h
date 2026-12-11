#pragma once

// The R1 measurement (G20-T2): read what `tools/r1/build.cmake` built (`binaries.json`) and what
// `donkey-cli decompile --json --no-pseudocode` printed for each binary, and count, for every
// binary, the functions by status, the reasons of the Partial ones, and, for a stripped binary, the
// function starts found against the symbols of its unstripped twin. Nothing here runs a binary.

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey::r1 {

/// One entry of `binaries.json`.
struct Binary {
  std::string file;
  std::string build;
  std::string source;
  std::string toolchain;
  std::string architecture;
  std::string level;
  std::string variant;     ///< "unstripped" or "stripped"
  std::string unstripped;  ///< a stripped copy's twin; empty for an unstripped binary
  std::string compiler;
  std::string sha256;
};

/// The entries of `binaries.json`. Refused (`r1.bad_binaries`) when it is not the schema-1 list.
[[nodiscard]] Result<std::vector<Binary>> read_binaries(std::string_view json);

/// A Partial function that carries no specific note: its result does not say why it is Partial.
struct Unexplained {
  std::string address;
  std::string name;
};

/// One call left without arguments and a result, as the call census reads it (G21).
struct CensusCall {
  std::string kind;  ///< "import", "same_image", "indirect", ...
  /// The operand class of a call through a register or memory (G21-T6-S1), or the kind when the
  /// output has none: a direct call, or output of a CLI before the class existed.
  std::string cls;
  std::uint64_t target = 0;
};

/// One Partial function, for the per-class upper bound (the +666 method of G21).
struct FunctionCensus {
  std::uint64_t address = 0;
  /// Every specific reason is one a resolved call would remove (is_call_related_note): the
  /// function could become Complete if its calls did.
  bool only_call_reasons = false;
  std::vector<CensusCall> calls;
};

struct Measure {
  std::string file;
  /// The decompile output could not be used: the process failed, timed out or wrote no readable
  /// JSON. Every other count is then zero.
  bool error = false;
  std::string error_reason;
  std::size_t functions = 0;
  std::size_t complete = 0;
  std::size_t partial = 0;
  std::size_t unsupported = 0;
  std::size_t invalid_ir = 0;
  /// The first specific note of each Partial function (see `specific_notes`), normalised.
  std::map<std::string, std::size_t> first_notes;
  /// Every specific note, counted once per Partial function, normalised.
  std::map<std::string, std::size_t> all_notes;
  std::vector<Unexplained> unexplained;
  /// Output from a CLI built before the notes array existed: no reasons are counted.
  bool has_notes = true;
  /// The function starts the decompile run found.
  std::set<std::uint64_t> starts;
  /// The analysis was Partial, and the codes of its diagnostics (none is a resource limit: such
  /// an output is refused).
  bool analysis_partial = false;
  std::vector<std::string> analysis_notes;
  /// One of `analysis_notes` may leave function starts out (see `leaves_starts_complete`): the
  /// counts of this binary may miss functions, and its starts comparison may miss starts.
  bool starts_may_be_missing = false;
  /// The call census (G21): every call the lifter left without arguments and a result, by kind of
  /// target ("import", "same_image", "aarch64_import", ...).
  std::map<std::string, std::size_t> calls_by_kind;
  /// Partial functions whose only specific reason is the unresolved-call note, and, for those, the
  /// kinds of their unresolved calls joined with '+' ("import", "import+same_image"), and the
  /// imports they call (a function counted once per import).
  std::size_t call_only_partial = 0;
  std::map<std::string, std::size_t> call_only_by_kinds;
  std::map<std::string, std::size_t> call_only_imports;
  /// The output had no `unresolved_calls` arrays (a CLI from before the census).
  bool has_call_census = true;
  /// Unresolved calls by operand class (G21-T6-S1): the class the output gives, or the kind for a
  /// direct call or an older output.
  std::map<std::string, std::size_t> calls_by_class;
  /// Per class: sites whose target set the analysis proved, the targets it proved, and the
  /// proved targets that are not function starts.
  std::map<std::string, std::size_t> class_sites_with_targets;
  std::map<std::string, std::size_t> class_targets;
  std::map<std::string, std::size_t> class_dropped_targets;
  /// The input of upper_bounds(): every Partial function whose notes array was read, and the
  /// starts of the Complete functions.
  std::vector<FunctionCensus> census_functions;
  std::set<std::uint64_t> complete_starts;

  /// The +666 upper bound per class (docs/IDA_GAP_LEDGER.md, G21): for each class C, how many
  /// Partial functions could become Complete if every unresolved call of class C resolved, and
  /// every same-image callee that would then be Complete did (a fixpoint). A function with at
  /// least one unresolved call counts when every specific note it carries is one a resolved call
  /// would remove, and every call it makes is of class C or goes to a function that is Complete
  /// or would become so. Upper bounds: nothing is lifted or executed for them.
  [[nodiscard]] std::map<std::string, std::size_t> upper_bounds() const;
};

/// Counts one decompile output. A missing `notes` array is accepted (`has_notes` is false); a
/// malformed document, one without `functions`, one truncated by --max-functions, and one whose
/// analysis stopped at a resource limit (see `is_resource_limit`) are refused (`r1.bad_decompile`).
[[nodiscard]] Result<Measure> measure_decompile(std::string_view file, std::string_view json);

/// An analysis diagnostic that means the analysis stopped early, so functions may be missing:
/// `analysis.instruction_limit`, `analysis.block_limit` and `analysis.traversal_limit`.
[[nodiscard]] bool is_resource_limit(std::string_view code);

/// True for an analysis diagnostic known to leave function discovery whole
/// (`analysis.no_return_unverified`). Any other one, such as `analysis.eh_frame_incomplete` or a
/// reader's refusal of a start table, may leave starts out; an unknown code is taken to.
[[nodiscard]] bool leaves_starts_complete(std::string_view code);

/// The notes that every function of an architecture carries, and so explain nothing: "x86-64
/// subset; locals are not recovered" and the like, and "signature inferred from ...".
[[nodiscard]] bool is_generic_note(std::string_view note);

/// Whether a specific note is one a resolved call would remove: the call-related notes the +666
/// upper bound filters on (the call note, a tail call's, the clobber read, the undetermined
/// return register).
[[nodiscard]] bool is_call_related_note(std::string_view note);

/// A note with its addresses and numbers replaced, so notes that differ only in them group
/// together: `0x...` becomes `0xN`, `sub_...` becomes `sub_N`, other digit runs become `N`.
[[nodiscard]] std::string normalise_note(std::string_view note);

/// The defined function symbols of an image (`SymbolKind::Function`: ELF `STT_FUNC` and
/// `STT_GNU_IFUNC`, whose value is its resolver's start) that lie in an executable section.
[[nodiscard]] std::set<std::uint64_t> function_symbol_starts(const BinaryImage& image);

/// The starts of `found` that lie in an ELF import-stub section (`.plt`, `.plt.sec`, `.plt.got`):
/// stubs are functions with no symbol, so they are counted apart from the extra starts.
[[nodiscard]] std::set<std::uint64_t> starts_in_stub_sections(const BinaryImage& image,
                                                              const std::set<std::uint64_t>& found);

struct StartsComparison {
  std::size_t truth = 0;
  std::size_t found = 0;
  std::size_t matched = 0;
  std::size_t missed = 0;
  /// Found starts that are import stubs (see `starts_in_stub_sections`).
  std::size_t stubs = 0;
  /// Found starts that are neither a symbol's start nor a stub.
  std::size_t extra = 0;
};

[[nodiscard]] StartsComparison compare_starts(const std::set<std::uint64_t>& truth,
                                              const std::set<std::uint64_t>& found,
                                              const std::set<std::uint64_t>& stubs = {});

}  // namespace donkey::r1
