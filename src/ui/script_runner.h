#pragma once

// The in-app script runner (G31-T2): executes JSON-RPC request lines (one
// per line, or a whole file of them) against a live `donkey::rpc` backend
// on a `JobScheduler` worker -- never on the render thread. There is no
// embedded interpreter: a script is the same wire protocol an external
// Python caller already speaks, so Python stays optional and external.
//
// Requests run one at a time, in submission order. Each run carries a
// generation and a cancellation token: Stop bumps the generation and
// cancels the token, and a result computed for an older generation (or
// after cancellation) is dropped with a note in the console instead of
// being published. A request that ignores its token is bounded the same
// way -- by the generation check when it tries to publish.

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "donkey/core/cancellation.h"
#include "donkey/core/scheduler.h"
#include "donkey/rpc/rpc.h"

namespace donkey::ui {

class ScriptRunner {
 public:
  explicit ScriptRunner(rpc::Backend& backend);
  ~ScriptRunner();

  ScriptRunner(const ScriptRunner&) = delete;
  ScriptRunner& operator=(const ScriptRunner&) = delete;

  /// Queue one request line (a single JSON-RPC object). Returns at once.
  void submit_line(std::string line);
  /// Queue a file of request lines, read and run on the worker. Returns at
  /// once; an unreadable or over-limit file is reported in the output.
  void submit_file(std::string path);

  /// Cancel the running run and drop queued ones. Their results, if a
  /// request finishes anyway, are dropped by the generation check.
  void stop();
  /// Block until no run is queued or running. Tests only; the console
  /// polls `running()` instead.
  void wait_idle();

  [[nodiscard]] bool running() const;
  /// A copy of the console lines (request echoes and responses).
  [[nodiscard]] std::vector<std::string> output() const;
  /// Bumped on every output change, so a view can skip re-copying.
  [[nodiscard]] std::uint64_t output_version() const;
  void clear_output();

 private:
  void run_lines(const std::vector<std::string>& lines, std::uint64_t generation,
                 const CancellationToken& token, const CancellationToken& job_token);
  void append(std::string line);
  /// Append `line` only if `generation` is still current and neither token
  /// is cancelled; otherwise append the dropped note and return false.
  bool publish(const std::string& line, std::uint64_t generation, const CancellationToken& token,
               const CancellationToken& job_token);
  [[nodiscard]] bool superseded(std::uint64_t generation, const CancellationToken& token,
                                const CancellationToken& job_token) const;

  rpc::Backend& backend_;

  mutable std::mutex mutex_;
  std::vector<std::string> output_;
  std::uint64_t output_version_ = 0;
  std::uint64_t generation_ = 0;      // guarded by mutex_
  CancellationToken current_token_;   // guarded by mutex_
  std::uint64_t current_job_id_ = 0;  // guarded by mutex_

  /// Declared last: destroyed first, so its worker stops before the
  /// members above (and the backend reference they use) go away.
  JobScheduler scheduler_{1};
};

}  // namespace donkey::ui
