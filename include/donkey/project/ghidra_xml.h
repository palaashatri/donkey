#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "donkey/core/result.h"
#include "donkey/project/interchange.h"

namespace donkey {

/// Resource caps enforced while parsing untrusted Ghidra Program XML documents (#257 slice 3).
struct GhidraXmlLimits {
  std::size_t max_bytes = 16U * 1024U * 1024U;
  std::size_t max_depth = 32;
  std::size_t max_elements = 200'000;
  std::size_t max_annotations = 100'000;
};

/// Exports the portable annotation subset (`FunctionStart`, `Rename`, `Comment`, `Bookmark`)
/// of `bundle` as deterministic Ghidra-compatible Program XML. Returns `ghidra_xml.bad_char`
/// if any exported text contains characters that XML 1.0 cannot represent.
[[nodiscard]] Result<std::string> export_ghidra_xml(const AnnotationBundle& bundle);

/// Parses a bounded subset of Ghidra Program XML (`<PROGRAM>`, `<FUNCTIONS>/<FUNCTION>`,
/// `<SYMBOL_TABLE>/<SYMBOL>`, `<COMMENTS>/<COMMENT>`, `<BOOKMARKS>/<BOOKMARK>`) into an
/// `AnnotationBundle`. Zero external XML dependencies; explicitly refuses `<!DOCTYPE` and
/// `<!ENTITY` declarations (`ghidra_xml.dtd_forbidden`) and enforces strict depth/size caps.
[[nodiscard]] Result<AnnotationBundle> parse_ghidra_xml(std::string_view xml,
                                                        const GhidraXmlLimits& limits = {});

}  // namespace donkey
