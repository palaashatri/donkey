// The Diff window (#122 / G28): compares the open binary against a second binary
// using the headless `diff_images` matcher (donkey/analysis/diff.h) on a worker
// thread. The render thread only draws the newest finished result.

#include <cstdio>
#include <string>
#include <vector>

#include "components.h"
#include "diff_logic.h"
#include "donkey/analysis/analysis.h"
#include "donkey/analysis/diff.h"
#include "donkey/binary/image.h"
#include "imgui.h"
#include "views.h"
#include "workspace.h"

namespace donkey::ui {
namespace {

struct DiffOutput {
  std::string base_sha256;
  std::string other_path;
  std::string error;
  std::string status;
  DiffSummaryCounts counts;
  std::vector<DiffViewRow> rows;
};

DiffOutput run_diff_job(const Document& base_doc, const std::string& other_path,
                        const CancellationToken& token) {
  DiffOutput out;
  out.base_sha256 = base_doc.loaded.image.sha256;
  out.other_path = other_path;
  if (other_path.empty()) {
    out.error = "diff.empty_path: enter the path to a second binary to compare";
    return out;
  }
  auto loaded = load_binary(other_path);
  if (!loaded) {
    out.error = loaded.diagnostic().code + ": " + loaded.diagnostic().message;
    return out;
  }
  if (token.is_cancelled()) {
    out.status = "Cancelled";
    return out;
  }
  AnalysisOptions options;
  options.cancellation_token = token;
  auto analysis = analyze(loaded.value().image, loaded.value().data.span(), options);
  if (!analysis) {
    out.error = analysis.diagnostic().code + ": " + analysis.diagnostic().message;
    return out;
  }
  if (token.is_cancelled()) {
    out.status = "Cancelled";
    return out;
  }
  auto diffed = diff_images(base_doc.loaded.image, base_doc.loaded.data.span(), base_doc.analysis,
                            loaded.value().image, loaded.value().data.span(), analysis.value());
  if (!diffed) {
    out.error = diffed.diagnostic().code + ": " + diffed.diagnostic().message;
    return out;
  }
  out.counts = summarize_diff(diffed.value());
  out.rows = build_diff_rows(diffed.value());
  out.status = std::to_string(out.rows.size()) + " rows";
  return out;
}

}  // namespace

void AsyncDiffState::start(std::shared_ptr<const Document> base_doc, std::string other_path) {
  if (!base_doc) {
    return;
  }
  std::uint64_t gen = 0;
  {
    std::lock_guard<std::mutex> lock(mutex);
    gen = ++generation;
    running = true;
    error.clear();
    rows.clear();
    counts = {};
    base_sha256.clear();
    other_path_result.clear();
    status = "Comparing...";
  }
  scheduler.cancel_all();
  scheduler.submit(
      JobPriority::Visible,
      [this, gen, base_doc, other_path](const CancellationToken& token) {
        DiffOutput out = run_diff_job(*base_doc, other_path, token);
        std::lock_guard<std::mutex> lock(mutex);
        if (generation != gen) {
          return;
        }
        running = false;
        base_sha256 = std::move(out.base_sha256);
        other_path_result = std::move(out.other_path);
        error = std::move(out.error);
        status = std::move(out.status);
        counts = out.counts;
        rows = std::move(out.rows);
      },
      "diff");
}

void AsyncDiffState::wait() {
  scheduler.wait_idle();
}

}  // namespace donkey::ui

namespace donkey::ui::views {

void diff(const Document& document, UiState& state) {
  AsyncDiffState& diff_state = *state.diff;

  ImGui::SetNextItemWidth(-100.0f);
  const bool enter =
      ImGui::InputTextWithHint("##diffpath", "Path to second binary", diff_state.path_input,
                               sizeof(diff_state.path_input), ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SameLine();
  if ((ImGui::Button("Compare") || enter) && state.diff_document_owner) {
    diff_state.start(state.diff_document_owner, diff_state.path_input);
  }

  static const char* const kFilters =
      "All\0Identical\0Matched\0Changed\0Added\0Removed\0Ambiguous\0";
  ImGui::SetNextItemWidth(140.0f);
  ImGui::Combo("##diffkind", &diff_state.filter_kind, kFilters);
  ImGui::SameLine();
  components::search_field("##difffilter", diff_state.filter_text, "Filter functions or addresses");

  std::string error;
  std::string base_sha256;
  std::string status;
  DiffSummaryCounts counts;
  bool running = false;
  std::vector<DiffViewRow> rows;
  std::vector<std::size_t> visible;
  {
    std::lock_guard<std::mutex> lock(diff_state.mutex);
    error = diff_state.error;
    base_sha256 = diff_state.base_sha256;
    counts = diff_state.counts;
    running = diff_state.running;
    status = diff_state.status;
    rows = diff_state.rows;
    visible = filter_diff_rows(rows, static_cast<DiffRowFilter>(diff_state.filter_kind),
                               diff_state.filter_text);
  }
  if (!error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
    ImGui::TextWrapped("%s", error.c_str());
    ImGui::PopStyleColor();
  }
  const bool stale = !base_sha256.empty() && base_sha256 != document.loaded.image.sha256;
  if (stale) {
    components::badge("Stale", components::status_color("Partial"));
    ImGui::SameLine();
    ImGui::TextDisabled("Base binary changed; run Compare again.");
  } else if (counts.partial && !rows.empty()) {
    components::badge("Partial", components::status_color("Partial"));
    ImGui::SameLine();
  }

  if (running) {
    ImGui::TextDisabled("%s", status.c_str());
  } else if (!rows.empty() || !status.empty()) {
    const DiffSummaryCounts& c = counts;
    ImGui::TextDisabled(
        "%zu/%zu shown | identical %zu, matched %zu, changed %zu, added %zu, removed %zu, "
        "ambiguous %zu (excluded: %zu stubs, %zu no-extent)",
        visible.size(), rows.size(), c.identical, c.matched, c.changed, c.added, c.removed,
        c.ambiguous, c.excluded_stubs, c.excluded_no_extent);
  } else {
    ImGui::TextDisabled("Enter a second binary path and click Compare.");
  }

  const ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV;
  if (!ImGui::BeginTable("##diffrows", 6, flags)) {
    return;
  }
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Old Address", ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableSetupColumn("New Address", ImGuiTableColumnFlags_WidthStretch, 1.0f);
  ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthStretch, 0.8f);
  ImGui::TableSetupColumn("Evidence", ImGuiTableColumnFlags_WidthStretch, 1.5f);
  ImGui::TableSetupColumn("Old Name", ImGuiTableColumnFlags_WidthStretch, 2.0f);
  ImGui::TableSetupColumn("New Name", ImGuiTableColumnFlags_WidthStretch, 2.0f);
  ImGui::TableHeadersRow();

  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(visible.size()));
  while (clipper.Step()) {
    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
      const DiffViewRow& row = rows[visible[static_cast<std::size_t>(i)]];
      ImGui::PushID(i);
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      if (row.has_old) {
        if (ImGui::Selectable(components::format_address(row.old_address).c_str(),
                              state.selected_address == row.old_address,
                              ImGuiSelectableFlags_SpanAllColumns)) {
          state.navigate_to(row.old_address, &document);
        }
      } else {
        ImGui::TextDisabled("-");
      }
      ImGui::TableSetColumnIndex(1);
      if (row.has_new) {
        ImGui::TextUnformatted(components::format_address(row.new_address).c_str());
      } else {
        ImGui::TextDisabled("-");
      }
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.status.c_str());
      ImGui::TableSetColumnIndex(3);
      if (row.masked_equal || row.extent_estimated) {
        std::string ev = row.evidence;
        if (row.masked_equal) {
          ev += " [masked]";
        }
        if (row.extent_estimated) {
          ev += " [estimated]";
        }
        ImGui::TextUnformatted(ev.c_str());
      } else {
        ImGui::TextUnformatted(row.evidence.c_str());
      }
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(row.old_name.empty() ? "-" : row.old_name.c_str());
      ImGui::TableSetColumnIndex(5);
      ImGui::TextUnformatted(row.new_name.empty() ? "-" : row.new_name.c_str());
      ImGui::PopID();
    }
  }
  ImGui::EndTable();
}

}  // namespace donkey::ui::views
