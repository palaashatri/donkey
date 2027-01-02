#include "donkey/project/ghidra_xml.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace donkey {
namespace {

std::string hex_u64(std::uint64_t value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "0x%llx", static_cast<unsigned long long>(value));
  return buf;
}

bool has_invalid_xml_char(std::string_view text) noexcept {
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    const auto b = static_cast<unsigned char>(ch);
    if (b < 0x20U && ch != '\t' && ch != '\n' && ch != '\r') {
      return true;
    }
    // XML 1.0 forbids U+FFFE (EF BF BE) and U+FFFF (EF BF BF).
    if (b == 0xEFU && i + 2 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0xBFU &&
        (static_cast<unsigned char>(text[i + 2]) == 0xBEU ||
         static_cast<unsigned char>(text[i + 2]) == 0xBFU)) {
      return true;
    }
  }
  return false;
}

Result<std::string> xml_escape(std::string_view text, bool in_attr = false) {
  if (has_invalid_xml_char(text)) {
    return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_char",
                            "text contains characters that XML 1.0 cannot represent");
  }
  std::string out;
  out.reserve(text.size());
  for (char ch : text) {
    switch (ch) {
      case '&':
        out += "&amp;";
        break;
      case '<':
        out += "&lt;";
        break;
      case '>':
        out += "&gt;";
        break;
      case '"':
        out += "&quot;";
        break;
      case '\'':
        out += "&apos;";
        break;
      case '\t':
        out += in_attr ? "&#9;" : "\t";
        break;
      case '\n':
        out += in_attr ? "&#10;" : "\n";
        break;
      case '\r':
        out += in_attr ? "&#13;" : "\r";
        break;
      default:
        out.push_back(ch);
        break;
    }
  }
  return out;
}

bool parse_hex_or_dec_u64(std::string_view text, std::uint64_t& out) {
  // Ghidra writes XML address attributes as hexadecimal with or without a 0x prefix.
  if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
    text.remove_prefix(2);
  }
  if (text.empty()) {
    return false;
  }
  const auto res = std::from_chars(text.data(), text.data() + text.size(), out, 16);
  return res.ec == std::errc{} && res.ptr == text.data() + text.size();
}

bool is_ws(char ch) {
  return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

bool is_name_char(char ch) {
  return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
         ch == '_' || ch == '-' || ch == ':' || ch == '.';
}

Result<std::string> xml_unescape(std::string_view raw) {
  if (has_invalid_xml_char(raw)) {
    return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_char",
                            "invalid XML 1.0 control character");
  }
  std::string out;
  out.reserve(raw.size());
  for (std::size_t i = 0; i < raw.size(); ++i) {
    if (raw[i] != '&') {
      out.push_back(raw[i]);
      continue;
    }
    const std::size_t semi = raw.find(';', i + 1);
    if (semi == std::string_view::npos) {
      return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_entity",
                              "unterminated XML entity reference");
    }
    const std::string_view ent = raw.substr(i + 1, semi - (i + 1));
    if (ent == "amp") {
      out.push_back('&');
    } else if (ent == "lt") {
      out.push_back('<');
    } else if (ent == "gt") {
      out.push_back('>');
    } else if (ent == "quot") {
      out.push_back('"');
    } else if (ent == "apos") {
      out.push_back('\'');
    } else if (ent.size() >= 2 && ent[0] == '#') {
      std::uint32_t cp = 0;
      std::string_view digits = ent.substr(1);
      int base = 10;
      if (!digits.empty() && (digits[0] == 'x' || digits[0] == 'X')) {
        base = 16;
        digits.remove_prefix(1);
      }
      if (digits.empty()) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_entity",
                                "empty numeric XML character reference");
      }
      const auto r = std::from_chars(digits.data(), digits.data() + digits.size(), cp, base);
      if (r.ec != std::errc{} || r.ptr != digits.data() + digits.size() || cp == 0 ||
          cp > 0x10FFFFU || (cp >= 0xD800U && cp <= 0xDFFFU) || cp == 0xFFFEU || cp == 0xFFFFU ||
          (cp < 0x20U && cp != '\t' && cp != '\n' && cp != '\r')) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_entity",
                                "unsupported or invalid numeric XML character reference");
      }
      if (cp <= 0x7FU) {
        out.push_back(static_cast<char>(cp));
      } else if (cp <= 0x7FFU) {
        out.push_back(static_cast<char>(0xC0U | (cp >> 6U)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
      } else if (cp <= 0xFFFFU) {
        out.push_back(static_cast<char>(0xE0U | (cp >> 12U)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
      } else {
        out.push_back(static_cast<char>(0xF0U | (cp >> 18U)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 12U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
      }
    } else {
      return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_entity",
                              "unknown XML entity reference");
    }
    i = semi;
  }
  return out;
}

std::string_view find_attr(const std::map<std::string, std::string>& attrs, const char* key) {
  const auto it = attrs.find(key);
  return it == attrs.end() ? std::string_view{} : std::string_view{it->second};
}

}  // namespace

Result<std::string> export_ghidra_xml(const AnnotationBundle& bundle) {
  std::vector<const Annotation*> functions;
  std::vector<const Annotation*> renames;
  std::vector<const Annotation*> comments;
  std::vector<const Annotation*> bookmarks;
  std::map<std::uint64_t, std::string> rename_by_addr;
  for (const Annotation& ann : bundle.annotations) {
    switch (ann.kind) {
      case AnnotationKind::FunctionStart:
        if (ann.text != "remove") {
          functions.push_back(&ann);
        }
        break;
      case AnnotationKind::Rename:
        renames.push_back(&ann);
        rename_by_addr.try_emplace(ann.address, ann.text);
        break;
      case AnnotationKind::Comment:
        comments.push_back(&ann);
        break;
      case AnnotationKind::Bookmark:
        bookmarks.push_back(&ann);
        break;
      default:
        break;
    }
  }
  auto by_addr_text = [](const Annotation* a, const Annotation* b) {
    if (a->address != b->address) {
      return a->address < b->address;
    }
    return a->text < b->text;
  };
  std::sort(functions.begin(), functions.end(), by_addr_text);
  std::sort(renames.begin(), renames.end(), by_addr_text);
  std::sort(comments.begin(), comments.end(), by_addr_text);
  std::sort(bookmarks.begin(), bookmarks.end(), by_addr_text);

  auto image_path = xml_escape(bundle.image.path, true);
  if (!image_path) {
    return image_path.diagnostic();
  }
  auto tool_version = xml_escape(bundle.tool_version, true);
  if (!tool_version) {
    return tool_version.diagnostic();
  }

  std::string out = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
  out += "<PROGRAM NAME=\"" + image_path.value() + "\" IMAGE_BASE=\"" +
         hex_u64(bundle.image.image_base) + "\">\n";
  out += "  <INFO_SOURCE TOOL=\"donkey\" VERSION=\"" + tool_version.value() + "\"/>\n";

  out += "  <FUNCTIONS>\n";
  for (const Annotation* fn : functions) {
    const auto rename = rename_by_addr.find(fn->address);
    const std::string_view fn_name =
        rename != rename_by_addr.end() ? std::string_view{rename->second} : std::string_view{};
    auto esc_name = xml_escape(fn_name, true);
    if (!esc_name) {
      return esc_name.diagnostic();
    }
    out += "    <FUNCTION ENTRY_POINT=\"" + hex_u64(fn->address) + "\" NAME=\"" + esc_name.value() +
           "\"/>\n";
  }
  out += "  </FUNCTIONS>\n";

  out += "  <SYMBOL_TABLE>\n";
  for (const Annotation* sym : renames) {
    auto esc_name = xml_escape(sym->text, true);
    if (!esc_name) {
      return esc_name.diagnostic();
    }
    out += "    <SYMBOL ADDRESS=\"" + hex_u64(sym->address) + "\" NAME=\"" + esc_name.value() +
           "\" TYPE=\"Function\"/>\n";
  }
  out += "  </SYMBOL_TABLE>\n";

  out += "  <COMMENTS>\n";
  for (const Annotation* cmt : comments) {
    auto esc_text = xml_escape(cmt->text);
    if (!esc_text) {
      return esc_text.diagnostic();
    }
    out += "    <COMMENT ADDRESS=\"" + hex_u64(cmt->address) + "\" TYPE=\"end-of-line\">" +
           esc_text.value() + "</COMMENT>\n";
  }
  out += "  </COMMENTS>\n";

  out += "  <BOOKMARKS>\n";
  for (const Annotation* bm : bookmarks) {
    auto esc_desc = xml_escape(bm->text, true);
    if (!esc_desc) {
      return esc_desc.diagnostic();
    }
    out += "    <BOOKMARK ADDRESS=\"" + hex_u64(bm->address) +
           "\" TYPE=\"Note\" CATEGORY=\"Donkey\" DESCRIPTION=\"" + esc_desc.value() + "\"/>\n";
  }
  out += "  </BOOKMARKS>\n";
  out += "</PROGRAM>\n";
  return out;
}

Result<AnnotationBundle> parse_ghidra_xml(std::string_view xml, const GhidraXmlLimits& limits) {
  if (xml.size() > limits.max_bytes) {
    return Diagnostic::make(Status::ResourceLimit, "ghidra_xml.too_large",
                            "Ghidra XML document exceeds max_bytes");
  }

  AnnotationBundle bundle;
  bundle.schema = "ghidra.program.xml.subset";
  struct Frame {
    std::string tag;
    std::map<std::string, std::string> attrs;
    std::string text;
  };
  std::vector<Frame> stack;
  std::vector<std::pair<std::uint64_t, std::string>> pending_fn_renames;
  std::map<std::uint64_t, bool> seen_rename_addrs;
  bool saw_root = false;
  std::size_t element_count = 0;
  std::size_t pos = 0;

  auto skip_ws = [&]() {
    while (pos < xml.size() && is_ws(xml[pos])) {
      ++pos;
    }
  };

  auto add_annotation = [&](AnnotationKind kind, std::uint64_t addr,
                            std::string text) -> Result<bool> {
    if (bundle.annotations.size() >= limits.max_annotations) {
      return Diagnostic::make(Status::ResourceLimit, "ghidra_xml.too_many_annotations",
                              "Ghidra XML exceeded max_annotations");
    }
    Annotation ann;
    ann.kind = kind;
    ann.address = addr;
    ann.text = std::move(text);
    bundle.annotations.push_back(std::move(ann));
    return true;
  };

  auto finish_element = [&](const Frame& frame) -> Result<bool> {
    const std::string parent = stack.empty() ? std::string{} : stack.back().tag;
    if (frame.tag == "PROGRAM" && parent.empty()) {
      bundle.image.path = std::string(find_attr(frame.attrs, "NAME"));
      const auto base_str = find_attr(frame.attrs, "IMAGE_BASE");
      if (!base_str.empty() && !parse_hex_or_dec_u64(base_str, bundle.image.image_base)) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_address",
                                "invalid IMAGE_BASE attribute");
      }
    } else if (frame.tag == "INFO_SOURCE" && parent == "PROGRAM") {
      bundle.tool = std::string(find_attr(frame.attrs, "TOOL"));
      bundle.tool_version = std::string(find_attr(frame.attrs, "VERSION"));
    } else if (frame.tag == "FUNCTION" && parent == "FUNCTIONS") {
      std::uint64_t addr = 0;
      if (!parse_hex_or_dec_u64(find_attr(frame.attrs, "ENTRY_POINT"), addr)) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_address",
                                "invalid FUNCTION ENTRY_POINT attribute");
      }
      auto r = add_annotation(AnnotationKind::FunctionStart, addr, "define");
      if (!r) {
        return r.diagnostic();
      }
      const std::string_view fn_name = find_attr(frame.attrs, "NAME");
      if (!fn_name.empty()) {
        pending_fn_renames.emplace_back(addr, std::string(fn_name));
      }
    } else if (frame.tag == "SYMBOL" && parent == "SYMBOL_TABLE") {
      std::uint64_t addr = 0;
      if (!parse_hex_or_dec_u64(find_attr(frame.attrs, "ADDRESS"), addr)) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_address",
                                "invalid SYMBOL ADDRESS attribute");
      }
      seen_rename_addrs[addr] = true;
      auto r =
          add_annotation(AnnotationKind::Rename, addr, std::string(find_attr(frame.attrs, "NAME")));
      if (!r) {
        return r.diagnostic();
      }
    } else if (frame.tag == "COMMENT" && parent == "COMMENTS") {
      std::uint64_t addr = 0;
      if (!parse_hex_or_dec_u64(find_attr(frame.attrs, "ADDRESS"), addr)) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_address",
                                "invalid COMMENT ADDRESS attribute");
      }
      auto r = add_annotation(AnnotationKind::Comment, addr, frame.text);
      if (!r) {
        return r.diagnostic();
      }
    } else if (frame.tag == "BOOKMARK" && parent == "BOOKMARKS") {
      std::uint64_t addr = 0;
      if (!parse_hex_or_dec_u64(find_attr(frame.attrs, "ADDRESS"), addr)) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_address",
                                "invalid BOOKMARK ADDRESS attribute");
      }
      auto r = add_annotation(AnnotationKind::Bookmark, addr,
                              std::string(find_attr(frame.attrs, "DESCRIPTION")));
      if (!r) {
        return r.diagnostic();
      }
    }
    return true;
  };

  while (pos < xml.size()) {
    const std::size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) {
      if (!stack.empty()) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.unclosed_tag",
                                "unclosed XML element at end of document");
      }
      for (std::size_t i = pos; i < xml.size(); ++i) {
        if (!is_ws(xml[i])) {
          return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_root",
                                  "unexpected text outside <PROGRAM> root element");
        }
      }
      break;
    }
    if (lt > pos) {
      const std::string_view text_span = xml.substr(pos, lt - pos);
      if (!stack.empty()) {
        auto unescaped = xml_unescape(text_span);
        if (!unescaped) {
          return unescaped.diagnostic();
        }
        stack.back().text += unescaped.value();
      } else {
        for (char ch : text_span) {
          if (!is_ws(ch)) {
            return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_root",
                                    "unexpected text outside <PROGRAM> root element");
          }
        }
      }
    }
    pos = lt;

    if (xml.substr(pos).starts_with("<?")) {
      const std::size_t end = xml.find("?>", pos + 2);
      if (end == std::string_view::npos) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_prolog",
                                "unterminated XML processing instruction");
      }
      pos = end + 2;
      continue;
    }
    if (xml.substr(pos).starts_with("<!--")) {
      const std::size_t end = xml.find("-->", pos + 4);
      if (end == std::string_view::npos) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_comment",
                                "unterminated XML comment");
      }
      pos = end + 3;
      continue;
    }
    if (xml.substr(pos).starts_with("<!DOCTYPE") || xml.substr(pos).starts_with("<!ENTITY") ||
        xml.substr(pos).starts_with("<!")) {
      return Diagnostic::make(Status::InvalidInput, "ghidra_xml.dtd_forbidden",
                              "CDATA, DOCTYPE, and ENTITY declarations are forbidden");
    }
    if (xml.substr(pos).starts_with("</")) {
      pos += 2;
      const std::size_t name_start = pos;
      while (pos < xml.size() && is_name_char(xml[pos])) {
        ++pos;
      }
      const std::string_view close_name = xml.substr(name_start, pos - name_start);
      skip_ws();
      if (pos >= xml.size() || xml[pos] != '>' || stack.empty() || stack.back().tag != close_name) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.mismatched_tag",
                                "mismatched or malformed closing XML tag");
      }
      ++pos;
      Frame finished = std::move(stack.back());
      stack.pop_back();
      auto r = finish_element(finished);
      if (!r) {
        return r.diagnostic();
      }
      continue;
    }

    // Start tag.
    ++pos;
    const std::size_t name_start = pos;
    while (pos < xml.size() && is_name_char(xml[pos])) {
      ++pos;
    }
    if (pos == name_start) {
      return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_tag",
                              "missing XML element name");
    }
    if (++element_count > limits.max_elements) {
      return Diagnostic::make(Status::ResourceLimit, "ghidra_xml.too_many_elements",
                              "Ghidra XML exceeded max_elements");
    }
    if (stack.size() >= limits.max_depth) {
      return Diagnostic::make(Status::ResourceLimit, "ghidra_xml.too_deep",
                              "Ghidra XML exceeded max_depth");
    }
    Frame frame;
    frame.tag = std::string(xml.substr(name_start, pos - name_start));
    if (stack.empty()) {
      if (saw_root || frame.tag != "PROGRAM") {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_root",
                                "root element must be a single <PROGRAM>");
      }
      saw_root = true;
    }

    bool self_closing = false;
    bool need_attr_ws = false;
    while (true) {
      const std::size_t ws_start = pos;
      skip_ws();
      const bool had_ws = pos > ws_start;
      if (pos >= xml.size()) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.unclosed_tag",
                                "unterminated XML start tag");
      }
      if (xml[pos] == '>') {
        ++pos;
        break;
      }
      if (xml.substr(pos).starts_with("/>")) {
        pos += 2;
        self_closing = true;
        break;
      }
      if (need_attr_ws && !had_ws) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_attribute",
                                "expected whitespace between XML attributes");
      }
      const std::size_t attr_start = pos;
      while (pos < xml.size() && is_name_char(xml[pos])) {
        ++pos;
      }
      if (pos == attr_start) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_attribute",
                                "malformed XML attribute name");
      }
      const std::string attr_name(xml.substr(attr_start, pos - attr_start));
      if (frame.attrs.count(attr_name) != 0) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_attribute",
                                "duplicate XML attribute '" + attr_name + "'");
      }
      skip_ws();
      if (pos >= xml.size() || xml[pos] != '=') {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_attribute",
                                "expected '=' after XML attribute name");
      }
      ++pos;
      skip_ws();
      if (pos >= xml.size() || (xml[pos] != '"' && xml[pos] != '\'')) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_attribute",
                                "expected quoted XML attribute value");
      }
      const char quote_ch = xml[pos++];
      const std::size_t val_end = xml.find(quote_ch, pos);
      if (val_end == std::string_view::npos) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_attribute",
                                "unterminated XML attribute value");
      }
      const std::string_view raw_val = xml.substr(pos, val_end - pos);
      if (raw_val.find('<') != std::string_view::npos) {
        return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_attribute",
                                "unescaped '<' is forbidden in XML attribute values");
      }
      auto val = xml_unescape(raw_val);
      if (!val) {
        return val.diagnostic();
      }
      frame.attrs[attr_name] = std::move(val.value());
      pos = val_end + 1;
      need_attr_ws = true;
    }

    if (self_closing) {
      auto r = finish_element(frame);
      if (!r) {
        return r.diagnostic();
      }
    } else {
      stack.push_back(std::move(frame));
    }
  }

  if (!saw_root || !stack.empty()) {
    return Diagnostic::make(Status::InvalidInput, "ghidra_xml.bad_root",
                            "missing or unclosed <PROGRAM> root element");
  }
  for (auto& [addr, name] : pending_fn_renames) {
    if (seen_rename_addrs.emplace(addr, true).second) {
      auto r = add_annotation(AnnotationKind::Rename, addr, std::move(name));
      if (!r) {
        return r.diagnostic();
      }
    }
  }
  return bundle;
}

}  // namespace donkey
