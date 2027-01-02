#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "donkey/core/json.h"
#include "donkey/rpc/rpc.h"
#include "rpc_live_session.h"
#include "script_runner.h"
#include "serve.h"
#include "session.h"

namespace {

using donkey::JsonValue;
using donkey::rpc::Backend;
using donkey::ui::LiveRpcBackend;
using donkey::ui::ScriptRunner;
using donkey::ui::Session;

std::string fixture_path(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

std::string json_escape_path(std::string path) {
  std::string out;
  for (const char c : path) {
    if (c == '\\') {
      out += '/';
    } else {
      out.push_back(c);
    }
  }
  return out;
}

std::optional<std::string> call(Backend& backend, const std::string& line) {
  return donkey::rpc::handle_line(line, backend);
}

const JsonValue* member(const JsonValue& object, const std::string& key) {
  return object.find(key);
}

// Parses a response line and returns its `result` object by value.
JsonValue result_value(const std::string& response) {
  auto parsed = donkey::parse_json(response);
  EXPECT_TRUE(parsed.has_value()) << response;
  if (!parsed) {
    return JsonValue{};
  }
  const JsonValue* result = parsed.value().find("result");
  EXPECT_NE(result, nullptr) << response;
  return result != nullptr ? *result : JsonValue{};
}

std::string error_code_of(const std::string& response) {
  auto parsed = donkey::parse_json(response);
  if (!parsed) {
    return {};
  }
  const JsonValue* error = parsed.value().find("error");
  if (error == nullptr) {
    return {};
  }
  const JsonValue* data = error->find("data");
  const JsonValue* code = data != nullptr ? data->find("donkey_code") : nullptr;
  return code != nullptr ? code->text : std::string();
}

std::set<std::string> keys_of(const JsonValue& object) {
  std::set<std::string> keys;
  for (const std::string& key : object.keys) {
    keys.insert(key);
  }
  return keys;
}

std::string text_of(const JsonValue& object, const std::string& key) {
  const JsonValue* value = member(object, key);
  return value != nullptr && value->is_string() ? value->text : std::string();
}

bool contains(const std::string& haystack, const std::string& needle) {
  return haystack.find(needle) != std::string::npos;
}

// A backend whose `analyze` blocks until its token is cancelled, so the
// runner Stop test can stop it deterministically mid-request.
class BlockingBackend final : public Backend {
 public:
  [[nodiscard]] std::vector<std::string> methods() const override { return {"hello", "analyze"}; }
  [[nodiscard]] bool writes_enabled() const override { return false; }
  std::optional<donkey::rpc::RpcError> open(std::string_view,
                                            const donkey::CancellationToken&) override {
    return std::nullopt;
  }
  std::optional<donkey::rpc::RpcError> ensure_analysis(const donkey::CancellationToken&) override {
    return std::nullopt;
  }
  std::optional<donkey::rpc::RpcError> reanalyze(const donkey::CancellationToken& token) override {
    entered.store(true);
    while (!token.is_cancelled()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return donkey::rpc::RpcError{donkey::rpc::kAnalysisFailed, "rpc.analysis_failed", "cancelled"};
  }
  [[nodiscard]] donkey::rpc::Snapshot snapshot() const override {
    donkey::rpc::Snapshot snapshot;
    snapshot.has_image = true;
    snapshot.loaded = &loaded_;
    snapshot.analysis = &analysis_;
    return snapshot;
  }
  [[nodiscard]] bool is_current(const donkey::rpc::Snapshot&) const override { return true; }
  std::optional<donkey::rpc::RpcError> store_annotation(donkey::AnnotationKind, std::uint64_t,
                                                        const std::string&) override {
    return std::nullopt;
  }
  std::optional<donkey::rpc::RpcError> set_local_name(std::uint64_t, const std::string&,
                                                      const std::string&) override {
    return std::nullopt;
  }

  std::atomic<bool> entered{false};

 private:
  donkey::LoadedBinary loaded_;
  donkey::AnalysisResult analysis_;
};

}  // namespace

// G31-T2 done-when: the same dispatch answers over the CLI backend and the
// live session backend with the same result shapes for the read methods.
TEST(RpcBackend, ServeAndLiveBackendsAgreeOnReadMethods) {
  std::string error;
  auto cli = donkey::cli::make_cli_backend("", false, error);
  ASSERT_NE(cli, nullptr) << error;

  Session session;
  auto pending = std::make_shared<donkey::rpc::PendingUiActions>();
  LiveRpcBackend live(session, pending);

  const std::string open_line =
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":"
      "{\"path\":\"" +
      json_escape_path(fixture_path("tiny-elf-x86_64")) + "\"}}";
  const auto cli_open = call(*cli, open_line);
  const auto live_open = call(live, open_line);
  ASSERT_TRUE(cli_open.has_value()) << (cli_open ? *cli_open : std::string("no response"));
  ASSERT_TRUE(live_open.has_value()) << (live_open ? *live_open : std::string("no response"));
  const JsonValue cli_opened = result_value(*cli_open);
  const JsonValue live_opened = result_value(*live_open);
  EXPECT_EQ(keys_of(cli_opened), keys_of(live_opened));
  EXPECT_EQ(text_of(cli_opened, "sha256"), text_of(live_opened, "sha256"));
  EXPECT_EQ(text_of(cli_opened, "format"), text_of(live_opened, "format"));

  const std::vector<std::pair<std::string, std::string>> reads = {
      {"hello", "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"hello\"}"},
      {"info", "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"info\",\"params\":{\"limit\":5}}"},
      {"functions",
       "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"functions\",\"params\":{\"limit\":10}}"},
      {"strings",
       "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"strings\",\"params\":{\"limit\":10}}"},
      {"xrefs", "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"xrefs\"}"},
      {"disasm",
       "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"disasm\",\"params\":{\"address\":\"0x400100\","
       "\"count\":3}}"},
      {"callgraph",
       "{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"callgraph\",\"params\":{\"limit\":10}}"},
      {"decompile",
       "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"decompile\",\"params\":{\"address\":"
       "\"0x400100\"}}"},
      {"ir",
       "{\"jsonrpc\":\"2.0\",\"id\":10,\"method\":\"ir\",\"params\":{\"address\":"
       "\"0x400100\"}}"},
  };
  for (const auto& [name, line] : reads) {
    const auto cli_response = call(*cli, line);
    const auto live_response = call(live, line);
    ASSERT_TRUE(cli_response.has_value()) << name << " (cli)";
    ASSERT_TRUE(live_response.has_value()) << name << " (live)";
    const JsonValue cli_result = result_value(*cli_response);
    const JsonValue live_result = result_value(*live_response);
    EXPECT_EQ(keys_of(cli_result), keys_of(live_result)) << name;
    if (name == "info") {
      EXPECT_EQ(text_of(cli_result, "sha256"), text_of(live_result, "sha256")) << name;
    }
    if (name == "functions") {
      const JsonValue* cli_count = member(cli_result, "count");
      const JsonValue* live_count = member(live_result, "count");
      ASSERT_NE(cli_count, nullptr);
      ASSERT_NE(live_count, nullptr);
      EXPECT_EQ(cli_count->number, live_count->number) << name;
    }
    if (name == "disasm") {
      const JsonValue* cli_items = member(cli_result, "instructions");
      const JsonValue* live_items = member(live_result, "instructions");
      ASSERT_NE(cli_items, nullptr);
      ASSERT_NE(live_items, nullptr);
      ASSERT_FALSE(cli_items->items.empty());
      ASSERT_FALSE(live_items->items.empty());
      EXPECT_EQ(text_of(cli_items->items.front(), "mnemonic"),
                text_of(live_items->items.front(), "mnemonic"))
          << name;
    }
    if (name == "decompile") {
      EXPECT_EQ(text_of(cli_result, "name"), text_of(live_result, "name")) << name;
      EXPECT_TRUE(contains(text_of(live_result, "pseudocode"), text_of(live_result, "name")))
          << name;
    }
    if (name == "ir") {
      // G31-T3: the verified IR JSON agrees across both backends (same lift).
      EXPECT_EQ(text_of(cli_result, "schema"), "donkey.ir.v2") << name;
      EXPECT_EQ(text_of(cli_result, "schema"), text_of(live_result, "schema")) << name;
      EXPECT_EQ(text_of(cli_result, "address"), text_of(live_result, "address")) << name;
      EXPECT_EQ(text_of(cli_result, "name"), text_of(live_result, "name")) << name;
      EXPECT_EQ(text_of(cli_result, "tool_version"), text_of(live_result, "tool_version")) << name;
      const JsonValue* cli_blocks = member(cli_result, "blocks");
      const JsonValue* live_blocks = member(live_result, "blocks");
      ASSERT_NE(cli_blocks, nullptr);
      ASSERT_NE(live_blocks, nullptr);
      ASSERT_FALSE(cli_blocks->items.empty());
      EXPECT_EQ(cli_blocks->items.size(), live_blocks->items.size()) << name;
      EXPECT_EQ(text_of(cli_blocks->items.front(), "address"),
                text_of(live_blocks->items.front(), "address"))
          << name;
      const JsonValue* cli_statements = member(cli_blocks->items.front(), "statements");
      const JsonValue* live_statements = member(live_blocks->items.front(), "statements");
      ASSERT_NE(cli_statements, nullptr);
      ASSERT_NE(live_statements, nullptr);
      ASSERT_FALSE(cli_statements->items.empty());
      EXPECT_EQ(cli_statements->items.size(), live_statements->items.size()) << name;
      EXPECT_EQ(text_of(cli_statements->items.front(), "op"),
                text_of(live_statements->items.front(), "op"))
          << name;
    }
    if (name == "hello") {
      const JsonValue* cli_methods = member(cli_result, "methods");
      const JsonValue* live_methods = member(live_result, "methods");
      ASSERT_NE(cli_methods, nullptr);
      ASSERT_NE(live_methods, nullptr);
      const auto has = [](const JsonValue& methods, const std::string& wanted) {
        for (const JsonValue& item : methods.items) {
          if (item.is_string() && item.text == wanted) {
            return true;
          }
        }
        return false;
      };
      EXPECT_FALSE(has(*cli_methods, "ui.navigate"));
      EXPECT_FALSE(has(*cli_methods, "debug.launch"));
      EXPECT_TRUE(has(*live_methods, "ui.navigate"));
      EXPECT_TRUE(has(*live_methods, "debug.launch"));
      EXPECT_EQ(text_of(cli_result, "writes"), "disabled");
      EXPECT_EQ(text_of(live_result, "writes"), "enabled");
    }
  }
}

// G31-T3: `ir` answers the versioned IR JSON shape, and an address with no
// function start is `rpc.unknown_function` (the `decompile` diagnostics).
TEST(RpcBackend, IrMethodShapeAndUnknownFunction) {
  std::string error;
  auto cli = donkey::cli::make_cli_backend("", false, error);
  ASSERT_NE(cli, nullptr) << error;
  const auto opened = call(*cli,
                           "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":"
                           "{\"path\":\"" +
                               json_escape_path(fixture_path("tiny-elf-x86_64")) + "\"}}");
  ASSERT_TRUE(opened.has_value()) << *opened;
  EXPECT_EQ(error_code_of(*opened), "");

  const auto ir = call(*cli,
                       "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"ir\",\"params\":"
                       "{\"address\":\"0x400100\"}}");
  ASSERT_TRUE(ir.has_value()) << *ir;
  EXPECT_EQ(error_code_of(*ir), "");
  const JsonValue result = result_value(*ir);
  EXPECT_EQ(text_of(result, "schema"), "donkey.ir.v2");
  EXPECT_EQ(text_of(result, "address"), "0x400100");
  const JsonValue* blocks = member(result, "blocks");
  ASSERT_NE(blocks, nullptr);
  ASSERT_FALSE(blocks->items.empty());
  const JsonValue* partial = member(result, "partial");
  ASSERT_NE(partial, nullptr);
  EXPECT_TRUE(partial->is_bool());
  // `_start` in this fixture lifts Partial (its call is not modelled): the IR
  // still answers, with `partial` true and its notes verbatim (G31-T3).
  EXPECT_TRUE(partial->boolean);
  const JsonValue* notes = member(result, "notes");
  ASSERT_NE(notes, nullptr);
  ASSERT_FALSE(notes->items.empty());
  EXPECT_TRUE(contains(notes->items.front().text, "not Complete") ||
              contains(notes->items.front().text, "x86-64 subset"))
      << notes->items.front().text;

  const auto unknown = call(*cli,
                            "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"ir\",\"params\":"
                            "{\"address\":\"0x401000\"}}");
  ASSERT_TRUE(unknown.has_value()) << *unknown;
  EXPECT_EQ(error_code_of(*unknown), "rpc.unknown_function");

  const auto missing = call(*cli, "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"ir\"}");
  ASSERT_TRUE(missing.has_value()) << *missing;
  EXPECT_EQ(error_code_of(*missing), "rpc.invalid_params");
}

// Live writes land in the session snapshot with undo, and later live reads
// see them in the same session -- the desktop's own edit semantics.
TEST(RpcBackend, LiveWritesGoThroughSessionAndUndo) {
  Session session;
  LiveRpcBackend live(session);

  const auto opened = call(live,
                           "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":"
                           "{\"path\":\"" +
                               json_escape_path(fixture_path("tiny-elf-x86_64")) + "\"}}");
  ASSERT_TRUE(opened.has_value());

  const auto renamed = call(live,
                            "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"rename\",\"params\":"
                            "{\"address\":\"0x400100\",\"text\":\"script_entry\"}}");
  ASSERT_TRUE(renamed.has_value()) << *renamed;
  EXPECT_EQ(error_code_of(*renamed), "");
  const auto annotations = session.annotations();
  ASSERT_NE(annotations, nullptr);
  ASSERT_NE(annotations->rename_at(0x400100), nullptr);
  EXPECT_EQ(*annotations->rename_at(0x400100), "script_entry");
  EXPECT_TRUE(session.dirty());
  EXPECT_TRUE(session.can_undo());

  const auto functions = call(live, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"functions\"}");
  ASSERT_TRUE(functions.has_value());
  EXPECT_TRUE(contains(*functions, "script_entry")) << *functions;
  const auto decompiled = call(live,
                               "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"decompile\",\"params\":"
                               "{\"address\":\"0x400100\"}}");
  ASSERT_TRUE(decompiled.has_value());
  EXPECT_TRUE(contains(*decompiled, "script_entry")) << *decompiled;

  const auto bookmarked = call(live,
                               "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"bookmark\",\"params\":"
                               "{\"address\":\"0x400100\",\"text\":\"mark\"}}");
  ASSERT_TRUE(bookmarked.has_value()) << *bookmarked;
  EXPECT_TRUE(session.annotations()->has_bookmark(0x400100));
  const auto cleared = call(live,
                            "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"bookmark\",\"params\":"
                            "{\"address\":\"0x400100\",\"text\":\"\"}}");
  ASSERT_TRUE(cleared.has_value()) << *cleared;
  EXPECT_FALSE(session.annotations()->has_bookmark(0x400100));

  // A keyword local name is refused by the dispatch before the session.
  const auto refused = call(live,
                            "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"local_rename\",\"params\":"
                            "{\"function\":\"0x400100\",\"variable\":\"arg:0\",\"name\":\"int\"}}");
  ASSERT_TRUE(refused.has_value());
  EXPECT_EQ(error_code_of(*refused), "rpc.invalid_params");
  const auto local = call(live,
                          "{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"local_rename\",\"params\":"
                          "{\"function\":\"0x400100\",\"variable\":\"arg:0\",\"name\":\"count\"}}");
  ASSERT_TRUE(local.has_value()) << *local;
  ASSERT_NE(session.annotations()->local_name_at(0x400100, "arg:0"), nullptr);
  EXPECT_EQ(*session.annotations()->local_name_at(0x400100, "arg:0"), "count");

  // Undo takes the local name back (the most recent edit), redo reapplies.
  EXPECT_TRUE(session.undo());
  EXPECT_EQ(session.annotations()->local_name_at(0x400100, "arg:0"), nullptr);
  EXPECT_TRUE(session.redo());
  ASSERT_NE(session.annotations()->local_name_at(0x400100, "arg:0"), nullptr);
  EXPECT_EQ(*session.annotations()->local_name_at(0x400100, "arg:0"), "count");
}

// A boundary write through the live backend re-analyses and is visible to
// the next read in the same session, without any workspace frame running
// (the backend performs the deferred-reanalysis retry the workspace does).
TEST(RpcBackend, LiveBoundaryWriteReanalysesInSameSession) {
  Session session;
  LiveRpcBackend live(session);

  const auto opened = call(live,
                           "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":"
                           "{\"path\":\"" +
                               json_escape_path(fixture_path("tiny-elf-x86_64")) + "\"}}");
  ASSERT_TRUE(opened.has_value());

  const auto made = call(live,
                         "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"make_code\",\"params\":"
                         "{\"address\":\"0x40010c\"}}");
  ASSERT_TRUE(made.has_value()) << *made;
  EXPECT_EQ(error_code_of(*made), "");
  ASSERT_NE(session.annotations()->code_start_at(0x40010c), nullptr);

  const auto functions = call(live, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"functions\"}");
  ASSERT_TRUE(functions.has_value()) << "functions after make_code";
  EXPECT_TRUE(contains(*functions, "0x40010c")) << *functions;
}

// `ui.*`/`debug.*` exist only live: the CLI backend refuses them as unknown
// methods, the live backend queues render actions (and a launch queues a
// consent request only -- it launches nothing by itself).
TEST(RpcBackend, LiveOnlyMethodsQueueAndCliRefuses) {
  std::string error;
  auto cli = donkey::cli::make_cli_backend("", false, error);
  ASSERT_NE(cli, nullptr) << error;
  for (const char* line :
       {"{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ui.navigate\",\"params\":"
        "{\"address\":\"0x400100\"}}",
        "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"debug.status\"}",
        "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"debug.launch\",\"params\":{}}"}) {
    const auto response = call(*cli, line);
    ASSERT_TRUE(response.has_value()) << line;
    EXPECT_EQ(error_code_of(*response), "rpc.method_not_found") << line;
  }

  Session session;
  auto pending = std::make_shared<donkey::rpc::PendingUiActions>();
  LiveRpcBackend live(session, pending);

  const auto navigated = call(live,
                              "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ui.navigate\",\"params\":"
                              "{\"address\":\"0x400104\"}}");
  ASSERT_TRUE(navigated.has_value()) << *navigated;
  EXPECT_EQ(error_code_of(*navigated), "");
  ASSERT_EQ(pending->size(), 1U);
  {
    const auto actions = pending->drain();
    ASSERT_EQ(actions.size(), 1U);
    EXPECT_EQ(actions[0].kind, donkey::rpc::PendingUiAction::Kind::Navigate);
    EXPECT_EQ(actions[0].address, 0x400104U);
  }

  const auto launched = call(live,
                             "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"debug.launch\","
                             "\"params\":{\"arguments\":\"--flag value\"}}");
  ASSERT_TRUE(launched.has_value()) << *launched;
  EXPECT_TRUE(contains(*launched, "\"consent\": \"required\"")) << *launched;
  {
    const auto actions = pending->drain();
    ASSERT_EQ(actions.size(), 1U);
    EXPECT_EQ(actions[0].kind, donkey::rpc::PendingUiAction::Kind::DebugLaunchConsent);
    ASSERT_EQ(actions[0].arguments.size(), 2U);
    EXPECT_EQ(actions[0].arguments[0], "--flag");
    EXPECT_EQ(actions[0].arguments[1], "value");
  }

  const auto continued = call(live, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"debug.continue\"}");
  ASSERT_TRUE(continued.has_value()) << *continued;
  EXPECT_TRUE(contains(*continued, "\"queued\": true")) << *continued;
  {
    const auto actions = pending->drain();
    ASSERT_EQ(actions.size(), 1U);
    EXPECT_EQ(actions[0].kind, donkey::rpc::PendingUiAction::Kind::DebugCommand);
    EXPECT_EQ(actions[0].debug_command, "continue");
  }

  // Without a controller yet, a live debug status still answers (the
  // disconnected view), where the CLI transport refuses the method.
  const auto status = call(live, "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"debug.status\"}");
  ASSERT_TRUE(status.has_value()) << *status;
  EXPECT_TRUE(contains(*status, "\"state\": \"Disconnected\"")) << *status;
}

// The runner executes a request file against the live session off the
// calling thread and streams request/response lines to its output.
TEST(ScriptRunner, RunsFileAgainstLiveSession) {
  Session session;
  LiveRpcBackend live(session);

  const std::string path =
      (std::filesystem::temp_directory_path() /
       ("donkey-script-runner-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".jsonl"))
          .string();
  {
    std::ofstream out(path);
    out << "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\""
        << json_escape_path(fixture_path("tiny-elf-x86_64")) << "\"}}\n";
    out << "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"rename\",\"params\":{\"address\":"
           "\"0x400100\",\"text\":\"file_entry\"}}\n";
    out << "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"decompile\",\"params\":{\"address\":"
           "\"0x400100\"}}\n";
    out << "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"ir\",\"params\":{\"address\":"
           "\"0x400100\"}}\n";
  }

  ScriptRunner runner(live);
  runner.submit_file(path);
  runner.wait_idle();
  EXPECT_FALSE(runner.running());

  std::string joined;
  for (const std::string& line : runner.output()) {
    joined += line;
    joined += '\n';
  }
  EXPECT_TRUE(contains(joined, "file_entry")) << joined;
  EXPECT_TRUE(contains(joined, "pseudocode")) << joined;
  EXPECT_TRUE(contains(joined, "\"schema\": \"donkey.ir.v2\"")) << joined;
  ASSERT_NE(session.annotations()->rename_at(0x400100), nullptr);
  EXPECT_EQ(*session.annotations()->rename_at(0x400100), "file_entry");

  std::error_code ignored;
  std::filesystem::remove(path, ignored);
}

// Stop during a blocked request drops its result (the generation check on
// publish), and the runner accepts new work afterwards.
TEST(ScriptRunner, StopDropsSupersededResult) {
  BlockingBackend backend;
  ScriptRunner runner(backend);
  runner.submit_line("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"analyze\"}");

  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
  while (!backend.entered.load()) {
    ASSERT_LT(std::chrono::steady_clock::now(), deadline) << "analyze never started";
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  runner.stop();
  runner.wait_idle();
  EXPECT_FALSE(runner.running());

  std::string joined;
  for (const std::string& line : runner.output()) {
    joined += line;
    joined += '\n';
  }
  EXPECT_TRUE(contains(joined, "dropped")) << joined;
  EXPECT_FALSE(contains(joined, "\"result\"")) << joined;

  runner.submit_line("{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"hello\"}");
  runner.wait_idle();
  joined.clear();
  for (const std::string& line : runner.output()) {
    joined += line;
    joined += '\n';
  }
  EXPECT_TRUE(contains(joined, "donkey.rpc.v1")) << joined;
}

TEST(RpcBackend, LiveExposesProjectTypesTypeApplicationsAndLocalTypes) {
  // Plain binary: no project type store yet, while local_types works via Session edits.
  {
    Session session;
    LiveRpcBackend live(session);
    ASSERT_TRUE(call(live,
                     "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":"
                     "{\"path\":\"" +
                         json_escape_path(fixture_path("tiny-elf-x86_64")) + "\"}}")
                    .has_value());
    EXPECT_EQ(
        error_code_of(*call(live, "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"types.list\"}")),
        "rpc.no_project");
    EXPECT_EQ(error_code_of(
                  *call(live, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"type.applications\"}")),
              "rpc.no_project");
    EXPECT_EQ(
        error_code_of(*call(live,
                            "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"type.apply\",\"params\":"
                            "{\"address\":\"0x400100\",\"kind\":\"prototype\",\"type_id\":1}}")),
        "rpc.no_project");

    const auto set_local =
        call(live,
             "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"local_type\",\"params\":"
             "{\"address\":\"0x400100\",\"variable\":\"arg:0\",\"type\":\"int *\"}}");
    ASSERT_TRUE(set_local.has_value()) << *set_local;
    EXPECT_EQ(error_code_of(*set_local), "") << *set_local;
    const auto listed =
        call(live, "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"local_types.list\"}");
    ASSERT_TRUE(listed.has_value()) << *listed;
    const JsonValue res = result_value(*listed);
    const JsonValue* rows = member(res, "local_types");
    ASSERT_NE(rows, nullptr);
    ASSERT_EQ(rows->items.size(), 1U);
    EXPECT_EQ(text_of(rows->items[0], "variable"), "arg:0");

    // Register local types are still refused cleanly with rpc.invalid_params.
    const auto bad = call(live,
                          "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"local_type\",\"params\":"
                          "{\"address\":\"0x400100\",\"variable\":\"reg:rax\",\"type\":\"int\"}}");
    ASSERT_TRUE(bad.has_value());
    EXPECT_EQ(error_code_of(*bad), "rpc.invalid_params");

    // Clearing removes the local type, and undo restores it.
    const auto cleared = call(live,
                              "{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"local_type\",\"params\":"
                              "{\"address\":\"0x400100\",\"variable\":\"arg:0\",\"type\":\"\"}}");
    ASSERT_TRUE(cleared.has_value());
    EXPECT_EQ(error_code_of(*cleared), "");
    EXPECT_TRUE(session.annotations()->local_types.empty());
    EXPECT_TRUE(session.undo());
    EXPECT_NE(session.annotations()->local_type_at(0x400100, "arg:0"), nullptr);
  }

  // Project-backed live session exposes stored types, type applications, and local types.
  const std::string bin_path = fixture_path("tiny-elf-x86_64");
  const std::string db_path =
      (std::filesystem::temp_directory_path() /
       ("donkey-live-rpc-types-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".db"))
          .string();
  {
    auto loaded = donkey::load_binary(bin_path);
    ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    auto project = donkey::Project::create(db_path);
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto img_id = project.value().import(loaded.value(), analysis.value());
    ASSERT_TRUE(img_id.has_value()) << img_id.diagnostic().message;

    donkey::TypeTable table;
    donkey::TypeDefinition i32;
    i32.id = donkey::TypeId(1);
    i32.kind = donkey::TypeKind::Integer;
    i32.name = "int";
    i32.size = 4;
    i32.is_signed = true;
    table.put(i32);
    donkey::TypeDefinition fn;
    fn.id = donkey::TypeId(2);
    fn.kind = donkey::TypeKind::Function;
    fn.name = "entry_sig";
    fn.target = donkey::TypeId(1);
    table.put(fn);
    ASSERT_TRUE(project.value().replace_types(table).has_value());
    ASSERT_TRUE(project.value()
                    .set_type_application(img_id.value(),
                                          donkey::TypeApplicationKind::FunctionPrototype, 0x400100,
                                          donkey::TypeId(2), donkey::TypeProvenance::User)
                    .has_value());
    ASSERT_TRUE(project.value()
                    .set_local_type(img_id.value(), 0x400100, "arg:0", "int *__donkey_local_type__")
                    .has_value());
  }

  Session session;
  session.open_project(db_path);
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
  while (session.busy()) {
    ASSERT_LT(std::chrono::steady_clock::now(), deadline) << "open_project timed out";
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  ASSERT_NE(session.document(), nullptr) << session.status();

  LiveRpcBackend live(session);
  const auto types_reply = call(live, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"types.list\"}");
  ASSERT_TRUE(types_reply.has_value()) << *types_reply;
  EXPECT_EQ(error_code_of(*types_reply), "") << *types_reply;
  EXPECT_TRUE(contains(*types_reply, "entry_sig")) << *types_reply;

  const auto apps_reply =
      call(live, "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"type.applications\"}");
  ASSERT_TRUE(apps_reply.has_value()) << *apps_reply;
  EXPECT_EQ(error_code_of(*apps_reply), "") << *apps_reply;
  const JsonValue apps_result = result_value(*apps_reply);
  const JsonValue* apps = member(apps_result, "applications");
  ASSERT_NE(apps, nullptr);
  ASSERT_EQ(apps->items.size(), 1U);
  EXPECT_EQ(text_of(apps->items[0], "address"), "0x400100");
  EXPECT_EQ(text_of(apps->items[0], "kind"), "prototype");

  const auto lt_reply =
      call(live, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"local_types.list\"}");
  ASSERT_TRUE(lt_reply.has_value()) << *lt_reply;
  EXPECT_EQ(error_code_of(*lt_reply), "") << *lt_reply;
  EXPECT_TRUE(contains(*lt_reply, "int *__donkey_local_type__")) << *lt_reply;

  // type.apply remains explicitly refused on the live session (read-only snapshot).
  EXPECT_EQ(
      error_code_of(*call(live,
                          "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"type.apply\",\"params\":"
                          "{\"address\":\"0x400100\",\"kind\":\"prototype\",\"type_id\":2}}")),
      "rpc.no_project");

  std::error_code ignored;
  std::filesystem::remove(db_path, ignored);
  std::filesystem::remove(db_path + "-wal", ignored);
  std::filesystem::remove(db_path + "-shm", ignored);
}

TEST(RpcBackend, DecompileReturnsStructuredNotesWithAddresses) {
  const std::string bin = std::string(DONKEY_FIXTURE_DIR) + "/calls/lea_stack_argument-x86_64";
  std::string error;
  auto backend = donkey::cli::make_cli_backend("", false, error);
  ASSERT_NE(backend, nullptr) << error;
  const auto open_reply =
      call(*backend, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"" +
                         json_escape_path(bin) + "\"}}");
  ASSERT_TRUE(open_reply.has_value());
  EXPECT_EQ(error_code_of(*open_reply), "") << *open_reply;

  const auto fns_reply = call(*backend, "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"functions\"}");
  ASSERT_TRUE(fns_reply.has_value());
  const JsonValue fns_result = result_value(*fns_reply);
  const JsonValue* list = member(fns_result, "functions");
  ASSERT_NE(list, nullptr);
  std::string caller_addr;
  for (const JsonValue& fn : list->items) {
    if (text_of(fn, "name") == "caller") {
      caller_addr = text_of(fn, "address");
      break;
    }
  }
  ASSERT_FALSE(caller_addr.empty());

  const auto dec_reply =
      call(*backend,
           "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"decompile\",\"params\":{\"address\":\"" +
               caller_addr + "\"}}");
  ASSERT_TRUE(dec_reply.has_value());
  EXPECT_EQ(error_code_of(*dec_reply), "") << *dec_reply;
  const JsonValue dec_result = result_value(*dec_reply);
  const JsonValue* snotes = member(dec_result, "structured_notes");
  ASSERT_NE(snotes, nullptr);
  ASSERT_TRUE(snotes->is_array());
  bool found_call_note = false;
  for (const JsonValue& n : snotes->items) {
    if (text_of(n, "code") == "call_args_unknown" && !text_of(n, "address").empty()) {
      found_call_note = true;
    }
  }
  EXPECT_TRUE(found_call_note) << *dec_reply;
}
