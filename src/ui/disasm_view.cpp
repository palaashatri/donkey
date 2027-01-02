#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "components.h"
#include "views.h"

namespace donkey::ui::views {
namespace {

struct DisasmDataRow {
  std::uint64_t address = 0;
  std::string raw_text;
  std::string bytes_preview;
  std::string summary;
  std::string badge_label;
  bool is_undefined = false;
  bool is_string = false;
  bool unmapped = false;
};

struct DisasmRow {
  std::uint64_t address = 0;
  std::uint32_t index = 0;
  bool is_data = false;
};

struct DisassemblyCache {
  const Document* document = nullptr;
  std::weak_ptr<const Annotations> annotations_owner;
  std::string filter;
  std::uint64_t max_address = 0;
  std::vector<std::uint32_t> indices;
  std::vector<DisasmDataRow> data_rows;
  /// Merged sorted rows when `data_rows` is non-empty; empty otherwise so instruction-only views
  /// (including 1M-row virtualization) keep the 4-byte-per-row footprint.
  std::vector<DisasmRow> rows;
  /// Functions by entry address, for the readable names of call targets (G10-T4).
  std::unordered_map<std::uint64_t, const Function*> functions_at;
};

bool contains_lower(std::string_view haystack, std::string_view needle) {
  if (needle.empty()) {
    return true;
  }
  auto lower = [](char ch) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  };
  std::size_t matched = 0;
  for (const char ch : haystack) {
    if (lower(ch) == lower(needle[matched])) {
      ++matched;
      if (matched == needle.size()) {
        return true;
      }
    }
  }
  return false;
}

void rebuild(const Document& document, const UiState& state, DisassemblyCache& cache) {
  cache.document = &document;
  cache.annotations_owner = state.annotations_owner;
  cache.filter = state.disassembly_filter;
  cache.max_address = 0;
  cache.indices.clear();
  cache.data_rows.clear();
  cache.rows.clear();
  cache.functions_at.clear();
  for (const Function& function : document.analysis.functions) {
    cache.functions_at.emplace(function.address, &function);
  }
  const auto& instructions = document.analysis.instructions;
  cache.indices.reserve(instructions.size());
  char address[32];
  for (std::uint32_t i = 0; i < instructions.size(); ++i) {
    cache.max_address = std::max(cache.max_address, instructions[i].address);
    if (!cache.filter.empty()) {
      std::snprintf(address, sizeof(address), "%llx",
                    static_cast<unsigned long long>(instructions[i].address));
      const bool address_match = contains_lower(address, cache.filter) ||
                                 contains_lower(instructions[i].mnemonic, cache.filter) ||
                                 contains_lower(instructions[i].operands, cache.filter);
      if (!address_match) {
        continue;
      }
    }
    cache.indices.push_back(i);
  }

  if (state.annotations == nullptr || state.annotations->data_ranges.empty()) {
    return;
  }

  std::vector<std::pair<std::uint64_t, std::string>> sorted(state.annotations->data_ranges.begin(),
                                                            state.annotations->data_ranges.end());
  std::sort(sorted.begin(), sorted.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });
  cache.data_rows.reserve(sorted.size());
  for (const auto& [addr, raw_text] : sorted) {
    cache.max_address = std::max(cache.max_address, addr);
    std::uint64_t element_size = 0;
    std::uint64_t count = 0;
    StringEncoding encoding = StringEncoding::None;
    const bool valid = parse_data_extent(raw_text, element_size, count, encoding);
    DisasmDataRow row;
    row.address = addr;
    row.raw_text = raw_text;
    row.summary = describe_data_range(document, addr, raw_text);
    row.bytes_preview = data_bytes_preview(document, addr, raw_text, row.unmapped);
    row.is_undefined = valid && encoding == StringEncoding::None && element_size == 0;
    row.is_string = encoding == StringEncoding::Bytes || encoding == StringEncoding::Utf16Le;
    if (!valid) {
      row.badge_label = "BAD";
    } else if (encoding == StringEncoding::Utf16Le) {
      row.badge_label = "STR16";
    } else if (encoding == StringEncoding::Bytes) {
      row.badge_label = "STR";
    } else if (element_size == 0) {
      row.badge_label = "UNDEF";
    } else {
      row.badge_label = "DATA";
    }
    if (!cache.filter.empty()) {
      std::snprintf(address, sizeof(address), "%llx", static_cast<unsigned long long>(addr));
      const bool matched =
          contains_lower(address, cache.filter) || contains_lower(row.summary, cache.filter) ||
          contains_lower(row.badge_label, cache.filter) || contains_lower(raw_text, cache.filter);
      if (!matched) {
        continue;
      }
    }
    cache.data_rows.push_back(std::move(row));
  }

  if (cache.data_rows.empty()) {
    return;
  }
  cache.rows.reserve(cache.indices.size() + cache.data_rows.size());
  std::size_t ii = 0;
  std::size_t di = 0;
  while (ii < cache.indices.size() && di < cache.data_rows.size()) {
    const std::uint64_t inst_addr = instructions[cache.indices[ii]].address;
    const std::uint64_t data_addr = cache.data_rows[di].address;
    if (data_addr <= inst_addr) {
      cache.rows.push_back(DisasmRow{data_addr, static_cast<std::uint32_t>(di), true});
      ++di;
    } else {
      cache.rows.push_back(DisasmRow{inst_addr, cache.indices[ii], false});
      ++ii;
    }
  }
  while (ii < cache.indices.size()) {
    const std::uint32_t idx = cache.indices[ii++];
    cache.rows.push_back(DisasmRow{instructions[idx].address, idx, false});
  }
  while (di < cache.data_rows.size()) {
    const std::uint64_t data_addr = cache.data_rows[di].address;
    cache.rows.push_back(DisasmRow{data_addr, static_cast<std::uint32_t>(di), true});
    ++di;
  }
}

void draw_data_row(const Document& document, UiState& state, const DisasmDataRow& data_row,
                   float row_height) {
  const bool selected = state.selected_address == data_row.address;
  ImGui::TableNextRow(ImGuiTableRowFlags_None, row_height);
  ImGui::TableSetColumnIndex(0);
  const bool bookmarked =
      state.annotations != nullptr && state.annotations->has_bookmark(data_row.address);
  const std::string address =
      (bookmarked ? "[*] " : "") + components::format_address(data_row.address);
  if (ImGui::Selectable(address.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns)) {
    state.navigate_to(data_row.address, &document);
    state.followed(SynchronisedView::Disassembly) = data_row.address;
  }
  if (ImGui::BeginPopupContextItem("##disasm_data_context")) {
    if (ImGui::MenuItem("Edit data…")) {
      state.request_annotation(AnnotationKind::DataRange, data_row.address, data_row.raw_text);
    }
    if (ImGui::MenuItem("Remove data")) {
      state.request_annotation(AnnotationKind::DataRange, data_row.address, "");
    }
    ImGui::Separator();
    if (ImGui::MenuItem(bookmarked ? "Remove bookmark" : "Add bookmark")) {
      state.request_annotation(AnnotationKind::Bookmark, data_row.address,
                               bookmarked ? "" : "Bookmark");
    }
    const std::string* comment =
        state.annotations != nullptr ? state.annotations->comment_at(data_row.address) : nullptr;
    if (ImGui::MenuItem(comment != nullptr ? "Edit comment…" : "Add comment…")) {
      state.request_annotation(AnnotationKind::Comment, data_row.address,
                               comment != nullptr ? *comment : "");
    }
    ImGui::EndPopup();
  }

  ImGui::TableSetColumnIndex(1);
  ImGui::TextDisabled("%s", data_row.bytes_preview.c_str());

  ImGui::TableSetColumnIndex(2);
  const char* status_key = data_row.is_undefined ? "Unsupported"
                           : data_row.is_string  ? "Complete"
                                                 : "Partial";
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0.0f));
  components::badge(data_row.badge_label, components::status_color(status_key));
  ImGui::PopStyleVar();
  ImGui::SameLine();
  ImGui::TextUnformatted(data_row.summary.c_str());

  ImGui::TableSetColumnIndex(3);
  if (data_row.unmapped) {
    ImGui::TextDisabled("(unmapped)");
  }

  ImGui::TableSetColumnIndex(4);
  if (state.annotations != nullptr) {
    if (const std::string* comment = state.annotations->comment_at(data_row.address)) {
      ImGui::TextColored(components::status_color("Partial"), "%s", comment->c_str());
    }
  }
}

DisassemblyCache& disassembly_cache() {
  static DisassemblyCache cache;
  return cache;
}

void ensure_cache(const Document& document, const UiState& state, DisassemblyCache& cache) {
  const bool annotations_changed = cache.annotations_owner.lock().get() != state.annotations;
  if (cache.document != &document || cache.filter != state.disassembly_filter ||
      annotations_changed) {
    rebuild(document, state, cache);
  }
}

}  // namespace

bool disasm_data_row_summary(const Document& document, const UiState& state, std::uint64_t address,
                             std::string& summary) {
  DisassemblyCache& cache = disassembly_cache();
  ensure_cache(document, state, cache);
  const auto it = std::lower_bound(
      cache.data_rows.begin(), cache.data_rows.end(), address,
      [](const DisasmDataRow& row, std::uint64_t addr) { return row.address < addr; });
  if (it == cache.data_rows.end() || it->address != address) {
    return false;
  }
  summary = it->summary;
  return true;
}

void disassembly(const Document& document, UiState& state) {
  DisassemblyCache& cache = disassembly_cache();
  ensure_cache(document, state, cache);

  const auto& instructions = document.analysis.instructions;
  ImGui::SetNextItemWidth(-1.0f);
  char filter[128];
  std::snprintf(filter, sizeof(filter), "%s", state.disassembly_filter.c_str());
  if (ImGui::InputTextWithHint("##disasmfilter", "Filter by address, mnemonic or data", filter,
                               sizeof(filter))) {
    state.disassembly_filter = filter;
    rebuild(document, state, cache);
  }

  if (cache.data_rows.empty()) {
    ImGui::TextDisabled("%zu of %zu instructions", cache.indices.size(), instructions.size());
  } else {
    ImGui::TextDisabled("%zu of %zu instructions, %zu data range(s)", cache.indices.size(),
                        instructions.size(), cache.data_rows.size());
  }

  // Measure the height remaining below the filter input and row-count text before entering the
  // scrollable table child window.
  const float table_avail_height = std::max(0.0f, ImGui::GetContentRegionAvail().y);
  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##disasm", 5, flags)) {
    state.disasm_visible_rows = 0;
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  const std::string max_addr_sample = "[*] " + components::format_address(std::max<std::uint64_t>(
                                                   cache.max_address, 0xffffffffULL));
  ImGui::TableSetupColumn(
      "Address", ImGuiTableColumnFlags_WidthFixed,
      ImGui::CalcTextSize(max_addr_sample.c_str()).x + ImGui::GetStyle().CellPadding.x * 2.0f);
  ImGui::TableSetupColumn("Bytes", ImGuiTableColumnFlags_WidthStretch, 0.85f);
  ImGui::TableSetupColumn("Instruction", ImGuiTableColumnFlags_WidthStretch, 3.1f);
  ImGui::TableSetupColumn("Target", ImGuiTableColumnFlags_WidthStretch, 1.15f);
  ImGui::TableSetupColumn("Comment", ImGuiTableColumnFlags_WidthStretch, 1.1f);
  ImGui::TableHeadersRow();

  const bool has_data = !cache.data_rows.empty();
  const std::size_t total_rows = has_data ? cache.rows.size() : cache.indices.size();

  // When the selection changes elsewhere (Go to, Functions, Xrefs, Data, history),
  // bring its row into view; clicks inside this table do not jump.
  const float row_height = ImGui::GetTextLineHeightWithSpacing();
  const float cell_pad_y = ImGui::GetStyle().CellPadding.y * 2.0f;
  const float header_height = ImGui::GetTextLineHeight() + cell_pad_y + 1.0f;
  const float table_height = std::min(table_avail_height, ImGui::GetWindowHeight());
  const float body_height = std::max(0.0f, table_height - header_height);
  float measured_row_step = 0.0f;
  int prev_measured_row = -1;
  float prev_row_y = 0.0f;
  if (state.follow_selection &&
      state.selected_address != state.followed(SynchronisedView::Disassembly)) {
    std::size_t found_row = total_rows;
    if (has_data) {
      const auto it = std::lower_bound(
          cache.rows.begin(), cache.rows.end(), state.selected_address,
          [](const DisasmRow& row, std::uint64_t addr) { return row.address < addr; });
      if (it != cache.rows.end()) {
        found_row = static_cast<std::size_t>(it - cache.rows.begin());
      }
    } else {
      const auto it =
          std::lower_bound(cache.indices.begin(), cache.indices.end(), state.selected_address,
                           [&](std::uint32_t index, std::uint64_t addr) {
                             return instructions[index].address < addr;
                           });
      if (it != cache.indices.end()) {
        found_row = static_cast<std::size_t>(it - cache.indices.begin());
      }
    }
    if (found_row < total_rows) {
      state.followed(SynchronisedView::Disassembly) = state.selected_address;
      const float row = static_cast<float>(found_row);
      const float top = ImGui::GetScrollY();
      const float visible = ImGui::GetWindowHeight() - 2.0f * row_height;
      if (row * row_height < top || row * row_height > top + visible) {
        ImGui::SetScrollY(std::max(0.0f, row * row_height - visible / 3.0f));
      }
    }
  }

  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(total_rows), row_height);
  while (clipper.Step()) {
    for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
      ImGui::PushID(row);
      if (has_data) {
        const DisasmRow& entry = cache.rows[static_cast<std::size_t>(row)];
        if (entry.is_data) {
          draw_data_row(document, state, cache.data_rows[entry.index], row_height);
          ImGui::PopID();
          continue;
        }
      }
      const std::uint32_t inst_index = has_data ? cache.rows[static_cast<std::size_t>(row)].index
                                                : cache.indices[static_cast<std::size_t>(row)];
      const Instruction& instruction = instructions[inst_index];
      const bool selected = state.selected_address == instruction.address;

      ImGui::TableNextRow(ImGuiTableRowFlags_None, row_height);
      ImGui::TableSetColumnIndex(0);
      const float row_y = ImGui::GetCursorScreenPos().y;
      if (measured_row_step <= 0.0f && prev_measured_row == row - 1 && row_y > prev_row_y) {
        measured_row_step = row_y - prev_row_y;
      }
      prev_measured_row = row;
      prev_row_y = row_y;
      const bool bookmarked =
          state.annotations != nullptr && state.annotations->has_bookmark(instruction.address);
      const std::string address =
          (bookmarked ? "[*] " : "") + components::format_address(instruction.address);
      if (ImGui::Selectable(address.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns)) {
        state.navigate_to(instruction.address, &document);
        state.followed(SynchronisedView::Disassembly) = instruction.address;  // already on screen
      }
      if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        if (instruction.direct_target.has_value()) {
          state.navigate_to(instruction.direct_target.value(), &document);
        } else if (!instruction.data_references.empty()) {
          state.navigate_to(instruction.data_references.front(), &document);
        }
      }
      if (ImGui::BeginPopupContextItem("##disasmcontext")) {
        {
          // Function boundaries: define a start here, or remove the
          // discovered one. Either re-runs analysis on the worker.
          const std::string* edit = state.annotations != nullptr
                                        ? state.annotations->function_edit_at(instruction.address)
                                        : nullptr;
          bool is_start = false;
          for (const Function& function : document.analysis.functions) {
            if (function.address == instruction.address) {
              is_start = true;
              break;
            }
          }
          const char* label = nullptr;
          std::string action;
          if (edit != nullptr) {
            label =
                *edit == "define" ? "Undefine function (user-defined)" : "Restore removed function";
            action.clear();
          } else if (is_start) {
            label = "Remove function here";
            action = "remove";
          } else {
            label = "Define function here";
            action = "define";
          }
          if (ImGui::MenuItem(label)) {
            state.function_edit_requested = true;
            state.function_edit_address = instruction.address;
            state.function_edit_action = action;
          }
          ImGui::Separator();
        }
        if (ImGui::MenuItem(bookmarked ? "Remove bookmark" : "Add bookmark")) {
          state.annotation_kind = AnnotationKind::Bookmark;
          state.annotation_address = instruction.address;
          std::snprintf(state.annotation_buffer, sizeof(state.annotation_buffer), "%s",
                        bookmarked ? "" : "Bookmark");
          state.annotation_modal_requested = true;
        }
        const std::string* comment = state.annotations != nullptr
                                         ? state.annotations->comment_at(instruction.address)
                                         : nullptr;
        if (ImGui::MenuItem(comment != nullptr ? "Edit comment…" : "Add comment…")) {
          state.annotation_kind = AnnotationKind::Comment;
          state.annotation_address = instruction.address;
          std::snprintf(state.annotation_buffer, sizeof(state.annotation_buffer), "%s",
                        comment != nullptr ? comment->c_str() : "");
          state.annotation_modal_requested = true;
        }
        if (instruction.direct_target.has_value()) {
          const std::uint64_t target = instruction.direct_target.value();
          const std::string* rename =
              state.annotations != nullptr ? state.annotations->rename_at(target) : nullptr;
          if (ImGui::MenuItem("Rename target…")) {
            state.annotation_kind = AnnotationKind::Rename;
            state.annotation_address = target;
            std::snprintf(state.annotation_buffer, sizeof(state.annotation_buffer), "%s",
                          rename != nullptr ? rename->c_str() : "");
            state.annotation_modal_requested = true;
          }
        }
        ImGui::EndPopup();
      }

      ImGui::TableSetColumnIndex(1);
      ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.62f, 0.68f, 0.76f, 1.0f));
      ImGui::TextUnformatted(instruction_bytes_hex(instruction).c_str());
      ImGui::PopStyleColor();

      ImGui::TableSetColumnIndex(2);
      const std::string text = instruction.mnemonic + " " + instruction.operands;
      // Unknown and Interrupt instructions keep the default colour, so pop
      // only what was pushed.
      bool coloured = true;
      if (instruction.classification == InstructionClass::Call) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.82f, 0.62f, 1.0f));
      } else if (instruction.classification == InstructionClass::Return) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.90f, 0.55f, 0.55f, 1.0f));
      } else if (instruction.classification == InstructionClass::Jump ||
                 instruction.classification == InstructionClass::ConditionalJump) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.80f, 0.50f, 1.0f));
      } else {
        coloured = false;
      }
      ImGui::TextUnformatted(text.c_str());
      if (coloured) {
        ImGui::PopStyleColor();
      }

      ImGui::TableSetColumnIndex(3);
      if (instruction.direct_target.has_value()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.62f, 0.78f, 0.98f, 1.0f));
        ImGui::TextUnformatted(
            components::format_address(instruction.direct_target.value()).c_str());
        ImGui::PopStyleColor();
        if (const auto target = cache.functions_at.find(instruction.direct_target.value());
            target != cache.functions_at.end()) {
          const std::string shown = shown_function_name(state, *target->second);
          ImGui::SameLine();
          ImGui::TextUnformatted(shown.c_str());
          if (ImGui::IsItemHovered() && shown != target->second->name) {
            ImGui::SetTooltip("%s", target->second->name.c_str());
          }
        }
      }

      ImGui::TableSetColumnIndex(4);
      if (state.annotations != nullptr) {
        if (const std::string* comment = state.annotations->comment_at(instruction.address)) {
          ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.78f, 0.55f, 1.0f));
          ImGui::TextUnformatted(comment->c_str());
          ImGui::PopStyleColor();
        }
      }
      ImGui::PopID();
    }
  }
  const float fallback_step = std::max(
      {row_height, ImGui::GetTextLineHeight() + cell_pad_y, ImGui::GetFrameHeight() + cell_pad_y});
  const float row_step = measured_row_step > 0.0f ? measured_row_step : fallback_step;
  state.disasm_visible_rows =
      row_step > 0.0f ? static_cast<int>(std::floor(body_height / row_step)) : 0;
  ImGui::EndTable();
}

}  // namespace donkey::ui::views
