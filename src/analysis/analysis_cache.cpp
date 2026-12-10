// G16-T2: the analysis cache shared by the serve session and the desktop session.
// A boundary edit invalidates the current result but keeps it as the incremental baseline,
// so the next read re-analyses with `analyze_incremental` and falls back to a full analysis
// on any doubt. The result is exactly what a full analysis under the new options gives.

#include "donkey/analysis/analysis_cache.h"

#include <utility>

namespace donkey {

void IncrementalAnalysisCache::invalidate() {
  if (!result.has_value()) {
    // Nothing current: keep the retained previous pair, so several writes before one read
    // still diff against the result that preceded them all.
    return;
  }
  previous = std::move(result);
  previous_options = std::move(options);
  result.reset();
  options.reset();
}

void IncrementalAnalysisCache::reset() {
  result.reset();
  options.reset();
  previous.reset();
  previous_options.reset();
}

std::optional<Diagnostic> IncrementalAnalysisCache::ensure(const BinaryImage& image,
                                                           std::span<const std::byte> file,
                                                           const AnalysisOptions& new_options) {
  if (result.has_value()) {
    return std::nullopt;
  }
  if (previous.has_value() && previous_options.has_value()) {
    auto incremental = analyze_incremental(image, file, *previous, *previous_options, new_options);
    if (incremental.has_value()) {
      if (incremental->has_value()) {
        result = std::move(incremental->value().result);
        options = new_options;
        last_incremental_stats = incremental->value().stats;
        ++incremental_runs;
        previous.reset();
        previous_options.reset();
        return std::nullopt;
      }
      // A real failure (cancellation), never a guess: report it and keep the previous pair.
      return incremental->diagnostic();
    }
    // Any doubt: fall back to the full analysis below.
  }
  auto full = analyze(image, file, new_options);
  if (!full.has_value()) {
    return full.diagnostic();
  }
  result = std::move(full.value());
  options = new_options;
  ++full_runs;
  previous.reset();
  previous_options.reset();
  return std::nullopt;
}

}  // namespace donkey
