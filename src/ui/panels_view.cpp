#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "components.h"
#include "names.h"
#include "nav_band.h"
#include "views.h"

#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/project/project.h"

namespace donkey::ui::views {
namespace {

bool matches(std::string_view haystack, const std::string& needle) {
  if (needle.empty()) {
    return true;
  }
  return haystack.find(needle) != std::string_view::npos;
}

std::string permissions(bool readable, bool writable, bool executable) {
  std::string out = "---";
  out[0] = readable ? 'r' : '-';
  out[1] = writable ? 'w' : '-';
  out[2] = executable ? 'x' : '-';
  return out;
}

ImU32 nav_band_color(NavBandCategory category) noexcept {
  switch (category) {
    case NavBandCategory::Unmapped:
      return IM_COL32(28, 30, 36, 255);
    case NavBandCategory::WritableData:
      return IM_COL32(156, 128, 86, 255);
    case NavBandCategory::ReadOnlyData:
      return IM_COL32(102, 118, 138, 255);
    case NavBandCategory::StringData:
      return IM_COL32(108, 186, 132, 255);
    case NavBandCategory::Code:
      return IM_COL32(72, 124, 178, 255);
    case NavBandCategory::Function:
      return IM_COL32(98, 166, 240, 255);
    case NavBandCategory::ImportStub:
      return IM_COL32(218, 118, 132, 255);
  }
  return IM_COL32(28, 30, 36, 255);
}

void draw_nav_band(const Document& document, UiState& state) {
  struct NavBandCache {
    std::uint64_t image_load_id = 0;
    const Document* doc = nullptr;
    std::string sha256;
    std::size_t function_count = 0;
    std::size_t string_count = 0;
    std::size_t section_count = 0;
    std::uint64_t first_fn_end = 0;
    std::uint64_t last_fn_end = 0;
    NavBandModel model;
  };
  auto cache = std::static_pointer_cast<NavBandCache>(state.nav_band_cache);
  if (!cache) {
    cache = std::make_shared<NavBandCache>();
    state.nav_band_cache = cache;
  }
  const BinaryImage& image = document.loaded.image;
  const AnalysisResult& analysis = document.analysis;
  const std::uint64_t first_end =
      analysis.functions.empty() ? 0 : analysis.functions.front().end_address;
  const std::uint64_t last_end =
      analysis.functions.empty() ? 0 : analysis.functions.back().end_address;
  if (cache->image_load_id != document.image_load_id || cache->doc != &document ||
      cache->sha256 != image.sha256 || cache->function_count != analysis.functions.size() ||
      cache->string_count != analysis.strings.size() ||
      cache->section_count != image.sections.size() || cache->first_fn_end != first_end ||
      cache->last_fn_end != last_end) {
    cache->image_load_id = document.image_load_id;
    cache->doc = &document;
    cache->sha256 = image.sha256;
    cache->function_count = analysis.functions.size();
    cache->string_count = analysis.strings.size();
    cache->section_count = image.sections.size();
    cache->first_fn_end = first_end;
    cache->last_fn_end = last_end;
    cache->model = build_nav_band(image, analysis, 256);
  }
  const NavBandModel& model = cache->model;
  if (model.empty()) {
    return;
  }

  ImGui::Spacing();
  components::heading("Navigation band");
  const float avail_w = std::max(60.0f, ImGui::GetContentRegionAvail().x);
  constexpr float kBandHeight = 24.0f;
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("##navband", ImVec2(avail_w, kBandHeight),
                         ImGuiButtonFlags_MouseButtonLeft);
  const bool hovered = ImGui::IsItemHovered();
  const bool active = ImGui::IsItemActive();

  ImDrawList* draw = ImGui::GetWindowDrawList();
  const ImVec2 end(origin.x + avail_w, origin.y + kBandHeight);
  draw->AddRectFilled(origin, end, nav_band_color(NavBandCategory::Unmapped), 2.0f);

  const float count_f = static_cast<float>(model.buckets.size());
  for (std::size_t i = 0; i < model.buckets.size(); ++i) {
    const NavBandBucket& bucket = model.buckets[i];
    if (bucket.category == NavBandCategory::Unmapped) {
      continue;
    }
    const float x0 = origin.x + (static_cast<float>(i) / count_f) * avail_w;
    const float x1 = origin.x + (static_cast<float>(i + 1) / count_f) * avail_w;
    draw->AddRectFilled(ImVec2(x0, origin.y + 1.0f), ImVec2(std::max(x1, x0 + 1.0f), end.y - 1.0f),
                        nav_band_color(bucket.category));
  }
  draw->AddRect(origin, end, IM_COL32(82, 90, 108, 220), 2.0f, 0, 1.0f);

  if (image.has_entry_point()) {
    const float f = nav_band_fraction_for(model, image.entry_point);
    const float x = origin.x + f * avail_w;
    draw->AddLine(ImVec2(x, origin.y), ImVec2(x, end.y), IM_COL32(140, 235, 160, 220), 1.5f);
  }
  if (state.selected_address >= model.min_address && state.selected_address <= model.max_address) {
    const float f = nav_band_fraction_for(model, state.selected_address);
    const float x = origin.x + f * avail_w;
    draw->AddLine(ImVec2(x, origin.y - 2.0f), ImVec2(x, end.y + 2.0f), IM_COL32(255, 224, 96, 255),
                  2.0f);
  }

  if (hovered || active) {
    const float rel = std::clamp((ImGui::GetIO().MousePos.x - origin.x) / avail_w, 0.0f, 1.0f);
    const std::uint64_t hover_addr = nav_band_address_at(model, rel);
    const std::size_t idx =
        std::min<std::size_t>(model.buckets.size() - 1, static_cast<std::size_t>(rel * count_f));
    const NavBandBucket& bucket = model.buckets[idx];
    if (hovered) {
      ImGui::BeginTooltip();
      ImGui::Text("%s  [%s]", components::format_address(hover_addr).c_str(),
                  nav_band_category_name(bucket.category));
      if (!bucket.section_name.empty()) {
        ImGui::TextDisabled("Section: %s", bucket.section_name.c_str());
      }
      if (!bucket.symbol_hint.empty()) {
        ImGui::TextDisabled("%s", bucket.symbol_hint.c_str());
      }
      ImGui::EndTooltip();
    }
    if (ImGui::IsItemActivated() || ImGui::IsItemDeactivatedAfterEdit() ||
        (active && ImGui::IsMouseReleased(ImGuiMouseButton_Left))) {
      state.navigate_to(hover_addr, &document);
    } else if (active && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      state.selected_address = hover_addr;
    }
  }

  struct LegendItem {
    NavBandCategory category;
    const char* label;
  };
  constexpr LegendItem kLegend[] = {
      {NavBandCategory::Function, "Functions"},
      {NavBandCategory::ImportStub, "Imports"},
      {NavBandCategory::Code, "Code"},
      {NavBandCategory::StringData, "Strings"},
      {NavBandCategory::ReadOnlyData, "R/O Data"},
      {NavBandCategory::WritableData, "Data"},
  };
  const float sq = ImGui::GetFontSize() * 0.7f;
  for (std::size_t i = 0; i < sizeof(kLegend) / sizeof(kLegend[0]); ++i) {
    if (i > 0) {
      ImGui::SameLine(0.0f, 10.0f);
    }
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float y_off = (ImGui::GetTextLineHeight() - sq) * 0.5f;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x, p.y + y_off),
                                              ImVec2(p.x + sq, p.y + y_off + sq),
                                              nav_band_color(kLegend[i].category), 1.5f);
    ImGui::Dummy(ImVec2(sq, sq));
    ImGui::SameLine(0.0f, 3.0f);
    ImGui::TextDisabled("%s", kLegend[i].label);
  }
}

}  // namespace

void overview(const Document& document, UiState& state) {
  const BinaryImage& image = document.loaded.image;
  const AnalysisResult& analysis = document.analysis;

  components::heading("File");
  ImGui::TextWrapped("%s", image.path.c_str());
  ImGui::Spacing();
  ImGui::Text("Format      %s", image.format_detail.c_str());
  ImGui::Text("Architecture %s", architecture_name(image.architecture));
  ImGui::Text("Size        %s", components::format_size(image.file_size).c_str());
  ImGui::Text("Entry       %s", image.has_entry_point()
                                    ? components::format_address(image.entry_point).c_str()
                                    : "unavailable");
  ImGui::Text("Base        %s", components::format_address(image.image_base).c_str());
  ImGui::Text("SHA-256");
  ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.62f, 0.78f, 0.98f, 1.0f));
  ImGui::TextWrapped("%s", image.sha256.c_str());
  ImGui::PopStyleColor();

  ImGui::Spacing();
  components::heading("Status");
  const char* image_status = image.partial ? "Partial" : "Complete";
  components::badge(image_status, components::status_color(image_status));
  ImGui::SameLine();
  const char* analysis_status = analysis.partial ? "Partial" : "Complete";
  components::badge(analysis_status, components::status_color(analysis_status));

  ImGui::Spacing();
  components::heading("Analysis");
  ImGui::Text("Instructions %zu", analysis.instructions.size());
  ImGui::Text("Functions    %zu seeds", analysis.functions.size());
  ImGui::Text("Xrefs        %zu", analysis.xrefs.size());
  ImGui::Text("Strings      %zu", analysis.strings.size());

  ImGui::Spacing();
  components::heading("Debug information");
  ImGui::TextWrapped(
      "%s", document.debug_info_note.empty() ? "Not read" : document.debug_info_note.c_str());
  if (document.debug_info) {
    for (const std::string& producer : document.debug_info->producers) {
      ImGui::TextDisabled("%s", producer.c_str());
    }
    ImGui::TextDisabled("Imported names never replace your renames.");
  }

  ImGui::Spacing();
  components::heading("Selection");
  ImGui::Text("Address %s", components::format_address(state.selected_address).c_str());
  if (const Section* section = image.section_for_va(state.selected_address); section != nullptr) {
    ImGui::Text("Section %s", section->name.c_str());
  }
  draw_nav_band(document, state);
}

void sections(const Document& document, UiState& state) {
  const BinaryImage& image = document.loaded.image;
  components::search_field("##sectionfilter", state.section_filter, "Filter sections");

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##sections", 4, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 2.2f);
  ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthStretch, 1.2f);
  ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch, 0.8f);
  ImGui::TableSetupColumn("Perm", ImGuiTableColumnFlags_WidthStretch, 0.6f);
  ImGui::TableHeadersRow();

  for (const Section& section : image.sections) {
    if (!matches(section.name, state.section_filter)) {
      continue;
    }
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    const bool selected = state.selected_section == section.name &&
                          state.selected_address >= section.address &&
                          state.selected_address < section.address + section.virtual_size;
    if (ImGui::Selectable(section.name.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns)) {
      state.selected_section = section.name;
      state.selected_address = section.address;
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(components::format_address(section.address).c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(components::format_size(section.virtual_size).c_str());
    ImGui::TableSetColumnIndex(3);
    ImGui::TextUnformatted(
        permissions(section.readable, section.writable, section.executable).c_str());
  }
  ImGui::EndTable();
}

namespace {

const Function* function_containing(const Document& document, std::uint64_t address) {
  const Function* best = nullptr;
  for (const Function& function : document.analysis.functions) {
    if (function.address == address) {
      return &function;
    }
    if (function.has_extent && address >= function.address && address < function.end_address &&
        (best == nullptr || function.address > best->address)) {
      best = &function;
    }
  }
  return best;
}

std::string function_label(UiState& state, const Document& document, std::uint64_t address) {
  for (const Function& function : document.analysis.functions) {
    if (function.address == address) {
      return shown_function_name(state, function);
    }
  }
  return components::format_address(address);
}

/// After a function's Selectable: its raw symbol in a tooltip when the readable name differs.
void raw_name_tooltip(UiState& state, const Document& document, std::uint64_t address) {
  if (!ImGui::IsItemHovered()) {
    return;
  }
  for (const Function& function : document.analysis.functions) {
    if (function.address == address) {
      if (shown_function_name(state, function) != function.name) {
        ImGui::SetTooltip("%s", function.name.c_str());
      }
      return;
    }
  }
}

/// Callers and callees of the selected function, from the call graph.
void call_graph_panel(const Document& document, UiState& state) {
  const Function* function = function_containing(document, state.selected_address);
  if (function == nullptr) {
    ImGui::TextDisabled("Select a function to see its calls.");
    return;
  }
  const CallGraph& graph = document.analysis.call_graph;
  const auto callees = graph.callees_of(function->address);
  const auto callers = graph.callers_of(function->address);
  std::size_t indirect = 0;
  for (const auto& site : graph.unresolved) {
    indirect += site.caller == function->address ? 1 : 0;
  }
  const std::string shown = shown_function_name(state, *function);
  ImGui::TextDisabled("%s: calls %zu, called by %zu%s", shown.c_str(), callees.size(),
                      callers.size(),
                      indirect != 0 ? (", " + std::to_string(indirect) + " indirect").c_str() : "");
  if (ImGui::IsItemHovered() && shown != function->name) {
    ImGui::SetTooltip("%s", function->name.c_str());
  }
  if (ImGui::BeginChild("##calls", ImVec2(0.0f, 0.0f))) {
    if (ImGui::TreeNodeEx("Calls", ImGuiTreeNodeFlags_DefaultOpen)) {
      for (const CallGraphEdge& edge : callees) {
        ImGui::PushID(static_cast<int>(edge.site & 0x7fffffff));
        const std::string label = function_label(state, document, edge.callee) + "  (at " +
                                  components::format_address(edge.site) + ")";
        if (ImGui::Selectable(label.c_str())) {
          state.navigate_to(edge.callee, &document);
        }
        raw_name_tooltip(state, document, edge.callee);
        ImGui::PopID();
      }
      ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("Called by", ImGuiTreeNodeFlags_DefaultOpen)) {
      for (const CallGraphEdge& edge : callers) {
        ImGui::PushID(static_cast<int>(edge.site & 0x7fffffff));
        const std::string label = function_label(state, document, edge.caller) + "  (at " +
                                  components::format_address(edge.site) + ")";
        if (ImGui::Selectable(label.c_str())) {
          state.navigate_to(edge.site, &document);
        }
        raw_name_tooltip(state, document, edge.caller);
        ImGui::PopID();
      }
      ImGui::TreePop();
    }
  }
  ImGui::EndChild();
}

}  // namespace

std::string shown_function_name(UiState& state, const Function& function) {
  const std::string* renamed =
      state.annotations != nullptr ? state.annotations->rename_at(function.address) : nullptr;
  if (renamed != nullptr) {
    return *renamed;  // a user's name is shown as typed
  }
  return cached_readable_name(state.readable_names, function.name);
}

void functions(const Document& document, UiState& state) {
  components::search_field("##functionfilter", state.function_filter, "Filter functions");

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  // Leave room under the table for the selected function's calls.
  const float calls_height = ImGui::GetTextLineHeightWithSpacing() * 9.0f;
  const float table_height = std::max(ImGui::GetContentRegionAvail().y - calls_height, 80.0f);
  if (!ImGui::BeginTable("##functions", 4, flags, ImVec2(0.0f, table_height))) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthStretch, 0.9f);
  ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.8f);
  ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch, 0.65f);
  ImGui::TableSetupColumn("Blocks", ImGuiTableColumnFlags_WidthStretch, 0.75f);
  ImGui::TableHeadersRow();

  for (const Function& function : document.analysis.functions) {
    const std::string* renamed =
        state.annotations != nullptr ? state.annotations->rename_at(function.address) : nullptr;
    const std::string display = shown_function_name(state, function);
    if (!matches(display, state.function_filter) &&
        !matches(function.name, state.function_filter)) {
      continue;
    }
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    if (ImGui::Selectable(components::format_address(function.address).c_str(),
                          state.selected_address == function.address,
                          ImGuiSelectableFlags_SpanAllColumns)) {
      state.selected_address = function.address;
    }
    if (ImGui::BeginPopupContextItem("##functioncontext")) {
      if (ImGui::MenuItem("Rename…")) {
        state.annotation_kind = AnnotationKind::Rename;
        state.annotation_address = function.address;
        std::snprintf(state.annotation_buffer, sizeof(state.annotation_buffer), "%s",
                      (renamed != nullptr ? *renamed : function.name).c_str());
        state.annotation_modal_requested = true;
      }
      const std::string* comment =
          state.annotations != nullptr ? state.annotations->comment_at(function.address) : nullptr;
      if (ImGui::MenuItem(comment != nullptr ? "Edit comment…" : "Add comment…")) {
        state.annotation_kind = AnnotationKind::Comment;
        state.annotation_address = function.address;
        std::snprintf(state.annotation_buffer, sizeof(state.annotation_buffer), "%s",
                      comment != nullptr ? comment->c_str() : "");
        state.annotation_modal_requested = true;
      }
      ImGui::EndPopup();
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(display.c_str());
    const DebugFunction* debug =
        document.debug_info ? document.debug_info->function_at(function.address) : nullptr;
    if (debug == nullptr && display != function.name && ImGui::IsItemHovered()) {
      ImGui::SetTooltip("%s", function.name.c_str());
    } else if (debug != nullptr && ImGui::IsItemHovered()) {
      std::string tip = document.debug_info->prototype(*debug);
      if (!debug->file.empty()) {
        tip += "\n" + debug->file + ":" + std::to_string(debug->line);
      }
      tip += "\nfrom " + debug->provenance.label();
      ImGui::SetTooltip("%s", tip.c_str());
    }
    if (debug != nullptr && !function.from_symbol && renamed == nullptr) {
      ImGui::SameLine();
      components::badge("dwarf", components::status_color("Partial"));
    }
    if (renamed != nullptr) {
      ImGui::SameLine();
      components::badge("user", components::status_color("Success"));
    }
    if (function.exported) {
      ImGui::SameLine();
      components::badge("export", components::status_color("Success"));
    }
    if (function.estimated) {
      ImGui::SameLine();
      components::badge("~", components::status_color("Partial"));
      if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Extent is a lower bound: indirect branch, overlap or limit");
      }
    }
    ImGui::TableSetColumnIndex(2);
    if (function.has_extent) {
      ImGui::TextUnformatted(
          components::format_size(function.end_address - function.address).c_str());
    } else {
      ImGui::TextDisabled("unknown");
    }
    ImGui::TableSetColumnIndex(3);
    ImGui::Text("%u", function.block_count);
  }
  ImGui::EndTable();
  call_graph_panel(document, state);
}

void strings(const Document& document, UiState& state) {
  components::search_field("##stringfilter", state.string_filter, "Filter strings");

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##strings", 3, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthStretch, 1.1f);
  ImGui::TableSetupColumn("Encoding", ImGuiTableColumnFlags_WidthStretch, 0.7f);
  ImGui::TableSetupColumn("Text", ImGuiTableColumnFlags_WidthStretch, 3.0f);
  ImGui::TableHeadersRow();

  for (const StringLiteral& literal : document.analysis.strings) {
    if (!matches(literal.text, state.string_filter)) {
      continue;
    }
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    if (literal.mapped) {
      if (ImGui::Selectable(components::format_address(literal.address).c_str(),
                            state.selected_address == literal.address,
                            ImGuiSelectableFlags_SpanAllColumns)) {
        state.selected_address = literal.address;
      }
    } else {
      ImGui::TextDisabled("<unmapped>");
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::TextDisabled("%s", literal.encoding.c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(literal.text.c_str());
  }
  ImGui::EndTable();
}

namespace {

/// Functions sorted by entry address, built once per document, so the Xrefs window can find the
/// function containing an address without a scan per row (G10-T4).
struct FunctionIndex {
  const Document* document = nullptr;
  std::vector<const Function*> by_address;
};

const FunctionIndex& function_index(const Document& document) {
  static FunctionIndex index;
  if (index.document != &document) {
    index.document = &document;
    index.by_address.clear();
    for (const Function& function : document.analysis.functions) {
      index.by_address.push_back(&function);
    }
    std::sort(index.by_address.begin(), index.by_address.end(),
              [](const Function* a, const Function* b) { return a->address < b->address; });
  }
  return index;
}

/// The function that contains `address`, by the rule function_containing uses: the function
/// starting at it, or else the one with the largest start whose extent covers it.
const Function* containing_function(const Document& document, std::uint64_t address) {
  const std::vector<const Function*>& starts = function_index(document).by_address;
  auto it =
      std::upper_bound(starts.begin(), starts.end(), address,
                       [](std::uint64_t value, const Function* f) { return value < f->address; });
  while (it != starts.begin()) {
    --it;
    const Function* function = *it;
    if (function->address == address) {
      return function;
    }
    if (function->has_extent && address < function->end_address) {
      return function;
    }
  }
  return nullptr;
}

}  // namespace

const Function* function_containing_address(const Document& document, std::uint64_t address) {
  return containing_function(document, address);
}

void xrefs(const Document& document, UiState& state) {
  components::search_field("##xreffilter", state.xref_filter, "Filter by kind, source or target");

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##xrefs", 5, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("From", ImGuiTableColumnFlags_WidthStretch, 1.2f);
  ImGui::TableSetupColumn("In", ImGuiTableColumnFlags_WidthStretch, 1.8f);
  ImGui::TableSetupColumn("To", ImGuiTableColumnFlags_WidthStretch, 1.2f);
  ImGui::TableSetupColumn("Target", ImGuiTableColumnFlags_WidthStretch, 1.8f);
  ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableHeadersRow();

  // The function name a row shows, and the raw symbol as its tooltip when the two differ (G10-T4).
  const auto name_cell = [&](std::uint64_t address) {
    const Function* function = containing_function(document, address);
    if (function == nullptr) {
      ImGui::TextDisabled("-");
      return;
    }
    const std::string shown = shown_function_name(state, *function);
    ImGui::TextUnformatted(shown.c_str());
    if (ImGui::IsItemHovered() && shown != function->name) {
      ImGui::SetTooltip("%s", function->name.c_str());
    }
  };

  for (const Xref& xref : document.analysis.xrefs) {
    const std::string from = components::format_address(xref.from);
    const std::string to = components::format_address(xref.to);
    const std::string kind = xref_kind_name(xref.kind);
    if (!matches(from + to + kind, state.xref_filter)) {
      continue;
    }
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    if (ImGui::Selectable(from.c_str(), state.selected_address == xref.from,
                          ImGuiSelectableFlags_SpanAllColumns)) {
      state.selected_address = xref.from;
    }
    ImGui::TableSetColumnIndex(1);
    name_cell(xref.from);
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(to.c_str());
    ImGui::TableSetColumnIndex(3);
    name_cell(xref.to);
    ImGui::TableSetColumnIndex(4);
    ImGui::TextDisabled("%s", kind.c_str());
  }
  ImGui::EndTable();
}

void bookmarks(const Document& document, UiState& state) {
  if (state.annotations == nullptr || state.annotations->bookmarks.empty()) {
    ImGui::TextDisabled(
        "No bookmarks set. Right-click an instruction or use Edit -> Toggle Bookmark to set one.");
    return;
  }

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##bookmarks", 3, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableSetupColumn("Label / Note", ImGuiTableColumnFlags_WidthStretch, 2.5f);
  ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthStretch, 0.8f);
  ImGui::TableHeadersRow();

  std::vector<std::pair<std::uint64_t, std::string>> sorted_bookmarks(
      state.annotations->bookmarks.begin(), state.annotations->bookmarks.end());
  std::sort(sorted_bookmarks.begin(), sorted_bookmarks.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });

  for (const auto& [address, note] : sorted_bookmarks) {
    const std::string addr_str = components::format_address(address);
    const bool selected = state.selected_address == address;

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    if (ImGui::Selectable(addr_str.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns)) {
      state.navigate_to(address, &document);
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(note.c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::PushID(static_cast<int>(address));
    if (ImGui::SmallButton("Remove")) {
      state.annotation_kind = AnnotationKind::Bookmark;
      state.annotation_address = address;
      state.annotation_buffer[0] = '\0';
      state.annotation_modal_requested = true;
    }
    ImGui::PopID();
  }
  ImGui::EndTable();
}

namespace {

/// The text of a string's bytes for the Data view: printable characters as they are, and the rest
/// escaped, at most 48 characters. `count` includes the terminator, which is not shown.
std::string string_preview(const Document& document, std::uint64_t address, std::uint64_t count) {
  const std::optional<FileLocation> location = file_location_of(document.loaded.image, address);
  const std::span<const std::byte> file = document.loaded.data.span();
  if (!location || location->offset >= file.size() || count == 0) {
    return "";
  }
  std::string out;
  const std::uint64_t end =
      std::min<std::uint64_t>({count - 1, location->remaining, file.size() - location->offset});
  for (std::uint64_t i = 0; i < end && out.size() < 48; ++i) {
    const unsigned char c = std::to_integer<unsigned char>(file[location->offset + i]);
    if (c >= 0x20 && c < 0x7f && c != '"' && c != '\\') {
      out += static_cast<char>(c);
    } else {
      char escaped[8];
      std::snprintf(escaped, sizeof(escaped), "\\x%02x", static_cast<unsigned>(c));
      out += escaped;
    }
  }
  return out;
}

/// What a data range's text says, in words: the array's shape, the string and its preview, or the
/// undefined bytes (element size 0).
/// The text of a UTF-16LE string for the Data view: each code unit below 0x80 that is printable is
/// shown as it is, and every other unit as \uXXXX, at most 48 characters. `bytes` includes the
/// terminator unit, which is not shown.
std::string string16_preview(const Document& document, std::uint64_t address, std::uint64_t bytes) {
  const std::optional<FileLocation> location = file_location_of(document.loaded.image, address);
  const std::span<const std::byte> file = document.loaded.data.span();
  if (!location || location->offset >= file.size() || bytes < 2) {
    return "";
  }
  const std::uint64_t limit =
      std::min<std::uint64_t>({bytes - 2, location->remaining, file.size() - location->offset});
  std::string out;
  for (std::uint64_t i = 0; i + 2 <= limit && out.size() < 48; i += 2) {
    const unsigned unit = std::to_integer<unsigned>(file[location->offset + i]) |
                          (std::to_integer<unsigned>(file[location->offset + i + 1]) << 8);
    if (unit >= 0x20 && unit < 0x7f && unit != '"' && unit != '\\') {
      out += static_cast<char>(unit);
    } else {
      char escaped[8];
      std::snprintf(escaped, sizeof(escaped), "\\u%04x", unit);
      out += escaped;
    }
  }
  return out;
}

}  // namespace

std::string describe_data_range(const Document& document, std::uint64_t address,
                                const std::string& text) {
  std::uint64_t element_size = 0;
  std::uint64_t count = 0;
  StringEncoding encoding = StringEncoding::None;
  if (!parse_data_extent(text, element_size, count, encoding)) {
    return "invalid: " + text;
  }
  if (encoding == StringEncoding::Bytes) {
    return "string, " + std::to_string(count) + " bytes: \"" +
           string_preview(document, address, count) + "\"";
  }
  if (encoding == StringEncoding::Utf16Le) {
    const std::uint64_t bytes = count * element_size;
    return "UTF-16 string, " + std::to_string(bytes) + " bytes: \"" +
           string16_preview(document, address, bytes) + "\"";
  }
  if (element_size == 0) {
    return "undefined, " + std::to_string(count) + " bytes";
  }
  if (element_size == 1) {
    return "bytes, " + std::to_string(count);
  }
  return "array, " + std::to_string(count) + " elements of " + std::to_string(element_size) +
         " bytes";
}

std::string data_bytes_preview(const Document& document, std::uint64_t address,
                               const std::string& text, bool& unmapped) {
  unmapped = false;
  std::uint64_t element_size = 0;
  std::uint64_t count = 0;
  StringEncoding encoding = StringEncoding::None;
  if (!parse_data_extent(text, element_size, count, encoding)) {
    return "";
  }
  const std::optional<FileLocation> location = file_location_of(document.loaded.image, address);
  const std::span<const std::byte> file = document.loaded.data.span();
  if (!location || location->offset >= file.size()) {
    unmapped = true;
    return "(unmapped)";
  }
  const std::uint64_t stride = element_size == 0 ? 1 : element_size;
  const std::uint64_t total_bytes = count > std::numeric_limits<std::uint64_t>::max() / stride
                                        ? std::numeric_limits<std::uint64_t>::max()
                                        : count * stride;
  constexpr std::uint64_t kMaxPreviewBytes = 16;
  const std::uint64_t available = std::min(location->remaining, file.size() - location->offset);
  const std::uint64_t shown = std::min({total_bytes, kMaxPreviewBytes, available});
  std::string out;
  out.reserve(static_cast<std::size_t>(shown) * 3 + 4);
  for (std::uint64_t i = 0; i < shown; ++i) {
    if (i != 0) {
      out.push_back(' ');
    }
    char byte[4];
    std::snprintf(byte, sizeof(byte), "%02x",
                  std::to_integer<unsigned>(file[location->offset + i]));
    out += byte;
  }
  if (shown < total_bytes) {
    out += " ...";
  }
  return out;
}

void data_ranges(const Document& document, UiState& state) {
  if (state.annotations == nullptr || state.annotations->data_ranges.empty()) {
    ImGui::TextDisabled(
        "No data defined. D makes a byte, A a string at the selected address, and Shift+D an "
        "array (<size>:<count>).");
    return;
  }
  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##data", 3, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableSetupColumn("Definition", ImGuiTableColumnFlags_WidthStretch, 2.5f);
  ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthStretch, 0.9f);
  ImGui::TableHeadersRow();

  std::vector<std::pair<std::uint64_t, std::string>> sorted(state.annotations->data_ranges.begin(),
                                                            state.annotations->data_ranges.end());
  std::sort(sorted.begin(), sorted.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });
  for (const auto& [address, text] : sorted) {
    const std::string addr_str = components::format_address(address);
    const bool selected = state.selected_address == address;
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    if (ImGui::Selectable(addr_str.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns)) {
      state.navigate_to(address, &document);
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(describe_data_range(document, address, text).c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::PushID(static_cast<int>(address));
    if (ImGui::SmallButton("Edit")) {
      state.annotation_kind = AnnotationKind::DataRange;
      state.annotation_address = address;
      std::snprintf(state.annotation_buffer, sizeof(state.annotation_buffer), "%s", text.c_str());
      state.annotation_modal_requested = true;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Remove")) {
      state.annotation_kind = AnnotationKind::DataRange;
      state.annotation_address = address;
      state.annotation_buffer[0] = '\0';
      state.annotation_modal_requested = true;
    }
    ImGui::PopID();
  }
  ImGui::EndTable();
}

void classes(const Document& document, UiState& state) {
  components::search_field("##classfilter", state.class_filter, "Filter classes");
  if (!document.rtti) {
    ImGui::TextWrapped("%s", document.rtti_note.empty() ? "No RTTI was read for this image."
                                                        : document.rtti_note.c_str());
    return;
  }
  const RttiInfo& info = *document.rtti;
  ImGui::TextDisabled("%s", document.rtti_note.c_str());

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##classes", 5, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthStretch, 2.4f);
  ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthStretch, 0.9f);
  ImGui::TableSetupColumn("Bases", ImGuiTableColumnFlags_WidthStretch, 2.0f);
  ImGui::TableSetupColumn("Vtable", ImGuiTableColumnFlags_WidthStretch, 1.1f);
  ImGui::TableSetupColumn("Slots", ImGuiTableColumnFlags_WidthStretch, 0.6f);
  ImGui::TableHeadersRow();

  for (const RttiClass& cls : info.classes) {
    if (!matches(cls.name, state.class_filter)) {
      continue;
    }
    const std::uint64_t address =
        cls.vtable_address != 0 ? cls.vtable_address : cls.typeinfo_address;
    std::string bases;
    for (const std::uint64_t base : rtti_direct_bases(cls)) {
      const RttiClass* found = find_rtti_class(info, base);
      if (!bases.empty()) {
        bases += ", ";
      }
      bases += found != nullptr ? found->name : components::format_address(base);
    }
    std::size_t slots = cls.groups.empty() ? 0 : cls.groups.front().slots.size();

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    const std::string label = cls.name + "##" + std::to_string(cls.typeinfo_address);
    if (ImGui::Selectable(label.c_str(), state.selected_address == address,
                          ImGuiSelectableFlags_SpanAllColumns)) {
      state.navigate_to(address, &document);
    }
    if (ImGui::IsItemHovered() && !cls.typeinfo_symbol.empty()) {
      ImGui::SetTooltip("%s", cls.typeinfo_symbol.c_str());
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(rtti_kind_name(cls.kind));
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(bases.empty() ? "-" : bases.c_str());
    ImGui::TableSetColumnIndex(3);
    if (cls.vtable_address != 0) {
      ImGui::TextUnformatted(components::format_address(cls.vtable_address).c_str());
    } else {
      ImGui::TextDisabled("-");
    }
    ImGui::TableSetColumnIndex(4);
    ImGui::Text("%zu", slots);
  }
  ImGui::EndTable();
}

void diagnostics(const Document& document, UiState& state) {
  (void)state;
  const auto& diagnostics = document.analysis.diagnostics;
  const auto& image_diagnostics = document.loaded.image.diagnostics;
  if (diagnostics.empty() && image_diagnostics.empty()) {
    ImGui::TextWrapped("No diagnostics. Nothing was silently dropped.");
    return;
  }

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##diagnostics", 3, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthStretch, 0.7f);
  ImGui::TableSetupColumn("Code", ImGuiTableColumnFlags_WidthStretch, 1.6f);
  ImGui::TableSetupColumn("Message", ImGuiTableColumnFlags_WidthStretch, 3.0f);
  ImGui::TableHeadersRow();

  auto row = [](const Diagnostic& diagnostic) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color(status_name(diagnostic.status)));
    ImGui::TextUnformatted(status_name(diagnostic.status));
    ImGui::PopStyleColor();
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(diagnostic.code.c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextWrapped("%s", diagnostic.message.c_str());
  };

  for (const Diagnostic& diagnostic : image_diagnostics) {
    row(diagnostic);
  }
  for (const Diagnostic& diagnostic : diagnostics) {
    row(diagnostic);
  }
  ImGui::EndTable();
}

std::string type_summary(const TypeTable& table, const TypeDefinition& type) {
  std::string out = std::string(type_kind_name(type.kind)) + " " +
                    (type.name.empty() ? std::string("<unnamed>") : type.name) + " (" +
                    type_provenance_name(type.provenance) + ")";
  const std::string declaration = c_declaration(table, type.id, "");
  out += "; declaration: " + (declaration.empty() ? std::string("?") : declaration);
  if (type.kind == TypeKind::Function) {
    out += "; size: n/a (function)";
  } else if (const auto size = table.size_of(type.id); !size) {
    out += "; size: n/a (" + size.diagnostic().code + ")";
  } else {
    out += "; size " + std::to_string(size.value());
    if (const auto alignment = table.alignment_of(type.id); alignment) {
      out += ", alignment " + std::to_string(alignment.value());
    }
  }
  if (!type.fields.empty()) {
    out += "; " + std::to_string(type.fields.size()) + " fields";
  }
  if (!type.enumerators.empty()) {
    out += "; " + std::to_string(type.enumerators.size()) + " enumerators";
  }
  return out;
}

std::string type_definition_text(const TypeTable& table, const TypeDefinition& type) {
  auto append_fields = [&table, &type](std::string& out) {
    for (const TypeField& field : type.fields) {
      const std::string member = field.padding ? std::string() : field.name;
      out += "  " + c_declaration(table, field.type, member);
      if (field.bit_size != 0) {
        out += " : " + std::to_string(static_cast<unsigned>(field.bit_size));
      } else if (field.padding) {
        out += " : 0";
      }
      out += ";\n";
    }
  };
  switch (type.kind) {
    case TypeKind::Struct:
    case TypeKind::Union: {
      const char* keyword = type.kind == TypeKind::Struct ? "struct" : "union";
      if (!type.complete) {
        return std::string(keyword) + (type.name.empty() ? "" : " " + type.name) + ";";
      }
      std::string out;
      if (type.typedef_named && !type.name.empty()) {
        out = std::string("typedef ") + keyword + " {\n";
        append_fields(out);
        out += "} " + type.name + ";";
        return out;
      }
      out = std::string(keyword) + (type.name.empty() ? "" : " " + type.name) + " {\n";
      append_fields(out);
      out += "};";
      return out;
    }
    case TypeKind::Enum: {
      std::string out;
      if (type.typedef_named && !type.name.empty()) {
        out = "typedef enum {\n";
      } else {
        out = "enum" + (type.name.empty() ? "" : " " + type.name) + " {\n";
      }
      for (const TypeEnumerator& enumerator : type.enumerators) {
        out += "  " + enumerator.name + " = " + std::to_string(enumerator.value) + ",\n";
      }
      out += type.typedef_named && !type.name.empty() ? "} " + type.name + ";" : "};";
      return out;
    }
    case TypeKind::Typedef:
      return "typedef " + c_declaration(table, type.target, type.name) + ";";
    case TypeKind::Function:
      return c_declaration(table, type.id, type.name) + ";";
    default:
      return c_declaration(table, type.id, "") + ";";
  }
}

std::vector<TypeDefinition> type_listing(const TypeTable& table, const std::string& filter) {
  std::vector<TypeDefinition> shown;
  for (const TypeDefinition& type : table.list()) {
    // An unnamed type is listed by its declaration, so it can be filtered and chosen too.
    const std::string label = type.name.empty() ? c_declaration(table, type.id, "") : type.name;
    if (matches(label, filter)) {
      shown.push_back(type);
    }
  }
  return shown;
}

void types(const Document& document, UiState& state) {
  components::search_field("##typefilter", state.type_filter, "Filter types");
  if (!document.types) {
    ImGui::TextWrapped(
        "No type store in this document. Open a project to see the types it holds; the "
        "Decompiler's Type Local command still types a local from a declaration snippet.");
    return;
  }
  const TypeTable& table = *document.types;

  const std::vector<TypeDefinition> shown = type_listing(table, state.type_filter);

  // Keep the selection on a listed type: the first one when it is gone or was never set.
  if (!shown.empty()) {
    const bool listed = std::any_of(shown.begin(), shown.end(), [&state](const TypeDefinition& t) {
      return t.id == state.selected_type;
    });
    if (!listed) {
      state.selected_type = shown.front().id;
    }
  } else {
    state.selected_type = TypeId{};
  }

  // Up and Down move the selection while the window has focus and no field is typing (the
  // search box keeps the arrow keys when it has them).
  if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
      !ImGui::GetIO().WantTextInput && !shown.empty()) {
    auto position = std::find_if(shown.begin(), shown.end(), [&state](const TypeDefinition& t) {
      return t.id == state.selected_type;
    });
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow) && position + 1 != shown.end()) {
      state.selected_type = (position + 1)->id;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && position != shown.begin()) {
      state.selected_type = (position - 1)->id;
    }
  }

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (ImGui::BeginTable("##types", 3, flags, ImVec2(0.0f, 180.0f))) {
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 2.2f);
    ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthStretch, 0.9f);
    ImGui::TableSetupColumn("Provenance", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableHeadersRow();
    for (const TypeDefinition& type : shown) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      // The id is the identity: names may repeat, and an unnamed type has none.
      const std::string id_text = std::to_string(type.id.value());
      ImGui::PushID(id_text.c_str());
      const std::string label = type.name.empty() ? c_declaration(table, type.id, "") : type.name;
      if (ImGui::Selectable(label.c_str(), type.id == state.selected_type,
                            ImGuiSelectableFlags_SpanAllColumns)) {
        state.selected_type = type.id;
      }
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(type_kind_name(type.kind));
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(type_provenance_name(type.provenance));
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
  ImGui::TextDisabled("%zu of %zu types%s", shown.size(), table.size(),
                      state.type_filter.empty() ? "" : " (filtered)");

  const TypeDefinition* selected = table.find(state.selected_type);
  if (selected != nullptr) {
    ImGui::Separator();
    ImGui::TextWrapped("%s", type_summary(table, *selected).c_str());
    if (!selected->fields.empty()) {
      const ImGuiTableFlags field_flags = ImGuiTableFlags_SizingStretchProp |
                                          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                          ImGuiTableFlags_ScrollY;
      if (ImGui::BeginTable("##typefields", 4, field_flags, ImVec2(0.0f, 120.0f))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Member", ImGuiTableColumnFlags_WidthStretch, 1.4f);
        ImGui::TableSetupColumn("Offset", ImGuiTableColumnFlags_WidthStretch, 0.8f);
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("Bits", ImGuiTableColumnFlags_WidthStretch, 0.7f);
        ImGui::TableHeadersRow();
        for (const TypeField& field : selected->fields) {
          ImGui::TableNextRow();
          ImGui::TableSetColumnIndex(0);
          ImGui::TextUnformatted(field.name.empty() ? "<anonymous>" : field.name.c_str());
          ImGui::TableSetColumnIndex(1);
          ImGui::Text("+%llu", static_cast<unsigned long long>(field.offset));
          ImGui::TableSetColumnIndex(2);
          ImGui::TextUnformatted(c_declaration(table, field.type, "").c_str());
          ImGui::TableSetColumnIndex(3);
          if (field.bit_size != 0) {
            ImGui::Text("%u:%u", static_cast<unsigned>(field.bit_offset),
                        static_cast<unsigned>(field.bit_size));
          } else {
            ImGui::TextDisabled("-");
          }
        }
        ImGui::EndTable();
      }
    }
    for (const TypeEnumerator& enumerator : selected->enumerators) {
      ImGui::Text("%s = %lld", enumerator.name.c_str(), static_cast<long long>(enumerator.value));
    }
  }

  // Type-store edits (G05-T4): add, edit or remove user-defined types in the project snapshot.
  if (components::toolbar_button("Add type...", "Add C declarations to the project type store")) {
    state.request_add_type();
  }
  ImGui::SameLine();
  const bool can_modify_type = selected != nullptr && selected->provenance == TypeProvenance::User;
  if (!can_modify_type) {
    ImGui::BeginDisabled();
  }
  if (components::toolbar_button("Edit type...", "Replace the selected user-defined type") &&
      can_modify_type) {
    state.request_edit_type(selected->id, type_definition_text(table, *selected));
  }
  ImGui::SameLine();
  if (components::toolbar_button("Remove type", "Remove the selected unused user-defined type") &&
      can_modify_type) {
    state.type_remove_target = selected->id;
    state.type_remove_requested = true;
  }
  if (!can_modify_type) {
    ImGui::EndDisabled();
  }
  if (selected != nullptr && selected->provenance != TypeProvenance::User) {
    ImGui::SameLine();
    ImGui::TextDisabled("(read-only: %s)", type_provenance_name(selected->provenance));
  }
  if (!state.type_panel_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
    ImGui::TextWrapped("%s", state.type_panel_error.c_str());
    ImGui::PopStyleColor();
  }

  // "Set type..." types the local the Decompiler's rename gesture would act on, with the type
  // the panel selected. The modal is the same editor as the palette's Type Local command.
  const LocalEntry* target = state.local_to_rename();
  const bool can_set = selected != nullptr && target != nullptr;
  if (!can_set) {
    ImGui::BeginDisabled();
  }
  if (ImGui::Button("Set type...") && can_set) {
    const std::string text =
        selected->name.empty() ? c_declaration(table, selected->id, "") : selected->name;
    state.request_local_type(state.pseudocode_address, target->variable, text, selected->id);
  }
  if (!can_set) {
    ImGui::EndDisabled();
  }
  ImGui::SameLine();
  if (target == nullptr) {
    ImGui::TextDisabled("Select a local in the Decompiler first.");
  } else {
    ImGui::TextDisabled("for %s of %s", target->variable.c_str(),
                        components::format_address(state.pseudocode_address).c_str());
  }
}

}  // namespace donkey::ui::views
