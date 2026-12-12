#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/status.h"

namespace donkey {

/// A cached analysis for one image, with the options that produced it, and the previous pair
/// retained across an invalidation so the next `ensure` can re-analyse incrementally
/// (`analyze_incremental`) instead of from scratch (G16-T2). `result`/`options` are engaged
/// together, as are `previous`/`previous_options`. The counters and `last_incremental_stats`
/// are the test-visible record of which path `ensure` took; they are statistics for the
/// cache's lifetime and `reset` does not clear them.
struct IncrementalAnalysisCache {
  std::optional<AnalysisResult> result;
  std::optional<AnalysisOptions> options;
  std::optional<AnalysisResult> previous;
  std::optional<AnalysisOptions> previous_options;
  std::size_t full_runs = 0;
  std::size_t incremental_runs = 0;
  IncrementalAnalysisStats last_incremental_stats{};

  [[nodiscard]] bool current() const noexcept { return result.has_value(); }

  /// An edit changed the analysis options: retain the current result as the incremental
  /// baseline and drop the current one, so the next `ensure` re-analyses. With no current
  /// result (never analysed, or already invalidated by an earlier edit) this is a no-op and
  /// any retained previous pair stands, so several edits before one read still diff against
  /// the result that preceded them all.
  void invalidate();

  /// A new binary, or a forced rebuild: drop the current and the retained previous pair, so
  /// the next `ensure` runs a full analysis.
  void reset();

  /// Builds `result` when it is absent, from `new_options`: incrementally from the retained
  /// previous pair when one is held (any doubt in `analyze_incremental` falls back to the
  /// full analysis), otherwise in full. Returns no diagnostic on success; on failure the
  /// cache keeps its previous pair and the caller reports the diagnostic.
  std::optional<Diagnostic> ensure(const BinaryImage& image, std::span<const std::byte> file,
                                   const AnalysisOptions& new_options);
};

}  // namespace donkey
