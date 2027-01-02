// End-to-end tests of the native debugger against a real child process. They
// run wherever the host adapter reports launch support and are skipped (and
// reported as skipped) elsewhere.
//
// Acceptance mapping (docs/DESIGN.md §12):
//   A18  LaunchStopsAtTheRealProgramEntry, BreakpointsHitAndMemoryWrites...,
//        SingleStepAndStepOut..., PauseAndTerminate..., DestroyingTheAdapter...
//   A19  LaunchStopsAtTheRealProgramEntry (runtime base from the live
//        process; PIE/ASLR on Linux) and every symbol translation below.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/debug/controller.h"
#include "donkey/debug/debug.h"
#include "donkey/debug/emulate_start.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/lift.h"

#if !defined(_WIN32)
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

using donkey::debug::DebugAdapter;
using donkey::debug::LaunchConfig;
using donkey::debug::SessionState;
using donkey::debug::StopReason;

const char* kDebuggee = DONKEY_TEST_DEBUGGEE_PATH;

std::unique_ptr<DebugAdapter> native_adapter() {
  return donkey::debug::create_debug_adapter(/*mock=*/false);
}

bool native_supported() {
  return native_adapter()->capabilities().can_launch;
}

#define REQUIRE_NATIVE()                                                  \
  do {                                                                    \
    if (!native_supported()) {                                            \
      GTEST_SKIP() << "native debugging is not implemented on this host"; \
    }                                                                     \
  } while (0)

/// Static image of the debuggee, for symbol addresses and file bytes.
const donkey::LoadedBinary& debuggee_image() {
  static const donkey::LoadedBinary loaded = [] {
    auto result = donkey::load_binary(kDebuggee);
    EXPECT_TRUE(result.has_value()) << result.diagnostic().message;
    return result.has_value() ? std::move(result.value()) : donkey::LoadedBinary{};
  }();
  return loaded;
}

std::uint64_t static_symbol(const std::string& name) {
  for (const auto& symbol : debuggee_image().image.symbols) {
    // Mach-O and some PE toolchains prefix C symbols with an underscore.
    if (!symbol.imported && (symbol.name == name || symbol.name == "_" + name)) {
      return symbol.address;
    }
  }
  ADD_FAILURE() << "debuggee has no symbol " << name;
  return 0;
}

std::uint64_t register_value(DebugAdapter& adapter, const std::vector<std::string>& names) {
  auto registers = adapter.read_registers();
  EXPECT_TRUE(registers.has_value()) << registers.diagnostic().message;
  if (!registers) {
    return 0;
  }
  for (const auto& reg : registers.value()) {
    if (std::find(names.begin(), names.end(), reg.name) != names.end()) {
      return reg.value;
    }
  }
  ADD_FAILURE() << "no register named " << names.front();
  return 0;
}

std::uint64_t pc(DebugAdapter& adapter) {
  return register_value(adapter, {"rip", "pc"});
}

std::int32_t read_int(DebugAdapter& adapter, std::uint64_t address) {
  auto bytes = adapter.read_memory(address, 4);
  EXPECT_TRUE(bytes.has_value()) << bytes.diagnostic().message;
  std::int32_t value = 0;
  if (bytes && bytes.value().size() == 4) {
    std::memcpy(&value, bytes.value().data(), 4);
  }
  return value;
}

std::unique_ptr<DebugAdapter> launch_at_entry(std::vector<std::string> args = {}) {
  auto adapter = native_adapter();
  LaunchConfig config;
  config.binary_path = kDebuggee;
  config.arguments = std::move(args);
  config.stop_at_entry = true;
  auto launched = adapter->launch(config);
  EXPECT_TRUE(launched.has_value())
      << launched.diagnostic().code << ": " << launched.diagnostic().message;
  return adapter;
}

TEST(NativeDebug, LaunchStopsAtTheRealProgramEntry) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  ASSERT_EQ(adapter->state(), SessionState::Stopped);
  auto event = adapter->poll_events();
  ASSERT_TRUE(event.has_value());
  EXPECT_EQ(event.value().reason, StopReason::Entrypoint);

  const auto& translator = adapter->address_translator();
  EXPECT_NE(translator.runtime_base, 0U);
  EXPECT_GT(translator.size, 0U);
  const std::uint64_t entry = translator.static_to_runtime(debuggee_image().image.entry_point);
  EXPECT_EQ(pc(*adapter), entry);
  EXPECT_EQ(event.value().address, entry);
  EXPECT_EQ(translator.runtime_to_static(entry), debuggee_image().image.entry_point);

  // Code bytes at the entry are the file's bytes, not the debugger's trap.
  auto offset = debuggee_image().image.va_to_file_offset(debuggee_image().image.entry_point);
  ASSERT_TRUE(offset.has_value());
  auto live = adapter->read_memory(entry, 8);
  ASSERT_TRUE(live.has_value()) << live.diagnostic().message;
  for (std::size_t i = 0; i < 8; ++i) {
    EXPECT_EQ(live.value()[i], debuggee_image().data[offset.value() + i]) << "byte " << i;
  }

  auto modules = adapter->modules();
  ASSERT_TRUE(modules.has_value());
  EXPECT_TRUE(std::any_of(modules.value().begin(), modules.value().end(), [&](const auto& m) {
    return m.base_address == translator.runtime_base;
  }));
  auto threads = adapter->threads();
  ASSERT_TRUE(threads.has_value());
  ASSERT_FALSE(threads.value().empty());
  EXPECT_TRUE(std::any_of(threads.value().begin(), threads.value().end(),
                          [](const auto& t) { return t.is_current; }));

  ASSERT_TRUE(adapter->terminate().has_value());
  EXPECT_EQ(adapter->state(), SessionState::Exited);
}

// A19: under ASLR the executable runs away from its file addresses, and
// translation still lands on the same bytes and symbols.
TEST(NativeDebug, RelocatedExecutableTranslatesToItsStaticImage) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  if (translator.runtime_base == translator.static_base) {
    // A non-PIE build (or ASLR disabled for the process) is not relocated;
    // the test must not pass by comparing equal addresses.
    ASSERT_TRUE(adapter->terminate().has_value());
    GTEST_SKIP() << "debuggee was not relocated on this host (no PIE/ASLR)";
  }
  const std::uint64_t tick_static = static_symbol("donkey_debuggee_tick");
  const std::uint64_t tick_runtime = translator.static_to_runtime(tick_static);
  EXPECT_NE(tick_runtime, tick_static);
  auto resolved = adapter->resolve_address(tick_runtime);
  ASSERT_TRUE(resolved.has_value()) << resolved.diagnostic().message;
  EXPECT_EQ(resolved.value().static_address, tick_static);
  EXPECT_NE(resolved.value().function_name.find("donkey_debuggee_tick"), std::string::npos);
  auto back = adapter->runtime_address(resolved.value().module_name, tick_static);
  ASSERT_TRUE(back.has_value()) << back.diagnostic().message;
  EXPECT_EQ(back.value(), tick_runtime);
  ASSERT_TRUE(adapter->terminate().has_value());
}

// M7 dynamic-module fixture: a library loaded with dlopen/LoadLibrary after
// launch shows up as a module, its runtime addresses map to its own static
// image, a breakpoint set through that mapping hits, and the frame is named
// from the library's symbols.
TEST(NativeDebug, ModuleLoadedAfterLaunchMapsToItsStaticImage) {
  REQUIRE_NATIVE();
  const std::string module_path = DONKEY_TEST_MODULE_PATH;
  const std::string module_file = std::filesystem::path(module_path).filename().string();
  auto module_image = donkey::load_binary(module_path);
  ASSERT_TRUE(module_image.has_value()) << module_image.diagnostic().message;
  std::uint64_t answer_static = 0;
  for (const auto& symbol : module_image.value().image.symbols) {
    if (!symbol.imported &&
        (symbol.name == "donkey_module_answer" || symbol.name == "_donkey_module_answer")) {
      answer_static = symbol.address;
    }
  }
  ASSERT_NE(answer_static, 0U);

  auto adapter = launch_at_entry({"load", module_path});
  auto before = adapter->modules();
  ASSERT_TRUE(before.has_value());
  EXPECT_TRUE(std::none_of(before.value().begin(), before.value().end(), [&](const auto& m) {
    return m.name == module_file;
  })) << "the module must not be loaded before the program loads it";

  const auto& translator = adapter->address_translator();
  const std::uint64_t loaded_hook =
      translator.static_to_runtime(static_symbol("donkey_debuggee_module_loaded"));
  ASSERT_TRUE(adapter->set_breakpoint(loaded_hook).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto hit = adapter->wait_for_event(10000);
  ASSERT_TRUE(hit.has_value());
  ASSERT_EQ(hit.value().reason, StopReason::Breakpoint);
  ASSERT_EQ(hit.value().address, loaded_hook);

  auto after = adapter->modules();
  ASSERT_TRUE(after.has_value());
  const auto module = std::find_if(after.value().begin(), after.value().end(),
                                   [&](const auto& m) { return m.name == module_file; });
  ASSERT_NE(module, after.value().end()) << "loaded module missing from the module list";

  // The program stored dlsym/GetProcAddress's answer in a global.
  auto stored = adapter->read_memory(
      translator.static_to_runtime(static_symbol("donkey_debuggee_module_function")), 8);
  ASSERT_TRUE(stored.has_value()) << stored.diagnostic().message;
  std::uint64_t answer_runtime = 0;
  std::memcpy(&answer_runtime, stored.value().data(), 8);
  ASSERT_NE(answer_runtime, 0U);
  EXPECT_GE(answer_runtime, module->base_address);
  EXPECT_LT(answer_runtime, module->base_address + module->size);

  auto resolved = adapter->resolve_address(answer_runtime);
  ASSERT_TRUE(resolved.has_value()) << resolved.diagnostic().message;
  EXPECT_EQ(resolved.value().module_name, module_file);
  EXPECT_EQ(resolved.value().static_address, answer_static);
  EXPECT_NE(resolved.value().function_name.find("donkey_module_answer"), std::string::npos);
  auto mapped = adapter->runtime_address(module_file, answer_static);
  ASSERT_TRUE(mapped.has_value()) << mapped.diagnostic().message;
  EXPECT_EQ(mapped.value(), answer_runtime);

  // The bytes there are the library file's bytes.
  auto offset = module_image.value().image.va_to_file_offset(answer_static);
  ASSERT_TRUE(offset.has_value());
  auto live = adapter->read_memory(answer_runtime, 8);
  ASSERT_TRUE(live.has_value());
  for (std::size_t i = 0; i < 8; ++i) {
    EXPECT_EQ(live.value()[i], module_image.value().data[offset.value() + i]) << "byte " << i;
  }

  ASSERT_TRUE(adapter->set_breakpoint(mapped.value()).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto in_module = adapter->wait_for_event(10000);
  ASSERT_TRUE(in_module.has_value());
  ASSERT_EQ(in_module.value().reason, StopReason::Breakpoint);
  EXPECT_EQ(in_module.value().address, answer_runtime);
  auto stack = adapter->call_stack();
  ASSERT_TRUE(stack.has_value());
  ASSERT_FALSE(stack.value().empty());
  EXPECT_NE(stack.value()[0].function_name.find("donkey_module_answer"), std::string::npos)
      << "frame 0 is '" << stack.value()[0].function_name << "'";
  EXPECT_EQ(stack.value()[0].module_name, module_file);

  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited);
  EXPECT_EQ(exited.value().exit_code, 42);
}

TEST(NativeDebug, RunsToExitWithTheRealExitCode) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  ASSERT_TRUE(adapter->resume().has_value());
  auto event = adapter->wait_for_event(10000);
  ASSERT_TRUE(event.has_value());
  EXPECT_EQ(event.value().reason, StopReason::Exited);
  EXPECT_EQ(event.value().exit_code, 42);
  EXPECT_EQ(adapter->state(), SessionState::Exited);
}

TEST(NativeDebug, BreakpointsHitAndMemoryWritesChangeTheTarget) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t tick = translator.static_to_runtime(static_symbol("donkey_debuggee_tick"));
  const std::uint64_t counter =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  const std::uint64_t step = translator.static_to_runtime(static_symbol("donkey_debuggee_step"));

  auto bp = adapter->set_breakpoint(tick);
  ASSERT_TRUE(bp.has_value()) << bp.diagnostic().message;

  for (int hit = 1; hit <= 3; ++hit) {
    ASSERT_TRUE(adapter->resume().has_value());
    auto event = adapter->wait_for_event(10000);
    ASSERT_TRUE(event.has_value());
    ASSERT_EQ(event.value().reason, StopReason::Breakpoint) << event.value().description;
    EXPECT_EQ(event.value().address, tick);
    EXPECT_EQ(pc(*adapter), tick);
    EXPECT_EQ(read_int(*adapter, counter), (hit - 1) * 10);

    auto stack = adapter->call_stack();
    ASSERT_TRUE(stack.has_value());
    ASSERT_GE(stack.value().size(), 2U);
    EXPECT_NE(stack.value()[0].function_name.find("donkey_debuggee_tick"), std::string::npos);
    EXPECT_NE(stack.value()[1].function_name.find("main"), std::string::npos)
        << stack.value()[1].function_name;

    if (hit == 1) {
      // The trap is invisible to memory reads.
      auto offset = debuggee_image().image.va_to_file_offset(static_symbol("donkey_debuggee_tick"));
      ASSERT_TRUE(offset.has_value());
      auto live = adapter->read_memory(tick, 1);
      ASSERT_TRUE(live.has_value());
      EXPECT_EQ(live.value()[0], debuggee_image().data[offset.value()]);
      // Change the program's data: each tick now adds 10.
      const std::int32_t ten = 10;
      std::vector<std::byte> bytes(4);
      std::memcpy(bytes.data(), &ten, 4);
      auto written = adapter->write_memory(step, bytes);
      ASSERT_TRUE(written.has_value()) << written.diagnostic().message;
      EXPECT_EQ(read_int(*adapter, step), 10);
    }
  }

  ASSERT_TRUE(adapter->remove_breakpoint(bp.value().id).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited);
  EXPECT_EQ(exited.value().exit_code, 30);  // 3 ticks of 10, not 42
}

// A breakpoint hit in a thread the program created stops the whole process
// and is reported on that thread; the other threads stay stopped meanwhile,
// and the program still runs to its real exit code.
TEST(NativeDebug, BreakpointInACreatedThreadStopsTheProcessOnThatThread) {
  REQUIRE_NATIVE();
#if defined(__APPLE__)
  // Known gap (docs/SUPPORT_MATRIX.md, macOS native debugging, G14-T3): a breakpoint hit on a
  // worker thread produces no stop on macOS yet. Not fixed; this test stays skipped there.
  GTEST_SKIP() << "known gap on macOS: worker-thread breakpoints are not reported (G14-T3)";
#endif
  auto adapter = launch_at_entry({"thread"});
  const auto& translator = adapter->address_translator();
  const std::uint64_t tick = translator.static_to_runtime(static_symbol("donkey_debuggee_tick"));
  const std::uint64_t counter =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  // The thread stopped at the entry point runs main. (Windows may already
  // have loader worker threads at this point, so it is not the only one.)
  auto initial = adapter->threads();
  ASSERT_TRUE(initial.has_value());
  std::uint64_t main_thread = 0;
  for (const auto& thread : initial.value()) {
    if (thread.is_current) {
      main_thread = thread.id;
    }
  }
  ASSERT_NE(main_thread, 0U);

  auto bp = adapter->set_breakpoint(tick);
  ASSERT_TRUE(bp.has_value()) << bp.diagnostic().message;
  for (int hit = 1; hit <= 3; ++hit) {
    ASSERT_TRUE(adapter->resume().has_value());
    auto event = adapter->wait_for_event(10000);
    ASSERT_TRUE(event.has_value());
    ASSERT_EQ(event.value().reason, StopReason::Breakpoint) << event.value().description;
    EXPECT_EQ(event.value().address, tick);
    EXPECT_NE(event.value().thread_id, main_thread) << "the hit is on the worker thread";
    EXPECT_EQ(pc(*adapter), tick);
    EXPECT_EQ(read_int(*adapter, counter), hit - 1);
    auto threads = adapter->threads();
    ASSERT_TRUE(threads.has_value());
    EXPECT_GE(threads.value().size(), 2U);
    bool current_is_worker = false;
    for (const auto& thread : threads.value()) {
      current_is_worker =
          current_is_worker || (thread.is_current && thread.id == event.value().thread_id);
    }
    EXPECT_TRUE(current_is_worker);
  }
  ASSERT_TRUE(adapter->remove_breakpoint(bp.value().id).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited) << exited.value().description;
  EXPECT_EQ(exited.value().exit_code, 42);
}

TEST(NativeDebug, SingleStepAndStepOutMoveTheRealProgramCounter) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t entry = pc(*adapter);
  ASSERT_TRUE(adapter->step_into().has_value());
  auto stepped = adapter->poll_events();
  ASSERT_TRUE(stepped.has_value());
  EXPECT_EQ(stepped.value().reason, StopReason::SingleStep)
      << stepped.value().description << " (exit_code=" << stepped.value().exit_code << ")";
  EXPECT_NE(pc(*adapter), entry);

  const std::uint64_t tick = translator.static_to_runtime(static_symbol("donkey_debuggee_tick"));
  ASSERT_TRUE(adapter->set_breakpoint(tick).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  ASSERT_EQ(adapter->wait_for_event(10000).value().reason, StopReason::Breakpoint);

  // Stepping off a breakpoint executes the original instruction.
  ASSERT_TRUE(adapter->step_into().has_value());
  EXPECT_NE(pc(*adapter), tick);
  ASSERT_TRUE(adapter->step_out().has_value());
  auto out = adapter->wait_for_event(10000);
  ASSERT_TRUE(out.has_value());
  EXPECT_EQ(out.value().reason, StopReason::SingleStep) << out.value().description;
  auto stack = adapter->call_stack();
  ASSERT_TRUE(stack.has_value());
  EXPECT_NE(stack.value()[0].function_name.find("main"), std::string::npos)
      << stack.value()[0].function_name;

  // Changing a register changes the program's behaviour: skip the remaining
  // ticks by moving the instruction pointer is too ABI-specific, so change
  // the counter instead and confirm the exit code follows.
  const std::uint64_t counter =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  const std::int32_t value = 100;
  std::vector<std::byte> bytes(4);
  std::memcpy(bytes.data(), &value, 4);
  ASSERT_TRUE(adapter->write_memory(counter, bytes).has_value());
  ASSERT_TRUE(adapter->remove_breakpoint(tick).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited);
  EXPECT_EQ(exited.value().exit_code, 102);
}

TEST(NativeDebug, WriteRegisterIsVisibleToTheTarget) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const std::uint64_t before = pc(*adapter);
  auto registers = adapter->read_registers();
  ASSERT_TRUE(registers.has_value());
  const bool x86 = std::any_of(registers.value().begin(), registers.value().end(),
                               [](const auto& reg) { return reg.name == "rip"; });
  const std::string name = x86 ? "rip" : "pc";
  ASSERT_TRUE(adapter->write_register(name, before).has_value());
  EXPECT_EQ(pc(*adapter), before);
  auto bad = adapter->write_register("no_such_register", 1);
  ASSERT_FALSE(bad.has_value());
  EXPECT_EQ(bad.diagnostic().code, "debug.unknown_register");
  ASSERT_TRUE(adapter->terminate().has_value());
}

TEST(NativeDebug, PauseAndTerminateARunningProcess) {
  REQUIRE_NATIVE();
  auto adapter = native_adapter();
  LaunchConfig config;
  config.binary_path = kDebuggee;
  config.arguments = {"spin"};
  config.stop_at_entry = false;
  ASSERT_TRUE(adapter->launch(config).has_value());
  EXPECT_EQ(adapter->state(), SessionState::Running);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  ASSERT_TRUE(adapter->pause().has_value());
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
  EXPECT_EQ(adapter->poll_events().value().reason, StopReason::UserPause);
  auto threads = adapter->threads();
  ASSERT_TRUE(threads.has_value());
  ASSERT_FALSE(threads.value().empty());
  const auto pid = threads.value().front().id;

  ASSERT_TRUE(adapter->terminate().has_value());
  EXPECT_EQ(adapter->state(), SessionState::Exited);
#if !defined(_WIN32)
  // A failure here says whether the target is alive, a zombie, or no longer our child.
  const pid_t target_pid = static_cast<pid_t>(pid);
  if (::kill(target_pid, 0) == 0) {
    int status = 0;
    const pid_t probe = ::waitpid(target_pid, &status, WNOHANG);
    const int probe_errno = errno;
    ADD_FAILURE() << "target process still exists: pid=" << target_pid << " waitpid=" << probe
                  << " errno=" << probe_errno
                  << " adapter_state=" << static_cast<int>(adapter->state());
  }
#else
  (void)pid;
#endif
}

TEST(NativeDebug, DestroyingTheAdapterKillsALaunchedTarget) {
  REQUIRE_NATIVE();
  std::uint64_t pid = 0;
  {
    auto adapter = launch_at_entry({"spin"});
    auto threads = adapter->threads();
    ASSERT_TRUE(threads.has_value());
    ASSERT_FALSE(threads.value().empty());
    pid = threads.value().front().id;
  }
#if !defined(_WIN32)
  EXPECT_NE(::kill(static_cast<pid_t>(pid), 0), 0) << "orphaned target process";
#else
  (void)pid;
#endif
}

TEST(NativeDebug, OperationsOnAStoppedSessionAreRejectedWhileRunning) {
  REQUIRE_NATIVE();
  auto adapter = native_adapter();
  LaunchConfig config;
  config.binary_path = kDebuggee;
  config.arguments = {"spin"};
  config.stop_at_entry = false;
  ASSERT_TRUE(adapter->launch(config).has_value());
  EXPECT_FALSE(adapter->read_registers().has_value());
  EXPECT_FALSE(adapter->read_memory(0x1000, 4).has_value());
  EXPECT_FALSE(adapter->step_into().has_value());
  EXPECT_FALSE(adapter->resume().has_value());
  ASSERT_TRUE(adapter->terminate().has_value());
}

#if defined(__linux__)
TEST(NativeDebug, AttachAndDetachLeaveTheProcessRunning) {
  REQUIRE_NATIVE();
  const pid_t child = ::fork();
  ASSERT_GE(child, 0);
  if (child == 0) {
    ::execl(kDebuggee, kDebuggee, "spin", static_cast<char*>(nullptr));
    ::_exit(127);
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  {
    auto adapter = native_adapter();
    auto attached = adapter->attach(static_cast<std::uint32_t>(child));
    ASSERT_TRUE(attached.has_value()) << attached.diagnostic().message;
    EXPECT_EQ(adapter->state(), SessionState::Stopped);
    EXPECT_NE(adapter->address_translator().runtime_base, 0U);
    // Ask the spinning loop to finish, then let the process go.
    const std::uint64_t flag =
        adapter->address_translator().static_to_runtime(static_symbol("donkey_debuggee_spinning"));
    std::vector<std::byte> zero(4, std::byte{0});
    ASSERT_TRUE(adapter->write_memory(flag, zero).has_value());
    ASSERT_TRUE(adapter->detach().has_value());
    EXPECT_EQ(adapter->state(), SessionState::Detached);
  }
  int status = 0;
  ASSERT_EQ(::waitpid(child, &status, 0), child);
  ASSERT_TRUE(WIFEXITED(status));
  EXPECT_EQ(WEXITSTATUS(status), 7);  // left the spin loop after our write
}
#endif

// M7: a refused attach explains which permission is missing, and neither
// the debugger nor static analysis is left unusable.
TEST(NativeDebug, RefusedAttachExplainsItselfAndNothingElseBreaks) {
  REQUIRE_NATIVE();
#if defined(_WIN32)
  const std::uint32_t protected_pid = 4;  // the System process
#else
  if (::geteuid() == 0) {
    // Root may attach to init; never stop init to prove a point.
    GTEST_SKIP() << "running as root: attach would be permitted";
  }
  const std::uint32_t protected_pid = 1;
#endif
  auto adapter = native_adapter();
  auto refused = adapter->attach(protected_pid);
  ASSERT_FALSE(refused.has_value()) << "attach to a protected process unexpectedly succeeded";
  EXPECT_EQ(adapter->state(), SessionState::Error);
  EXPECT_FALSE(refused.diagnostic().message.empty());
#if defined(_WIN32)
  if (refused.diagnostic().status == donkey::Status::PermissionDenied) {
    EXPECT_EQ(refused.diagnostic().code, "debug.permission_denied");
  }
#elif defined(__APPLE__)
  // As on Windows above, the remedy is platform-specific; on macOS it is the
  // debugger entitlement or root, not ptrace_scope.
  EXPECT_EQ(refused.diagnostic().status, donkey::Status::PermissionDenied);
  EXPECT_EQ(refused.diagnostic().code, "debug.permission_denied");
  EXPECT_NE(refused.diagnostic().message.find("com.apple.security.cs.debugger"), std::string::npos)
      << "the message must say what to change: " << refused.diagnostic().message;
  EXPECT_NE(refused.diagnostic().message.find("root"), std::string::npos)
      << "the message must say what to change: " << refused.diagnostic().message;
#else
  EXPECT_EQ(refused.diagnostic().status, donkey::Status::PermissionDenied);
  EXPECT_EQ(refused.diagnostic().code, "debug.permission_denied");
  EXPECT_NE(refused.diagnostic().message.find("ptrace_scope"), std::string::npos)
      << "the message must say what to change: " << refused.diagnostic().message;
#endif

  // The same adapter still launches and runs our own program...
  LaunchConfig config;
  config.binary_path = kDebuggee;
  config.stop_at_entry = true;
  ASSERT_TRUE(adapter->launch(config).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().exit_code, 42);
  // ...and static analysis of the file never depended on the debugger.
  EXPECT_FALSE(debuggee_image().image.symbols.empty());
}

#if defined(__linux__) && defined(__x86_64__)
// Hardware watchpoints (G14-T5). The debug registers trap after each write to the counter; the
// stop names the watchpoint, and once it is removed the program runs to its own exit.
TEST(NativeDebug, HardwareWatchpointStopsAfterEachWriteToACounter) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  ASSERT_TRUE(adapter->capabilities().can_hardware_watchpoints);
  const auto& translator = adapter->address_translator();
  const std::uint64_t counter =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  const std::uint64_t step = translator.static_to_runtime(static_symbol("donkey_debuggee_step"));
  const std::int32_t increment = read_int(*adapter, step);

  auto watch = adapter->set_watchpoint(counter, 4, donkey::debug::WatchKind::Write);
  ASSERT_TRUE(watch.has_value()) << watch.diagnostic().code << ": " << watch.diagnostic().message;
  EXPECT_EQ(watch.value().address, counter);
  EXPECT_EQ(watch.value().length, 4U);

  for (int hit = 1; hit <= 3; ++hit) {
    ASSERT_TRUE(adapter->resume().has_value());
    auto event = adapter->wait_for_event(10000);
    ASSERT_TRUE(event.has_value());
    ASSERT_EQ(event.value().reason, StopReason::Watchpoint) << event.value().description;
    EXPECT_NE(event.value().description.find("watchpoint " + std::to_string(watch.value().id)),
              std::string::npos)
        << event.value().description;
    // The trap follows the store, so the counter already holds this tick's value.
    EXPECT_EQ(read_int(*adapter, counter), hit * increment);
  }

  ASSERT_TRUE(adapter->remove_watchpoint(watch.value().id).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited) << exited.value().description;
  EXPECT_EQ(exited.value().exit_code, 42);  // three ticks of one: the counter is 3
}

// A conditional watchpoint stops only at the writes where its condition holds (G14-T5). The counter
// takes the values 1, 2 and 3. With the condition `counter == 2`, the write of 1 is passed over
// without a stop, the write of 2 stops the target with the counter at 2, and removing the watch
// lets the program run to its exit: a stop at 1 or 3 would show up as the wrong value or reason.
TEST(NativeDebug, ConditionalWatchpointStopsOnlyWhereItsConditionHolds) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t counter =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  char address_text[32];
  std::snprintf(address_text, sizeof(address_text), "*0x%llx == 2",
                static_cast<unsigned long long>(counter));
  const std::string condition = address_text;

  auto watch =
      adapter->set_conditional_watchpoint(counter, 4, donkey::debug::WatchKind::Write, condition);
  ASSERT_TRUE(watch.has_value()) << watch.diagnostic().code << ": " << watch.diagnostic().message;
  EXPECT_EQ(watch.value().condition, condition);

  ASSERT_TRUE(adapter->resume().has_value());
  auto event = adapter->wait_for_event(10000);
  ASSERT_TRUE(event.has_value());
  ASSERT_EQ(event.value().reason, StopReason::Watchpoint) << event.value().description;
  EXPECT_EQ(read_int(*adapter, counter), 2);
  EXPECT_NE(event.value().description.find("watchpoint " + std::to_string(watch.value().id)),
            std::string::npos)
      << event.value().description;

  ASSERT_TRUE(adapter->remove_watchpoint(watch.value().id).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited) << exited.value().description;
  EXPECT_EQ(exited.value().exit_code, 42);
}

// A condition is checked when the watch is set: one that does not parse, or names a register the
// host does not have, is refused, and no debug register is used for it.
TEST(NativeDebug, ConditionalWatchpointRefusesABadConditionBeforeAnySlotIsUsed) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const std::uint64_t counter =
      adapter->address_translator().static_to_runtime(static_symbol("donkey_debuggee_counter"));
  auto malformed = adapter->set_conditional_watchpoint(counter, 4, donkey::debug::WatchKind::Write,
                                                       "counter ~ 2");
  EXPECT_FALSE(malformed.has_value());
  auto no_register = adapter->set_conditional_watchpoint(
      counter, 4, donkey::debug::WatchKind::Write, "nosuchregister == 1");
  EXPECT_FALSE(no_register.has_value());
  // Both refusals left the slot free: an unconditional watch still fits.
  auto plain = adapter->set_watchpoint(counter, 4, donkey::debug::WatchKind::Write);
  EXPECT_TRUE(plain.has_value()) << plain.diagnostic().code;
}

// A request that cannot be honoured is refused with its reason before any debug register is
// written, and only four watches fit.
TEST(NativeDebug, HardwareWatchpointRequestsAreCheckedBeforeAnySlotIsUsed) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const std::uint64_t counter =
      adapter->address_translator().static_to_runtime(static_symbol("donkey_debuggee_counter"));
  using donkey::debug::WatchKind;

  auto misaligned = adapter->set_watchpoint(counter + 1, 4, WatchKind::Write);
  ASSERT_FALSE(misaligned.has_value());
  EXPECT_EQ(misaligned.diagnostic().code, "debug.watch_alignment");
  auto odd_length = adapter->set_watchpoint(counter, 3, WatchKind::Write);
  ASSERT_FALSE(odd_length.has_value());
  EXPECT_EQ(odd_length.diagnostic().code, "debug.watch_length");
  auto unknown_kind = adapter->set_watchpoint(counter, 4, static_cast<WatchKind>(7));
  ASSERT_FALSE(unknown_kind.has_value());
  EXPECT_EQ(unknown_kind.diagnostic().code, "debug.watch_kind");
  auto missing = adapter->remove_watchpoint(999);
  ASSERT_FALSE(missing.has_value());
  EXPECT_EQ(missing.diagnostic().code, "debug.no_watchpoint");

  std::vector<std::uint64_t> ids;
  for (std::uint64_t byte = 0; byte < 4; ++byte) {
    auto slot = adapter->set_watchpoint(counter + byte, 1, WatchKind::ReadWrite);
    ASSERT_TRUE(slot.has_value()) << slot.diagnostic().code << ": " << slot.diagnostic().message;
    ids.push_back(slot.value().id);
  }
  auto fifth = adapter->set_watchpoint(counter + 4, 1, WatchKind::Write);
  ASSERT_FALSE(fifth.has_value());
  EXPECT_EQ(fifth.diagnostic().status, donkey::Status::ResourceLimit);
  EXPECT_EQ(fifth.diagnostic().code, "debug.watch_slots");
  for (const std::uint64_t id : ids) {
    EXPECT_TRUE(adapter->remove_watchpoint(id).has_value());
  }
  ASSERT_TRUE(adapter->terminate().has_value());
}

// A running target has no debug registers to program: the request waits for a stop, and the
// refusal says so.
TEST(NativeDebug, HardwareWatchpointsCannotChangeWhileTheTargetRuns) {
  REQUIRE_NATIVE();
  auto adapter = native_adapter();
  LaunchConfig config;
  config.binary_path = kDebuggee;
  config.arguments = {"spin"};
  config.stop_at_entry = false;
  ASSERT_TRUE(adapter->launch(config).has_value());
  auto refused = adapter->set_watchpoint(0x1000, 4, donkey::debug::WatchKind::Write);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "debug.not_stopped");
  ASSERT_TRUE(adapter->terminate().has_value());
}
#else
// Hosts without hardware watchpoints say so and refuse, rather than set one that never traps.
TEST(NativeDebug, HardwareWatchpointsAreUnsupportedWhereTheHostHasNone) {
  auto adapter = native_adapter();
  EXPECT_FALSE(adapter->capabilities().can_hardware_watchpoints);
  auto watch = adapter->set_watchpoint(0x1000, 4, donkey::debug::WatchKind::Write);
  ASSERT_FALSE(watch.has_value());
  EXPECT_EQ(watch.diagnostic().status, donkey::Status::Unsupported);
  EXPECT_EQ(watch.diagnostic().code, "debug.watchpoints_unsupported");
}
#endif

TEST(NativeDebug, UnsupportedHostsReportNothingAndFabricateNothing) {
  if (native_supported()) {
    GTEST_SKIP() << "this host has a native debugger";
  }
  auto adapter = native_adapter();
  const auto caps = adapter->capabilities();
  EXPECT_FALSE(caps.can_step || caps.can_read_memory || caps.can_write_memory ||
               caps.can_software_breakpoints || caps.can_attach);
  LaunchConfig config;
  config.binary_path = kDebuggee;
  EXPECT_EQ(adapter->launch(config).diagnostic().code, "debug.unsupported_platform");
  EXPECT_FALSE(adapter->read_memory(0, 1).has_value());
  EXPECT_FALSE(adapter->read_registers().has_value());
  EXPECT_FALSE(adapter->step_into().has_value());
}

// G27-T4: emulate from a real breakpoint stop. The capture reads the live
// target's registers and stack while it stays stopped; the emulation runs
// over copies, so the target must be exactly as it was at the hit
// afterwards. Under a non-zero ASLR delta the tick function's RIP-relative
// global accesses are absolute in-image operands in the lifted IR, so the
// run is refused with `emulation.address_space` (M6); at delta zero it runs
// and must agree, register for register, with a direct `emulate_ir` over
// the same inputs.
TEST(NativeDebug, EmulatesFromARealStopWithoutTouchingTheTarget) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t tick_static = static_symbol("donkey_debuggee_tick");
  const std::uint64_t tick_runtime = translator.static_to_runtime(tick_static);
  const std::uint64_t counter_runtime =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  auto bp = adapter->set_breakpoint(tick_runtime);
  ASSERT_TRUE(bp.has_value()) << bp.diagnostic().message;
  ASSERT_TRUE(adapter->resume().has_value());
  auto hit = adapter->wait_for_event(10000);
  ASSERT_TRUE(hit.has_value());
  ASSERT_EQ(hit.value().reason, StopReason::Breakpoint);
  ASSERT_EQ(pc(*adapter), tick_runtime);
  ASSERT_EQ(read_int(*adapter, counter_runtime), 0);

  const donkey::BinaryImage& image = debuggee_image().image;
  const donkey::ByteBuffer& file = debuggee_image().data;
  auto analyzed = donkey::analyze(image, file);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* tick = nullptr;
  for (const donkey::Function& candidate : analyzed.value().functions) {
    if (candidate.address == tick_static) {
      tick = &candidate;
    }
  }
  ASSERT_NE(tick, nullptr);
  donkey::LiftOptions lift_options;
  lift_options.call_summaries = std::make_shared<donkey::CallSummaryCache>();
  lift_options.file_bytes = file;
  auto lifted = donkey::lift_function(image, analyzed.value(), *tick, lift_options);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  ASSERT_TRUE(donkey::verify_ir(lifted.value()).has_value());

  donkey::debug::EmulateFromStopOptions options;
  if (image.architecture == donkey::Architecture::AArch64) {
    options.convention = donkey::IrCallingConvention::Aapcs64;
  } else if (image.format == donkey::BinaryFormat::Pe) {
    options.convention = donkey::IrCallingConvention::Win64;
  }
  auto ran = donkey::debug::emulate_from_stop(*adapter, image, file, lifted.value(), options);

  if (translator.runtime_base != translator.static_base) {
    ASSERT_FALSE(ran.has_value());
    EXPECT_EQ(ran.diagnostic().code, "emulation.address_space");
  } else {
    ASSERT_TRUE(ran.has_value()) << ran.diagnostic().code << ": " << ran.diagnostic().message;
    EXPECT_FALSE(ran.value().ran_in_runtime_space);
    EXPECT_EQ(ran.value().capture.static_pc, tick_static);
    EXPECT_EQ(ran.value().outcome.stop == donkey::IrEmulationStop::Returned,
              ran.value().outcome.return_value.has_value());

    // The same inputs through a direct `emulate_ir` agree exactly.
    donkey::IrEvalMemory memory(image, file);
    ASSERT_TRUE(memory.add_region(ran.value().capture.stack_base, ran.value().capture.stack_bytes));
    donkey::IrEmulationOptions direct;
    direct.eval.architecture = image.architecture;
    direct.eval.convention = options.convention;
    direct.caller_provided_stack = true;
    direct.initial_registers = ran.value().capture.registers;
    direct.initial_flags = ran.value().capture.flags;
    direct.start_source_address = ran.value().capture.static_pc;
    auto again = donkey::emulate_ir(lifted.value(), {}, memory, direct);
    ASSERT_TRUE(again.has_value()) << again.diagnostic().code;
    EXPECT_EQ(again.value().stop, ran.value().outcome.stop);
    EXPECT_EQ(again.value().code, ran.value().outcome.code);
    EXPECT_EQ(again.value().return_value, ran.value().outcome.return_value);
    EXPECT_EQ(again.value().steps, ran.value().outcome.steps);
    ASSERT_EQ(again.value().registers.size(), ran.value().outcome.registers.size());
    for (std::size_t i = 0; i < again.value().registers.size(); ++i) {
      EXPECT_EQ(again.value().registers[i].name, ran.value().outcome.registers[i].name);
      EXPECT_EQ(again.value().registers[i].value, ran.value().outcome.registers[i].value);
    }
  }

  // Untouched: still stopped at the tick, counter still 0, and the program
  // then runs to its own exit code.
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
  EXPECT_EQ(pc(*adapter), tick_runtime);
  EXPECT_EQ(read_int(*adapter, counter_runtime), 0);
  ASSERT_TRUE(adapter->remove_breakpoint(bp.value().id).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited);
  EXPECT_EQ(exited.value().exit_code, 42);
}

// ---------------------------------------------------------------------------
// DebugController: the adapter on its own thread, as the GUI uses it.
// ---------------------------------------------------------------------------

using donkey::debug::DebugController;
using donkey::debug::DebugSnapshot;

TEST(DebugController, RunsARealTargetWithoutBlockingTheCaller) {
  REQUIRE_NATIVE();
#if defined(__APPLE__)
  // Known gap (docs/SUPPORT_MATRIX.md, macOS native debugging, G14-T3): the controller runs the
  // target on its worker thread, and a breakpoint hit there produces no stop on macOS yet. Not
  // fixed; this test stays skipped there, as BreakpointInACreatedThreadStopsTheProcessOnThatThread.
  GTEST_SKIP() << "known gap on macOS: worker-thread breakpoints are not reported (G14-T3)";
#endif
  DebugController controller;
  const std::uint64_t tick = static_symbol("donkey_debuggee_tick");
  controller.toggle_breakpoint(tick);  // static address, armed at launch

  LaunchConfig config;
  config.binary_path = kDebuggee;
  const auto before = std::chrono::steady_clock::now();
  controller.launch(config);
  controller.resume();
  const auto elapsed = std::chrono::steady_clock::now() - before;
  // Commands only enqueue work; launching and running happen on the worker.
  EXPECT_LT(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(), 50);

  int hits = 0;
  std::uint64_t last_revision = 0;
  while (hits < 3) {
    ASSERT_TRUE(controller.wait_until(
        [&](const DebugSnapshot& s) {
          return s.revision > last_revision && !s.busy &&
                 (s.stop.reason == StopReason::Breakpoint || s.state == SessionState::Exited);
        },
        10000))
        << "no stop after " << hits << " hits";
    const DebugSnapshot snap = controller.snapshot();
    last_revision = snap.revision;
    ASSERT_EQ(snap.stop.reason, StopReason::Breakpoint) << snap.message;
    EXPECT_EQ(snap.static_pc, tick);
    EXPECT_FALSE(snap.registers.empty());
    ASSERT_FALSE(snap.frames.empty());
    EXPECT_NE(snap.frames.front().function_name.find("donkey_debuggee_tick"), std::string::npos);
    ++hits;
    controller.resume();
  }
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.state == SessionState::Exited && !s.busy; }, 10000));
  const DebugSnapshot done = controller.snapshot();
  EXPECT_EQ(done.stop.exit_code, 42);
  EXPECT_TRUE(done.registers.empty()) << "registers of an exited target must not be shown";
}

TEST(DebugController, NeverPublishesRegistersWhileTheTargetRuns) {
  REQUIRE_NATIVE();
  DebugController controller;
  LaunchConfig config;
  config.binary_path = kDebuggee;
  config.arguments = {"spin"};
  controller.launch(config);
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.state == SessionState::Stopped && !s.busy; }, 10000));
  EXPECT_FALSE(controller.snapshot().registers.empty());
  controller.resume();
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.state == SessionState::Running; }, 10000));
  const DebugSnapshot running = controller.snapshot();
  EXPECT_TRUE(running.registers.empty());
  EXPECT_TRUE(running.frames.empty());
  controller.pause();
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.stop.reason == StopReason::UserPause && !s.busy; },
      10000));
  EXPECT_FALSE(controller.snapshot().registers.empty());
  controller.terminate();
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.state == SessionState::Exited; }, 10000));
}

TEST(DebugController, ReportsFailuresInTheSnapshot) {
  DebugController controller(/*mock=*/false);
  LaunchConfig config;
  config.binary_path = "";
  controller.launch(config);
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return !s.busy && !s.message.empty(); }, 10000));
  EXPECT_NE(controller.snapshot().message.find("Launch failed"), std::string::npos);
}

TEST(DebugController, ActiveTracksIdleRunningAndStoppedStates) {
  DebugController controller(/*mock=*/true);
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.revision > 0 && !s.busy; }, 5000));
  EXPECT_FALSE(controller.active());

  LaunchConfig config;
  config.binary_path = "mock";
  config.stop_at_entry = false;
  controller.launch(config);
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.state == SessionState::Running && !s.busy; }, 5000));
  EXPECT_TRUE(controller.active());

  controller.pause();
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.state == SessionState::Stopped && !s.busy; }, 5000));
  EXPECT_FALSE(controller.active());

  controller.terminate();
  ASSERT_TRUE(controller.wait_until(
      [](const DebugSnapshot& s) { return s.state == SessionState::Exited && !s.busy; }, 5000));
  EXPECT_FALSE(controller.active());
}

}  // namespace

// Conditional breakpoints (G14-T5). A breakpoint whose condition is false is passed over: the
// target runs on, no hit is counted and nothing is reported. Memory and register operands are both
// read at the hit, on x86-64 and AArch64.
#if (defined(__linux__) && (defined(__x86_64__) || defined(__aarch64__))) || \
    (defined(_WIN32) &&                                                      \
     (defined(_M_X64) || defined(__x86_64__) || defined(_M_ARM64) || defined(__aarch64__)))
#if defined(__x86_64__) || defined(_M_X64)
constexpr const char* kStackPointerName = "rsp";
#else
constexpr const char* kStackPointerName = "sp";
#endif

std::string memory_condition(std::uint64_t address, const char* op, int value) {
  char text[96];
  std::snprintf(text, sizeof(text), "*0x%llx %s %d", static_cast<unsigned long long>(address), op,
                value);
  return text;
}

// The counter is 0, 1 and 2 at the three calls to donkey_debuggee_tick, so the condition holds at
// the third call only. The hit count the breakpoint reports counts that one stop.
TEST(NativeDebug, ConditionalBreakpointStopsOnlyWhenItsConditionHolds) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t tick = translator.static_to_runtime(static_symbol("donkey_debuggee_tick"));
  const std::uint64_t counter =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  const std::string condition = memory_condition(counter, "==", 2);

  auto bp = adapter->set_conditional_breakpoint(tick, condition);
  ASSERT_TRUE(bp.has_value()) << bp.diagnostic().code << ": " << bp.diagnostic().message;
  EXPECT_EQ(bp.value().condition, condition);
  ASSERT_TRUE(adapter->resume().has_value());
  auto event = adapter->wait_for_event(10000);
  ASSERT_TRUE(event.has_value());
  ASSERT_EQ(event.value().reason, StopReason::Breakpoint) << event.value().description;
  EXPECT_EQ(pc(*adapter), tick);
  EXPECT_EQ(read_int(*adapter, counter), 2);

  // set_breakpoint returns the existing breakpoint with its current count.
  auto current = adapter->set_breakpoint(tick);
  ASSERT_TRUE(current.has_value());
  EXPECT_EQ(current.value().id, bp.value().id);
  EXPECT_EQ(current.value().hit_count, 1U);
  EXPECT_EQ(current.value().condition, condition);

  // Removed, the breakpoint no longer stops, and the program runs to its own exit: three ticks.
  ASSERT_TRUE(adapter->remove_breakpoint(bp.value().id).has_value());
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited) << exited.value().description;
  EXPECT_EQ(exited.value().exit_code, 42);
}

// A register condition that holds at the first call stops there, with the counter still 0.
TEST(NativeDebug, ConditionOnARegisterIsReadAtTheHit) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t tick = translator.static_to_runtime(static_symbol("donkey_debuggee_tick"));
  const std::uint64_t counter =
      translator.static_to_runtime(static_symbol("donkey_debuggee_counter"));
  auto bp = adapter->set_conditional_breakpoint(tick, std::string(kStackPointerName) + " != 0");
  ASSERT_TRUE(bp.has_value()) << bp.diagnostic().message;
  ASSERT_TRUE(adapter->resume().has_value());
  auto event = adapter->wait_for_event(10000);
  ASSERT_TRUE(event.has_value());
  ASSERT_EQ(event.value().reason, StopReason::Breakpoint) << event.value().description;
  EXPECT_EQ(read_int(*adapter, counter), 0);
  ASSERT_TRUE(adapter->terminate().has_value());
}

// A condition that is false at every call never stops: the program runs to its own exit, which
// shows that all three traps were passed over.
TEST(NativeDebug, ConditionalBreakpointWhoseConditionIsFalseNeverStops) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t tick = translator.static_to_runtime(static_symbol("donkey_debuggee_tick"));
  auto bp = adapter->set_conditional_breakpoint(tick, std::string(kStackPointerName) + " == 0");
  ASSERT_TRUE(bp.has_value()) << bp.diagnostic().message;
  ASSERT_TRUE(adapter->resume().has_value());
  auto exited = adapter->wait_for_event(10000);
  ASSERT_TRUE(exited.has_value());
  EXPECT_EQ(exited.value().reason, StopReason::Exited) << exited.value().description;
  EXPECT_EQ(exited.value().exit_code, 42);
}

// A condition is checked before anything is set. A plain breakpoint already at the address is not
// given a condition behind the user's back: the request is refused and the plain one is unchanged.
TEST(NativeDebug, ConditionalBreakpointsAreRefusedWhenTheyCannotBeHonoured) {
  REQUIRE_NATIVE();
  auto adapter = launch_at_entry();
  const auto& translator = adapter->address_translator();
  const std::uint64_t tick = translator.static_to_runtime(static_symbol("donkey_debuggee_tick"));

  auto malformed = adapter->set_conditional_breakpoint(tick, "rsp ==");
  ASSERT_FALSE(malformed.has_value());
  EXPECT_EQ(malformed.diagnostic().code, "debug.condition");

  auto unknown = adapter->set_conditional_breakpoint(tick, "nosuchregister == 1");
  ASSERT_FALSE(unknown.has_value());
  EXPECT_EQ(unknown.diagnostic().code, "debug.condition_register");

  auto plain = adapter->set_breakpoint(tick);
  ASSERT_TRUE(plain.has_value()) << plain.diagnostic().message;
  auto clash = adapter->set_conditional_breakpoint(tick, std::string(kStackPointerName) + " == 0");
  ASSERT_FALSE(clash.has_value());
  EXPECT_EQ(clash.diagnostic().code, "debug.breakpoint_exists");
  auto unchanged = adapter->set_breakpoint(tick);
  ASSERT_TRUE(unchanged.has_value());
  EXPECT_EQ(unchanged.value().id, plain.value().id);
  EXPECT_TRUE(unchanged.value().condition.empty());
  ASSERT_TRUE(adapter->terminate().has_value());
}
#endif
