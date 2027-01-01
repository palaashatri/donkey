#include "donkey/project/sarif.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <set>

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

std::optional<std::uint64_t> parse_optional_u64(const JsonValue* value) {
  if (value == nullptr) {
    return std::nullopt;
  }
  if ((value->is_number() || value->is_string()) && !value->text.empty()) {
    std::string_view text = value->text;
    int base = 10;
    if (value->is_string() && text.size() > 2 && text[0] == '0' &&
        (text[1] == 'x' || text[1] == 'X')) {
      base = 16;
      text.remove_prefix(2);
    }
    if (text.empty()) {
      return std::nullopt;
    }
    std::uint64_t parsed = 0;
    const auto res = std::from_chars(text.data(), text.data() + text.size(), parsed, base);
    if (res.ec == std::errc{} && res.ptr == text.data() + text.size()) {
      return parsed;
    }
  }
  return std::nullopt;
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

  if (const JsonValue* tool = run.find("tool")) {
    if (const JsonValue* driver = tool->find("driver")) {
      if (const JsonValue* name = driver->find("name"); name != nullptr && name->is_string()) {
        doc.tool_name = name->text;
      }
      if (const JsonValue* ver = driver->find("version"); ver != nullptr && ver->is_string()) {
        doc.tool_version = ver->text;
      }
    }
  }

  if (const JsonValue* artifacts = run.find("artifacts");
      artifacts != nullptr && artifacts->is_array() && !artifacts->items.empty()) {
    const JsonValue& art = artifacts->items.front();
    if (const JsonValue* loc = art.find("location")) {
      if (const JsonValue* uri = loc->find("uri"); uri != nullptr && uri->is_string()) {
        doc.artifact_uri = uri->text;
      }
    }
    if (const JsonValue* hashes = art.find("hashes")) {
      if (const JsonValue* sha = hashes->find("sha-256"); sha != nullptr && sha->is_string()) {
        doc.image_sha256 = sha->text;
      }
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

  doc.results.reserve(results->items.size());
  for (const JsonValue& item : results->items) {
    if (!item.is_object()) {
      return Diagnostic::make(Status::InvalidInput, "sarif.bad_result",
                              "SARIF result entry must be an object");
    }
    SarifResult r;
    if (const JsonValue* rule = item.find("ruleId"); rule != nullptr && rule->is_string()) {
      r.rule_id = rule->text;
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
    if (const JsonValue* locs = item.find("locations");
        locs != nullptr && locs->is_array() && !locs->items.empty()) {
      if (const JsonValue* phys = locs->items.front().find("physicalLocation")) {
        if (const JsonValue* art = phys->find("artifactLocation")) {
          if (const JsonValue* uri = art->find("uri"); uri != nullptr && uri->is_string()) {
            r.artifact_uri = uri->text;
          }
        }
        if (const JsonValue* region = phys->find("region")) {
          r.file_offset = parse_optional_u64(region->find("byteOffset"));
        }
        if (const JsonValue* addr = phys->find("address")) {
          r.address = parse_optional_u64(addr->find("absoluteAddress"));
        }
      }
    }
    doc.results.push_back(std::move(r));
  }

  return doc;
}

}  // namespace donkey
