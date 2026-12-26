#include "donkey/binary/svd.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <string_view>
#include <unordered_set>
#include <utility>

#include "donkey/binary/byte_reader.h"
#include "donkey/core/checked.h"

namespace donkey {
namespace {

// ---------------------------------------------------------------------------
// A small bounded DOM. Parsing builds this tree with an explicit stack; the
// semantic walk below then picks out the CMSIS-SVD subset. Unknown elements
// are ordinary nodes that the walk simply never looks inside, which is how
// they are "skipped by subtree".
// ---------------------------------------------------------------------------

struct Node {
  std::string name;
  std::vector<std::pair<std::string, std::string>> attributes;
  std::string text;  // concatenated decoded character data directly inside
  std::vector<Node> children;
  std::uint64_t offset = 0;
};

using NodeResult = Result<Node>;

Diagnostic fail(Status status, const char* code, std::string message,
                std::optional<std::uint64_t> offset = std::nullopt) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

bool is_space(char c) noexcept {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
bool is_name_start(char c) noexcept {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c == ':';
}
bool is_name_char(char c) noexcept {
  return is_name_start(c) || (c >= '0' && c <= '9') || c == '-' || c == '.';
}

std::string_view trimmed(std::string_view text) noexcept {
  while (!text.empty() && is_space(text.front())) {
    text.remove_prefix(1);
  }
  while (!text.empty() && is_space(text.back())) {
    text.remove_suffix(1);
  }
  return text;
}

/// Decodes the five predefined XML entities in `chunk` into `out`. Any other
/// entity (including numeric character references) is refused, per the plan:
/// half-parsing an entity would silently change a name.
std::optional<Diagnostic> decode_entities(std::string_view chunk, std::string& out,
                                          std::uint64_t offset) {
  for (std::size_t i = 0; i < chunk.size();) {
    if (chunk[i] != '&') {
      out.push_back(chunk[i]);
      ++i;
      continue;
    }
    const std::size_t semi = chunk.find(';', i + 1);
    if (semi == std::string_view::npos || semi == i + 1 || semi - i > 6) {
      return fail(Status::InvalidInput, "svd.bad_entity",
                  "an entity reference is not one of the five predefined entities", offset);
    }
    const std::string_view entity = chunk.substr(i + 1, semi - i - 1);
    char decoded = '\0';
    if (entity == "amp") {
      decoded = '&';
    } else if (entity == "lt") {
      decoded = '<';
    } else if (entity == "gt") {
      decoded = '>';
    } else if (entity == "quot") {
      decoded = '"';
    } else if (entity == "apos") {
      decoded = '\'';
    } else {
      return fail(
          Status::InvalidInput, "svd.bad_entity",
          "entity '&" + std::string(entity) + ";' is not one of the five predefined entities",
          offset);
    }
    out.push_back(decoded);
    i = semi + 1;
  }
  return std::nullopt;
}

/// Parses one tag name or attribute name at `pos`; empty when none starts there.
std::string_view take_name(std::string_view text, std::size_t& pos) {
  if (pos >= text.size() || !is_name_start(text[pos])) {
    return {};
  }
  const std::size_t start = pos;
  ++pos;
  while (pos < text.size() && is_name_char(text[pos])) {
    ++pos;
  }
  return text.substr(start, pos - start);
}

void skip_space(std::string_view text, std::size_t& pos) {
  while (pos < text.size() && is_space(text[pos])) {
    ++pos;
  }
}

/// The whole document as one root element. `offset` of every node is the byte
/// offset of its opening '<', which the semantic errors below report.
NodeResult parse_document(std::string_view text, const SvdOptions& options) {
  std::vector<Node> roots;
  std::vector<Node> stack;
  std::size_t elements = 0;
  std::size_t pos = 0;

  const auto attach = [&](Node node) {
    if (!stack.empty()) {
      stack.back().children.push_back(std::move(node));
    } else {
      roots.push_back(std::move(node));
    }
  };

  while (pos < text.size()) {
    if (text[pos] != '<') {
      const std::size_t end = text.find('<', pos);
      const std::size_t chunk_end = end == std::string_view::npos ? text.size() : end;
      std::string decoded;
      if (auto bad = decode_entities(text.substr(pos, chunk_end - pos), decoded, pos)) {
        return *bad;
      }
      if (stack.empty()) {
        if (!trimmed(decoded).empty()) {
          return fail(Status::InvalidInput, "svd.bad_document",
                      "character data appears outside the root element", pos);
        }
      } else {
        stack.back().text += decoded;
      }
      pos = chunk_end;
      continue;
    }

    const std::size_t tag_offset = pos;
    if (text.substr(pos, 4) == "<!--") {
      const std::size_t end = text.find("-->", pos + 4);
      if (end == std::string_view::npos) {
        return fail(Status::InvalidInput, "svd.truncated", "an XML comment is not terminated",
                    tag_offset);
      }
      pos = end + 3;
      continue;
    }
    if (text.substr(pos, 9) == "<![CDATA[") {
      return fail(Status::InvalidInput, "svd.cdata_refused",
                  "CDATA sections are refused, not half-parsed", tag_offset);
    }
    if (text.substr(pos, 2) == "<?") {
      const std::size_t end = text.find("?>", pos + 2);
      if (end == std::string_view::npos) {
        return fail(Status::InvalidInput, "svd.truncated",
                    "a processing instruction is not terminated", tag_offset);
      }
      pos = end + 2;
      continue;
    }
    if (text.substr(pos, 2) == "<!") {
      return fail(Status::InvalidInput, "svd.bad_markup",
                  "markup declarations (DOCTYPE and the like) are not supported", tag_offset);
    }

    if (text.substr(pos, 2) == "</") {
      pos += 2;
      const std::string_view name = take_name(text, pos);
      if (name.empty()) {
        return fail(Status::InvalidInput, "svd.bad_markup", "an end tag has no name", tag_offset);
      }
      skip_space(text, pos);
      if (pos >= text.size() || text[pos] != '>') {
        return fail(Status::InvalidInput, "svd.bad_markup", "an end tag is not terminated",
                    tag_offset);
      }
      ++pos;
      if (stack.empty() || stack.back().name != name) {
        return fail(Status::InvalidInput, "svd.mismatched_tag",
                    "end tag </" + std::string(name) + "> does not match the open element",
                    tag_offset);
      }
      Node done = std::move(stack.back());
      stack.pop_back();
      attach(std::move(done));
      continue;
    }

    // A start tag, possibly empty-element (`<name/>`).
    ++pos;
    const std::string_view name = take_name(text, pos);
    if (name.empty()) {
      return fail(Status::InvalidInput, "svd.bad_markup", "a tag has no name", tag_offset);
    }
    if (stack.size() + 1 > options.max_depth) {
      return fail(Status::ResourceLimit, "svd.too_deep", "element nesting exceeds the limit",
                  tag_offset);
    }
    if (++elements > options.max_elements) {
      return fail(Status::ResourceLimit, "svd.too_many_elements",
                  "the document has too many elements", tag_offset);
    }
    Node node;
    node.name = std::string(name);
    node.offset = tag_offset;
    bool self_closing = false;
    bool closed = false;
    while (!closed) {
      skip_space(text, pos);
      if (pos >= text.size()) {
        return fail(Status::InvalidInput, "svd.truncated", "a start tag is not terminated",
                    tag_offset);
      }
      if (text[pos] == '>') {
        ++pos;
        closed = true;
        break;
      }
      if (text[pos] == '/') {
        if (pos + 1 < text.size() && text[pos + 1] == '>') {
          pos += 2;
          self_closing = true;
          closed = true;
          break;
        }
        return fail(Status::InvalidInput, "svd.bad_markup", "a '/' in a tag is not followed by '>'",
                    tag_offset);
      }
      const std::string_view attr = take_name(text, pos);
      if (attr.empty()) {
        return fail(Status::InvalidInput, "svd.bad_attribute", "an attribute has no name",
                    tag_offset);
      }
      skip_space(text, pos);
      if (pos >= text.size() || text[pos] != '=') {
        return fail(Status::InvalidInput, "svd.bad_attribute",
                    "attribute '" + std::string(attr) + "' has no value", tag_offset);
      }
      ++pos;
      skip_space(text, pos);
      if (pos >= text.size() || (text[pos] != '"' && text[pos] != '\'')) {
        return fail(Status::InvalidInput, "svd.bad_attribute",
                    "attribute '" + std::string(attr) + "' has an unquoted value", tag_offset);
      }
      const char quote = text[pos++];
      const std::size_t value_end = text.find(quote, pos);
      if (value_end == std::string_view::npos) {
        return fail(Status::InvalidInput, "svd.truncated", "an attribute value is not terminated",
                    tag_offset);
      }
      const std::string_view raw_value = text.substr(pos, value_end - pos);
      if (raw_value.find('<') != std::string_view::npos) {
        return fail(Status::InvalidInput, "svd.bad_attribute",
                    "attribute '" + std::string(attr) + "' contains '<'", tag_offset);
      }
      std::string value;
      if (auto bad = decode_entities(raw_value, value, tag_offset)) {
        return *bad;
      }
      for (const auto& [seen, unused] : node.attributes) {
        (void)unused;
        if (seen == attr) {
          return fail(Status::InvalidInput, "svd.bad_attribute",
                      "attribute '" + std::string(attr) + "' appears twice", tag_offset);
        }
      }
      node.attributes.emplace_back(std::string(attr), std::move(value));
      pos = value_end + 1;
    }
    if (self_closing) {
      attach(std::move(node));
    } else {
      stack.push_back(std::move(node));
    }
    if (!roots.empty() && stack.empty() && roots.size() > 1) {
      return fail(Status::InvalidInput, "svd.bad_document", "the document has more than one root",
                  tag_offset);
    }
  }

  if (!stack.empty()) {
    return fail(Status::InvalidInput, "svd.truncated",
                "element <" + stack.back().name + "> is not closed", stack.back().offset);
  }
  if (roots.empty()) {
    return fail(Status::InvalidInput, "svd.truncated", "the document has no root element", 0);
  }
  if (roots.size() != 1) {
    return fail(Status::InvalidInput, "svd.bad_document", "the document has more than one root",
                roots[1].offset);
  }
  return std::move(roots.front());
}

const Node* child_named(const Node& node, std::string_view name) noexcept {
  for (const Node& child : node.children) {
    if (child.name == name) {
      return &child;
    }
  }
  return nullptr;
}

/// The text of the first child `name`, trimmed; empty when absent.
std::string child_text(const Node& node, std::string_view name) {
  const Node* child = child_named(node, name);
  if (child == nullptr) {
    return {};
  }
  return std::string(trimmed(child->text));
}

/// Parses CMSIS-SVD bracketed `<bitRange>[msb:lsb]</bitRange>` syntax (base-10
/// unsigned integers only). Returns false on any malformed input.
bool parse_bit_range_bracket(std::string_view text, std::uint64_t& msb,
                             std::uint64_t& lsb) noexcept {
  text = trimmed(text);
  if (text.size() < 5 || text.front() != '[' || text.back() != ']') {
    return false;
  }
  text.remove_prefix(1);
  text.remove_suffix(1);
  const std::size_t colon = text.find(':');
  if (colon == std::string_view::npos || text.find(':', colon + 1) != std::string_view::npos) {
    return false;
  }
  const std::string_view msb_text = trimmed(text.substr(0, colon));
  const std::string_view lsb_text = trimmed(text.substr(colon + 1));
  if (msb_text.empty() || lsb_text.empty()) {
    return false;
  }
  const auto parse_dec = [](std::string_view part, std::uint64_t& out) noexcept {
    if (part.front() == '+' || part.front() == '-') {
      return false;
    }
    const char* begin = part.data();
    const char* end = begin + part.size();
    const auto res = std::from_chars(begin, end, out, 10);
    return res.ec == std::errc{} && res.ptr == end;
  };
  return parse_dec(msb_text, msb) && parse_dec(lsb_text, lsb);
}

/// Parses a decimal or `0x`-hex unsigned integer (the SVD number forms).
bool parse_number(std::string_view text, std::uint64_t& out) noexcept {
  text = trimmed(text);
  if (text.empty()) {
    return false;
  }
  int base = 10;
  if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    text.remove_prefix(2);
  }
  const char* begin = text.data();
  const char* end = text.data() + text.size();
  const auto parsed = std::from_chars(begin, end, out, base);
  return parsed.ec == std::errc() && parsed.ptr == end;
}

template <typename T>
Result<T> svd_error(const char* code, const std::string& message, std::uint64_t offset) {
  return make_error<T>(Status::InvalidInput, code, message, offset);
}

/// A required name child, sanitised and length-checked.
Result<std::string> required_name(const Node& node, const char* code, const std::string& what,
                                  const SvdOptions& options) {
  const std::string raw = child_text(node, "name");
  if (raw.empty()) {
    return svd_error<std::string>(code, what + " has no <name>", node.offset);
  }
  if (raw.size() > options.max_name_bytes) {
    return make_error<std::string>(Status::ResourceLimit, "svd.name_too_long",
                                   what + " name exceeds the length limit", node.offset);
  }
  return sanitize_name(raw);
}

Result<std::uint64_t> required_number(const Node& node, std::string_view element,
                                      const std::string& what) {
  const std::string raw = child_text(node, element);
  std::uint64_t value = 0;
  if (raw.empty() || !parse_number(raw, value)) {
    return svd_error<std::uint64_t>(
        "svd.bad_number", what + " has no valid <" + std::string(element) + ">", node.offset);
  }
  return value;
}

}  // namespace

const SvdPeripheral* SvdIndex::find_peripheral(const std::string& name) const noexcept {
  for (const SvdPeripheral& peripheral : peripherals) {
    if (peripheral.name == name) {
      return &peripheral;
    }
  }
  return nullptr;
}

const SvdPeripheral* SvdIndex::derived_source(const SvdPeripheral& peripheral) const noexcept {
  if (peripheral.derived_from.empty()) {
    return nullptr;
  }
  const SvdPeripheral* next = find_peripheral(peripheral.derived_from);
  return next == &peripheral ? nullptr : next;
}

const SvdPeripheral* SvdIndex::effective_registers_source(
    const SvdPeripheral& peripheral) const noexcept {
  const SvdPeripheral* current = &peripheral;
  std::unordered_set<const SvdPeripheral*> seen;
  for (std::size_t depth = 0; depth <= 8; ++depth) {
    if (!seen.insert(current).second) {
      return nullptr;
    }
    if (!current->registers.empty() || current->derived_from.empty()) {
      return current;
    }
    const SvdPeripheral* next = find_peripheral(current->derived_from);
    if (next == nullptr) {
      return nullptr;
    }
    current = next;
  }
  return nullptr;
}

bool SvdIndex::effective_base_address(const SvdPeripheral& peripheral,
                                      std::uint64_t& out) const noexcept {
  const SvdPeripheral* current = &peripheral;
  std::unordered_set<const SvdPeripheral*> seen;
  for (std::size_t depth = 0; depth <= 8; ++depth) {
    if (!seen.insert(current).second) {
      return false;
    }
    if (current->has_base_address) {
      out = current->base_address;
      return true;
    }
    if (current->derived_from.empty()) {
      return false;
    }
    const SvdPeripheral* next = find_peripheral(current->derived_from);
    if (next == nullptr) {
      return false;
    }
    current = next;
  }
  return false;
}

Result<SvdIndex> read_svd(std::span<const std::byte> data, const SvdOptions& options) {
  if (data.empty()) {
    return make_error<SvdIndex>(Status::InvalidInput, "svd.truncated", "the SVD document is empty",
                                0);
  }
  const std::string_view text(reinterpret_cast<const char*>(data.data()), data.size());
  auto document = parse_document(text, options);
  if (!document) {
    return document.diagnostic();
  }
  const Node& root = document.value();
  if (root.name != "device") {
    return make_error<SvdIndex>(Status::InvalidInput, "svd.bad_document",
                                "the root element is <" + root.name + ">, not <device>",
                                root.offset);
  }

  SvdIndex index;
  std::size_t register_count = 0;
  std::size_t field_count = 0;
  const Node* peripherals = child_named(root, "peripherals");
  if (peripherals == nullptr) {
    return index;  // a subset with no peripherals element is an empty index
  }

  for (const Node& node : peripherals->children) {
    if (node.name != "peripheral") {
      continue;  // unknown element: skipped by subtree
    }
    if (index.peripherals.size() >= options.max_peripherals) {
      return make_error<SvdIndex>(Status::ResourceLimit, "svd.too_many_peripherals",
                                  "the SVD declares too many peripherals", node.offset);
    }
    SvdPeripheral peripheral;
    auto name = required_name(node, "svd.bad_peripheral", "a peripheral", options);
    if (!name) {
      return name.diagnostic();
    }
    peripheral.name = name.value();
    if (index.find_peripheral(peripheral.name) != nullptr) {
      return make_error<SvdIndex>(Status::InvalidInput, "svd.duplicate_peripheral",
                                  "peripheral '" + peripheral.name + "' is declared twice",
                                  node.offset);
    }

    const std::string derived = child_text(node, "derivedFrom");
    if (!derived.empty()) {
      if (derived.size() > options.max_name_bytes) {
        return make_error<SvdIndex>(Status::ResourceLimit, "svd.name_too_long",
                                    "a derivedFrom name exceeds the length limit", node.offset);
      }
      peripheral.derived_from = sanitize_name(derived);
    }

    if (const Node* base = child_named(node, "baseAddress")) {
      std::uint64_t value = 0;
      if (!parse_number(base->text, value)) {
        return make_error<SvdIndex>(
            Status::InvalidInput, "svd.bad_number",
            "peripheral '" + peripheral.name + "' has an invalid <baseAddress>", base->offset);
      }
      peripheral.base_address = value;
      peripheral.has_base_address = true;
    } else if (peripheral.derived_from.empty()) {
      return make_error<SvdIndex>(Status::InvalidInput, "svd.bad_peripheral",
                                  "peripheral '" + peripheral.name + "' has no <baseAddress>",
                                  node.offset);
    }

    if (const Node* block = child_named(node, "addressBlock")) {
      if (const Node* size = child_named(*block, "size")) {
        std::uint64_t value = 0;
        if (!parse_number(size->text, value)) {
          return make_error<SvdIndex>(
              Status::InvalidInput, "svd.bad_number",
              "peripheral '" + peripheral.name + "' has an invalid addressBlock <size>",
              size->offset);
        }
        peripheral.address_block_size = value;
        peripheral.has_address_block_size = true;
      }
    }

    // Registers (direct <registers><register>…; clusters are skipped).
    if (const Node* registers = child_named(node, "registers")) {
      for (const Node& reg_node : registers->children) {
        if (reg_node.name != "register") {
          continue;
        }
        if (++register_count > options.max_registers) {
          return make_error<SvdIndex>(Status::ResourceLimit, "svd.too_many_registers",
                                      "the SVD declares too many registers", reg_node.offset);
        }
        SvdRegister reg;
        auto reg_name =
            required_name(reg_node, "svd.bad_register",
                          "a register of peripheral '" + peripheral.name + "'", options);
        if (!reg_name) {
          return reg_name.diagnostic();
        }
        reg.name = reg_name.value();
        auto offset = required_number(reg_node, "addressOffset", "register '" + reg.name + "'");
        if (!offset) {
          return make_error<SvdIndex>(offset.diagnostic().status, offset.diagnostic().code,
                                      offset.diagnostic().message, reg_node.offset);
        }
        reg.address_offset = offset.value();

        if (const Node* fields = child_named(reg_node, "fields")) {
          for (const Node& field_node : fields->children) {
            if (field_node.name != "field") {
              continue;  // enumeratedValues and friends are not read
            }
            SvdField field;
            auto field_name = required_name(field_node, "svd.bad_field",
                                            "a field of register '" + reg.name + "'", options);
            if (!field_name) {
              return field_name.diagnostic();
            }
            field.name = field_name.value();
            const auto assign_lsb_msb = [&](std::uint64_t lsb_val,
                                            std::uint64_t msb_val) -> std::optional<Diagnostic> {
              if (msb_val < lsb_val) {
                return fail(Status::InvalidInput, "svd.bad_field",
                            "field '" + field.name + "' has a bit range with msb below lsb",
                            field_node.offset);
              }
              std::uint64_t diff = 0;
              if (checked::sub_overflow(msb_val, lsb_val, diff) ||
                  checked::add_overflow(diff, 1, field.bit_width)) {
                return fail(Status::InvalidInput, "svd.bad_field",
                            "field '" + field.name + "' has a wrapping bit range",
                            field_node.offset);
              }
              field.bit_offset = lsb_val;
              return std::nullopt;
            };
            if (const Node* range = child_named(field_node, "bitRange")) {
              std::uint64_t lsb_val = 0;
              std::uint64_t msb_val = 0;
              if (child_named(*range, "lsb") != nullptr || child_named(*range, "msb") != nullptr) {
                auto lsb = required_number(*range, "lsb", "field '" + field.name + "'");
                auto msb = required_number(*range, "msb", "field '" + field.name + "'");
                if (!lsb) {
                  return lsb.diagnostic();
                }
                if (!msb) {
                  return msb.diagnostic();
                }
                lsb_val = lsb.value();
                msb_val = msb.value();
              } else if (!parse_bit_range_bracket(range->text, msb_val, lsb_val)) {
                return make_error<SvdIndex>(
                    Status::InvalidInput, "svd.bad_field",
                    "field '" + field.name + "' has a malformed bitRange (expected [msb:lsb])",
                    range->offset);
              }
              if (auto err = assign_lsb_msb(lsb_val, msb_val)) {
                return *err;
              }
            } else if (child_named(field_node, "lsb") != nullptr ||
                       child_named(field_node, "msb") != nullptr) {
              auto lsb = required_number(field_node, "lsb", "field '" + field.name + "'");
              auto msb = required_number(field_node, "msb", "field '" + field.name + "'");
              if (!lsb) {
                return lsb.diagnostic();
              }
              if (!msb) {
                return msb.diagnostic();
              }
              if (auto err = assign_lsb_msb(lsb.value(), msb.value())) {
                return *err;
              }
            } else {
              auto bit_offset =
                  required_number(field_node, "bitOffset", "field '" + field.name + "'");
              auto bit_width =
                  required_number(field_node, "bitWidth", "field '" + field.name + "'");
              if (!bit_offset) {
                return bit_offset.diagnostic();
              }
              if (!bit_width) {
                return bit_width.diagnostic();
              }
              field.bit_offset = bit_offset.value();
              field.bit_width = bit_width.value();
            }
            std::uint64_t end_bit = 0;
            if (field.bit_width == 0 ||
                checked::add_overflow(field.bit_offset, field.bit_width, end_bit) ||
                end_bit > 8192) {
              return make_error<SvdIndex>(
                  Status::InvalidInput, "svd.bad_field",
                  "field '" + field.name + "' has a bit range outside a register",
                  field_node.offset);
            }
            if (++field_count > options.max_fields) {
              return make_error<SvdIndex>(Status::ResourceLimit, "svd.too_many_fields",
                                          "the SVD declares too many fields", field_node.offset);
            }
            reg.fields.push_back(std::move(field));
          }
        }
        peripheral.registers.push_back(std::move(reg));
      }
    }

    // Interrupts: repeated <interrupt> children, or one <interrupts> wrapper
    // (both shapes occur in the wild; the subset reads either).
    const auto read_interrupt = [&](const Node& intr_node) -> Result<SvdInterrupt> {
      SvdInterrupt intr;
      auto intr_name =
          required_name(intr_node, "svd.bad_interrupt",
                        "an interrupt of peripheral '" + peripheral.name + "'", options);
      if (!intr_name) {
        return intr_name.diagnostic();
      }
      intr.name = intr_name.value();
      auto value = required_number(intr_node, "value", "interrupt '" + intr.name + "'");
      if (!value) {
        return value.diagnostic();
      }
      intr.value = value.value();
      intr.peripheral = peripheral.name;
      return intr;
    };
    for (const Node& child : node.children) {
      const Node* container = nullptr;
      if (child.name == "interrupt") {
        container = &child;
      } else if (child.name == "interrupts") {
        for (const Node& intr_node : child.children) {
          if (intr_node.name != "interrupt") {
            continue;
          }
          auto intr = read_interrupt(intr_node);
          if (!intr) {
            return intr.diagnostic();
          }
          if (index.interrupts.size() >= options.max_interrupts) {
            return make_error<SvdIndex>(Status::ResourceLimit, "svd.too_many_interrupts",
                                        "the SVD declares too many interrupts", intr_node.offset);
          }
          peripheral.interrupts.push_back(intr.value());
          index.interrupts.push_back(std::move(intr.value()));
        }
        continue;
      } else {
        continue;
      }
      auto intr = read_interrupt(*container);
      if (!intr) {
        return intr.diagnostic();
      }
      if (index.interrupts.size() >= options.max_interrupts) {
        return make_error<SvdIndex>(Status::ResourceLimit, "svd.too_many_interrupts",
                                    "the SVD declares too many interrupts", container->offset);
      }
      peripheral.interrupts.push_back(intr.value());
      index.interrupts.push_back(std::move(intr.value()));
    }

    // A derivedFrom must name an earlier peripheral. That already excludes
    // cycles; the explicit walk below keeps the chain cap (and would catch a
    // cycle in a hand-built index) with its own codes for diagnostics.
    if (!peripheral.derived_from.empty()) {
      if (peripheral.derived_from == peripheral.name) {
        return make_error<SvdIndex>(Status::InvalidInput, "svd.derived_cycle",
                                    "peripheral '" + peripheral.name + "' derives from itself",
                                    node.offset);
      }
      if (index.find_peripheral(peripheral.derived_from) == nullptr) {
        return make_error<SvdIndex>(Status::InvalidInput, "svd.unknown_derived_from",
                                    "peripheral '" + peripheral.name + "' derives from '" +
                                        peripheral.derived_from +
                                        "', which is not an earlier peripheral",
                                    node.offset);
      }
      std::unordered_set<std::string> seen{peripheral.name};
      std::string cursor = peripheral.derived_from;
      for (std::size_t depth = 1;; ++depth) {
        if (depth > options.max_derived_chain) {
          return make_error<SvdIndex>(
              Status::ResourceLimit, "svd.derived_chain_too_long",
              "the derivedFrom chain of '" + peripheral.name + "' exceeds the limit", node.offset);
        }
        if (!seen.insert(cursor).second) {
          return make_error<SvdIndex>(Status::InvalidInput, "svd.derived_cycle",
                                      "the derivedFrom chain of '" + peripheral.name + "' cycles",
                                      node.offset);
        }
        const SvdPeripheral* source = index.find_peripheral(cursor);
        if (source == nullptr || source->derived_from.empty()) {
          break;
        }
        cursor = source->derived_from;
      }
    }

    index.peripherals.push_back(std::move(peripheral));
  }

  return index;
}

}  // namespace donkey
