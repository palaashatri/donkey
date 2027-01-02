#include "donkey/project/sarif.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <map>
#include <set>

#include "donkey/core/checked.h"
#include "donkey/core/json.h"

namespace donkey {

namespace {

constexpr std::string_view kSarifSchema = "https://json.schemastore.org/sarif-2.1.0.json";
constexpr std::string_view kSarifVersion = "2.1.0";

bool is_valid_sarif_level(std::string_view level) noexcept {
  return level == "error" || level == "warning" || level == "note" || level == "none";
}

std::string format_hex(std::uint64_t value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "0x%llx", static_cast<unsigned long long>(value));
  return std::string(buf);
}

bool parse_nonneg_decimal_or_exp(std::string_view text, std::uint64_t& out) {
  if (text.empty()) {
    return false;
  }
  const auto res = std::from_chars(text.data(), text.data() + text.size(), out, 10);
  if (res.ec == std::errc{} && res.ptr == text.data() + text.size()) {
    return true;
  }
  const std::size_t exp_pos = text.find_first_of("eE");
  const std::string_view mant = exp_pos == std::string_view::npos ? text : text.substr(0, exp_pos);
  int exp_val = 0;
  if (exp_pos != std::string_view::npos) {
    std::string_view exp_str = text.substr(exp_pos + 1);
    if (exp_str.empty()) {
      return false;
    }
    if (exp_str[0] == '+') {
      exp_str.remove_prefix(1);
    }
    const auto eres = std::from_chars(exp_str.data(), exp_str.data() + exp_str.size(), exp_val);
    if (eres.ec != std::errc{} || eres.ptr != exp_str.data() + exp_str.size() || exp_val < -64 ||
        exp_val > 64) {
      return false;
    }
  }
  if (mant.empty() || mant[0] == '-' || mant[0] == '+') {
    return false;
  }
  std::string digits;
  std::size_t frac = 0;
  bool seen_dot = false;
  for (char ch : mant) {
    if (ch == '.' && !seen_dot) {
      seen_dot = true;
    } else if (ch >= '0' && ch <= '9') {
      digits.push_back(ch);
      if (seen_dot) {
        ++frac;
      }
    } else {
      return false;
    }
  }
  if (digits.empty()) {
    return false;
  }
  const std::int64_t shift = static_cast<std::int64_t>(exp_val) - static_cast<std::int64_t>(frac);
  if (shift >= 0) {
    digits.append(static_cast<std::size_t>(shift), '0');
  } else {
    const auto trim_len = static_cast<std::size_t>(-shift);
    if (trim_len >= digits.size()) {
      if (!std::all_of(digits.begin(), digits.end(), [](char c) { return c == '0'; })) {
        return false;
      }
      digits = "0";
    } else {
      if (!std::all_of(digits.end() - static_cast<std::ptrdiff_t>(trim_len), digits.end(),
                       [](char c) { return c == '0'; })) {
        return false;
      }
      digits.resize(digits.size() - trim_len);
    }
  }
  const auto f = std::from_chars(digits.data(), digits.data() + digits.size(), out, 10);
  return f.ec == std::errc{} && f.ptr == digits.data() + digits.size();
}

Result<std::optional<std::uint64_t>> parse_optional_u64_checked(const JsonValue* value,
                                                                const char* field_name) {
  if (value == nullptr) {
    return std::optional<std::uint64_t>{std::nullopt};
  }
  if (!value->is_number() && !value->is_string()) {
    return Diagnostic::make(Status::InvalidInput, "sarif.bad_number",
                            std::string(field_name) + " must be a non-negative integer");
  }
  std::string_view text = value->text;
  if (text.empty()) {
    return Diagnostic::make(Status::InvalidInput, "sarif.bad_number",
                            std::string(field_name) + " must not be empty");
  }
  // SARIF 2.1.0 uses numeric -1 to mean "unknown / not set" for byteOffset, absoluteAddress,
  // and artifactLocation.index. Other negative values remain invalid.
  if (value->is_number() && text[0] == '-') {
    std::uint64_t magnitude = 0;
    if (parse_nonneg_decimal_or_exp(text.substr(1), magnitude) && magnitude == 1U) {
      return std::optional<std::uint64_t>{std::nullopt};
    }
    return Diagnostic::make(
        Status::InvalidInput, "sarif.bad_number",
        std::string(field_name) + " is not a valid non-negative 64-bit integer");
  }
  int base = 10;
  if (value->is_string() && text.size() > 2 && text[0] == '0' &&
      (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    text.remove_prefix(2);
  }
  if (text.empty()) {
    return Diagnostic::make(Status::InvalidInput, "sarif.bad_number",
                            std::string(field_name) + " must not be empty");
  }
  std::uint64_t parsed = 0;
  if (base == 16) {
    const auto res = std::from_chars(text.data(), text.data() + text.size(), parsed, 16);
    if (res.ec == std::errc{} && res.ptr == text.data() + text.size()) {
      return std::optional<std::uint64_t>{parsed};
    }
  } else if (value->is_string()) {
    const auto res = std::from_chars(text.data(), text.data() + text.size(), parsed, 10);
    if (res.ec == std::errc{} && res.ptr == text.data() + text.size()) {
      return std::optional<std::uint64_t>{parsed};
    }
  } else if (parse_nonneg_decimal_or_exp(text, parsed)) {
    return std::optional<std::uint64_t>{parsed};
  }
  return Diagnostic::make(Status::InvalidInput, "sarif.bad_number",
                          std::string(field_name) + " is not a valid non-negative 64-bit integer");
}

}  // namespace

const char* sarif_level_for_status(Status status) noexcept {
  switch (status) {
    case Status::Success:
      return "none";
    case Status::Partial:
    case Status::Unsupported:
      return "warning";
    case Status::InvalidInput:
    case Status::ResourceLimit:
    case Status::Cancelled:
    case Status::PermissionDenied:
    case Status::CorruptProject:
    case Status::InternalError:
      return "error";
  }
  return "note";
}

SarifResult sarif_result_from_diagnostic(const Diagnostic& diagnostic,
                                         std::string_view artifact_uri) {
  SarifResult out;
  out.rule_id = diagnostic.code.empty() ? "donkey.diagnostic" : diagnostic.code;
  out.level = sarif_level_for_status(diagnostic.status);
  out.message = diagnostic.message;
  out.artifact_uri = std::string(artifact_uri);
  out.file_offset = diagnostic.offset;
  return out;
}

Result<std::string> export_sarif(const SarifDocument& document, const SarifLimits& limits) {
  if (document.results.size() > limits.max_results) {
    return Diagnostic::make(Status::ResourceLimit, "sarif.too_many_results",
                            "SARIF result count exceeds configured limit");
  }

  // Sort results deterministically by rule_id, artifact_uri, address, file_offset, message.
  std::vector<const SarifResult*> ordered;
  ordered.reserve(document.results.size());
  std::set<std::string> rule_ids;
  for (const SarifResult& res : document.results) {
    if (!is_valid_sarif_level(res.level)) {
      return Diagnostic::make(Status::InvalidInput, "sarif.invalid_level",
                              "SARIF result level must be error, warning, note, or none");
    }
    ordered.push_back(&res);
    if (!res.rule_id.empty()) {
      rule_ids.insert(res.rule_id);
    }
  }
  std::sort(ordered.begin(), ordered.end(), [](const SarifResult* a, const SarifResult* b) {
    if (a->rule_id != b->rule_id) {
      return a->rule_id < b->rule_id;
    }
    if (a->artifact_uri != b->artifact_uri) {
      return a->artifact_uri < b->artifact_uri;
    }
    if (a->address != b->address) {
      return a->address < b->address;
    }
    if (a->file_offset != b->file_offset) {
      return a->file_offset < b->file_offset;
    }
    if (a->level != b->level) {
      return a->level < b->level;
    }
    return a->message < b->message;
  });

  std::string out;
  const auto check_size = [&]() -> bool { return out.size() <= limits.max_bytes; };
  auto too_large = []() {
    return Diagnostic::make(Status::ResourceLimit, "sarif.too_large",
                            "Serialized SARIF output exceeds configured byte limit");
  };
  out += "{\n";
  out += "  \"$schema\": " + json_quote_utf8(kSarifSchema) + ",\n";
  out += "  \"version\": " + json_quote_utf8(kSarifVersion) + ",\n";
  out += "  \"runs\": [\n";
  out += "    {\n";
  out += "      \"tool\": {\n";
  out += "        \"driver\": {\n";
  out += "          \"name\": " +
         json_quote_utf8(document.tool_name.empty() ? "donkey" : document.tool_name);
  if (!document.tool_version.empty()) {
    out += ",\n          \"version\": " + json_quote_utf8(document.tool_version);
  }
  if (!rule_ids.empty()) {
    out += ",\n          \"rules\": [\n";
    bool first_rule = true;
    for (const std::string& id : rule_ids) {
      if (!first_rule) {
        out += ",\n";
      }
      first_rule = false;
      out += "            { \"id\": " + json_quote_utf8(id) + " }";
      if (!check_size()) {
        return too_large();
      }
    }
    out += "\n          ]";
  }
  out += "\n        }\n";
  out += "      },\n";

  if (!document.artifact_uri.empty() || !document.image_sha256.empty()) {
    out += "      \"artifacts\": [\n";
    out += "        {\n";
    out += "          \"location\": { \"uri\": " + json_quote_utf8(document.artifact_uri) + " }";
    if (!document.image_sha256.empty()) {
      out += ",\n          \"hashes\": { \"sha-256\": " + json_quote_utf8(document.image_sha256) +
             " }";
    }
    out += "\n        }\n";
    out += "      ],\n";
  }

  out += "      \"results\": [";
  if (!ordered.empty()) {
    out += "\n";
  }
  for (std::size_t i = 0; i < ordered.size(); ++i) {
    const SarifResult& r = *ordered[i];
    if (i > 0) {
      out += ",\n";
    }
    out += "        {\n";
    out += "          \"ruleId\": " + json_quote_utf8(r.rule_id) + ",\n";
    out += "          \"level\": " + json_quote_utf8(r.level) + ",\n";
    out += "          \"message\": { \"text\": " + json_quote_utf8(r.message) + " }";

    const std::string uri = r.artifact_uri.empty() ? document.artifact_uri : r.artifact_uri;
    if (uri.empty() && !r.address.has_value() && r.file_offset.has_value()) {
      return Diagnostic::make(Status::InvalidInput, "sarif.invalid_location",
                              "SARIF physicalLocation requires an artifactLocation or address");
    }
    if (!uri.empty() || r.file_offset.has_value() || r.address.has_value()) {
      out += ",\n          \"locations\": [\n";
      out += "            {\n";
      out += "              \"physicalLocation\": {\n";
      bool need_comma = false;
      if (!uri.empty()) {
        out += "                \"artifactLocation\": { \"uri\": " + json_quote_utf8(uri) + " }";
        need_comma = true;
      }
      if (r.file_offset.has_value()) {
        if (need_comma) {
          out += ",\n";
        }
        out += "                \"region\": { \"byteOffset\": " + std::to_string(*r.file_offset) +
               " }";
        need_comma = true;
      }
      if (r.address.has_value()) {
        if (need_comma) {
          out += ",\n";
        }
        out += "                \"address\": { \"absoluteAddress\": " + std::to_string(*r.address) +
               ", \"name\": " + json_quote_utf8(format_hex(*r.address)) + " }";
      }
      out += "\n              }\n";
      out += "            }\n";
      out += "          ]";
    }
    out += "\n        }";
    if (!check_size()) {
      return too_large();
    }
  }
  if (!ordered.empty()) {
    out += "\n      ";
  }
  out += "]\n";
  out += "    }\n";
  out += "  ]\n";
  out += "}\n";

  if (!check_size()) {
    return too_large();
  }
  return out;
}

Result<SarifDocument> import_sarif(std::string_view json_text, const SarifLimits& limits) {
  if (json_text.size() > limits.max_bytes) {
    return Diagnostic::make(Status::ResourceLimit, "sarif.too_large",
                            "SARIF input exceeds configured byte limit");
  }

  JsonLimits json_limits;
  json_limits.max_bytes = limits.max_bytes;
  auto parsed = parse_json(json_text, json_limits);
  if (!parsed) {
    return Diagnostic::make(Status::InvalidInput, "sarif.invalid_json",
                            "SARIF input is not valid JSON: " + parsed.diagnostic().message);
  }
  const JsonValue& root = parsed.value();
  if (!root.is_object()) {
    return Diagnostic::make(Status::InvalidInput, "sarif.bad_root",
                            "SARIF root value must be a JSON object");
  }

  const JsonValue* version = root.find("version");
  if (version == nullptr || !version->is_string() || version->text != kSarifVersion) {
    return Diagnostic::make(Status::Unsupported, "sarif.unsupported_version",
                            "Only SARIF version 2.1.0 is supported");
  }

  const JsonValue* runs = root.find("runs");
  if (runs == nullptr || !runs->is_array()) {
    return Diagnostic::make(Status::InvalidInput, "sarif.missing_runs",
                            "SARIF document must contain a runs array");
  }
  if (runs->items.size() > limits.max_runs) {
    return Diagnostic::make(Status::ResourceLimit, "sarif.too_many_runs",
                            "SARIF runs array exceeds configured limit");
  }

  SarifDocument doc;
  if (runs->items.empty()) {
    return doc;
  }

  const JsonValue& run = runs->items.front();
  if (!run.is_object()) {
    return Diagnostic::make(Status::InvalidInput, "sarif.bad_run",
                            "SARIF run entry must be an object");
  }

  std::map<std::string, std::string> rule_default_levels;
  if (const JsonValue* tool = run.find("tool")) {
    if (const JsonValue* driver = tool->find("driver")) {
      if (const JsonValue* name = driver->find("name"); name != nullptr && name->is_string()) {
        doc.tool_name = name->text;
      }
      if (const JsonValue* ver = driver->find("version"); ver != nullptr && ver->is_string()) {
        doc.tool_version = ver->text;
      }
      if (const JsonValue* rules = driver->find("rules"); rules != nullptr && rules->is_array()) {
        for (const JsonValue& rule : rules->items) {
          if (!rule.is_object()) {
            continue;
          }
          const JsonValue* id = rule.find("id");
          const JsonValue* cfg = rule.find("defaultConfiguration");
          const JsonValue* lvl = cfg != nullptr ? cfg->find("level") : nullptr;
          if (id != nullptr && id->is_string() && lvl != nullptr && lvl->is_string() &&
              is_valid_sarif_level(lvl->text)) {
            rule_default_levels[id->text] = lvl->text;
          }
        }
      }
    }
  }

  std::vector<std::string> artifact_uris;
  if (const JsonValue* artifacts = run.find("artifacts");
      artifacts != nullptr && artifacts->is_array()) {
    artifact_uris.reserve(artifacts->items.size());
    for (std::size_t i = 0; i < artifacts->items.size(); ++i) {
      const JsonValue& art = artifacts->items[i];
      std::string a_uri;
      if (art.is_object()) {
        if (const JsonValue* loc = art.find("location")) {
          if (const JsonValue* uri = loc->find("uri"); uri != nullptr && uri->is_string()) {
            a_uri = uri->text;
          }
        }
        if (i == 0) {
          doc.artifact_uri = a_uri;
          if (const JsonValue* hashes = art.find("hashes")) {
            if (const JsonValue* sha = hashes->find("sha-256");
                sha != nullptr && sha->is_string()) {
              doc.image_sha256 = sha->text;
            }
          }
        }
      }
      artifact_uris.push_back(std::move(a_uri));
    }
  }

  const JsonValue* results = run.find("results");
  if (results == nullptr) {
    return doc;
  }
  if (!results->is_array()) {
    return Diagnostic::make(Status::InvalidInput, "sarif.bad_results",
                            "SARIF results field must be an array");
  }
  if (results->items.size() > limits.max_results) {
    return Diagnostic::make(Status::ResourceLimit, "sarif.too_many_results",
                            "SARIF results array exceeds configured limit");
  }

  std::size_t effective_uri_budget = limits.max_resolved_uri_bytes;
  if (effective_uri_budget == 0) {
    constexpr std::uint64_t kMinUriBudget = 1U * 1024U * 1024U;
    const std::uint64_t max_bytes_u64 = static_cast<std::uint64_t>(limits.max_bytes);
    std::uint64_t scaled = 0;
    if (!checked::mul_overflow(static_cast<std::uint64_t>(json_text.size()), std::uint64_t{4},
                               scaled)) {
      scaled = std::max<std::uint64_t>(scaled, kMinUriBudget);
    } else {
      scaled = max_bytes_u64;
    }
    effective_uri_budget = static_cast<std::size_t>(std::min<std::uint64_t>(max_bytes_u64, scaled));
  }
  std::size_t resolved_uri_bytes = 0;

  doc.results.reserve(results->items.size());
  for (const JsonValue& item : results->items) {
    if (!item.is_object()) {
      return Diagnostic::make(Status::InvalidInput, "sarif.bad_result",
                              "SARIF result entry must be an object");
    }
    SarifResult r;
    r.level = "warning";  // SARIF 2.1.0 default when neither result nor rule specifies a level.
    if (const JsonValue* rule = item.find("ruleId"); rule != nullptr && rule->is_string()) {
      r.rule_id = rule->text;
      if (const auto def = rule_default_levels.find(r.rule_id); def != rule_default_levels.end()) {
        r.level = def->second;
      }
    }
    if (const JsonValue* level = item.find("level"); level != nullptr && level->is_string()) {
      if (!is_valid_sarif_level(level->text)) {
        return Diagnostic::make(Status::InvalidInput, "sarif.invalid_level",
                                "SARIF result level must be error, warning, note, or none");
      }
      r.level = level->text;
    }
    if (const JsonValue* msg = item.find("message")) {
      if (const JsonValue* text = msg->find("text"); text != nullptr && text->is_string()) {
        r.message = text->text;
      }
    }
    auto assign_uri = [&](std::string_view candidate) -> Result<void> {
      if (candidate.size() > effective_uri_budget - resolved_uri_bytes) {
        return Diagnostic::make(Status::ResourceLimit, "sarif.uri_storage_limit",
                                "resolved SARIF artifact URIs exceed configured storage limit");
      }
      resolved_uri_bytes += candidate.size();
      r.artifact_uri.assign(candidate.data(), candidate.size());
      return Result<void>();
    };
    if (const JsonValue* locs = item.find("locations");
        locs != nullptr && locs->is_array() && !locs->items.empty()) {
      if (const JsonValue* phys = locs->items.front().find("physicalLocation")) {
        if (const JsonValue* art = phys->find("artifactLocation")) {
          if (const JsonValue* uri = art->find("uri"); uri != nullptr && uri->is_string()) {
            auto assigned = assign_uri(uri->text);
            if (!assigned) {
              return assigned.diagnostic();
            }
          } else if (const JsonValue* idx_val = art->find("index")) {
            auto idx = parse_optional_u64_checked(idx_val, "artifactLocation.index");
            if (!idx) {
              return Diagnostic::make(Status::InvalidInput, "sarif.bad_artifact_index",
                                      "SARIF artifactLocation.index is invalid or out of range");
            }
            if (idx.value().has_value()) {
              if (idx.value().value() >= artifact_uris.size()) {
                return Diagnostic::make(Status::InvalidInput, "sarif.bad_artifact_index",
                                        "SARIF artifactLocation.index is invalid or out of range");
              }
              const std::string& resolved_uri =
                  artifact_uris[static_cast<std::size_t>(*idx.value())];
              if (resolved_uri.empty() && *idx.value() != 0) {
                return Diagnostic::make(
                    Status::InvalidInput, "sarif.missing_artifact_uri",
                    "SARIF artifactLocation.index references an artifact without a URI");
              }
              auto assigned = assign_uri(resolved_uri);
              if (!assigned) {
                return assigned.diagnostic();
              }
            }
          }
        }
        if (const JsonValue* region = phys->find("region")) {
          auto off = parse_optional_u64_checked(region->find("byteOffset"), "region.byteOffset");
          if (!off) {
            return off.diagnostic();
          }
          r.file_offset = off.value();
        }
        if (const JsonValue* addr = phys->find("address")) {
          auto abs =
              parse_optional_u64_checked(addr->find("absoluteAddress"), "address.absoluteAddress");
          if (!abs) {
            return abs.diagnostic();
          }
          r.address = abs.value();
        }
      }
    }
    doc.results.push_back(std::move(r));
  }

  return doc;
}

}  // namespace donkey
