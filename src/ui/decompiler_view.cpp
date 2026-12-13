#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "components.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/local_names.h"
#include "donkey/project/string_literals.h"
#include "imgui.h"
#include "views.h"

namespace donkey::ui {

namespace {

/// At most this many locals are listed for one function (the list is a menu, not a report).
constexpr std::size_t kMaxLocals = 128;

/// True for the registers recover_stack_variables treats as a frame or stack base: the ones a
/// "frame:<base>:<offset>" key can name.
bool is_frame_register(const std::string& reg) {
  return reg == "rbp" || reg == "ebp" || reg == "bp" || reg == "x29" || reg == "rsp" ||
         reg == "esp" || reg == "sp";
}

/// The parameters, frame slots and register-resident locals of a lifted function, each with the
/// key a user name is stored under (G12-T3). Parameters come first; frame slots follow in (base,
/// offset) order, including slots that only a memory access names, so they can be named before
/// they have a local; registers follow in name order. A register row is offered for every
/// register a statement names as a value, except the temporaries (var_N), the registers the
/// parameters arrive in (they are the arg rows) and the frame and stack pointers. The register
/// in the key is the operand's own name as lifted (already the family on x86-64 and AArch64);
/// applying the name matches the whole family.
std::vector<LocalEntry> locals_of(const IrFunction& function) {
  std::vector<LocalEntry> locals;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < function.parameters.size() && locals.size() < kMaxLocals; ++i) {
    LocalEntry entry;
    entry.variable = "arg:" + std::to_string(i);
    entry.name = function.parameters[i].name;
    entry.type = function.parameters[i].user_declaration;
    seen.insert(entry.variable);
    locals.push_back(std::move(entry));
  }
  std::map<std::pair<std::string, std::int64_t>, std::pair<std::string, std::string>> frames;
  for (const IrLocalVariable& local : function.local_variables) {
    frames[{local.base_reg, local.offset}] = {local.name, local.user_declaration};
  }
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      for (const IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        if (operand->kind != IrOperandKind::Memory || !operand->index.empty() ||
            !is_frame_register(operand->reg)) {
          continue;
        }
        const auto key = std::make_pair(operand->reg, static_cast<std::int64_t>(operand->constant));
        auto found = frames.find(key);
        if (found == frames.end()) {
          frames.emplace(key, std::pair<std::string, std::string>{operand->name, ""});
        } else if (found->second.first.empty()) {
          found->second.first = operand->name;
        }
      }
    }
  }
  for (const auto& [key, named] : frames) {
    if (locals.size() >= kMaxLocals) {
      break;
    }
    LocalEntry entry;
    entry.variable = "frame:" + key.first + ":" + std::to_string(key.second);
    if (!seen.insert(entry.variable).second) {
      continue;
    }
    entry.name = named.first;
    entry.type = named.second;
    locals.push_back(std::move(entry));
  }
  std::map<std::string, std::string> registers;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      const auto offer = [&](const IrOperand& operand) {
        if (operand.kind != IrOperandKind::Register || operand.reg.empty() ||
            operand.reg.rfind("var_", 0) == 0 || operand.reg.rfind("tmp_", 0) == 0 ||
            is_frame_register(operand.reg) || operand.reg == "fp") {
          return;
        }
        for (const IrParameter& parameter : function.parameters) {
          if (parameter.abi_register == operand.reg) {
            return;
          }
        }
        auto [added, inserted] = registers.emplace(operand.reg, operand.name);
        (void)added;
        if (!inserted && added->second.empty()) {
          added->second = operand.name;
        }
      };
      offer(statement.dest);
      offer(statement.a);
      offer(statement.b);
      offer(statement.c);
      for (const IrOperand& argument : statement.call_arguments) {
        offer(argument);
      }
    }
  }
  for (const auto& [reg, name] : registers) {
    if (locals.size() >= kMaxLocals) {
      break;
    }
    LocalEntry entry;
    entry.variable = "reg:" + reg;
    if (!seen.insert(entry.variable).second) {
      continue;
    }
    entry.name = name.empty() ? reg : name;
    locals.push_back(std::move(entry));
  }
  return locals;
}

AsyncDecompileState::Output lift_and_format(const Document& document, const Function& target,
                                            const std::vector<UserLocalName>& locals,
                                            const std::vector<UserLocalType>& local_types,
                                            const std::map<std::uint64_t, std::string>& literals) {
  AsyncDecompileState::Output out;
  LiftOptions options;
  options.file_bytes = document.loaded.data;
  options.rtti = document.rtti;  // names vtable call sites when the image has RTTI (G10-T3)
  auto lifted = lift_function(document.loaded.image, document.analysis, target, options);
  if (!lifted) {
    out.status = "Unsupported";
    out.code = lifted.diagnostic().code;
    out.text = lifted.diagnostic().message;
    return out;
  }
  if (!locals.empty()) {
    // A refused set is not applied at all: the function keeps its unnamed locals, and the
    // refusal code is shown beside the pseudocode.
    auto applied = apply_user_local_names(lifted.value(), locals);
    if (!applied) {
      out.code = applied.diagnostic().code;
    }
  }
  if (!local_types.empty() && out.code.empty()) {
    // After the names, so a type declares the final name; skipped when the names were refused,
    // because the declarations would carry names the function does not show. A refusal is shown
    // like a name refusal (the code beside the pseudocode) and the types are not applied.
    auto applied = apply_user_local_types(lifted.value(), local_types);
    if (!applied) {
      out.code = applied.diagnostic().code;
    }
  }
  out.locals = locals_of(lifted.value());
  PseudocodeOptions pseudo_options;
  pseudo_options.string_literals = literals;
  auto text = format_pseudocode_lines(lifted.value(), pseudo_options);
  if (!text) {
    out.status = "InvalidIR";
    out.code = text.diagnostic().code;
    out.text = text.diagnostic().code + ": " + text.diagnostic().message;
    return out;
  }
  out.status = lifted.value().partial ? "Partial" : "Complete";
  out.text = std::move(text.value().full_text);
  out.lines = std::move(text.value().lines);
  return out;
}

std::string local_names_key(const std::vector<UserLocalName>& locals) {
  std::string key;
  for (const UserLocalName& local : locals) {
    key += local.variable + "=" + local.name + ";";
  }
  return key;
}

std::string local_types_key(const std::vector<UserLocalType>& types) {
  std::string key;
  for (const UserLocalType& type : types) {
    key += type.variable + "=" + type.declaration + ";";
  }
  return key;
}

/// The identity of one lifted text: the printed function name and the user's local names/types.
std::string cache_key(const Function& target, const std::vector<UserLocalName>& locals,
                      const std::vector<UserLocalType>& types,
                      const std::map<std::uint64_t, std::string>& literals) {
  std::string key = std::to_string(target.address) + ":" + target.name + "|" +
                    local_names_key(locals) + "|" + local_types_key(types);
  // The literals change what is printed, so they are part of the identity too.
  key += "|";
  for (const auto& [address, literal] : literals) {
    key += std::to_string(address) + "=" + literal + ";";
  }
  return key;
}

/// The C literals of the strings the user defined in this document (G12-T2), from the annotation
/// snapshot. Built on the render thread, so the worker never reads the annotations.
std::map<std::uint64_t, std::string> literals_of(const Document& document,
                                                 const Annotations* annotations) {
  if (annotations == nullptr || annotations->data_ranges.empty()) {
    return {};
  }
  std::vector<Annotation> rows;
  rows.reserve(annotations->data_ranges.size());
  for (const auto& [address, text] : annotations->data_ranges) {
    Annotation row;
    row.kind = AnnotationKind::DataRange;
    row.address = address;
    row.text = text;
    rows.push_back(std::move(row));
  }
  return string_literals(rows, document.loaded.image, document.loaded.data);
}

}  // namespace

void AsyncDecompileState::reset_cache_for(const Document* document) {
  // Caller holds `mutex`.
  if (cache_document != document) {
    cache_document = document;
    cache.clear();
    scheduler.cancel_all();  // nothing queued for the old document is useful
  }
}

void AsyncDecompileState::request_lift(std::uint64_t gen, std::shared_ptr<const Document> doc,
                                       LiftRequest request) {
  if (!doc) {
    return;
  }
  const std::string key =
      cache_key(request.function, request.locals, request.local_types, request.string_literals);
  {
    std::lock_guard<std::mutex> lock(mutex);
    current_generation = gen;
    ready = false;
    reset_cache_for(doc.get());
    const auto hit = cache.find(key);
    if (hit != cache.end()) {
      ready_status = hit->second.status;
      ready_code = hit->second.code;
      ready_text = hit->second.text;
      ready_lines = hit->second.lines;
      ready_locals = hit->second.locals;
      ready_address = request.function.address;
      ready_name = key;
      ready = true;
      return;
    }
  }
  scheduler.submit(
      JobPriority::Visible,
      [this, gen, doc, request, key](const CancellationToken& token) {
        {
          std::lock_guard<std::mutex> lock(mutex);
          if (current_generation != gen || token.is_cancelled()) {
            return;  // superseded before the CPU-heavy part
          }
        }
        Output out = lift_and_format(*doc, request.function, request.locals, request.local_types,
                                     request.string_literals);
        std::lock_guard<std::mutex> lock(mutex);
        if (cache_document == doc.get()) {
          cache[key] = out;
        }
        if (current_generation == gen) {
          ready_status = std::move(out.status);
          ready_code = std::move(out.code);
          ready_text = std::move(out.text);
          ready_lines = std::move(out.lines);
          ready_locals = std::move(out.locals);
          ready_address = request.function.address;
          ready_name = key;
          ready = true;
        }
      },
      "visible");
}

void AsyncDecompileState::prefetch(const std::shared_ptr<const Document>& doc,
                                   std::vector<LiftRequest> targets) {
  if (!doc) {
    return;
  }
  for (LiftRequest& target : targets) {
    const std::string key =
        cache_key(target.function, target.locals, target.local_types, target.string_literals);
    {
      std::lock_guard<std::mutex> lock(mutex);
      reset_cache_for(doc.get());
      if (cache.count(key) != 0) {
        continue;
      }
    }
    scheduler.submit(
        JobPriority::Background,
        [this, doc, target = std::move(target), key](const CancellationToken& token) {
          if (token.is_cancelled()) {
            return;
          }
          Output out = lift_and_format(*doc, target.function, target.locals, target.local_types,
                                       target.string_literals);
          std::lock_guard<std::mutex> lock(mutex);
          if (cache_document == doc.get() && !token.is_cancelled()) {
            cache.emplace(key, std::move(out));
          }
        },
        "prefetch:" + key);
  }
}

}  // namespace donkey::ui

namespace donkey::ui::views {

namespace {

const Function* selected_function(const Document& document, std::uint64_t address) {
  const AnalysisResult& analysis = document.analysis;
  if (analysis.functions.empty()) {
    return nullptr;
  }
  for (const Function& function : analysis.functions) {
    if (function.address == address) {
      return &function;
    }
  }
  // Fall back to the function whose estimated extent contains the selection.
  for (const Function& function : analysis.functions) {
    if (function.has_extent && address >= function.address && address < function.end_address) {
      return &function;
    }
  }
  return &analysis.functions.front();
}

/// The user's names for the locals of the function at `address`, in key order.
std::vector<UserLocalName> local_names_of(const Annotations* annotations, std::uint64_t address) {
  std::vector<UserLocalName> names;
  if (annotations == nullptr) {
    return names;
  }
  for (auto it = annotations->local_names.lower_bound({address, std::string()});
       it != annotations->local_names.end() && it->first.first == address; ++it) {
    names.push_back(UserLocalName{it->first.second, it->second});
  }
  return names;
}

/// The user's types for the locals of the function at `address`, in key order (G12-T3).
std::vector<UserLocalType> local_types_of(const Annotations* annotations, std::uint64_t address) {
  std::vector<UserLocalType> types;
  if (annotations == nullptr) {
    return types;
  }
  for (auto it = annotations->local_types.lower_bound({address, std::string()});
       it != annotations->local_types.end() && it->first.first == address; ++it) {
    types.push_back(UserLocalType{it->first.second, it->second});
  }
  return types;
}

/// Lifts and formats one function asynchronously off the render thread, caching
/// the result in the shared UI state. The render thread never executes CPU-heavy
/// lifting synchronously.
void refresh(UiState& state, const Document& document, const Function& function) {
  const std::string* renamed =
      state.annotations != nullptr ? state.annotations->rename_at(function.address) : nullptr;
  Function target = function;
  if (renamed != nullptr) {
    target.name = *renamed;
  }
  const std::vector<UserLocalName> locals = local_names_of(state.annotations, function.address);
  const std::vector<UserLocalType> types = local_types_of(state.annotations, function.address);
  // What is shown is identified by the printed name and the local names/types, as the cache key is.
  const std::map<std::uint64_t, std::string> literals = literals_of(document, state.annotations);
  const std::string identity = cache_key(target, locals, types, literals);

  // 1. If currently showing this exact function and not in progress, nothing to do.
  if (state.pseudocode_document == &document && state.pseudocode_address == function.address &&
      state.pseudocode_function == identity && !state.pseudocode_in_progress) {
    return;
  }

  // 2. Check if background decompiler finished.
  if (state.async_decompile) {
    std::lock_guard<std::mutex> lock(state.async_decompile->mutex);
    if (state.async_decompile->ready && state.async_decompile->ready_address == function.address &&
        state.async_decompile->ready_name == identity && state.pseudocode_document == &document) {
      state.pseudocode_status = std::move(state.async_decompile->ready_status);
      state.pseudocode_code = std::move(state.async_decompile->ready_code);
      state.pseudocode_text = std::move(state.async_decompile->ready_text);
      state.pseudocode_lines = std::move(state.async_decompile->ready_lines);
      state.pseudocode_locals = std::move(state.async_decompile->ready_locals);
      if (state.selected_local.empty() && !state.pseudocode_locals.empty()) {
        state.selected_local = state.pseudocode_locals.front().variable;
      }
      state.pseudocode_address = function.address;
      state.pseudocode_function = identity;
      state.pseudocode_in_progress = false;
      state.async_decompile->ready = false;
      return;
    }
  }

  // 3. If already in progress for this exact function, wait for it to complete.
  if (state.pseudocode_document == &document && state.pseudocode_address == function.address &&
      state.pseudocode_function == identity && state.pseudocode_in_progress) {
    return;
  }

  // 4. Otherwise, initiate asynchronous lift off the UI render thread.
  // A different function or document starts a new local list; renaming a local of the same
  // function keeps the list while its new text lifts.
  if (state.pseudocode_document != &document || state.pseudocode_address != function.address) {
    state.pseudocode_locals.clear();
    state.selected_local.clear();
  }
  state.pseudocode_document = &document;
  state.pseudocode_address = function.address;
  state.pseudocode_function = identity;
  state.pseudocode_status = "Lifting";
  state.pseudocode_code.clear();
  state.pseudocode_text = "Lifting in background...";
  state.pseudocode_lines.clear();
  state.pseudocode_in_progress = true;

  if (!state.async_decompile) {
    state.async_decompile = std::make_shared<AsyncDecompileState>();
  }

  std::uint64_t gen = 0;
  {
    std::lock_guard<std::mutex> lock(state.async_decompile->mutex);
    gen = ++state.async_decompile->current_generation;
  }

  state.async_decompile->request_lift(gen, state.pseudocode_document_owner,
                                      LiftRequest{std::move(target), locals, types, literals});

  // Callees are the likeliest next stop; lift a few in the background.
  constexpr std::size_t kPrefetch = 4;
  std::vector<LiftRequest> next;
  for (const CallGraphEdge& edge : document.analysis.call_graph.callees_of(function.address)) {
    if (next.size() >= kPrefetch) {
      break;
    }
    for (const Function& candidate : document.analysis.functions) {
      if (candidate.address == edge.callee &&
          std::none_of(next.begin(), next.end(), [&](const LiftRequest& request) {
            return request.function.address == candidate.address;
          })) {
        Function callee = candidate;
        if (state.annotations != nullptr) {
          if (const std::string* rename = state.annotations->rename_at(candidate.address)) {
            callee.name = *rename;
          }
        }
        next.push_back(LiftRequest{std::move(callee),
                                   local_names_of(state.annotations, candidate.address),
                                   local_types_of(state.annotations, candidate.address), literals});
        break;
      }
    }
  }
  state.async_decompile->prefetch(state.pseudocode_document_owner, std::move(next));
}

}  // namespace

void decompiler(const Document& document, UiState& state) {
  const Function* function = selected_function(document, state.selected_address);
  if (function == nullptr) {
    ImGui::TextDisabled("No function seeds were discovered.");
    return;
  }
  refresh(state, document, *function);

  // F2 (IDA's rename key): rename the selected local. Function renames keep their N gesture.
  // The modal is drawn by the Workspace.
  if (!ImGui::GetIO().WantTextInput &&
      ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
      ImGui::IsKeyPressed(ImGuiKey_F2, false)) {
    if (const LocalEntry* target = state.local_to_rename()) {
      state.request_local_rename(function->address, target->variable, target->name);
    }
  }

  components::heading("Pseudocode");
  ImGui::SameLine();
  ImGui::TextDisabled("%s", components::format_address(function->address).c_str());
  ImGui::SameLine();
  components::badge(state.pseudocode_status, components::status_color(state.pseudocode_status));
  if (ImGui::IsItemHovered() && !state.pseudocode_code.empty()) {
    ImGui::SetTooltip("%s", state.pseudocode_code.c_str());
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Copy")) {
    ImGui::SetClipboardText(state.pseudocode_text.c_str());
  }
  ImGui::SameLine();
  ImGui::TextDisabled("verified IR only; no string-formatted or model-generated code");
  if (state.pseudocode_code.rfind("ir.local_", 0) == 0) {
    ImGui::TextDisabled("Local names or types refused (%s); showing the pseudocode without them.",
                        state.pseudocode_code.c_str());
  }
  // The debug-info prototype is shown beside, not inside, the pseudocode:
  // the pseudocode stays the engine's canonical output (same as the CLI).
  if (document.debug_info) {
    if (const DebugFunction* debug = document.debug_info->function_at(function->address)) {
      ImGui::TextDisabled("%s prototype: %s", debug->provenance.label().c_str(),
                          document.debug_info->prototype(*debug).c_str());
    }
  }

  // The pseudocode keeps the symbol as the engine names it (a C identifier); the readable name is
  // the header, with the raw symbol as its tooltip (G10-T4).
  const std::string header_name = shown_function_name(state, *function);
  ImGui::TextUnformatted(header_name.c_str());
  if (ImGui::IsItemHovered() && header_name != function->name) {
    ImGui::SetTooltip("%s", function->name.c_str());
  }
  if (ImGui::BeginPopupContextItem("##functionmenu")) {
    const std::string* rename =
        state.annotations != nullptr ? state.annotations->rename_at(function->address) : nullptr;
    if (ImGui::MenuItem("Rename function…")) {
      state.request_annotation(AnnotationKind::Rename, function->address,
                               rename != nullptr ? *rename : function->name);
    }
    if (ImGui::MenuItem("Comment…")) {
      const std::string* comment =
          state.annotations != nullptr ? state.annotations->comment_at(function->address) : nullptr;
      state.request_annotation(AnnotationKind::Comment, function->address,
                               comment != nullptr ? *comment : std::string());
    }
    ImGui::EndPopup();
  }

  // The locals of the lift (G12-T3): a parameter ("arg:<index>"), a frame slot
  // ("frame:<base>:<offset>") or a register ("reg:<register>"). A row is renamed by its context
  // menu, a double click or F2, and
  // typed from its context menu or the palette; the Type column shows the declaration the
  // pseudocode prints for a typed local.
  if (!state.pseudocode_locals.empty() &&
      ImGui::CollapsingHeader("Locals", ImGuiTreeNodeFlags_DefaultOpen)) {
    const ImGuiTableFlags local_flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                        ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("##locals", 3, local_flags, ImVec2(0.0f, 110.0f))) {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("Local", ImGuiTableColumnFlags_WidthStretch, 1.2f);
      ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch, 0.9f);
      ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 1.4f);
      ImGui::TableHeadersRow();
      for (const LocalEntry& local : state.pseudocode_locals) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::PushID(local.variable.c_str());
        if (ImGui::Selectable(
                local.name.empty() ? "<slot>" : local.name.c_str(),
                local.variable == state.selected_local,
                ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
          state.selected_local = local.variable;
          if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            state.request_local_rename(function->address, local.variable, local.name);
          }
        }
        if (ImGui::BeginPopupContextItem("##localmenu")) {
          if (ImGui::MenuItem("Rename…", "F2")) {
            state.selected_local = local.variable;
            state.request_local_rename(function->address, local.variable, local.name);
          }
          if (ImGui::MenuItem("Remove name", nullptr, false, !local.name.empty())) {
            state.selected_local = local.variable;
            state.request_local_rename(function->address, local.variable, "");
          }
          // A register local can be named but not typed yet (G12-T3).
          if (ImGui::MenuItem("Type…", nullptr, false, local.variable.rfind("reg:", 0) != 0)) {
            state.selected_local = local.variable;
            // Prefill with the stored snippet (the template without its declarator).
            std::string snippet;
            if (state.annotations != nullptr) {
              if (const std::string* stored =
                      state.annotations->local_type_at(function->address, local.variable)) {
                snippet = *stored;
                const std::string declarator(kLocalTypeDeclarator);
                if (const std::size_t at = snippet.find(declarator); at != std::string::npos) {
                  snippet.replace(at, declarator.size(), "");
                }
                while (!snippet.empty() && snippet.back() == ' ') {
                  snippet.pop_back();
                }
              }
            }
            state.request_local_type(function->address, local.variable, snippet);
          }
          if (ImGui::MenuItem("Remove type", nullptr, false, !local.type.empty())) {
            state.selected_local = local.variable;
            state.request_local_type(function->address, local.variable, "");
          }
          ImGui::EndPopup();
        }
        ImGui::TableSetColumnIndex(1);
        ImGui::TextDisabled("%s", local.variable.c_str());
        ImGui::TableSetColumnIndex(2);
        if (local.type.empty()) {
          ImGui::TextDisabled("—");
        } else {
          ImGui::TextUnformatted(local.type.c_str());
        }
        ImGui::PopID();
      }
      ImGui::EndTable();
    }
    ImGui::TextDisabled(
        "F2 renames the selected local; a row menu or the palette types it. "
        "Name and type are display only.");
  }
  ImGui::Separator();
  // The line the shared selection points at, if the pseudocode has one.
  std::size_t selected_line = static_cast<std::size_t>(-1);
  for (std::size_t i = 0; i < state.pseudocode_lines.size(); ++i) {
    const auto& line = state.pseudocode_lines[i];
    if (line.source_address != 0 && line.source_address == state.selected_address) {
      selected_line = i;
      break;
    }
  }
  ImGui::BeginChild("##pseudocode", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None,
                    ImGuiWindowFlags_HorizontalScrollbar);
  if (state.pseudocode_in_progress) {
    const std::string shown = shown_function_name(state, *function);
    ImGui::TextDisabled("Decompiling %s in background...", shown.c_str());
    if (ImGui::IsItemHovered() && shown != function->name) {
      ImGui::SetTooltip("%s", function->name.c_str());
    }
  } else if (state.pseudocode_status == "Unsupported" || state.pseudocode_status == "InvalidIR") {
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
    ImGui::TextWrapped("%s", state.pseudocode_text.c_str());
    ImGui::PopStyleColor();
    if (state.pseudocode_status == "Unsupported") {
      ImGui::Spacing();
      ImGui::TextWrapped(
          "The lifter models a documented x86-64 subset. Other architectures "
          "return an explicit refusal instead of wrong pseudocode.");
    }
  } else {
    if (state.follow_selection) {
      if (selected_line != static_cast<std::size_t>(-1)) {
        const float row_height = ImGui::GetTextLineHeightWithSpacing();
        const float visible = ImGui::GetWindowHeight() - 2.0f * row_height;
        const float row = static_cast<float>(selected_line) * row_height;
        if (row < ImGui::GetScrollY() || row > ImGui::GetScrollY() + visible) {
          ImGui::SetScrollY(std::max(0.0f, row - visible / 3.0f));
        }
      }
      // Followed: the finished pseudocode of this function is on screen (the selected line is
      // scrolled to when the address maps to one). A function entry need not be the source of a
      // line -- prologue instructions can print none -- so the marker is the function shown, not
      // the exact selection (G17-T5). Set only with finished lines, so a lift in progress never
      // claims to have followed.
      state.followed(SynchronisedView::Decompiler) = function->address;
    }
    for (std::size_t i = 0; i < state.pseudocode_lines.size(); ++i) {
      const auto& line = state.pseudocode_lines[i];
      const bool has_addr = line.source_address != 0;
      const bool selected = has_addr && state.selected_address == line.source_address;
      if (selected) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.9f, 0.4f, 1.0f));
      }
      char num[32];
      std::snprintf(num, sizeof(num), "%3zu ", i + 1);
      // Lines repeat (the same note on several lines, empty lines): the line number is the
      // identity, or Dear ImGui reports conflicting IDs under the pointer.
      ImGui::PushID(static_cast<int>(i));
      ImGui::TextDisabled("%s", num);
      ImGui::SameLine();
      if (ImGui::Selectable(line.text.c_str(), selected)) {
        if (has_addr) {
          state.navigate_to(line.source_address, &document);
        }
      }
      ImGui::PopID();
      if (selected) {
        ImGui::PopStyleColor();
      }
    }
  }
  ImGui::EndChild();
}

}  // namespace donkey::ui::views
