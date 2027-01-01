#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>

#include "donkey/debug/debug.h"

namespace donkey::debug {

/// Where a GDB remote target listens. gdbserver, `qemu -g` and
/// `lldb-server gdbserver` all speak the protocol on a TCP port.
struct GdbRemoteEndpoint {
  std::string host = "127.0.0.1";
  std::uint16_t port = 0;
  /// How long one protocol request may wait for its reply, in milliseconds.
  int timeout_ms = 5000;
};

/// A DebugAdapter for a GDB remote serial protocol target. It controls a
/// target that another program (gdbserver, qemu, lldb-server) already started;
/// it never launches or kills that program itself, beyond asking the server to
/// kill its inferior on terminate().
///
/// Connecting is an explicit act by the caller (`connect`, or
/// `attach(port)`, which connects to 127.0.0.1:port): nothing touches the
/// network otherwise.
class GdbRemoteAdapter : public DebugAdapter {
 public:
  explicit GdbRemoteAdapter(GdbRemoteEndpoint endpoint = {});
  ~GdbRemoteAdapter() override;
  GdbRemoteAdapter(const GdbRemoteAdapter&) = delete;
  GdbRemoteAdapter& operator=(const GdbRemoteAdapter&) = delete;

  [[nodiscard]] DebugCapabilities capabilities() const noexcept override;
  /// Refused: a remote target's program was started by the server program.
  /// Start gdbserver (or qemu -g) yourself and connect to it.
  [[nodiscard]] Result<bool> launch(const LaunchConfig& config) override;
  /// Connect to 127.0.0.1:pid. A GDB remote target has no process id; the
  /// argument is the TCP port of a gdbserver on this host, so that the
  /// existing attach path of the controller and CLI can reach one.
  [[nodiscard]] Result<bool> attach(std::uint32_t pid) override;
  /// Connect to `endpoint.host:endpoint.port`, negotiate with the server
  /// (qSupported, no-ack mode) and read the target's initial stop.
  [[nodiscard]] Result<bool> connect(const GdbRemoteEndpoint& endpoint);
  [[nodiscard]] Result<bool> detach() override;
  [[nodiscard]] Result<bool> terminate() override;
  [[nodiscard]] Result<bool> resume() override;
  [[nodiscard]] Result<bool> pause() override;
  [[nodiscard]] Result<bool> step_into() override;
  [[nodiscard]] Result<bool> step_over() override;
  [[nodiscard]] Result<bool> step_out() override;
  [[nodiscard]] Result<Breakpoint> set_breakpoint(std::uint64_t address) override;
  /// Software breakpoint with a condition evaluated on the host when the stop arrives
  /// (RSP `Z0`/`z0`). Only allowed while stopped; rejects invalid conditions, unknown
  /// registers (or registers wider than 64 bits) and addresses that already hold a
  /// breakpoint.
  [[nodiscard]] Result<Breakpoint> set_conditional_breakpoint(
      std::uint64_t address, const std::string& condition) override;
  [[nodiscard]] Result<bool> remove_breakpoint(std::uint64_t id_or_address) override;
  /// Hardware watchpoints over RSP `Z2`/`z2` (write), `Z3`/`z3` (read) and
  /// `Z4`/`z4` (read/write access). Only allowed while stopped; an empty reply
  /// from the server reports `Status::Unsupported`
  /// (`debug.watchpoints_unsupported`).
  [[nodiscard]] Result<Watchpoint> set_watchpoint(std::uint64_t address, std::uint8_t length,
                                                  WatchKind kind) override;
  [[nodiscard]] Result<bool> remove_watchpoint(std::uint64_t id) override;
  [[nodiscard]] Result<std::vector<std::byte>> read_memory(std::uint64_t address,
                                                           std::size_t size) override;
  [[nodiscard]] Result<std::size_t> write_memory(std::uint64_t address,
                                                 std::span<const std::byte> data) override;
  [[nodiscard]] Result<std::vector<RegisterValue>> read_registers() override;
  /// Read one register with a `p` packet, using the same register-number
  /// mapping as `g`. A reply that is short, long, non-hexadecimal or marked
  /// unavailable (`x` digits) is a diagnostic, never a guessed value, as is a
  /// register wider than 64 bits (which `RegisterValue` cannot carry).
  [[nodiscard]] Result<RegisterValue> read_register(const std::string& name);
  [[nodiscard]] Result<bool> write_register(const std::string& name, std::uint64_t value) override;
  /// Write registers with one `G` packet. The values name the registers to
  /// change (`size` is ignored; the target description governs each width);
  /// every other register is preserved verbatim from a preceding `g` reply,
  /// including wider ones. Refused without sending `G` when the description
  /// or that reply does not match (unknown, duplicate or unavailable
  /// registers, a reply that is not exactly the described set, a value that
  /// does not fit its register, or an assignment to a register wider than
  /// 64 bits): `G` has no way to say "leave this one alone".
  [[nodiscard]] Result<bool> write_registers(std::span<const RegisterValue> values);
  [[nodiscard]] Result<std::vector<StackFrame>> call_stack() override;
  [[nodiscard]] Result<std::vector<DebugThread>> threads() override;
  [[nodiscard]] Result<std::vector<DebugModule>> modules() override;
  [[nodiscard]] Result<StopInfo> poll_events() override;
  [[nodiscard]] Result<StopInfo> wait_for_event(int timeout_ms) override;
  [[nodiscard]] SessionState state() const noexcept override;
  [[nodiscard]] const AddressTranslator& address_translator() const noexcept override;

 private:
  [[nodiscard]] Result<StopInfo> filter_conditional_stop(const StopInfo& info, int step_timeout_ms);
  /// Re-arm the breakpoint a silent step disarmed, once its stop is in; with
  /// `resume_after`, a completed step continues the target.
  [[nodiscard]] Result<StopInfo> finish_silent_step(bool resume_after);
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

/// Create a GDB remote adapter for `endpoint`; connect with `connect` or
/// `attach(port)`.
[[nodiscard]] std::unique_ptr<GdbRemoteAdapter> create_gdb_remote_adapter(
    GdbRemoteEndpoint endpoint = {});

}  // namespace donkey::debug
