#pragma once

#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "diff_logic.h"
#include "donkey/analysis/graph_layout.h"
#include "donkey/core/navigation.h"
#include "donkey/core/scheduler.h"
#include "donkey/debug/controller.h"
#include "donkey/debug/debug.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/local_names.h"
#include "donkey/patch/patch.h"
#include "donkey/rpc/rpc.h"
#include "imgui.h"
#include "keymap.h"
#include "rpc_live_session.h"
#include "script_runner.h"
#include "session.h"
#include "stack_frame_model.h"
#include "theme.h"

namespace donkey::ui {

/// A function to lift, with the user's names and types for its locals (G12-T3).
struct LiftRequest {
  Function function;
  std::vector<UserLocalName> locals;
  std::vector<UserLocalType> local_types;
  /// The user-defined strings of the document, as the literals the pseudocode prints (G12-T2).
  std::map<std::uint64_t, std::string> string_literals;
};

/// One local of a lifted function (G12-T3): the key a user name is stored under
/// ("arg:<index>" for a parameter, "frame:<base register>:<offset>" for a stack slot,
/// "reg:<register>" for a register-resident local) and the name the pseudocode shows for it.
struct LocalEntry {
  std::string variable;
  std::string name;
  /// The user's type for this local as the pseudocode declares it (G12-T3); empty when untyped.
  std::string type;
};

struct AsyncDecompileState {
  AsyncDecompileState() = default;
  ~AsyncDecompileState() = default;

  AsyncDecompileState(const AsyncDecompileState&) = delete;
  AsyncDecompileState& operator=(const AsyncDecompileState&) = delete;

  /// Lift the function the user is looking at (Visible priority; a newer
  /// request supersedes a queued older one). Served from the cache when the
  /// same function of the same document was already lifted.
  void request_lift(std::uint64_t gen, std::shared_ptr<const Document> doc, LiftRequest target);
  /// Lift functions the user is likely to open next (Background priority).
  void prefetch(const std::shared_ptr<const Document>& doc, std::vector<LiftRequest> targets);

  struct Output {
    std::string status;
    std::string code;
    std::string text;
    std::vector<PseudocodeLine> lines;
    std::vector<IrNote> function_notes;
    /// The parameters and frame slots of the lifted function, in key order, so the view can
    /// offer to rename each (G12-T3).
    std::vector<LocalEntry> locals;
    StackFrameLayout stack_frame;
  };

  std::mutex mutex;
  std::uint64_t current_generation = 0;

  bool ready = false;
  std::uint64_t ready_address = 0;
  std::string ready_name;
  std::string ready_status;
  std::string ready_code;
  std::string ready_text;
  std::vector<PseudocodeLine> ready_lines;
  std::vector<IrNote> ready_function_notes;
  std::vector<LocalEntry> ready_locals;
  StackFrameLayout ready_stack_frame;

  /// Results for one document, keyed by "address:name|local names" (renames and local names change
  /// the printed text, so they are separate entries).
  const Document* cache_document = nullptr;
  std::unordered_map<std::string, Output> cache;

  /// Declared last: destroyed first, so no job outlives the state it uses.
  JobScheduler scheduler{2};

 private:
  void reset_cache_for(const Document* document);
};

inline constexpr const char* kGalleryWindow = "Component gallery";

/// The component gallery / virtualisation test screen (gallery_view.cpp).
struct GalleryState {
  bool open = false;
  long long row_count = 1000000;
  std::string search;
  long long search_row = -1;
  long long selected_row = -1;
  long long scroll_to_row = -1;
  int button_presses = 0;
  int rows_submitted_last_frame = 0;
  float scroll_y = 0.0f;
  unsigned int search_id = 0;  ///< ImGui ID of the search field (tests)
};

void draw_component_gallery(GalleryState& gallery);

/// The Theme window's state (G17, theme_view.cpp): the tokens being edited
/// and the outcome of the last save.
struct ThemeEditorState {
  bool open = false;
  theme::Theme theme = theme::defaults();
  std::string status;
  /// Live edits not yet saved (saved when the edit ends or the application
  /// shuts down).
  bool unsaved = false;
};

/// Draw the Theme window. `on_change(tokens, persist)` applies `tokens` live
/// and, when `persist` is true, also saves them through the caller's path.
void draw_theme_editor(
    ThemeEditorState& state,
    const std::function<void(const theme::Theme& theme, bool persist)>& on_change);

/// What the Search window looks for (G17): bytes, an immediate number, or a regular expression over
/// the instruction text.
enum class SearchKind : int { Bytes = 0, Immediate = 1, Text = 2 };

/// One hit of a search, with the text it is shown with: the bytes at the address, or the
/// instruction.
struct SearchRow {
  std::uint64_t address = 0;
  std::string preview;
};

/// The Search window's searches (G17). A search runs on the scheduler, never on the render thread,
/// and only the newest one is kept. The window reads the last finished result under `mutex`.
struct AsyncSearchState {
  AsyncSearchState() = default;
  ~AsyncSearchState() = default;

  AsyncSearchState(const AsyncSearchState&) = delete;
  AsyncSearchState& operator=(const AsyncSearchState&) = delete;

  /// Starts a search of `doc`. A search still running is cancelled, and its result is dropped.
  void start(std::shared_ptr<const Document> doc, SearchKind kind, std::string query);
  /// Blocks until no search is running. UI scripts use it; the window never does.
  void wait();

  // Render-thread inputs: the kind and the text typed in the window.
  int kind_input = 0;
  char query_input[256] = {};

  std::mutex mutex;
  std::uint64_t generation = 0;  // guarded by mutex
  bool running = false;          // guarded by mutex
  std::string error;             // guarded by mutex: "code: message" when the pattern is refused
  std::string status;            // guarded by mutex
  std::vector<SearchRow> rows;   // guarded by mutex

  /// Declared last, so it is destroyed first: its workers stop before the members above go.
  JobScheduler scheduler{1};
};

/// The Diff window's asynchronous binary comparison (#122 / G28). Runs
/// `load_binary`, `analyze`, and `diff_images` on its own scheduler thread,
/// never on the render thread; stale results from superseded requests are dropped.
struct AsyncDiffState {
  AsyncDiffState() = default;
  ~AsyncDiffState() = default;

  AsyncDiffState(const AsyncDiffState&) = delete;
  AsyncDiffState& operator=(const AsyncDiffState&) = delete;

  void start(std::shared_ptr<const Document> base_doc, std::string other_path);
  void wait();

  char path_input[1024] = {};
  int filter_kind = 0;
  std::string filter_text;

  std::mutex mutex;
  std::uint64_t generation = 0;
  bool running = false;
  std::string base_sha256;
  std::string other_path_result;
  std::string error;
  std::string status;
  DiffSummaryCounts counts;
  std::vector<DiffViewRow> rows;

  /// Declared last, destroyed first.
  JobScheduler scheduler{1};
};

/// A view that follows the shared selection (G17-T5). The code views keep one
/// selection, `UiState::selected_address`: a click in any of them changes it and
/// the others bring it into view.
enum class SynchronisedView : int { None = 0, Disassembly, Hex, Decompiler, Graph, Count };

inline constexpr int kSynchronisedViewCount = static_cast<int>(SynchronisedView::Count);

/// One desktop emulation run's inputs (G27-T3), as typed in the Decompiler's
/// Emulate panel: register presets are `name=value` lines (unlisted registers
/// stay zero and no positional arguments are placed), and the step and heap
/// sizes are the typed text, parsed and refused on the worker like the CLI's.
/// A selection inside a function emulates from its entry; a mid-function
/// start is G27-T4.
struct EmulateRequest {
  Function function;
  std::string registers_text;
  std::string max_steps_text = "1000000";
  std::string heap_size_text = "1048576";
  bool writable_image = false;
  std::size_t stack_size = 64 * 1024;
  /// G27-T4b: start from a debugger stop instead of `function`'s entry. The
  /// typed register presets are then ignored (the stop's registers are the
  /// presets, as T4a captures them); `function` is the function containing
  /// the stop's static PC (address 0 when none does, which the worker
  /// refuses), and `debug_controller` is the session's controller, shared so
  /// it outlives the run even if the Debugger view replaces it.
  bool from_stop = false;
  std::shared_ptr<debug::DebugController> debug_controller;
};

/// The desktop emulation runs (G27-T3). Lifting, verifying and interpreting run
/// on the scheduler, never on the render thread; only the newest generation's
/// snapshot is kept. A run in flight is not cancellable (`emulate_ir` has no
/// token and the step cap is its bound): a newer run supersedes it and its
/// stale result is discarded. `comment_text` is the provenance stored by
/// "Store as comment" (`emulation: returned return=0x.. steps=N`, or
/// `emulation: stopped code=NAME steps=N`); `data_range` is the single
/// file-backed range the reported writes form, when they form one.
struct AsyncEmulateState {
  AsyncEmulateState() = default;
  ~AsyncEmulateState() = default;

  AsyncEmulateState(const AsyncEmulateState&) = delete;
  AsyncEmulateState& operator=(const AsyncEmulateState&) = delete;

  /// Starts a run of `request` over `doc`. A run still queued is cancelled
  /// and a run in flight is superseded; its result is dropped.
  void start(std::shared_ptr<const Document> doc, EmulateRequest request);
  /// Blocks until no run is queued or running. UI scripts use it; the window never does.
  void wait();

  std::mutex mutex;
  std::uint64_t generation = 0;        // guarded by mutex
  bool running = false;                // guarded by mutex
  std::string error;                   // guarded by mutex: "code: message" when a run is refused
  std::string status;                  // guarded by mutex
  std::uint64_t function_address = 0;  // guarded by mutex
  std::string function_name;           // guarded by mutex
  /// The run's document identity (image sha256 + path): a result run over one
  /// document is never stored into another's annotations.
  std::string document_key;                                         // guarded by mutex
  std::optional<IrEmulationOutcome> outcome;                        // guarded by mutex
  std::string comment_text;                                         // guarded by mutex
  std::optional<std::pair<std::uint64_t, std::size_t>> data_range;  // guarded by mutex
  std::size_t max_steps = 1'000'000;                                // guarded by mutex
  bool writable_image = false;                                      // guarded by mutex
  /// G27-T4b: the last run started from a debugger stop, with the capture's
  /// addresses and diagnostics as the core reported them (the refused
  /// registers and the runtime-space flag come from T4a's capture on a run
  /// that got that far; a refusal before the run leaves them empty).
  bool from_stop = false;                                // guarded by mutex
  std::uint64_t from_stop_static_pc = 0;                 // guarded by mutex
  std::uint64_t from_stop_runtime_pc = 0;                // guarded by mutex
  std::vector<std::string> from_stop_refused_registers;  // guarded by mutex
  bool from_stop_runtime_space = false;                  // guarded by mutex

  /// Declared last, so it is destroyed first: its workers stop before the members above go.
  JobScheduler scheduler{1};
};

/// Selection and filter state shared by every panel. It is render-thread
/// state only; the parsed document stays immutable.
struct UiState {
  std::uint64_t selected_address = 0;
  std::string selected_section;
  std::string section_filter;
  std::string function_filter;
  std::string string_filter;
  /// The Classes panel filter (G10-T4).
  std::string class_filter;
  /// The Types panel (G05-T4): the filter over type names, and the selected type (zero when
  /// none). The panel lists the open document's type store.
  std::string type_filter;
  TypeId selected_type{};
  /// The type store `selected_type` belongs to: ids are only unique within one store, so a
  /// selection from another project's store is dropped (see Workspace::sync_selected_type).
  const void* selected_type_store = nullptr;
  /// The Symbols window filter (G17).
  std::string symbol_filter;
  /// The cross-reference graph's depth: 1 or 2 calls out (G17).
  int xref_depth = 1;
  /// Readable names of the symbols the views show (G10-T4), cached by raw name.
  std::unordered_map<std::string, std::string> readable_names;
  std::string xref_filter;
  std::string disassembly_filter;
  bool show_hex_bytes = true;
  /// Follow the shared selection: when on, each code view brings a new
  /// selection into view (G17-T5). The selection itself is always shared; off
  /// only stops the views from scrolling to it.
  bool follow_selection = true;
  /// The address each synchronised view last followed, by SynchronisedView
  /// index: the disassembly's scrolled row, the hex dump's anchor, the function
  /// the decompiler shows, the block the graph centred. A view compares it with
  /// `selected_address` to know when to follow again.
  std::uint64_t followed_address[kSynchronisedViewCount] = {};
  /// The hex dump's top row (a virtual address). It follows the selection while
  /// `follow_selection` is on and stays where it is otherwise.
  std::uint64_t hex_anchor = 0;

  [[nodiscard]] std::uint64_t& followed(SynchronisedView view) {
    return followed_address[static_cast<int>(view)];
  }
  [[nodiscard]] std::uint64_t followed(SynchronisedView view) const {
    return followed_address[static_cast<int>(view)];
  }

  /// Current annotation snapshot for this frame, owned by the caller. Views
  /// only read it; edits go through Workspace's modal into the session.
  const Annotations* annotations = nullptr;
  /// Owner token for `annotations` so Disassembly caches can detect changes without ABA pointer
  /// reuse (G12-T2).
  std::shared_ptr<const Annotations> annotations_owner;

  // --- annotation editor ----------------------------------------------------
  // Views set a request; Workspace owns the modal and forwards the result to
  // Session::set_annotation, which mutates an immutable snapshot off-thread.
  bool annotation_modal_requested = false;
  AnnotationKind annotation_kind = AnnotationKind::Rename;
  std::uint64_t annotation_address = 0;
  char annotation_buffer[512] = {};
  /// Asks for the annotation editor, pre-filled with `existing` (G12).
  void request_annotation(AnnotationKind kind, std::uint64_t address, const std::string& existing) {
    annotation_kind = kind;
    annotation_address = address;
    std::snprintf(annotation_buffer, sizeof(annotation_buffer), "%s", existing.c_str());
    annotation_modal_requested = true;
  }

  // --- local rename editor (G12-T3) ----------------------------------------
  // The decompiler lists a lifted function's parameters and frame slots; F2 or a row's context
  // menu asks for this modal, and Workspace forwards the typed name to Session::set_local_name.
  bool local_rename_modal_requested = false;
  std::uint64_t local_rename_function = 0;
  std::string local_rename_variable;
  char local_rename_buffer[160] = {};
  void request_local_rename(std::uint64_t function, const std::string& variable,
                            const std::string& name) {
    local_rename_function = function;
    local_rename_variable = variable;
    std::snprintf(local_rename_buffer, sizeof(local_rename_buffer), "%s", name.c_str());
    local_rename_modal_requested = true;
  }
  // --- local type editor (G12-T3) --------------------------------------------
  // The same gesture family as the rename editor: F2's row menu, the palette, here with no key
  // of its own. Workspace forwards the typed text to Session::set_local_type, which resolves it
  // against the type store; a refusal keeps the modal open with the session's error shown.
  // When the Types panel chose the type (G05-T4), `local_type_id` is that type's id and
  // `local_type_initial` the text it pre-filled: an unedited field applies the exact type by id
  // through Session::set_local_type_id, an edited one resolves as typed.
  bool local_type_modal_requested = false;
  std::uint64_t local_type_function = 0;
  std::string local_type_variable;
  TypeId local_type_id{};
  std::string local_type_initial;
  char local_type_buffer[256] = {};
  std::string local_type_error;
  void request_local_type(std::uint64_t function, const std::string& variable,
                          const std::string& snippet, TypeId type_id = TypeId{}) {
    local_type_function = function;
    local_type_variable = variable;
    local_type_id = type_id;
    local_type_error.clear();
    std::snprintf(local_type_buffer, sizeof(local_type_buffer), "%s", snippet.c_str());
    // The baseline is what the field shows (a long name is cut to the buffer), so an unedited
    // field still counts as unedited.
    local_type_initial = local_type_buffer;
    local_type_modal_requested = true;
  }

  // --- type store editor (G05-T4) -------------------------------------------
  // The Types panel and palette request Add, Edit or Remove; Workspace owns the modal and forwards
  // mutations to Session::add_types / edit_type / remove_type. Refusals stay visible verbatim.
  bool type_editor_modal_requested = false;
  bool type_editor_is_edit = false;
  bool type_editor_refocus = false;
  TypeId type_editor_target{};
  char type_editor_buffer[16384] = {};
  std::string type_editor_error;
  bool type_remove_requested = false;
  TypeId type_remove_target{};
  std::string type_panel_error;
  void request_add_type() {
    type_editor_is_edit = false;
    type_editor_refocus = false;
    type_editor_target = TypeId{};
    type_editor_error.clear();
    type_editor_buffer[0] = '\0';
    type_editor_modal_requested = true;
  }
  bool request_edit_type(TypeId id, const std::string& definition_text) {
    if (definition_text.size() >= sizeof(type_editor_buffer)) {
      type_panel_error = "type declaration is too large for the inline editor";
      return false;
    }
    type_editor_is_edit = true;
    type_editor_refocus = false;
    type_editor_target = id;
    type_editor_error.clear();
    std::snprintf(type_editor_buffer, sizeof(type_editor_buffer), "%s", definition_text.c_str());
    type_editor_modal_requested = true;
    return true;
  }

  /// The local the rename gesture acts on: the selected row, or the first one. The type
  /// gesture acts on the same local.
  [[nodiscard]] const LocalEntry* local_to_rename() const {
    for (const LocalEntry& local : pseudocode_locals) {
      if (local.variable == selected_local) {
        return &local;
      }
    }
    return pseudocode_locals.empty() ? nullptr : &pseudocode_locals.front();
  }
  /// Function-boundary edit request ("define", "remove" or "" to clear).
  bool function_edit_requested = false;
  std::uint64_t function_edit_address = 0;
  std::string function_edit_action;

  /// Cached decompilation for the currently selected function. Lifting is
  /// bounded and executed asynchronously off the render thread.
  std::shared_ptr<const Document> pseudocode_document_owner;
  /// The Search window's searches, and the document they read (set each frame it is shown).
  std::shared_ptr<AsyncSearchState> search = std::make_shared<AsyncSearchState>();
  std::shared_ptr<const Document> search_document_owner;
  std::shared_ptr<AsyncDiffState> diff = std::make_shared<AsyncDiffState>();
  std::shared_ptr<const Document> diff_document_owner;
  const Document* pseudocode_document = nullptr;
  std::uint64_t pseudocode_address = 0;
  std::string pseudocode_function;
  std::string pseudocode_status;
  std::string pseudocode_code;
  std::string pseudocode_text;
  std::vector<PseudocodeLine> pseudocode_lines;
  std::vector<IrNote> pseudocode_function_notes;
  /// The locals of the lifted function, and the row the rename gesture acts on (G12-T3).
  std::vector<LocalEntry> pseudocode_locals;
  StackFrameLayout pseudocode_stack_frame;
  std::string selected_local;
  bool pseudocode_in_progress = false;
  /// Number of whole instruction / pseudocode rows fitting in each code viewport without scrolling
  /// (updated on each frame those panels draw; checked by default_layout.donkeyui for #403).
  int disasm_visible_rows = 0;
  int decompiler_visible_rows = 0;
  std::shared_ptr<AsyncDecompileState> async_decompile = std::make_shared<AsyncDecompileState>();

  // --- emulation panel (G27-T3) ---------------------------------------------
  // The panel in the Decompiler view: typed inputs (render-thread state) and
  // the run's state. The store buttons set a request; Workspace forwards the
  // stored result to Session::set_annotation, as the annotation modal does.
  std::shared_ptr<AsyncEmulateState> emulate = std::make_shared<AsyncEmulateState>();
  char emulate_registers[1024] = {};
  char emulate_max_steps[32] = "1000000";
  char emulate_heap_size[32] = "1048576";
  bool emulate_writable_image = false;
  bool emulate_stub_heap = true;
  bool emulate_store_comment_requested = false;
  bool emulate_store_data_requested = false;
  /// The Debugger panel's "Emulate from stop" button (G27-T4b); Workspace
  /// forwards it to run_emulate_from_stop, as it forwards the store requests.
  bool emulate_from_stop_requested = false;

  // --- navigation history ---------------------------------------------------
  NavigationHistory nav_history;

  void navigate_to(std::uint64_t address, const Document* doc = nullptr) {
    if (address == 0 || selected_address == address) {
      return;
    }
    // The selection may have been set without history (the entry point at
    // load, a click in Functions or Xrefs): keep it so Back returns there.
    nav_history.record_location(selected_address);
    nav_history.navigate_to(address);
    selected_address = address;
    if (doc != nullptr) {
      const Section* s = doc->loaded.image.section_for_va(address);
      if (s != nullptr) {
        selected_section = s->name;
      }
    }
  }

  [[nodiscard]] bool can_nav_back() const { return nav_history.can_nav_back(); }
  [[nodiscard]] bool can_nav_forward() const { return nav_history.can_nav_forward(); }

  void nav_back(const Document* doc = nullptr) {
    if (auto target = nav_history.nav_back(); target.has_value()) {
      selected_address = target.value();
      if (doc != nullptr) {
        const Section* s = doc->loaded.image.section_for_va(selected_address);
        if (s != nullptr) {
          selected_section = s->name;
        }
      }
    }
  }

  void nav_forward(const Document* doc = nullptr) {
    if (auto target = nav_history.nav_forward(); target.has_value()) {
      selected_address = target.value();
      if (doc != nullptr) {
        const Section* s = doc->loaded.image.section_for_va(selected_address);
        if (s != nullptr) {
          selected_section = s->name;
        }
      }
    }
  }

  // --- CFG graph view -------------------------------------------------------
  // Pan/zoom is render-thread state. The layout is re-derived per frame from
  // the immutable analysis; blocks are bounded by the CFG builder.
  float graph_zoom = 0.0f;  // 0 = fit on first draw
  ImVec2 graph_pan{0.0f, 0.0f};
  ImVec2 graph_canvas_size{0.0f, 0.0f};
  bool graph_user_adjusted = false;
  bool graph_show_minimap = true;
  bool graph_minimap_dragging = false;
  const Document* graph_document = nullptr;
  std::uint64_t graph_function = 0;
  /// Layout and node-to-node edges of the shown function, rebuilt only when
  /// the document or function changes (not every frame).
  struct GraphCache {
    const Document* document = nullptr;
    std::uint64_t function = 0;
    GraphLayout layout;
    struct Edge {
      std::size_t from = 0;  ///< index into layout.nodes
      std::size_t to = 0;
      CfgEdgeKind kind = CfgEdgeKind::Unknown;
    };
    std::vector<Edge> edges;
  };
  std::shared_ptr<GraphCache> graph_cache;
  std::shared_ptr<void> nav_band_cache;
  char graph_search[128] = {};

  // --- Hex editor / patching -------------------------------------------------
  // Edits never touch the opened file: they are staged in a PatchManager,
  // shown on a copy of the bytes and written only by an explicit export to a
  // new file (on a worker thread).
  const Document* patch_document = nullptr;
  std::uint64_t patch_document_image_id = 0;
  std::string patch_document_sha;
  std::shared_ptr<PatchManager> patches;
  std::vector<std::uint8_t> patched_bytes;
  std::uint64_t hex_cursor = ~std::uint64_t{0};  ///< file offset of the edit cursor
  int hex_inspector_endian = 0;                  ///< 0 = image endian, 1 = Little, 2 = Big
  char patch_hex[160] = {};
  char patch_export_path[1024] = {};
  std::string patch_message;
  struct PatchExportJob {
    std::mutex mutex;
    bool done = false;
    std::string message;
  };
  std::shared_ptr<PatchExportJob> patch_export;

  // --- Debugger state -------------------------------------------------------
  // The controller runs the adapter on its own thread; the render thread only
  // enqueues commands and draws the latest published snapshot. The script
  // runner's live backend may copy the shared pointer to read a snapshot
  // from its own thread, so creation and replacement go through the locked
  // helpers below; a copied pointer keeps its controller alive for the call.
  /// Shared so an emulate-from-stop run on the scheduler keeps the
  /// controller (and its worker thread) alive until its capture reads are
  /// done, even if the Debugger view replaces it meanwhile (G27-T4b).
  mutable std::mutex debug_mutex;
  std::shared_ptr<debug::DebugController> debug_controller;
  debug::DebugController& ensure_debug_controller() {
    std::lock_guard<std::mutex> lock(debug_mutex);
    if (debug_controller == nullptr) {
      debug_controller = std::make_shared<debug::DebugController>(debug_simulation);
    }
    return *debug_controller;
  }
  [[nodiscard]] std::shared_ptr<debug::DebugController> existing_debug_controller() const {
    std::lock_guard<std::mutex> lock(debug_mutex);
    return debug_controller;
  }
  void reset_debug_controller() {
    std::lock_guard<std::mutex> lock(debug_mutex);
    debug_controller.reset();
  }
  bool debug_simulation = false;      ///< controller uses the mock, by explicit choice
  bool debug_confirm_launch = false;  ///< launch modal requested
  char debug_arguments[512] = {};
  std::uint64_t debug_followed_revision = 0;  ///< last stop the code views jumped to
  char debug_memory_address[32] = {};
  char debug_import_name[128] = {};

  // --- Script console (G31-T2) ------------------------------------------------
  // The runner lives here so the console view, the UI tests and the
  // workspace lifetime (stopped before the session, which outlives the
  // workspace) all share one object. It runs on a scheduler worker against
  // the workspace's live RPC backend, never on this (render) thread.
  std::shared_ptr<ScriptRunner> script_runner;
  char script_line_input[1024] = {};
  char script_file_input[1024] = {};
  std::vector<std::string> script_output_cache;
  std::uint64_t script_output_version = 0;
};

class Workspace {
 public:
  explicit Workspace(Session& session);
  ~Workspace();

  /// Draw one frame: menu bar, dockspace and all panels. Sets `quit` when the
  /// user asks to close the application.
  void draw(bool& quit);

  /// The in-app script runner (G31-T2), or null after `stop_script_runner`
  /// has torn it down at shutdown.
  [[nodiscard]] std::shared_ptr<ScriptRunner> script_runner() { return state_.script_runner; }
  /// Cancel any running script and drop queued ones. The runner object
  /// itself is destroyed by the workspace destructor, before the backend
  /// and session it references.
  void stop_script_runner();

  /// Installs the native file-picker callback. Optional; without it the menu
  /// only offers the manual path entry box.
  void set_open_file_handler(std::function<void()> handler) {
    open_file_handler_ = std::move(handler);
  }

  void focus_address(std::uint64_t address, const std::string& section);
  /// UI-script hooks for the debugger (the consent dialog's Run button does
  /// the same launch). `debug_supported_for_testing` is false on hosts
  /// without a native debugger.
  bool debug_supported_for_testing();
  void debug_launch_for_testing(std::uint64_t break_static_address);
  void debug_continue_for_testing();
  void debug_terminate_for_testing();
  [[nodiscard]] bool debug_stopped_for_testing() const;

  /// Navigate like "Go to" does (history, section, view scrolling).
  void go_to(std::uint64_t address) { state_.navigate_to(address, session_.document().get()); }

  /// Whether the code views follow the shared selection (G17-T5).
  [[nodiscard]] bool follow_selection() const { return state_.follow_selection; }
  void set_follow_selection(bool follow) { state_.follow_selection = follow; }
  /// The address a synchronised view last followed ("disassembly", "hex",
  /// "decompiler" or "graph"). False for an unknown view.
  [[nodiscard]] bool view_followed(const std::string& view, std::uint64_t& address) const;
  /// Select `address` as a click in `view` does (UI scripts): the shared
  /// selection then reaches the other views on the next frames.
  void select_in_view(const std::string& view, std::uint64_t address);

  /// The Theme window (G17): the tokens loaded at startup and the callback
  /// that saves them (the configuration directory's theme.ini). Applying a
  /// change goes through commit_theme, the same path the editor's fields use.
  void set_theme(theme::Theme initial, std::function<bool(const theme::Theme& theme)> persist);
  [[nodiscard]] const theme::Theme& theme() const noexcept { return theme_editor_.theme; }
  [[nodiscard]] bool theme_editor_open() const noexcept { return theme_editor_.open; }
  void open_theme_editor() { theme_editor_.open = true; }
  void close_theme_editor() { theme_editor_.open = false; }
  /// Restore the built-in tokens, apply them and save them (the Theme
  /// window's Reset button; UI scripts use it).
  void reset_theme();
  /// Set the font scale through the same apply-and-save path as the Theme
  /// window's slider (UI scripts only).
  void set_theme_font_scale_for_testing(float scale);
  /// Save live Theme edits that no finished edit saved yet (application
  /// shutdown).
  void save_theme_if_pending();

  /// Skip the built-in dock layout because a saved one was loaded.
  void set_layout_restored(bool restored) { layout_initialized_ = restored; }
  /// Rebuild the default dock layout on the next frame.
  void reset_layout() { layout_initialized_ = false; }

  [[nodiscard]] const UiState& state() const noexcept { return state_; }
  [[nodiscard]] GalleryState& gallery() noexcept { return gallery_; }

  /// Resolve a "Go to" query: a hex address (0x optional) or a function,
  /// symbol or user-renamed name. Returns 0 when nothing matches.
  /// Runs a search of the open document, as the Search window's button does (G17). The UI tests use
  /// it.
  void run_search(SearchKind kind, const std::string& query);
  /// The Symbols window: how many symbols it lists under the filter, and the readable name of the
  /// first symbol with a raw name (UI scripts only; the window draws the same rows).
  [[nodiscard]] std::size_t symbol_row_count();
  /// The key of the local at `row` of the Decompiler's Locals list ("" when out of range), and
  /// selecting the local the F2 gesture renames, by row number or by the start of its key
  /// ("arg", "frame", "frame:rbp"). UI scripts set the gesture up with them.
  [[nodiscard]] std::string local_key_at(std::size_t row) const;
  bool select_local(const std::string& selector);
  /// The Types panel (G05-T4): how many types it lists under the current filter, selecting a
  /// type by exact name (or clearing with "-"), the selected type's name, and the summary line
  /// the panel shows for it (kind, provenance, declaration, ABI size and alignment). UI scripts
  /// read the same state the panel draws.
  [[nodiscard]] std::size_t type_row_count() const;
  bool select_type(const std::string& selector);
  [[nodiscard]] std::string selected_type_name() const;
  [[nodiscard]] std::string selected_type_summary() const;
  [[nodiscard]] bool has_type_named(const std::string& name) const;
  [[nodiscard]] std::string type_editor_error() const;
  /// The cross-reference graph of the selected function: its node and edge counts and the readable
  /// names of its nodes. False when no function is selected.
  [[nodiscard]] bool xref_graph_snapshot(std::size_t& nodes, std::size_t& edges,
                                         std::vector<std::string>& names);
  [[nodiscard]] bool symbol_shown(const std::string& raw, std::string& shown);
  void set_symbol_filter(const std::string& filter);
  void set_xref_depth(int depth);
  /// The name the views show for the function containing `address`, or false when none does.
  [[nodiscard]] bool function_containing_name(std::uint64_t address, std::string& shown);
  [[nodiscard]] bool symbol_kind(const std::string& raw, std::string& kind);
  /// Inline data row summary for `address` in the Disassembly listing (G12-T2), or false when no
  /// data range is defined there.
  [[nodiscard]] bool disasm_data_summary(std::uint64_t address, std::string& summary) const;
  /// Blocks until the search that is running has finished (UI scripts only).
  void wait_search();
  /// True when the decompiler has finished the function containing the selection (UI scripts).
  [[nodiscard]] bool pseudocode_ready_for_selection() const;
  /// Emulate the selected function (the one the pseudocode shows) off the
  /// render thread, with the Emulate panel's typed inputs: no positional
  /// arguments, unlisted registers zero (G27-T3). No document or no function
  /// makes it a no-op.
  void run_emulate_selected();
  /// Emulate from the debugger stop (G27-T4b): start the function containing
  /// the stop's static PC at that PC, with the stop's registers, flags and
  /// captured stack, on the scheduler (never the render thread). The button,
  /// menu and palette action are enabled only while the target is stopped;
  /// a run started otherwise (the UI script's `emulate_from_stop`) is refused
  /// by the core with `emulation.target_not_stopped`, shown verbatim. The
  /// panel's step cap, heap size and writable-image choice apply, as in
  /// run_emulate_selected; the typed register presets do not (the stop's do).
  void run_emulate_from_stop();
  /// The static PC of the last emulate-from-stop run's stop (0 if none).
  [[nodiscard]] std::uint64_t emulate_from_stop_static_pc();
  /// True when the last emulate-from-stop run reached a core outcome: either
  /// an emulation outcome, or T4a's `emulation.address_space` refusal at a
  /// stop under a non-zero ASLR delta (a host property, not a desktop one).
  [[nodiscard]] bool emulate_from_stop_ran();
  /// Blocks until the emulation that is running has finished (UI scripts only).
  void wait_emulate();
  /// Set the panel's inputs (UI scripts only), as if typed.
  void set_emulate_inputs(const std::string& registers, bool writable_image,
                          const std::string& heap_size, const std::string& max_steps);
  [[nodiscard]] std::string emulate_status();
  [[nodiscard]] std::string emulate_error();
  [[nodiscard]] std::string emulate_stop_code();
  [[nodiscard]] bool emulate_return_value(std::uint64_t& value);
  [[nodiscard]] bool emulate_register_value(const std::string& name, std::uint64_t& value);
  /// Store the last run's result as an ordinary annotation at the emulated
  /// function's address: the provenance comment, or (when the reported
  /// writes form one file-backed range) `1:<count>` data there. Both are
  /// undoable Session edits; false when there is nothing to store.
  bool store_emulate_comment();
  bool store_emulate_data();
  [[nodiscard]] std::size_t search_hit_count();
  [[nodiscard]] bool search_has_hit(std::uint64_t address);
  /// The shown text of a hit, or false when the address is not a hit.
  [[nodiscard]] bool search_preview(std::uint64_t address, std::string& preview);
  [[nodiscard]] std::string search_error();
  [[nodiscard]] std::string search_status();
  /// The name a view shows for the function at `address` (G10-T4), or empty.
  [[nodiscard]] std::string function_name_shown(std::uint64_t address);
  /// Whether the command palette (Ctrl/Cmd+Shift+P) is open. The palette lists commands that the
  /// menus also run, filters them by the words typed, and runs the chosen one (G17-T1).
  [[nodiscard]] bool command_palette_open() const;
  [[nodiscard]] const Keymap& keymap() const noexcept { return keymap_; }
  void set_keymap(Keymap keymap) noexcept { keymap_ = std::move(keymap); }
  [[nodiscard]] std::uint64_t resolve_location(const std::string& query) const;

 private:
  /// One command the palette can run. A disabled command is listed but cannot be chosen.
  struct PaletteEntry {
    std::string label;
    std::string shortcut;  ///< the menu shortcut, shown beside the label; may be empty
    bool enabled = true;
    std::function<void()> run;
  };

  void draw_menu_bar(bool& quit);
  /// Apply the script runner's queued navigation/debugger actions on this
  /// (render) thread. Runs at the top of every frame.
  void drain_pending_ui_actions();
  void draw_command_palette();
  /// Apply `candidate` live at the current display scale and, when `persist`,
  /// save it; the Theme window's last-save status is updated either way.
  void commit_theme(const theme::Theme& candidate, bool persist);
  [[nodiscard]] std::vector<PaletteEntry> palette_entries();
  /// Drops the selected type when the document's type store is not the one it was chosen in.
  void sync_selected_type();
  void draw_dockspace();
  void draw_panels();
  void build_default_layout(ImGuiID dockspace_id);
  void open_annotation_editor(AnnotationKind kind, std::uint64_t address);

  Session& session_;
  /// Queued render-thread actions from scripts (G31-T2), shared with the
  /// live RPC backend and drained at the top of `draw`.
  std::shared_ptr<rpc::PendingUiActions> pending_ui_actions_;
  std::unique_ptr<LiveRpcBackend> rpc_backend_;
  const Document* last_document_ = nullptr;
  /// The file the last shown document was made from. A new document of the same file keeps the
  /// selection; see draw_panels.
  std::string last_image_path_;
  UiState state_;
  bool layout_initialized_ = false;
  bool show_overview_ = true;
  bool show_sections_ = true;
  bool show_functions_ = true;
  bool show_disassembly_ = true;
  bool show_decompiler_ = true;
  bool show_graph_ = true;
  bool show_hex_ = true;
  bool show_strings_ = true;
  bool show_xrefs_ = true;
  bool show_bookmarks_ = true;
  bool show_data_ = true;
  bool show_debugger_ = true;
  bool show_diagnostics_ = true;
  bool show_classes_ = false;
  bool show_types_ = false;
  bool show_search_ = false;
  bool show_diff_ = false;
  bool show_script_console_ = true;
  bool show_symbols_ = false;
  bool show_xref_graph_ = false;
  Keymap keymap_ = Keymap::defaults();
  bool show_about_ = false;
  bool goto_popup_ = false;
  /// The command palette: opened by its shortcut, filtered by the text in its field, and closed
  /// after a command is run. The command runs at the end of the frame, after the popups are drawn.
  bool palette_request_ = false;
  /// Whether the palette popup is open. Kept here, not asked of ImGui, because a UI script reads it
  /// between frames, when ImGui has no current window to look a popup up in.
  bool palette_open_ = false;
  bool palette_focus_input_ = false;
  char palette_buffer_[128] = {};
  std::size_t palette_selected_ = 0;
  std::function<void()> pending_command_;
  /// A window to focus once it is shown: a palette "Show ..." command sets it, and the next frame
  /// focuses the window, after draw_panels has shown it.
  const char* focus_window_ = nullptr;
  /// Tabs a fresh default layout still has to bring forward, last first.
  std::vector<const char*> startup_focus_;
  char goto_buffer_[256] = {};
  std::string goto_error_;
  GalleryState gallery_;
  ThemeEditorState theme_editor_;
  std::function<bool(const theme::Theme& theme)> theme_persist_;
  char path_buffer_[1024] = {};
  char project_path_buffer_[1024] = {};
  char backup_path_buffer_[1024] = {};
  bool open_path_popup_ = false;
  bool open_project_popup_ = false;
  bool save_project_popup_ = false;
  bool backup_project_popup_ = false;
  bool restore_project_popup_ = false;
  std::function<void()> open_file_handler_;
};

}  // namespace donkey::ui
