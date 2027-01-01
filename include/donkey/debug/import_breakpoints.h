#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey::debug {

struct ImportBreakpointMatch {
  std::uint64_t address = 0;
  std::string display_name;
  std::string import_name;
  std::string library;
  bool executable = false;
};

[[nodiscard]] Result<std::vector<ImportBreakpointMatch>> resolve_import_breakpoints(
    const BinaryImage& image, const AnalysisResult& analysis, std::string_view query);

[[nodiscard]] Result<std::vector<std::uint64_t>> resolve_executable_import_addresses(
    const BinaryImage& image, const AnalysisResult& analysis, std::string_view query);

[[nodiscard]] std::vector<ImportBreakpointMatch> list_breakable_imports(
    const BinaryImage& image, const AnalysisResult& analysis);

}  // namespace donkey::debug
