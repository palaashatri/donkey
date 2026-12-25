// A Swift symbol demangler for the stable `$s`/`$S` mangling scheme (G25-T4), implementing the
// subset of the public grammar in the Swift ABI Mangling document
// (swiftlang/swift docs/ABI/Mangling.rst) that the recorded corpus exercises: modules and
// nominal/protocol types, standard substitutions, bound-generic types (with the Array,
// Dictionary and Optional spellings), tuple and function types, generic parameters and
// signatures with protocol requirements, and the function, variable, subscript and
// constructor entities. Written from that document; no demangler's source was consulted.
// The mangling is a postfix stack language: identifiers and types are pushed, and each
// operator consumes its operands from the stack. Anything outside the implemented grammar
// (extensions, closures, associated types, word substitutions, Punycode identifiers, the
// pre-4.2 `_T` mangling, type-metadata globals) is rejected, never guessed: callers keep
// the raw name when this demangler reports an error. Every length, count, stack size,
// nesting depth and output size is bounded by `DemangleOptions` or the caps below.

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "donkey/binary/demangle.h"

namespace donkey {
namespace {

constexpr std::size_t kMaxStackNodes = 1024;
constexpr std::size_t kMaxSubstitutions = 1024;
constexpr std::uint64_t kMaxGenericParamsPerDepth = 26;

bool is_digit(char c) {
  return c >= '0' && c <= '9';
}

bool is_identifier_start(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool is_identifier_char(char c) {
  return is_identifier_start(c) || is_digit(c) || c == '$';
}

/// The spelling with the one extra Mach-O leading underscore removed (`_$s` to `$s`), or
/// `name` unchanged.
std::string_view swift_spelling(std::string_view name) noexcept {
  if (name.size() >= 3 && name[0] == '_' && name[1] == '$' && (name[2] == 's' || name[2] == 'S')) {
    return name.substr(1);
  }
  return name;
}

struct Element {
  std::string label;
  bool has_label = false;
  bool variadic = false;
  bool inout = false;
  bool is_const = false;
  std::string type_text;
  bool type_is_function = false;
  int depth = 1;
};

std::string element_text(const Element& element) {
  std::string text;
  if (element.has_label && !element.label.empty() && element.label != "_") {
    text += element.label;
    text += ": ";
  }
  if (element.is_const) {
    text += "_const ";
  }
  if (element.inout) {
    text += "inout ";
  }
  text += element.type_text;
  if (element.variadic) {
    text += "...";
  }
  return text;
}

enum class FlagKind : std::uint8_t { Async, Throws, ThrowsType, Sendable, Actor };

struct Flag {
  FlagKind kind = FlagKind::Async;
  std::string text;
};

struct GenericSignature {
  std::vector<std::uint64_t> counts;
  std::vector<std::string> requirements;
};

struct Node {
  enum class Kind : std::uint8_t {
    Text,
    Type,
    EmptyList,
    Separator,
    ElementNode,
    FlagNode,
    SignatureNode,
    RequirementNode,
    Entity
  };

  Kind kind = Kind::Text;
  std::string text;
  bool known_module = false;
  bool is_function_type = false;
  bool is_tuple = false;
  bool is_existential = false;
  std::string base_name;
  std::vector<Element> elements;
  Element element;
  Flag flag;
  GenericSignature signature;
  std::vector<Element> func_params;
  std::string func_result;
  std::string func_prefix;
  std::string func_suffix;
  int depth = 1;
};

class SwiftParser {
 public:
  SwiftParser(std::string_view input, const DemangleOptions& options)
      : in_(input), options_(options) {}

  Result<std::string> run() {
    pos_ = 2;  // just after "$s" or "$S"
    while (pos_ < in_.size()) {
      const char c = in_[pos_++];
      if (!step(c)) {
        return error_result();
      }
    }
    if (stack_.size() != 1) {
      syntax("the name does not end in a single global");
      return error_result();
    }
    const Node& result = stack_.front();
    if (result.kind != Node::Kind::Type && result.kind != Node::Kind::Entity) {
      syntax("the name does not end in a type or an entity");
      return error_result();
    }
    if (result.text.size() > options_.max_output_bytes) {
      too_large();
      return error_result();
    }
    return result.text;
  }

 private:
  struct Failure {
    std::string code;
    std::string message;
    std::size_t offset = 0;
  };

  bool at_end() const { return pos_ >= in_.size(); }
  char peek() const { return pos_ < in_.size() ? in_[pos_] : '\0'; }

  bool fail(std::string code, std::string message) {
    if (!failure_) {
      failure_ = Failure{std::move(code), std::move(message), pos_};
    }
    return false;
  }
  bool syntax(std::string message) { return fail("demangle.syntax", std::move(message)); }
  bool unsupported(std::string message) { return fail("demangle.unsupported", std::move(message)); }
  bool too_deep() { return fail("demangle.too_deep", "the name nests too deeply"); }
  bool too_large() {
    return fail("demangle.too_large", "the demangled name is longer than the limit");
  }

  Result<std::string> error_result() const {
    const Failure& failure = failure_.value_or(Failure{"demangle.syntax", "malformed", 0});
    return make_error<std::string>(Status::InvalidInput, failure.code, failure.message,
                                   static_cast<std::uint64_t>(failure.offset));
  }

  bool add(std::string& out, std::string_view piece) {
    if (piece.size() > options_.max_output_bytes ||
        out.size() > options_.max_output_bytes - piece.size()) {
      return too_large();
    }
    out.append(piece);
    return true;
  }

  bool check_depth(int depth) { return depth <= options_.max_depth || too_deep(); }

  bool push_node(Node node) {
    if (node.text.size() > options_.max_output_bytes) {
      return too_large();
    }
    if (!check_depth(node.depth)) {
      return false;
    }
    if (stack_.size() >= kMaxStackNodes) {
      return too_deep();
    }
    stack_.push_back(std::move(node));
    return true;
  }

  bool register_substitution(const Node& node) {
    for (const Node& existing : substitutions_) {
      if (existing.kind == node.kind && existing.text == node.text) {
        return true;
      }
    }
    if (substitutions_.size() >= kMaxSubstitutions) {
      return too_deep();
    }
    substitutions_.push_back(node);
    return true;
  }

  bool pop_node(Node& out) {
    if (stack_.empty()) {
      return syntax("unexpected end of the name");
    }
    out = std::move(stack_.back());
    stack_.pop_back();
    return true;
  }

  /// A decimal natural (first digit 1-9), capped by the input size.
  bool parse_natural(std::uint64_t& value) {
    if (at_end() || !is_digit(peek()) || peek() == '0') {
      return syntax("expected a natural number");
    }
    std::uint64_t parsed = 0;
    while (!at_end() && is_digit(peek())) {
      const std::uint64_t digit = static_cast<std::uint64_t>(peek() - '0');
      if (parsed > (std::numeric_limits<std::uint64_t>::max() - digit) / 10U) {
        return syntax("a number in the name is out of range");
      }
      parsed = parsed * 10U + digit;
      ++pos_;
    }
    value = parsed;
    return true;
  }

  /// An INDEX: `_` for 0, or decimal digits followed by `_` for one more than the number.
  bool parse_index(std::uint64_t& value) {
    if (!at_end() && peek() == '_') {
      ++pos_;
      value = 0;
      return true;
    }
    if (at_end() || !is_digit(peek())) {
      return syntax("expected an index");
    }
    std::uint64_t parsed = 0;
    while (!at_end() && is_digit(peek())) {
      const std::uint64_t digit = static_cast<std::uint64_t>(peek() - '0');
      if (parsed > (std::numeric_limits<std::uint64_t>::max() - digit) / 10U) {
        return syntax("an index in the name is out of range");
      }
      parsed = parsed * 10U + digit;
      ++pos_;
    }
    if (at_end() || peek() != '_') {
      return syntax("an index is not terminated");
    }
    ++pos_;
    value = parsed + 1;
    return true;
  }

  bool generic_param_name(std::uint64_t depth, std::uint64_t index, bool self, std::string& name) {
    if (self) {
      name = "Self";
      return true;
    }
    if (index >= kMaxGenericParamsPerDepth) {
      return unsupported("a generic parameter index past Z is not supported");
    }
    name = std::string(1, static_cast<char>('A' + index));
    if (depth > 0) {
      name += std::to_string(depth);
    }
    return true;
  }

  /// A GENERIC-PARAM-INDEX immediate: `z` (depth 0, index 0), `s` (Self), `d` followed by
  /// two indexes (depth one more than the first, index the second), otherwise an index
  /// meaning depth 0 and one more than its value.
  bool parse_generic_param_index(std::uint64_t& depth, std::uint64_t& index, bool& self) {
    self = false;
    if (at_end()) {
      return syntax("a generic parameter index is missing");
    }
    if (peek() == 'z') {
      ++pos_;
      depth = 0;
      index = 0;
      return true;
    }
    if (peek() == 's') {
      ++pos_;
      depth = 0;
      index = 0;
      self = true;
      return true;
    }
    if (peek() == 'd') {
      ++pos_;
      std::uint64_t depth_value = 0;
      std::uint64_t index_value = 0;
      if (!parse_index(depth_value) || !parse_index(index_value)) {
        return false;
      }
      depth = depth_value + 1;
      index = index_value;
      return true;
    }
    std::uint64_t value = 0;
    if (!parse_index(value)) {
      return false;
    }
    depth = 0;
    index = value + 1;
    return true;
  }

  bool pop_element(Element& out) {
    if (stack_.empty()) {
      return syntax("unexpected end of the name");
    }
    Node& top = stack_.back();
    if (top.kind == Node::Kind::ElementNode) {
      out = top.element;
      stack_.pop_back();
      return true;
    }
    if (top.kind == Node::Kind::Text && stack_.size() >= 2 &&
        stack_[stack_.size() - 2].kind == Node::Kind::Type) {
      out.label = top.text;
      out.has_label = true;
      const Node type = stack_[stack_.size() - 2];
      out.type_text = type.text;
      out.type_is_function = type.is_function_type;
      out.depth = type.depth;
      stack_.pop_back();
      stack_.pop_back();
      return true;
    }
    if (top.kind == Node::Kind::Type) {
      out.type_text = top.text;
      out.type_is_function = top.is_function_type;
      out.depth = top.depth;
      stack_.pop_back();
      return true;
    }
    return syntax("expected a type in a list");
  }

  struct SignatureParts {
    std::vector<Element> params;
    std::string result;
    int depth = 1;
  };

  bool pop_params(std::vector<Element>& params, int& depth) {
    if (stack_.empty()) {
      return syntax("unexpected end of the name");
    }
    Node& top = stack_.back();
    if (top.kind == Node::Kind::EmptyList) {
      depth = 1;
      stack_.pop_back();
      params.clear();
      return true;
    }
    if (top.kind == Node::Kind::ElementNode) {
      depth = top.element.depth;
      params.assign(1, top.element);
      stack_.pop_back();
      return true;
    }
    if (top.kind == Node::Kind::Type) {
      depth = top.depth;
      if (top.is_tuple) {
        params = top.elements;
      } else {
        Element element;
        element.type_text = top.text;
        element.type_is_function = top.is_function_type;
        element.depth = top.depth;
        params.assign(1, element);
      }
      stack_.pop_back();
      return true;
    }
    return syntax("expected parameter types");
  }

  bool pop_result(std::string& result, int& depth) {
    if (stack_.empty()) {
      return syntax("unexpected end of the name");
    }
    Node& top = stack_.back();
    if (top.kind == Node::Kind::EmptyList) {
      result = "()";
      depth = 1;
      stack_.pop_back();
      return true;
    }
    if (top.kind == Node::Kind::Type) {
      result = top.text;
      depth = top.depth;
      stack_.pop_back();
      return true;
    }
    if (top.kind == Node::Kind::ElementNode) {
      result = top.element.type_text;
      depth = top.element.depth;
      stack_.pop_back();
      return true;
    }
    return syntax("expected a result type");
  }

  bool pop_flags(std::vector<Flag>& flags) {
    flags.clear();
    while (!stack_.empty() && stack_.back().kind == Node::Kind::FlagNode) {
      flags.push_back(stack_.back().flag);
      stack_.pop_back();
    }
    for (std::size_t i = 0; i < flags.size() / 2; ++i) {
      std::swap(flags[i], flags[flags.size() - 1 - i]);
    }
    return true;
  }

  bool flags_prefix(const std::vector<Flag>& flags, std::string& prefix) {
    for (const Flag& flag : flags) {
      if (flag.kind == FlagKind::Sendable) {
        if (!add(prefix, "@Sendable ")) {
          return false;
        }
      } else if (flag.kind == FlagKind::Actor) {
        if (!add(prefix, "@") || !add(prefix, flag.text) || !add(prefix, " ")) {
          return false;
        }
      }
    }
    return true;
  }

  bool flags_suffix(const std::vector<Flag>& flags, std::string& suffix) {
    for (const Flag& flag : flags) {
      if (flag.kind == FlagKind::Async) {
        if (!add(suffix, " async")) {
          return false;
        }
      } else if (flag.kind == FlagKind::Throws) {
        if (!add(suffix, " throws")) {
          return false;
        }
      } else if (flag.kind == FlagKind::ThrowsType) {
        if (!add(suffix, " throws(") || !add(suffix, flag.text) || !add(suffix, ")")) {
          return false;
        }
      }
    }
    return true;
  }

  bool join_elements(const std::vector<Element>& elements, std::string& out) {
    for (std::size_t i = 0; i < elements.size(); ++i) {
      if (i > 0 && !add(out, ", ")) {
        return false;
      }
      if (!add(out, element_text(elements[i]))) {
        return false;
      }
    }
    return true;
  }

  /// Parameter labels for `beneficiaries` count: an empty-list node means no labels, other
  /// nodes are popped in reverse (identifiers, or the list separator for an unnamed label).
  bool pop_labels(std::size_t count, std::vector<std::string>& labels) {
    labels.assign(count, std::string());
    if (count == 0) {
      return true;
    }
    if (stack_.empty()) {
      return syntax("unexpected end of the name");
    }
    if (stack_.back().kind == Node::Kind::EmptyList) {
      stack_.pop_back();
      return true;
    }
    for (std::size_t i = count; i > 0; --i) {
      if (stack_.empty()) {
        return syntax("unexpected end of the name");
      }
      Node& top = stack_.back();
      if (top.kind == Node::Kind::Text) {
        labels[i - 1] = top.text;
      } else if (top.kind == Node::Kind::Separator) {
        labels[i - 1] = "_";
      } else {
        return syntax("expected a parameter label");
      }
      stack_.pop_back();
    }
    return true;
  }

  bool apply_labels(const std::vector<Element>& params, const std::vector<std::string>& labels,
                    std::string& out) {
    std::vector<Element> labelled = params;
    for (std::size_t i = 0; i < labelled.size() && i < labels.size(); ++i) {
      if (!labels[i].empty()) {
        labelled[i].label = labels[i];
        labelled[i].has_label = true;
      }
    }
    for (std::size_t i = 0; i < labelled.size(); ++i) {
      if (i > 0 && !add(out, ", ")) {
        return false;
      }
      if (!add(out, element_text(labelled[i]))) {
        return false;
      }
    }
    return true;
  }

  bool signature_text(const GenericSignature& signature, std::string& out) {
    for (std::size_t depth = 0; depth < signature.counts.size(); ++depth) {
      if (!add(out, "<")) {
        return false;
      }
      for (std::uint64_t i = 0; i < signature.counts[depth]; ++i) {
        std::string name;
        if (!generic_param_name(depth, i, false, name)) {
          return false;
        }
        if (i > 0 && !add(out, ", ")) {
          return false;
        }
        if (!add(out, name)) {
          return false;
        }
      }
      if (depth + 1 == signature.counts.size() && !signature.requirements.empty()) {
        if (!add(out, " where ")) {
          return false;
        }
        for (std::size_t i = 0; i < signature.requirements.size(); ++i) {
          if (i > 0 && !add(out, ", ")) {
            return false;
          }
          if (!add(out, signature.requirements[i])) {
            return false;
          }
        }
      }
      if (!add(out, ">")) {
        return false;
      }
    }
    return true;
  }

  bool build_signature(const std::vector<std::uint64_t>& counts) {
    std::uint64_t total = 0;
    for (const std::uint64_t count : counts) {
      if (count > kMaxGenericParamsPerDepth) {
        return unsupported("a generic parameter count past Z is not supported");
      }
      total += count;
      if (total > static_cast<std::uint64_t>(options_.max_depth)) {
        return too_deep();
      }
    }
    Node node;
    node.kind = Node::Kind::SignatureNode;
    node.signature.counts = counts;
    while (!stack_.empty() && stack_.back().kind == Node::Kind::RequirementNode) {
      node.signature.requirements.push_back(stack_.back().text);
      stack_.pop_back();
    }
    for (std::size_t i = 0; i < node.signature.requirements.size() / 2; ++i) {
      std::swap(node.signature.requirements[i],
                node.signature.requirements[node.signature.requirements.size() - 1 - i]);
    }
    return push_node(std::move(node));
  }

  bool pop_protocol_text(std::string& text) {
    if (stack_.empty()) {
      return syntax("unexpected end of the name");
    }
    Node& top = stack_.back();
    if (top.kind == Node::Kind::Text && stack_.size() >= 2 &&
        (stack_[stack_.size() - 2].kind == Node::Kind::Text ||
         stack_[stack_.size() - 2].kind == Node::Kind::Type)) {
      const std::string decl = top.text;
      const Node context = stack_[stack_.size() - 2];
      stack_.pop_back();
      stack_.pop_back();
      if (context.kind == Node::Kind::Text && !context.known_module &&
          !register_substitution(context)) {
        return false;
      }
      text = context.text;
      if (!add(text, ".") || !add(text, decl)) {
        return false;
      }
      Node protocol;
      protocol.kind = Node::Kind::Type;
      protocol.text = text;
      protocol.depth = context.depth + 1;
      if (!register_substitution(protocol)) {
        return false;
      }
      return true;
    }
    if (top.kind == Node::Kind::Type) {
      text = top.text;
      stack_.pop_back();
      return true;
    }
    return syntax("expected a protocol");
  }

  bool make_nominal() {
    Node decl;
    if (!pop_node(decl) || decl.kind != Node::Kind::Text) {
      if (!failure_) {
        syntax("expected a declaration name");
      }
      return false;
    }
    Node context;
    if (!pop_node(context) ||
        (context.kind != Node::Kind::Text && context.kind != Node::Kind::Type)) {
      if (!failure_) {
        syntax("expected a context");
      }
      return false;
    }
    if (context.kind == Node::Kind::Text && !context.known_module) {
      if (!register_substitution(context)) {
        return false;
      }
    }
    Node node;
    node.kind = Node::Kind::Type;
    node.text = context.text;
    if (!add(node.text, ".") || !add(node.text, decl.text)) {
      return false;
    }
    node.depth = context.depth + 1;
    if (!register_substitution(node)) {
      return false;
    }
    return push_node(std::move(node));
  }

  bool build_function_type(std::string_view convention_prefix) {
    std::vector<Flag> flags;
    pop_flags(flags);
    SignatureParts parts;
    if (!pop_params(parts.params, parts.depth)) {
      return false;
    }
    int result_depth = 1;
    if (!pop_result(parts.result, result_depth)) {
      return false;
    }
    Node node;
    node.kind = Node::Kind::Type;
    node.is_function_type = true;
    node.func_params = parts.params;
    node.func_result = parts.result;
    if (!add(node.func_prefix, convention_prefix) || !flags_prefix(flags, node.func_prefix) ||
        !flags_suffix(flags, node.func_suffix)) {
      return false;
    }
    node.text = node.func_prefix;
    if (!add(node.text, "(")) {
      return false;
    }
    std::string params_text;
    if (!join_elements(parts.params, params_text) || !add(node.text, params_text) ||
        !add(node.text, ")") || !add(node.text, node.func_suffix) || !add(node.text, " -> ") ||
        !add(node.text, parts.result)) {
      return false;
    }
    node.depth = parts.depth;
    if (result_depth > node.depth) {
      node.depth = result_depth;
    }
    ++node.depth;
    return push_node(std::move(node));
  }

  bool entity_function() {
    GenericSignature signature;
    bool has_signature = false;
    if (!stack_.empty() && stack_.back().kind == Node::Kind::SignatureNode) {
      signature = stack_.back().signature;
      has_signature = true;
      stack_.pop_back();
    }
    std::vector<Flag> flags;
    pop_flags(flags);
    SignatureParts parts;
    if (!pop_params(parts.params, parts.depth)) {
      return false;
    }
    int result_depth = 1;
    if (!pop_result(parts.result, result_depth)) {
      return false;
    }
    std::vector<std::string> labels;
    if (!pop_labels(parts.params.size(), labels)) {
      return false;
    }
    Node decl;
    if (!pop_node(decl) || decl.kind != Node::Kind::Text) {
      if (!failure_) {
        syntax("expected a declaration name");
      }
      return false;
    }
    Node context;
    if (!pop_node(context) ||
        (context.kind != Node::Kind::Text && context.kind != Node::Kind::Type)) {
      if (!failure_) {
        syntax("expected a context");
      }
      return false;
    }
    Node node;
    node.kind = Node::Kind::Entity;
    node.text = context.text;
    if (!add(node.text, ".") || !add(node.text, decl.text)) {
      return false;
    }
    if (has_signature && !signature_text(signature, node.text)) {
      return false;
    }
    std::string prefix;
    std::string suffix;
    if (!flags_prefix(flags, prefix) || !flags_suffix(flags, suffix) || !add(node.text, prefix) ||
        !add(node.text, "(")) {
      return false;
    }
    std::string params_text;
    if (!apply_labels(parts.params, labels, params_text) || !add(node.text, params_text) ||
        !add(node.text, ")") || !add(node.text, suffix) || !add(node.text, " -> ") ||
        !add(node.text, parts.result)) {
      return false;
    }
    node.depth = parts.depth;
    if (result_depth > node.depth) {
      node.depth = result_depth;
    }
    ++node.depth;
    return push_node(std::move(node));
  }

  bool accessor_suffix(char accessor, std::string& suffix, bool subscript) {
    const char* text = nullptr;
    switch (accessor) {
      case 'p':
        text = subscript ? ".subscript" : "";
        break;
      case 'g':
        text = subscript ? ".subscript.getter" : ".getter";
        break;
      case 's':
        text = subscript ? ".subscript.setter" : ".setter";
        break;
      case 'M':
        text = subscript ? ".subscript.modify" : ".modify";
        break;
      case 'r':
        text = subscript ? ".subscript.read" : ".read";
        break;
      case 'W':
        if (!subscript) {
          text = ".willset";
        }
        break;
      case 'D':
        if (!subscript) {
          text = ".didset";
        }
        break;
      case 'x':
        text = subscript ? ".subscript.yielding_mutate" : ".yielding_mutate";
        break;
      case 'y':
        text = subscript ? ".subscript.yielding_borrow" : ".yielding_borrow";
        break;
      default:
        break;
    }
    if (text == nullptr) {
      return unsupported("this accessor kind is not supported");
    }
    suffix = text;
    return true;
  }

  bool entity_variable() {
    if (at_end()) {
      return syntax("a variable accessor is missing");
    }
    const char accessor = peek();
    ++pos_;
    std::string suffix;
    if (!accessor_suffix(accessor, suffix, false)) {
      return false;
    }
    Node type;
    if (!pop_node(type) ||
        (type.kind != Node::Kind::Type && type.kind != Node::Kind::ElementNode)) {
      if (!failure_) {
        syntax("expected a variable type");
      }
      return false;
    }
    // The stack order is context, declaration name, optional label list, type: an
    // empty-list label list sits between the name and the type just popped.
    if (!stack_.empty() && stack_.back().kind == Node::Kind::EmptyList) {
      stack_.pop_back();
    }
    Node decl;
    if (!pop_node(decl) || decl.kind != Node::Kind::Text) {
      if (!failure_) {
        syntax("expected a declaration name");
      }
      return false;
    }
    Node context;
    if (!pop_node(context) ||
        (context.kind != Node::Kind::Text && context.kind != Node::Kind::Type)) {
      if (!failure_) {
        syntax("expected a context");
      }
      return false;
    }
    Node node;
    node.kind = Node::Kind::Entity;
    node.text = context.text;
    const std::string type_text =
        type.kind == Node::Kind::ElementNode ? element_text(type.element) : type.text;
    if (!add(node.text, ".") || !add(node.text, decl.text) || !add(node.text, suffix) ||
        !add(node.text, " : ") || !add(node.text, type_text)) {
      return false;
    }
    node.depth = type.depth + 1;
    return push_node(std::move(node));
  }

  bool entity_subscript() {
    if (at_end()) {
      return syntax("a subscript accessor is missing");
    }
    const char accessor = peek();
    ++pos_;
    std::string suffix;
    if (!accessor_suffix(accessor, suffix, true)) {
      return false;
    }
    Node type;
    if (!pop_node(type) || type.kind != Node::Kind::Type || !type.is_function_type) {
      if (!failure_) {
        syntax("expected a subscript function type");
      }
      return false;
    }
    std::vector<std::string> labels;
    if (!pop_labels(type.func_params.size(), labels)) {
      return false;
    }
    std::string type_text = type.func_prefix;
    std::string labelled_params;
    if (!apply_labels(type.func_params, labels, labelled_params) || !add(type_text, "(") ||
        !add(type_text, labelled_params) || !add(type_text, ")") ||
        !add(type_text, type.func_suffix) || !add(type_text, " -> ") ||
        !add(type_text, type.func_result)) {
      return false;
    }
    Node context;
    if (!pop_node(context) ||
        (context.kind != Node::Kind::Text && context.kind != Node::Kind::Type)) {
      if (!failure_) {
        syntax("expected a context");
      }
      return false;
    }
    Node node;
    node.kind = Node::Kind::Entity;
    node.text = context.text;
    if (!add(node.text, suffix) || !add(node.text, " : ") || !add(node.text, type_text)) {
      return false;
    }
    node.depth = type.depth + 1;
    return push_node(std::move(node));
  }

  bool entity_constructor() {
    if (at_end()) {
      return syntax("a constructor kind is missing");
    }
    const char kind = peek();
    if (kind == 'd' || kind == 'D') {
      ++pos_;
      Node context;
      if (!pop_node(context) ||
          (context.kind != Node::Kind::Text && context.kind != Node::Kind::Type)) {
        if (!failure_) {
          syntax("expected a context");
        }
        return false;
      }
      Node node;
      node.kind = Node::Kind::Entity;
      node.text = context.text;
      if (!add(node.text, kind == 'd' ? ".deinit" : ".__deallocating_deinit")) {
        return false;
      }
      node.depth = context.depth + 1;
      return push_node(std::move(node));
    }
    if (kind != 'C' && kind != 'c') {
      return unsupported("this 'f' entity kind is not supported");
    }
    ++pos_;
    Node type;
    if (!pop_node(type) || type.kind != Node::Kind::Type || !type.is_function_type) {
      if (!failure_) {
        syntax("expected a constructor function type");
      }
      return false;
    }
    std::vector<std::string> labels;
    if (!pop_labels(type.func_params.size(), labels)) {
      return false;
    }
    Node context;
    if (!pop_node(context) ||
        (context.kind != Node::Kind::Text && context.kind != Node::Kind::Type)) {
      if (!failure_) {
        syntax("expected a context");
      }
      return false;
    }
    Node node;
    node.kind = Node::Kind::Entity;
    node.text = context.text;
    std::string labelled_params;
    if (!apply_labels(type.func_params, labels, labelled_params) ||
        !add(node.text, kind == 'C' ? ".__allocating_init(" : ".init(") ||
        !add(node.text, labelled_params) || !add(node.text, ")") ||
        !add(node.text, type.func_suffix) || !add(node.text, " -> ") ||
        !add(node.text, type.func_result)) {
      return false;
    }
    node.depth = type.depth + 1;
    return push_node(std::move(node));
  }

  bool step_identifier(char first_digit) {
    std::uint64_t length = static_cast<std::uint64_t>(first_digit - '0');
    while (!at_end() && is_digit(peek())) {
      length = length * 10U + static_cast<std::uint64_t>(peek() - '0');
      ++pos_;
      if (length > in_.size()) {
        return syntax("an identifier length is out of range");
      }
    }
    if (length == 0 || pos_ + length > in_.size()) {
      return syntax("an identifier is truncated");
    }
    const std::string_view text = in_.substr(pos_, static_cast<std::size_t>(length));
    if (!is_identifier_start(text.front())) {
      return syntax("an identifier starts with an invalid character");
    }
    for (const char c : text) {
      if (!is_identifier_char(c)) {
        return syntax("an identifier contains an invalid character");
      }
    }
    pos_ += static_cast<std::size_t>(length);
    Node node;
    node.kind = Node::Kind::Text;
    node.text = std::string(text);
    const bool first_node = stack_.empty();
    if (!push_node(node)) {
      return false;
    }
    // The first identifier of a global is its module context; the mangler enters a module
    // in the substitution map when it is mangled, so a later substitution can refer to it
    // before any nominal operator has consumed it as a context.
    if (first_node) {
      return register_substitution(stack_.back());
    }
    return true;
  }

  bool known_standard_type(bool second_set, Node& node) {
    if (at_end()) {
      return syntax("a standard substitution kind is missing");
    }
    const char kind = peek();
    ++pos_;
    const char* name = nullptr;
    const char* canonical = nullptr;
    if (second_set) {
      switch (kind) {
        case 'A':
          name = "Swift.Actor";
          break;
        case 'C':
          name = "Swift.CheckedContinuation";
          break;
        case 'c':
          name = "Swift.UnsafeContinuation";
          break;
        case 'E':
          name = "Swift.CancellationError";
          break;
        case 'e':
          name = "Swift.UnownedSerialExecutor";
          break;
        case 'F':
          name = "Swift.Executor";
          break;
        case 'f':
          name = "Swift.SerialExecutor";
          break;
        case 'G':
          name = "Swift.TaskGroup";
          break;
        case 'g':
          name = "Swift.ThrowingTaskGroup";
          break;
        case 'I':
          name = "Swift.AsyncIteratorProtocol";
          break;
        case 'i':
          name = "Swift.AsyncSequence";
          break;
        case 'J':
          name = "Swift.UnownedJob";
          break;
        case 'M':
          name = "Swift.MainActor";
          break;
        case 'P':
          name = "Swift.TaskPriority";
          break;
        case 'S':
          name = "Swift.AsyncStream";
          break;
        case 's':
          name = "Swift.AsyncThrowingStream";
          break;
        case 'T':
          name = "Swift.Task";
          break;
        case 't':
          name = "Swift.UnsafeCurrentTask";
          break;
        default:
          break;
      }
    } else {
      switch (kind) {
        case 'A':
          name = "Swift.AutoreleasingUnsafeMutablePointer";
          break;
        case 'a':
          name = "Swift.Array";
          break;
        case 'B':
          name = "Swift.BinaryFloatingPoint";
          break;
        case 'b':
          name = "Swift.Bool";
          break;
        case 'D':
          name = "Swift.Dictionary";
          break;
        case 'd':
          name = "Swift.Double";
          canonical = "Swift.Float64";
          break;
        case 'E':
          name = "Swift.Encodable";
          break;
        case 'e':
          name = "Swift.Decodable";
          break;
        case 'F':
          name = "Swift.FloatingPoint";
          break;
        case 'f':
          name = "Swift.Float";
          canonical = "Swift.Float32";
          break;
        case 'G':
          name = "Swift.RandomNumberGenerator";
          break;
        case 'H':
          name = "Swift.Hashable";
          break;
        case 'h':
          name = "Swift.Set";
          break;
        case 'I':
          name = "Swift.DefaultIndices";
          break;
        case 'i':
          name = "Swift.Int";
          break;
        case 'J':
          name = "Swift.Character";
          break;
        case 'j':
          name = "Swift.Numeric";
          break;
        case 'K':
          name = "Swift.BidirectionalCollection";
          break;
        case 'k':
          name = "Swift.RandomAccessCollection";
          break;
        case 'L':
          name = "Swift.Comparable";
          break;
        case 'l':
          name = "Swift.Collection";
          break;
        case 'M':
          name = "Swift.MutableCollection";
          break;
        case 'm':
          name = "Swift.RangeReplaceableCollection";
          break;
        case 'N':
          name = "Swift.ClosedRange";
          break;
        case 'n':
          name = "Swift.Range";
          break;
        case 'O':
          name = "Swift.ObjectIdentifier";
          break;
        case 'P':
          name = "Swift.UnsafePointer";
          break;
        case 'p':
          name = "Swift.UnsafeMutablePointer";
          break;
        case 'Q':
          name = "Swift.Equatable";
          break;
        case 'q':
          name = "Swift.Optional";
          break;
        case 'R':
          name = "Swift.UnsafeBufferPointer";
          break;
        case 'r':
          name = "Swift.UnsafeMutableBufferPointer";
          break;
        case 'S':
          name = "Swift.String";
          break;
        case 's':
          name = "Swift.Substring";
          break;
        case 'T':
          name = "Swift.Sequence";
          break;
        case 't':
          name = "Swift.IteratorProtocol";
          break;
        case 'U':
          name = "Swift.UnsignedInteger";
          break;
        case 'u':
          name = "Swift.UInt";
          break;
        case 'V':
          name = "Swift.UnsafeRawPointer";
          break;
        case 'v':
          name = "Swift.UnsafeMutableRawPointer";
          break;
        case 'W':
          name = "Swift.UnsafeRawBufferPointer";
          break;
        case 'w':
          name = "Swift.UnsafeMutableRawBufferPointer";
          break;
        case 'X':
          name = "Swift.RangeExpression";
          break;
        case 'x':
          name = "Swift.Strideable";
          break;
        case 'Y':
          name = "Swift.RawRepresentable";
          break;
        case 'y':
          name = "Swift.StringProtocol";
          break;
        case 'Z':
          name = "Swift.SignedInteger";
          break;
        case 'z':
          name = "Swift.BinaryInteger";
          break;
        default:
          break;
      }
    }
    if (name == nullptr) {
      return unsupported("an unknown standard substitution kind");
    }
    node.kind = Node::Kind::Type;
    node.text = name;
    node.base_name = canonical != nullptr ? canonical : name;
    return true;
  }

  bool step_standard() {
    if (at_end()) {
      return syntax("a standard substitution is truncated");
    }
    const char next = peek();
    if (next == 'g') {
      ++pos_;
      Node type;
      if (!pop_node(type) || type.kind != Node::Kind::Type) {
        if (!failure_) {
          syntax("expected a type before the optional operator");
        }
        return false;
      }
      Node node;
      node.kind = Node::Kind::Type;
      if (type.is_function_type) {
        node.text = "(";
        if (!add(node.text, type.text) || !add(node.text, ")?")) {
          return false;
        }
      } else {
        node.text = type.text;
        if (!add(node.text, "?")) {
          return false;
        }
      }
      node.depth = type.depth + 1;
      return push_node(std::move(node));
    }
    if (next == 'C' || next == 'o') {
      ++pos_;
      Node node;
      node.kind = Node::Kind::Text;
      node.known_module = true;
      node.text = next == 'C' ? "__C_Synthesized" : "__C";
      return push_node(std::move(node));
    }
    if (is_digit(next)) {
      std::uint64_t count = 0;
      if (!parse_natural(count)) {
        return false;
      }
      if (count > kMaxStackNodes) {
        return syntax("a repeated substitution count is out of range");
      }
      Node repeated;
      if (peek() == 'c') {
        ++pos_;
        if (!known_standard_type(true, repeated)) {
          return false;
        }
      } else if (!known_standard_type(false, repeated)) {
        return false;
      }
      for (std::uint64_t i = 0; i < count; ++i) {
        if (!push_node(repeated)) {
          return false;
        }
      }
      return true;
    }
    Node node;
    if (next == 'c') {
      ++pos_;
      if (!known_standard_type(true, node)) {
        return false;
      }
    } else if (!known_standard_type(false, node)) {
      return false;
    }
    return push_node(std::move(node));
  }

  bool step_builtin() {
    if (at_end()) {
      return syntax("a builtin type is truncated");
    }
    const char kind = peek();
    ++pos_;
    Node node;
    node.kind = Node::Kind::Type;
    if (kind == 'f' || kind == 'i') {
      std::uint64_t size = 0;
      if (!parse_natural(size)) {
        return false;
      }
      if (at_end() || peek() != '_') {
        return syntax("a builtin size is not terminated");
      }
      ++pos_;
      node.text = kind == 'f' ? "Builtin.FPIEEE" : "Builtin.Int";
      if (!add(node.text, std::to_string(size))) {
        return false;
      }
      return push_node(std::move(node));
    }
    if (kind == 'v') {
      std::uint64_t count = 0;
      if (!parse_natural(count)) {
        return false;
      }
      if (at_end() || peek() != '_') {
        return syntax("a builtin vector count is not terminated");
      }
      ++pos_;
      Node base;
      if (!pop_node(base) || base.kind != Node::Kind::Type) {
        if (!failure_) {
          syntax("expected a builtin vector element type");
        }
        return false;
      }
      node.text = "Builtin.Vec";
      // The element spelling drops the `Builtin.` prefix: `Builtin.Vec4xInt8`, not
      // `Builtin.Vec4xBuiltin.Int8`.
      std::string_view element_text = base.text;
      constexpr std::string_view kBuiltinPrefix = "Builtin.";
      if (element_text.size() >= kBuiltinPrefix.size() &&
          element_text.substr(0, kBuiltinPrefix.size()) == kBuiltinPrefix) {
        element_text = element_text.substr(kBuiltinPrefix.size());
      }
      if (!add(node.text, std::to_string(count)) || !add(node.text, "x") ||
          !add(node.text, element_text)) {
        return false;
      }
      node.depth = base.depth + 1;
      return push_node(std::move(node));
    }
    const char* name = nullptr;
    switch (kind) {
      case 'A':
        name = "Builtin.ImplicitActor";
        break;
      case 'B':
        name = "Builtin.UnsafeValueBuffer";
        break;
      case 'b':
        name = "Builtin.BridgeObject";
        break;
      case 'c':
        name = "Builtin.RawUnsafeContinuation";
        break;
      case 'D':
        name = "Builtin.DefaultActorStorage";
        break;
      case 'd':
        name = "Builtin.NonDefaultDistributedActorStorage";
        break;
      case 'e':
        name = "Builtin.Executor";
        break;
      case 'I':
        name = "Builtin.IntLiteral";
        break;
      case 'j':
        name = "Builtin.Job";
        break;
      case 'O':
        name = "Builtin.UnknownObject";
        break;
      case 'o':
        name = "Builtin.NativeObject";
        break;
      case 'P':
        name = "Builtin.PackIndex";
        break;
      case 'p':
        name = "Builtin.RawPointer";
        break;
      case 't':
        name = "Builtin.SILToken";
        break;
      case 'w':
        name = "Builtin.Word";
        break;
      default:
        break;
    }
    if (name == nullptr) {
      return unsupported("an unknown builtin type kind");
    }
    node.text = name;
    return push_node(std::move(node));
  }

  bool step_tuple() {
    Node node;
    node.kind = Node::Kind::Type;
    node.is_tuple = true;
    if (!stack_.empty() && stack_.back().kind == Node::Kind::EmptyList) {
      stack_.pop_back();
      node.text = "()";
      return push_node(std::move(node));
    }
    std::vector<Element> tail;
    bool found_separator = false;
    while (!stack_.empty()) {
      if (stack_.back().kind == Node::Kind::Separator) {
        stack_.pop_back();
        found_separator = true;
        break;
      }
      Element element;
      if (!pop_element(element)) {
        return false;
      }
      tail.push_back(element);
      if (tail.size() > kMaxStackNodes) {
        return too_deep();
      }
    }
    if (!found_separator) {
      return syntax("a tuple list has no separator");
    }
    Element head;
    if (!pop_element(head)) {
      return false;
    }
    node.elements.push_back(head);
    for (std::size_t i = tail.size(); i > 0; --i) {
      node.elements.push_back(tail[i - 1]);
    }
    node.text = "(";
    int depth = 1;
    for (const Element& element : node.elements) {
      if (element.depth > depth) {
        depth = element.depth;
      }
      if (!add(node.text, element_text(element))) {
        return false;
      }
      if (&element != &node.elements.back()) {
        if (!add(node.text, ", ")) {
          return false;
        }
      }
    }
    if (!add(node.text, ")")) {
      return false;
    }
    node.depth = depth + 1;
    return push_node(std::move(node));
  }

  bool step_bound_generic() {
    std::vector<Node> popped;
    while (!stack_.empty() && stack_.back().kind != Node::Kind::EmptyList) {
      Node node;
      if (!pop_node(node)) {
        return false;
      }
      if (node.kind != Node::Kind::Type && node.kind != Node::Kind::ElementNode &&
          node.kind != Node::Kind::Separator) {
        return syntax("unexpected node in generic arguments");
      }
      popped.push_back(std::move(node));
      if (popped.size() > kMaxStackNodes) {
        return too_deep();
      }
    }
    if (stack_.empty()) {
      return syntax("generic arguments have no list marker");
    }
    stack_.pop_back();
    if (popped.empty()) {
      return syntax("a bound generic type has no arguments");
    }
    std::vector<std::vector<Node>> levels;
    levels.emplace_back();
    for (std::size_t i = popped.size(); i > 0; --i) {
      Node& node = popped[i - 1];
      if (node.kind == Node::Kind::Separator) {
        levels.emplace_back();
      } else {
        levels.back().push_back(node);
      }
    }
    if (levels.size() != 1 || levels.front().empty()) {
      for (const std::vector<Node>& level : levels) {
        if (level.empty()) {
          return syntax("a bound generic type has an empty argument level");
        }
      }
      return unsupported("a nested bound generic type is not supported");
    }
    Node base;
    if (!pop_node(base) || base.kind != Node::Kind::Type) {
      if (!failure_) {
        syntax("expected a generic base type");
      }
      return false;
    }
    const std::vector<Node>& args = levels.front();
    Node node;
    node.kind = Node::Kind::Type;
    int depth = base.depth;
    std::vector<std::string> arg_texts;
    for (const Node& arg : args) {
      if (arg.depth > depth) {
        depth = arg.depth;
      }
      if (arg.kind == Node::Kind::ElementNode) {
        std::string text;
        if (arg.element.inout) {
          text += "inout ";
        }
        if (arg.element.is_const) {
          text += "_const ";
        }
        text += arg.element.type_text;
        if (arg.element.variadic) {
          text += "...";
        }
        arg_texts.push_back(text);
      } else {
        arg_texts.push_back(arg.text);
      }
    }
    if (base.base_name == "Swift.Array" && arg_texts.size() == 1) {
      node.text = "[";
      if (!add(node.text, arg_texts.front()) || !add(node.text, "]")) {
        return false;
      }
    } else if (base.base_name == "Swift.Dictionary" && arg_texts.size() == 2) {
      node.text = "[";
      if (!add(node.text, arg_texts[0]) || !add(node.text, " : ") ||
          !add(node.text, arg_texts[1]) || !add(node.text, "]")) {
        return false;
      }
    } else if (base.base_name == "Swift.Optional" && arg_texts.size() == 1) {
      const bool function_arg =
          args.front().kind == Node::Kind::Type && args.front().is_function_type;
      if (function_arg) {
        node.text = "(";
      }
      if (!add(node.text, arg_texts.front())) {
        return false;
      }
      if (!add(node.text, function_arg ? ")?" : "?")) {
        return false;
      }
    } else {
      node.text = base.text;
      if (!add(node.text, "<")) {
        return false;
      }
      for (std::size_t i = 0; i < arg_texts.size(); ++i) {
        if (i > 0 && !add(node.text, ", ")) {
          return false;
        }
        if (!add(node.text, arg_texts[i])) {
          return false;
        }
      }
      if (!add(node.text, ">")) {
        return false;
      }
    }
    node.depth = depth + 1;
    if (!register_substitution(node)) {
      return false;
    }
    return push_node(std::move(node));
  }

  bool step_existential() {
    Node node;
    node.kind = Node::Kind::Type;
    node.is_existential = true;
    if (!stack_.empty() && stack_.back().kind == Node::Kind::EmptyList) {
      stack_.pop_back();
      node.text = "Any";
      return push_node(std::move(node));
    }
    std::vector<std::string> tail;
    bool found_separator = false;
    while (!stack_.empty()) {
      if (stack_.back().kind == Node::Kind::Separator) {
        stack_.pop_back();
        found_separator = true;
        break;
      }
      std::string protocol;
      if (!pop_protocol_text(protocol)) {
        return false;
      }
      tail.push_back(protocol);
    }
    if (!found_separator) {
      return syntax("a protocol list has no separator");
    }
    std::string head;
    if (!pop_protocol_text(head)) {
      return false;
    }
    node.text = head;
    for (std::size_t i = tail.size(); i > 0; --i) {
      if (!add(node.text, " & ") || !add(node.text, tail[i - 1])) {
        return false;
      }
    }
    node.depth = 2;
    return push_node(std::move(node));
  }

  bool step(char c) {
    if (c >= '1' && c <= '9') {
      return step_identifier(c);
    }
    switch (c) {
      case '0':
        return unsupported("word substitutions and Punycode identifiers are not supported");
      case '_': {
        Node node;
        node.kind = Node::Kind::Separator;
        return push_node(std::move(node));
      }
      case 'y': {
        Node node;
        node.kind = Node::Kind::EmptyList;
        return push_node(std::move(node));
      }
      case 's': {
        Node node;
        node.kind = Node::Kind::Text;
        node.known_module = true;
        node.text = "Swift";
        return push_node(std::move(node));
      }
      case 'S':
        return step_standard();
      case 'B':
        return step_builtin();
      case 'A': {
        if (at_end()) {
          return syntax("a substitution is truncated");
        }
        std::uint64_t index = 0;
        if (peek() >= 'a' && peek() <= 'z') {
          return unsupported("a consecutive substitution list is not supported");
        }
        if (peek() >= 'A' && peek() <= 'Z') {
          index = static_cast<std::uint64_t>(peek() - 'A');
          ++pos_;
        } else {
          std::uint64_t value = 0;
          if (!parse_index(value)) {
            return false;
          }
          index = value + 26;
        }
        if (index >= substitutions_.size()) {
          return syntax("a substitution index is out of range");
        }
        return push_node(substitutions_[static_cast<std::size_t>(index)]);
      }
      case 'C':
      case 'O':
      case 'V':
      case 'P':
        return make_nominal();
      case 'X': {
        if (at_end()) {
          return syntax("a special function type is truncated");
        }
        const char kind = peek();
        if (kind == 'Y') {
          ++pos_;
          return make_nominal();
        }
        const char* prefix = nullptr;
        switch (kind) {
          case 'E':
            prefix = "";
            break;
          case 'C':
            prefix = "@convention(c) ";
            break;
          case 'B':
            prefix = "@convention(block) ";
            break;
          case 'f':
            prefix = "@convention(thin) ";
            break;
          default:
            break;
        }
        if (prefix == nullptr) {
          return unsupported("this special function type kind is not supported");
        }
        ++pos_;
        return build_function_type(prefix);
      }
      case 'c':
        return build_function_type("");
      case 'F':
        return entity_function();
      case 'v':
        return entity_variable();
      case 'i':
        return entity_subscript();
      case 'f':
        return entity_constructor();
      case 'Z': {
        Node entity;
        if (!pop_node(entity) || entity.kind != Node::Kind::Entity) {
          if (!failure_) {
            syntax("expected an entity before the static marker");
          }
          return false;
        }
        Node node;
        node.kind = Node::Kind::Entity;
        node.text = "static ";
        if (!add(node.text, entity.text)) {
          return false;
        }
        node.depth = entity.depth;
        return push_node(std::move(node));
      }
      case 'D': {
        Node type;
        if (!pop_node(type) || type.kind != Node::Kind::Type) {
          if (!failure_) {
            syntax("expected a type before the debugger marker");
          }
          return false;
        }
        return push_node(type);
      }
      case 't':
        return step_tuple();
      case 'G':
        return step_bound_generic();
      case 'p':
        return step_existential();
      case 'm': {
        Node type;
        if (!pop_node(type) || type.kind != Node::Kind::Type) {
          if (!failure_) {
            syntax("expected a type before the metatype operator");
          }
          return false;
        }
        Node node;
        node.kind = Node::Kind::Type;
        // A function type's metatype is `(() -> ()).Type`, not `() -> ().Type`,
        // and an existential metatype is spelled `.Protocol` (`Test.P.Protocol`).
        if (type.is_function_type && !add(node.text, "(")) {
          return false;
        }
        if (!add(node.text, type.text) || (type.is_function_type && !add(node.text, ")")) ||
            !add(node.text, type.is_existential ? ".Protocol" : ".Type")) {
          return false;
        }
        node.depth = type.depth + 1;
        return push_node(std::move(node));
      }
      case 'x': {
        Node node;
        node.kind = Node::Kind::Type;
        node.text = "A";
        return push_node(std::move(node));
      }
      case 'q': {
        std::uint64_t depth = 0;
        std::uint64_t index = 0;
        bool self = false;
        if (!parse_generic_param_index(depth, index, self)) {
          return false;
        }
        std::string name;
        if (!generic_param_name(depth, index, self, name)) {
          return false;
        }
        Node node;
        node.kind = Node::Kind::Type;
        node.text = name;
        return push_node(std::move(node));
      }
      case 'R': {
        if (at_end()) {
          return syntax("a requirement is truncated");
        }
        const char next = peek();
        if (next != 'z' && next != 'd' && next != '_' && !is_digit(next)) {
          return unsupported("this generic requirement kind is not supported");
        }
        std::string protocol;
        if (!pop_protocol_text(protocol)) {
          return false;
        }
        std::uint64_t depth = 0;
        std::uint64_t index = 0;
        bool self = false;
        if (!parse_generic_param_index(depth, index, self)) {
          return false;
        }
        std::string name;
        if (!generic_param_name(depth, index, self, name)) {
          return false;
        }
        Node node;
        node.kind = Node::Kind::RequirementNode;
        node.text = name;
        if (!add(node.text, ": ") || !add(node.text, protocol)) {
          return false;
        }
        return push_node(std::move(node));
      }
      case 'l':
        return build_signature({1});
      case 'r': {
        std::vector<std::uint64_t> counts;
        while (!at_end() && peek() != 'l') {
          if (peek() == 'z') {
            ++pos_;
            counts.push_back(0);
          } else if (peek() == '_' || is_digit(peek())) {
            std::uint64_t value = 0;
            if (!parse_index(value)) {
              return false;
            }
            counts.push_back(value + 1);
          } else {
            return syntax("a generic signature count is malformed");
          }
          if (counts.size() > 16) {
            return too_deep();
          }
        }
        if (at_end()) {
          return syntax("a generic signature is not terminated");
        }
        ++pos_;
        if (counts.empty()) {
          counts.push_back(1);
        }
        return build_signature(counts);
      }
      case 'Y': {
        if (at_end()) {
          return syntax("a function attribute is truncated");
        }
        const char kind = peek();
        ++pos_;
        Node node;
        node.kind = Node::Kind::FlagNode;
        if (kind == 'a') {
          node.flag.kind = FlagKind::Async;
          return push_node(std::move(node));
        }
        if (kind == 'b') {
          node.flag.kind = FlagKind::Sendable;
          return push_node(std::move(node));
        }
        if (kind == 'K' || kind == 'c') {
          Node type;
          if (!pop_node(type) || type.kind != Node::Kind::Type) {
            if (!failure_) {
              syntax("expected a type in a function attribute");
            }
            return false;
          }
          node.flag.kind = kind == 'K' ? FlagKind::ThrowsType : FlagKind::Actor;
          node.flag.text = type.text;
          node.depth = type.depth;
          return push_node(std::move(node));
        }
        if (kind == 't') {
          Element element;
          if (!pop_element(element)) {
            return false;
          }
          element.is_const = true;
          element.depth += 1;
          Node element_node;
          element_node.kind = Node::Kind::ElementNode;
          element_node.element = element;
          element_node.depth = element.depth;
          return push_node(std::move(element_node));
        }
        return unsupported("this function attribute is not supported");
      }
      case 'K': {
        Node node;
        node.kind = Node::Kind::FlagNode;
        node.flag.kind = FlagKind::Throws;
        return push_node(std::move(node));
      }
      case 'd':
      case 'z': {
        Element element;
        if (!pop_element(element)) {
          return false;
        }
        if (c == 'd') {
          element.variadic = true;
        } else {
          element.inout = true;
        }
        Node node;
        node.kind = Node::Kind::ElementNode;
        node.element = element;
        node.depth = element.depth;
        return push_node(std::move(node));
      }
      case 'h':
        return unsupported("the shared parameter convention is not supported");
      case '$': {
        bool negative = false;
        if (!at_end() && peek() == 'n') {
          ++pos_;
          negative = true;
        }
        std::uint64_t value = 0;
        if (!parse_index(value)) {
          return false;
        }
        if (negative && value == 0) {
          return syntax("a negative integer type of zero");
        }
        Node node;
        node.kind = Node::Kind::Type;
        node.text = negative ? "-" : "";
        if (!add(node.text, std::to_string(value))) {
          return false;
        }
        return push_node(std::move(node));
      }
      default: {
        std::string message = "the Swift mangling operator '";
        message += c;
        message += "' is not supported";
        return unsupported(message);
      }
    }
  }

  std::string_view in_;
  const DemangleOptions& options_;
  std::size_t pos_ = 0;
  std::vector<Node> stack_;
  std::vector<Node> substitutions_;
  std::optional<Failure> failure_;
};

}  // namespace

bool is_swift_name(std::string_view name) noexcept {
  const std::string_view spelling = swift_spelling(name);
  return spelling.size() >= 2 && spelling[0] == '$' && (spelling[1] == 's' || spelling[1] == 'S');
}

Result<std::string> demangle_swift(std::string_view name, const DemangleOptions& options) {
  if (name.size() > options.max_input_bytes) {
    return make_error<std::string>(Status::InvalidInput, "demangle.too_long",
                                   "the name is longer than the limit");
  }
  const std::string_view spelling = swift_spelling(name);
  if (spelling.size() >= 2 && spelling[0] == '_' && spelling[1] == 'T') {
    return make_error<std::string>(Status::InvalidInput, "demangle.unsupported",
                                   "the pre-4.2 _T Swift mangling is not supported");
  }
  if (!is_swift_name(name)) {
    return make_error<std::string>(Status::InvalidInput, "demangle.not_mangled",
                                   "the name does not start with $s or $S");
  }
  SwiftParser parser(spelling, options);
  return parser.run();
}

}  // namespace donkey
