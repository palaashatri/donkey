#pragma once

#include <string>
#include <string_view>

#include "donkey/analysis/analysis_cache.h"

namespace donkey::cli {

// The serve session's analysis cache is the library's IncrementalAnalysisCache (G16-T2):
// a boundary write invalidates the current result but keeps it as the incremental baseline,
// so the next read re-analyses with `analyze_incremental` and falls back to a full analysis
// on any doubt.
using ServeAnalysisCache = IncrementalAnalysisCache;

// Runs newline-separated JSON-RPC requests through a fresh session with no project, and returns
// the response lines, each followed by a newline. This is the request handling of
// `donkey-cli serve` without stdin, for fuzz/fuzz_rpc.cpp.
std::string serve_text(std::string_view input);

}  // namespace donkey::cli
