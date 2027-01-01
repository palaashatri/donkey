#include "donkey/plugin/plugin.h"

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <thread>
#include <vector>

namespace donkey {
namespace {

constexpr size_t kMaxPluginOutputBytes = 1024 * 1024;  // 1 MiB hard ceiling
constexpr size_t kMaxWorkerFrameBytes = kMaxPluginOutputBytes + 4096;
constexpr DWORD kStatusDllNotFound = 0xC0000135U;

struct ScopedHandle {
  HANDLE handle = nullptr;
  ScopedHandle() = default;
  explicit ScopedHandle(HANDLE h) : handle(h) {}
  ~ScopedHandle() { reset(); }
  ScopedHandle(const ScopedHandle&) = delete;
  ScopedHandle& operator=(const ScopedHandle&) = delete;
  void reset(HANDLE next = nullptr) {
    if (handle != nullptr && handle != INVALID_HANDLE_VALUE) {
      CloseHandle(handle);
    }
    handle = next;
  }
  HANDLE get() const noexcept { return handle; }
  explicit operator bool() const noexcept {
    return handle != nullptr && handle != INVALID_HANDLE_VALUE;
  }
};

void append_bytes(std::vector<char>& buf, const void* src, size_t size) {
  const char* ptr = static_cast<const char*>(src);
  buf.insert(buf.end(), ptr, ptr + size);
}

void append_string(std::vector<char>& buf, const std::string& value) {
  const uint32_t len = static_cast<uint32_t>(value.size());
  append_bytes(buf, &len, sizeof(len));
  if (len > 0) {
    append_bytes(buf, value.data(), len);
  }
}

bool read_buf_exact(std::span<const char> data, size_t& pos, void* dest, size_t size) {
  if (pos > data.size() || size > data.size() - pos) {
    return false;
  }
  std::memcpy(dest, data.data() + pos, size);
  pos += size;
  return true;
}

bool read_buf_string(std::span<const char> data, size_t& pos, std::string& out) {
  uint32_t len = 0;
  if (!read_buf_exact(data, pos, &len, sizeof(len)) || len > kMaxPluginOutputBytes) {
    return false;
  }
  if (pos > data.size() || len > data.size() - pos) {
    return false;
  }
  out.assign(data.data() + pos, len);
  pos += len;
  return true;
}

bool write_pipe_all(HANDLE pipe, std::span<const char> data) {
  size_t done = 0;
  while (done < data.size()) {
    const size_t chunk = (data.size() - done) > 65536U ? 65536U : (data.size() - done);
    DWORD written = 0;
    if (!WriteFile(pipe, data.data() + done, static_cast<DWORD>(chunk), &written, nullptr) ||
        written == 0) {
      return false;
    }
    done += static_cast<size_t>(written);
  }
  return true;
}

Result<std::wstring> find_worker_executable() {
  DWORD env_len = GetEnvironmentVariableW(L"DONKEY_PLUGIN_WORKER_PATH", nullptr, 0);
  if (env_len > 1) {
    std::wstring path(env_len, L'\0');
    const DWORD got = GetEnvironmentVariableW(L"DONKEY_PLUGIN_WORKER_PATH", path.data(), env_len);
    if (got > 0 && got < env_len) {
      path.resize(got);
      const DWORD attrs = GetFileAttributesW(path.c_str());
      if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        return path;
      }
    }
    return Diagnostic::make(Status::InternalError, "plugin.worker_not_found",
                            "DONKEY_PLUGIN_WORKER_PATH does not point to a worker executable");
  }

  std::wstring self(MAX_PATH, L'\0');
  DWORD copied = 0;
  while (true) {
    copied = GetModuleFileNameW(nullptr, self.data(), static_cast<DWORD>(self.size()));
    if (copied == 0) {
      return Diagnostic::make(Status::InternalError, "plugin.worker_not_found",
                              "Failed to determine host executable directory");
    }
    if (copied < self.size()) {
      self.resize(copied);
      break;
    }
    if (self.size() >= 32768U) {
      return Diagnostic::make(Status::InternalError, "plugin.worker_not_found",
                              "Host executable path exceeds supported length");
    }
    self.resize(self.size() * 2U);
  }

  const size_t slash = self.find_last_of(L"\\/");
  const std::wstring dir = slash == std::wstring::npos ? std::wstring() : self.substr(0, slash + 1);
  const std::wstring worker = dir + L"donkey-plugin-worker.exe";
  const DWORD attrs = GetFileAttributesW(worker.c_str());
  if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0) {
    return Diagnostic::make(Status::InternalError, "plugin.worker_not_found",
                            "Sibling donkey-plugin-worker.exe was not found next to host binary");
  }
  return worker;
}

struct WorkerRunOutcome {
  std::vector<char> response;
  DWORD exit_code = 0;
  bool timed_out = false;
  bool output_limit_exceeded = false;
};

Result<WorkerRunOutcome> run_worker_process(std::span<const char> request, uint32_t timeout_seconds,
                                            size_t max_memory_bytes) {
  auto worker_path = find_worker_executable();
  if (!worker_path) {
    return worker_path.diagnostic();
  }

  SECURITY_ATTRIBUTES sa{};
  sa.nLength = sizeof(sa);
  sa.lpSecurityDescriptor = nullptr;
  sa.bInheritHandle = TRUE;

  HANDLE raw_in_read = nullptr;
  HANDLE raw_in_write = nullptr;
  if (!CreatePipe(&raw_in_read, &raw_in_write, &sa, 0)) {
    return Diagnostic::make(Status::InternalError, "plugin.pipe_failed",
                            "Failed to create stdin pipe for isolated plugin worker");
  }
  ScopedHandle in_read(raw_in_read);
  ScopedHandle in_write(raw_in_write);
  SetHandleInformation(in_write.get(), HANDLE_FLAG_INHERIT, 0);

  HANDLE raw_out_read = nullptr;
  HANDLE raw_out_write = nullptr;
  if (!CreatePipe(&raw_out_read, &raw_out_write, &sa, 0)) {
    return Diagnostic::make(Status::InternalError, "plugin.pipe_failed",
                            "Failed to create stdout pipe for isolated plugin worker");
  }
  ScopedHandle out_read(raw_out_read);
  ScopedHandle out_write(raw_out_write);
  SetHandleInformation(out_read.get(), HANDLE_FLAG_INHERIT, 0);

  ScopedHandle nul_err(CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));

  ScopedHandle job(CreateJobObjectW(nullptr, nullptr));
  if (!job) {
    return Diagnostic::make(Status::InternalError, "plugin.job_failed",
                            "Failed to create Windows Job Object for plugin isolation");
  }

  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
  limits.BasicLimitInformation.LimitFlags =
      JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_ACTIVE_PROCESS;
  limits.BasicLimitInformation.ActiveProcessLimit = 1;
  if (max_memory_bytes > 0) {
    limits.BasicLimitInformation.LimitFlags |= JOB_OBJECT_LIMIT_PROCESS_MEMORY;
    limits.ProcessMemoryLimit = max_memory_bytes;
  }
  if (!SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &limits,
                               sizeof(limits))) {
    return Diagnostic::make(Status::InternalError, "plugin.job_failed",
                            "Failed to configure Windows Job Object limits");
  }

  STARTUPINFOEXW si{};
  si.StartupInfo.cb = sizeof(si);
  si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  si.StartupInfo.hStdInput = in_read.get();
  si.StartupInfo.hStdOutput = out_write.get();
  si.StartupInfo.hStdError = nul_err ? nul_err.get() : nullptr;

  HANDLE inheritable[3];
  DWORD inherit_count = 0;
  inheritable[inherit_count++] = in_read.get();
  inheritable[inherit_count++] = out_write.get();
  if (nul_err) {
    inheritable[inherit_count++] = nul_err.get();
  }
  SIZE_T attr_size = 0;
  InitializeProcThreadAttributeList(nullptr, 1, 0, &attr_size);
  std::vector<std::byte> attr_buf(attr_size);
  auto* attr_list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attr_buf.data());
  if (!InitializeProcThreadAttributeList(attr_list, 1, 0, &attr_size) ||
      !UpdateProcThreadAttribute(attr_list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inheritable,
                                 inherit_count * sizeof(HANDLE), nullptr, nullptr)) {
    return Diagnostic::make(Status::InternalError, "plugin.spawn_failed",
                            "Failed to initialize handle list for isolated plugin worker");
  }
  si.lpAttributeList = attr_list;

  PROCESS_INFORMATION pi{};
  std::wstring cmd = L"\"" + worker_path.value() + L"\"";
  const BOOL spawned =
      CreateProcessW(worker_path.value().c_str(), cmd.data(), nullptr, nullptr, TRUE,
                     CREATE_SUSPENDED | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr,
                     nullptr, &si.StartupInfo, &pi);
  DeleteProcThreadAttributeList(attr_list);
  if (!spawned) {
    return Diagnostic::make(Status::InternalError, "plugin.spawn_failed",
                            "Failed to spawn isolated plugin worker process");
  }
  ScopedHandle proc(pi.hProcess);
  ScopedHandle thread(pi.hThread);

  if (!AssignProcessToJobObject(job.get(), proc.get())) {
    TerminateProcess(proc.get(), 1);
    WaitForSingleObject(proc.get(), 1000);
    return Diagnostic::make(Status::InternalError, "plugin.job_failed",
                            "Failed to assign isolated plugin worker to Job Object");
  }

  in_read.reset();
  out_write.reset();
  nul_err.reset();

  if (ResumeThread(thread.get()) == static_cast<DWORD>(-1)) {
    TerminateJobObject(job.get(), 1);
    WaitForSingleObject(proc.get(), 1000);
    return Diagnostic::make(Status::InternalError, "plugin.spawn_failed",
                            "Failed to resume isolated plugin worker thread");
  }
  thread.reset();

  const uint32_t wait_secs = timeout_seconds > 0 ? timeout_seconds : 5U;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(wait_secs);

  // Run the pipe write off-thread so a stalled child cannot block past `deadline`
  // when `request` exceeds the anonymous pipe buffer.
  std::atomic<bool> write_done{false};
  std::thread writer([handle = in_write.get(), &request, &write_done]() {
    (void)write_pipe_all(handle, request);
    write_done.store(true, std::memory_order_release);
  });

  WorkerRunOutcome outcome;
  while (!write_done.load(std::memory_order_acquire)) {
    if (std::chrono::steady_clock::now() >= deadline) {
      outcome.timed_out = true;
      TerminateJobObject(job.get(), 1);
      break;
    }
    Sleep(2);
  }
  writer.join();
  in_write.reset();
  if (outcome.timed_out) {
    WaitForSingleObject(proc.get(), 1000);
    return outcome;
  }
  while (true) {
    if (std::chrono::steady_clock::now() >= deadline) {
      outcome.timed_out = true;
      break;
    }
    DWORD avail = 0;
    if (!PeekNamedPipe(out_read.get(), nullptr, 0, nullptr, &avail, nullptr)) {
      const DWORD err = GetLastError();
      if (err == ERROR_BROKEN_PIPE) {
        break;
      }
      break;
    }
    if (avail == 0) {
      Sleep(2);
      continue;
    }
    char chunk[4096];
    const DWORD to_read = avail > sizeof(chunk) ? static_cast<DWORD>(sizeof(chunk)) : avail;
    DWORD got = 0;
    if (!ReadFile(out_read.get(), chunk, to_read, &got, nullptr) || got == 0) {
      break;
    }
    if (outcome.response.size() + static_cast<size_t>(got) > kMaxWorkerFrameBytes) {
      outcome.output_limit_exceeded = true;
      break;
    }
    outcome.response.insert(outcome.response.end(), chunk, chunk + got);
  }
  out_read.reset();

  if (outcome.timed_out || outcome.output_limit_exceeded) {
    TerminateJobObject(job.get(), 1);
    WaitForSingleObject(proc.get(), 1000);
    return outcome;
  }

  const auto now = std::chrono::steady_clock::now();
  const auto raw_remaining =
      now >= deadline
          ? 0LL
          : std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();
  const DWORD remaining_ms =
      raw_remaining > static_cast<long long>(std::numeric_limits<DWORD>::max())
          ? std::numeric_limits<DWORD>::max()
          : static_cast<DWORD>(raw_remaining);
  const DWORD wait_rc = WaitForSingleObject(proc.get(), remaining_ms);
  if (wait_rc == WAIT_TIMEOUT) {
    TerminateJobObject(job.get(), 1);
    WaitForSingleObject(proc.get(), 1000);
    outcome.timed_out = true;
    return outcome;
  }

  GetExitCodeProcess(proc.get(), &outcome.exit_code);
  return outcome;
}

bool is_crash_exit(DWORD exit_code) noexcept {
  if (exit_code == 0U || exit_code == 2U || exit_code == 3U || exit_code == kStatusDllNotFound) {
    return false;
  }
  return true;
}

Diagnostic parse_error_frame(std::span<const char> payload) {
  size_t pos = 0;
  int32_t st_val = 0;
  std::string code;
  std::string message;
  if (!read_buf_exact(payload, pos, &st_val, sizeof(st_val)) ||
      !read_buf_string(payload, pos, code) || !read_buf_string(payload, pos, message)) {
    return Diagnostic::make(Status::InternalError, "plugin.ipc_error",
                            "Failed to read error diagnostic from plugin worker");
  }
  const Status status = (st_val >= static_cast<int32_t>(Status::Success) &&
                         st_val <= static_cast<int32_t>(Status::InternalError))
                            ? static_cast<Status>(st_val)
                            : Status::InternalError;
  return Diagnostic::make(status, code, message);
}

}  // namespace

Result<PluginManifest> PluginHost::inspect_manifest_isolated(const std::string& library_path,
                                                             uint32_t timeout_seconds,
                                                             size_t max_memory_bytes) {
  std::vector<char> req;
  const uint8_t op = 1;
  append_bytes(req, &op, 1);
  append_string(req, library_path);

  auto run = run_worker_process(req, timeout_seconds > 0 ? timeout_seconds : 3U, max_memory_bytes);
  if (!run) {
    return run.diagnostic();
  }
  if (run.value().timed_out) {
    return Diagnostic::make(Status::ResourceLimit, "plugin.timeout",
                            "Plugin manifest inspection exceeded timeout");
  }
  if (run.value().output_limit_exceeded) {
    return Diagnostic::make(Status::InternalError, "plugin.ipc_error",
                            "Plugin worker exceeded maximum response size during inspection");
  }
  const auto& resp = run.value().response;
  if (resp.empty()) {
    if (is_crash_exit(run.value().exit_code)) {
      return Diagnostic::make(Status::InternalError, "plugin.crashed",
                              "Plugin worker crashed during manifest inspection (exit " +
                                  std::to_string(run.value().exit_code) + ")");
    }
    return Diagnostic::make(Status::InternalError, "plugin.ipc_error",
                            "Plugin worker exited without returning a manifest response");
  }

  const uint8_t tag = static_cast<uint8_t>(resp[0]);
  const std::span<const char> payload(resp.data() + 1, resp.size() - 1);
  if (tag == 1) {
    return parse_error_frame(payload);
  }
  if (tag != 0) {
    return Diagnostic::make(Status::InternalError, "plugin.ipc_error",
                            "Plugin worker returned an unknown response tag");
  }

  size_t pos = 0;
  PluginManifest m;
  if (!read_buf_string(payload, pos, m.id) || !read_buf_string(payload, pos, m.name) ||
      !read_buf_string(payload, pos, m.version) || !read_buf_string(payload, pos, m.author) ||
      !read_buf_string(payload, pos, m.description) ||
      !read_buf_exact(payload, pos, &m.abi_version_major, sizeof(m.abi_version_major)) ||
      !read_buf_exact(payload, pos, &m.abi_version_minor, sizeof(m.abi_version_minor)) ||
      !read_buf_exact(payload, pos, &m.requested_capabilities, sizeof(m.requested_capabilities))) {
    return Diagnostic::make(Status::InternalError, "plugin.ipc_error",
                            "Failed to read complete manifest from plugin worker");
  }
  return m;
}

Result<PluginExecutionResult> PluginHost::execute_isolated(const std::string& library_path,
                                                           const std::string& input_json,
                                                           uint64_t granted_capabilities,
                                                           uint32_t timeout_seconds,
                                                           size_t max_memory_bytes) {
  std::vector<char> req;
  const uint8_t op = 2;
  append_bytes(req, &op, 1);
  append_string(req, library_path);
  append_bytes(req, &granted_capabilities, sizeof(granted_capabilities));
  append_string(req, input_json);

  const uint32_t wait_secs = timeout_seconds > 0 ? timeout_seconds : 5U;
  auto run = run_worker_process(req, wait_secs, max_memory_bytes);
  if (!run) {
    return run.diagnostic();
  }
  if (run.value().timed_out) {
    PluginExecutionResult res;
    res.timed_out = true;
    res.success = false;
    res.error_code = "plugin.timeout";
    res.error_message =
        "Plugin worker exceeded execution timeout (" + std::to_string(wait_secs) + " seconds)";
    return res;
  }
  if (run.value().output_limit_exceeded) {
    PluginExecutionResult res;
    res.success = false;
    res.error_code = "plugin.output_limit_exceeded";
    res.error_message = "Plugin worker exceeded maximum output size limit (1 MiB)";
    return res;
  }

  const auto& resp = run.value().response;
  if (resp.empty()) {
    PluginExecutionResult res;
    res.success = false;
    res.exit_code = static_cast<int>(run.value().exit_code);
    if (is_crash_exit(run.value().exit_code)) {
      res.crashed = true;
      res.error_code = "plugin.crashed";
      res.error_message =
          "Plugin worker crashed (exit " + std::to_string(run.value().exit_code) + ")";
    } else if (run.value().exit_code == 3U) {
      res.error_code = "plugin.ipc_error";
      res.error_message = "Plugin worker failed to write its response frame";
    } else {
      res.error_code = "plugin.worker_failed";
      res.error_message = "Plugin worker exited without writing a response";
    }
    return res;
  }

  const uint8_t tag = static_cast<uint8_t>(resp[0]);
  const std::span<const char> payload(resp.data() + 1, resp.size() - 1);
  if (tag == 1) {
    return parse_error_frame(payload);
  }
  if (tag != 0) {
    PluginExecutionResult res;
    res.success = false;
    res.error_code = "plugin.ipc_error";
    res.error_message = "Plugin worker returned an unknown response tag";
    return res;
  }
  return parse_worker_response(0, payload, timeout_seconds);
}

Result<PluginExecutionResult> PluginHost::parse_worker_response(int wstatus,
                                                                std::span<const char> response_acc,
                                                                uint32_t timeout_seconds) {
  (void)timeout_seconds;
  PluginExecutionResult res;
  if (wstatus != 0 || response_acc.size() < sizeof(int)) {
    res.success = false;
    res.exit_code = wstatus;
    res.error_code = "plugin.worker_failed";
    res.error_message = "Plugin worker exited with non-zero code";
    return res;
  }

  int exec_rc = 0;
  std::memcpy(&exec_rc, response_acc.data(), sizeof(exec_rc));
  res.exit_code = exec_rc;

  if (exec_rc == 0) {
    if (response_acc.size() < sizeof(int) + sizeof(uint32_t)) {
      res.success = false;
      res.error_code = "plugin.ipc_error";
      res.error_message = "Plugin worker response header was truncated";
      return res;
    }

    uint32_t out_len = 0;
    std::memcpy(&out_len, response_acc.data() + sizeof(int), sizeof(out_len));
    const size_t payload_len = response_acc.size() - sizeof(int) - sizeof(uint32_t);
    if (payload_len != static_cast<size_t>(out_len)) {
      res.success = false;
      res.error_code = "plugin.ipc_error";
      res.error_message = "Plugin worker response payload length mismatch (expected " +
                          std::to_string(out_len) + " bytes, received " +
                          std::to_string(payload_len) + " bytes)";
      return res;
    }

    res.success = true;
    res.output_json.assign(response_acc.data() + sizeof(int) + sizeof(uint32_t), out_len);
  } else {
    res.success = false;
    res.error_code = "plugin.execution_failed";
    res.error_message = "Plugin execute() returned non-zero code";
  }
  return res;
}

}  // namespace donkey

#else

#include <dlfcn.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace donkey {
namespace {

constexpr size_t kMaxPluginOutputBytes = 1024 * 1024;  // 1 MiB hard ceiling

bool write_all(int fd, const void* data, size_t size) {
  const char* ptr = static_cast<const char*>(data);
  size_t remaining = size;
  while (remaining > 0) {
    ssize_t n = write(fd, ptr, remaining);
    if (n > 0) {
      ptr += n;
      remaining -= static_cast<size_t>(n);
    } else if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      return false;
    } else {
      return false;
    }
  }
  return true;
}

bool write_string(int fd, const std::string& s) {
  const uint32_t len = static_cast<uint32_t>(s.size());
  return write_all(fd, &len, sizeof(len)) && (len == 0 || write_all(fd, s.data(), len));
}

bool read_exact(int fd, void* dest, size_t size,
                const std::chrono::steady_clock::time_point& deadline) {
  size_t offset = 0;
  char* ptr = static_cast<char*>(dest);
  while (offset < size) {
    auto now = std::chrono::steady_clock::now();
    if (now >= deadline) {
      return false;
    }
    int remaining_ms = static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
    if (remaining_ms <= 0) return false;

    struct pollfd pfd{};
    pfd.fd = fd;
    pfd.events = POLLIN | POLLHUP;

    int poll_rc = poll(&pfd, 1, remaining_ms);
    if (poll_rc <= 0) {
      if (poll_rc < 0 && errno == EINTR) continue;
      return false;
    }

    ssize_t bytes_read = read(fd, ptr + offset, size - offset);
    if (bytes_read > 0) {
      offset += static_cast<size_t>(bytes_read);
    } else if (bytes_read == 0) {
      return false;  // Unexpected EOF
    } else {
      if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
      return false;
    }
  }
  return true;
}

bool read_string(int fd, std::string& out, const std::chrono::steady_clock::time_point& deadline) {
  uint32_t len = 0;
  if (!read_exact(fd, &len, sizeof(len), deadline)) {
    return false;
  }
  if (len > kMaxPluginOutputBytes) {
    return false;
  }
  out.resize(len);
  if (len == 0) return true;
  return read_exact(fd, out.data(), len, deadline);
}

bool reap_child_bounded(pid_t pid, const std::chrono::steady_clock::time_point& deadline,
                        int* out_status) {
  while (true) {
    int wstatus = 0;
    pid_t res = waitpid(pid, &wstatus, WNOHANG);
    if (res == pid) {
      if (out_status != nullptr) {
        *out_status = wstatus;
      }
      return true;
    }
    if (res < 0) {
      if (errno == ECHILD) {
        return true;
      }
      if (errno == EINTR) {
        continue;
      }
      return false;
    }

    if (std::chrono::steady_clock::now() >= deadline) {
      kill(pid, SIGKILL);
      waitpid(pid, out_status, 0);
      return false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
}

}  // namespace

Result<PluginManifest> PluginHost::inspect_manifest_isolated(const std::string& library_path,
                                                             uint32_t timeout_seconds,
                                                             size_t max_memory_bytes) {
  int pipe_fds[2];
  if (pipe(pipe_fds) != 0) {
    return Diagnostic::make(Status::InternalError, "plugin.pipe_failed",
                            "Failed to allocate pipe for isolated manifest inspection");
  }

  pid_t pid = fork();
  if (pid < 0) {
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    return Diagnostic::make(Status::InternalError, "plugin.fork_failed",
                            "Failed to fork isolated worker for manifest inspection");
  }

  if (pid == 0) {
    // Isolated child worker process
    close(pipe_fds[0]);

    if (timeout_seconds > 0) {
      struct rlimit rl_cpu{};
      rl_cpu.rlim_cur = timeout_seconds;
      rl_cpu.rlim_max = timeout_seconds + 1;
      setrlimit(RLIMIT_CPU, &rl_cpu);
    }

#ifdef RLIMIT_AS
    if (max_memory_bytes > 0) {
      struct rlimit rl_as{};
      rl_as.rlim_cur = max_memory_bytes;
      rl_as.rlim_max = max_memory_bytes;
      setrlimit(RLIMIT_AS, &rl_as);
    }
#endif

    auto manifest_res = inspect_manifest(library_path);
    const int fd = pipe_fds[1];
    if (!manifest_res) {
      const uint8_t status_byte = 1;  // Error
      const int st = static_cast<int>(manifest_res.diagnostic().status);
      const bool ok = write_all(fd, &status_byte, 1) && write_all(fd, &st, sizeof(st)) &&
                      write_string(fd, manifest_res.diagnostic().code) &&
                      write_string(fd, manifest_res.diagnostic().message);
      close(fd);
      _exit(ok ? 1 : 3);
    }

    // A short write leaves an incomplete frame; the parent's checked reads
    // then report a protocol error instead of partial fields.
    const uint8_t status_byte = 0;  // Success
    const auto& m = manifest_res.value();
    const bool ok = write_all(fd, &status_byte, 1) && write_string(fd, m.id) &&
                    write_string(fd, m.name) && write_string(fd, m.version) &&
                    write_string(fd, m.author) && write_string(fd, m.description) &&
                    write_all(fd, &m.abi_version_major, sizeof(m.abi_version_major)) &&
                    write_all(fd, &m.abi_version_minor, sizeof(m.abi_version_minor)) &&
                    write_all(fd, &m.requested_capabilities, sizeof(m.requested_capabilities));
    close(fd);
    _exit(ok ? 0 : 3);
  }

  // Parent supervisor process
  close(pipe_fds[1]);

  int flags = fcntl(pipe_fds[0], F_GETFL, 0);
  if (flags >= 0) {
    fcntl(pipe_fds[0], F_SETFL, flags | O_NONBLOCK);
  }

  const auto deadline = std::chrono::steady_clock::now() +
                        std::chrono::seconds(timeout_seconds > 0 ? timeout_seconds : 3);

  uint8_t status_byte = 0xFF;
  bool read_ok = read_exact(pipe_fds[0], &status_byte, 1, deadline);

  if (!read_ok) {
    kill(pid, SIGKILL);
    int status = 0;
    waitpid(pid, &status, 0);
    close(pipe_fds[0]);
    if (WIFSIGNALED(status)) {
      return Diagnostic::make(Status::InternalError, "plugin.crashed",
                              "Plugin worker crashed during manifest inspection");
    }
    return Diagnostic::make(Status::ResourceLimit, "plugin.timeout",
                            "Plugin manifest inspection exceeded timeout");
  }

  if (status_byte == 1) {
    // Child reported an inspection error
    int st_val = 0;
    std::string err_code, err_msg;
    if (!read_exact(pipe_fds[0], &st_val, sizeof(st_val), deadline) ||
        !read_string(pipe_fds[0], err_code, deadline) ||
        !read_string(pipe_fds[0], err_msg, deadline)) {
      kill(pid, SIGKILL);
      close(pipe_fds[0]);
      int status = 0;
      waitpid(pid, &status, 0);
      return Diagnostic::make(Status::InternalError, "plugin.ipc_error",
                              "Failed to read error diagnostic from plugin worker");
    }
    close(pipe_fds[0]);
    int status = 0;
    if (!reap_child_bounded(pid, deadline, &status)) {
      return Diagnostic::make(Status::ResourceLimit, "plugin.timeout",
                              "Plugin worker exceeded timeout while exiting");
    }
    return Diagnostic::make(static_cast<Status>(st_val), err_code, err_msg);
  }

  // Child reported success
  PluginManifest m;
  if (!read_string(pipe_fds[0], m.id, deadline) || !read_string(pipe_fds[0], m.name, deadline) ||
      !read_string(pipe_fds[0], m.version, deadline) ||
      !read_string(pipe_fds[0], m.author, deadline) ||
      !read_string(pipe_fds[0], m.description, deadline) ||
      !read_exact(pipe_fds[0], &m.abi_version_major, sizeof(m.abi_version_major), deadline) ||
      !read_exact(pipe_fds[0], &m.abi_version_minor, sizeof(m.abi_version_minor), deadline) ||
      !read_exact(pipe_fds[0], &m.requested_capabilities, sizeof(m.requested_capabilities),
                  deadline)) {
    kill(pid, SIGKILL);
    close(pipe_fds[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    return Diagnostic::make(Status::InternalError, "plugin.ipc_error",
                            "Failed to read complete manifest from plugin worker");
  }

  close(pipe_fds[0]);
  int status = 0;
  if (!reap_child_bounded(pid, deadline, &status)) {
    return Diagnostic::make(Status::ResourceLimit, "plugin.timeout",
                            "Plugin worker exceeded timeout while exiting");
  }

  return m;
}

Result<PluginExecutionResult> PluginHost::execute_isolated(const std::string& library_path,
                                                           const std::string& input_json,
                                                           uint64_t granted_capabilities,
                                                           uint32_t timeout_seconds,
                                                           size_t max_memory_bytes) {
  int pipe_fds[2];
  if (pipe(pipe_fds) != 0) {
    return Diagnostic::make(Status::InternalError, "plugin.pipe_failed",
                            "Failed to allocate pipe for isolated worker");
  }

  // Security boundary: fork worker before loading library
  pid_t pid = fork();
  if (pid < 0) {
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    return Diagnostic::make(Status::InternalError, "plugin.fork_failed",
                            "Failed to fork isolated plugin worker");
  }

  if (pid == 0) {
    // Child process: untrusted execution domain
    close(pipe_fds[0]);

    if (timeout_seconds > 0) {
      struct rlimit rl_cpu{};
      rl_cpu.rlim_cur = timeout_seconds;
      rl_cpu.rlim_max = timeout_seconds + 1;
      setrlimit(RLIMIT_CPU, &rl_cpu);
    }

#ifdef RLIMIT_AS
    if (max_memory_bytes > 0) {
      struct rlimit rl_as{};
      rl_as.rlim_cur = max_memory_bytes;
      rl_as.rlim_max = max_memory_bytes;
      setrlimit(RLIMIT_AS, &rl_as);
    }
#endif

    void* handle = dlopen(library_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
      close(pipe_fds[1]);
      _exit(1);
    }

    void* sym = dlsym(handle, DONKEY_PLUGIN_ENTRY_SYMBOL);
    if (!sym) {
      dlclose(handle);
      close(pipe_fds[1]);
      _exit(2);
    }

    auto entry_fn = reinterpret_cast<DonkeyPluginEntryFn>(sym);
    const DonkeyPluginDescriptor* desc = entry_fn();
    if (!desc || desc->struct_size != sizeof(DonkeyPluginDescriptor) ||
        desc->abi_version_major != DONKEY_PLUGIN_ABI_VERSION_MAJOR) {
      dlclose(handle);
      close(pipe_fds[1]);
      _exit(3);
    }

    if ((desc->requested_capabilities & ~granted_capabilities) != 0) {
      dlclose(handle);
      close(pipe_fds[1]);
      _exit(5);
    }

    if (desc->init) {
      int init_rc = desc->init();
      if (init_rc != 0) {
        dlclose(handle);
        close(pipe_fds[1]);
        _exit(4);
      }
    }

    std::vector<char> out_buf(65536, 0);
    int exec_rc = 0;
    if (desc->execute) {
      exec_rc = desc->execute(input_json.c_str(), out_buf.data(), out_buf.size());
    }

    if (desc->shutdown) {
      desc->shutdown();
    }

    dlclose(handle);

    // Finding 5: Bounded length check on output buffer without trusting null termination
    const void* null_pos = std::memchr(out_buf.data(), '\0', out_buf.size());
    uint32_t out_len =
        null_pos ? static_cast<uint32_t>(static_cast<const char*>(null_pos) - out_buf.data())
                 : static_cast<uint32_t>(out_buf.size());

    // Write execution code (int) and length-prefixed output string
    bool write_ok = write_all(pipe_fds[1], &exec_rc, sizeof(exec_rc)) &&
                    write_all(pipe_fds[1], &out_len, sizeof(out_len));
    if (write_ok && out_len > 0) {
      write_ok = write_all(pipe_fds[1], out_buf.data(), out_len);
    }

    close(pipe_fds[1]);
    _exit(write_ok ? 0 : 1);
  }

  // Parent supervisor process
  close(pipe_fds[1]);

  // Finding 3: Non-blocking IPC with single monotonic deadline
  int flags = fcntl(pipe_fds[0], F_GETFL, 0);
  if (flags >= 0) {
    fcntl(pipe_fds[0], F_SETFL, flags | O_NONBLOCK);
  }

  const auto deadline = std::chrono::steady_clock::now() +
                        std::chrono::seconds(timeout_seconds > 0 ? timeout_seconds : 5);

  std::vector<char> response_acc;
  bool timed_out = false;
  bool output_limit_exceeded = false;

  while (true) {
    auto now = std::chrono::steady_clock::now();
    if (now >= deadline) {
      timed_out = true;
      break;
    }
    int remaining_ms = static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
    if (remaining_ms <= 0) {
      timed_out = true;
      break;
    }

    struct pollfd pfd{};
    pfd.fd = pipe_fds[0];
    pfd.events = POLLIN | POLLHUP;

    int poll_rc = poll(&pfd, 1, remaining_ms);
    if (poll_rc == 0) {
      timed_out = true;
      break;
    }
    if (poll_rc < 0) {
      if (errno == EINTR) continue;
      break;
    }

    char chunk[4096];
    ssize_t bytes_read = read(pipe_fds[0], chunk, sizeof(chunk));
    if (bytes_read > 0) {
      if (response_acc.size() + static_cast<size_t>(bytes_read) > kMaxPluginOutputBytes) {
        output_limit_exceeded = true;
        break;
      }
      response_acc.insert(response_acc.end(), chunk, chunk + bytes_read);
    } else if (bytes_read == 0) {
      // EOF - child worker closed pipe
      break;
    } else {
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        continue;
      }
      break;
    }
  }

  if (timed_out || output_limit_exceeded) {
    kill(pid, SIGKILL);
    int status = 0;
    waitpid(pid, &status, 0);
    close(pipe_fds[0]);

    PluginExecutionResult res;
    res.success = false;
    if (output_limit_exceeded) {
      res.error_code = "plugin.output_limit_exceeded";
      res.error_message = "Plugin worker exceeded maximum output size limit (1 MiB)";
    } else {
      res.timed_out = true;
      res.error_code = "plugin.timeout";
      res.error_message = "Plugin worker exceeded execution timeout (" +
                          std::to_string(timeout_seconds) + " seconds)";
    }
    return res;
  }

  close(pipe_fds[0]);

  int wstatus = 0;
  bool reaped = reap_child_bounded(pid, deadline, &wstatus);

  if (!reaped) {
    PluginExecutionResult res;
    res.timed_out = true;
    res.success = false;
    res.error_code = "plugin.timeout";
    res.error_message = "Plugin worker exceeded execution timeout (" +
                        std::to_string(timeout_seconds) + " seconds)";
    return res;
  }

  return parse_worker_response(wstatus, response_acc, timeout_seconds);
}

Result<PluginExecutionResult> PluginHost::parse_worker_response(int wstatus,
                                                                std::span<const char> response_acc,
                                                                uint32_t timeout_seconds) {
  (void)timeout_seconds;
  PluginExecutionResult res;
  if (WIFSIGNALED(wstatus)) {
    int sig = WTERMSIG(wstatus);
    res.crashed = true;
    res.termination_signal = sig;
    res.success = false;
    if (sig == SIGXCPU) {
      res.timed_out = true;
      res.error_code = "plugin.timeout";
      res.error_message = "Plugin worker exceeded CPU time limit";
    } else {
      res.error_code = "plugin.crashed";
      res.error_message = "Plugin worker terminated due to signal " + std::to_string(sig);
    }
    return res;
  }

  if (WIFEXITED(wstatus)) {
    int exit_code = WEXITSTATUS(wstatus);
    if (exit_code == 3) {
      return Diagnostic::make(Status::InvalidInput, "plugin.abi_version_mismatch",
                              "Plugin ABI version mismatch or invalid descriptor");
    }
    if (exit_code == 5) {
      return Diagnostic::make(Status::PermissionDenied, "plugin.capability_denied",
                              "Plugin requested capabilities that have not been granted by user");
    }
    if (exit_code == 1) {
      return Diagnostic::make(Status::InvalidInput, "plugin.load_failed",
                              "Failed to dlopen plugin in isolated worker");
    }
    if (exit_code == 2) {
      return Diagnostic::make(Status::InvalidInput, "plugin.missing_entry",
                              "Plugin does not export donkey_plugin_entry symbol");
    }
    if (exit_code == 4) {
      return Diagnostic::make(Status::InvalidInput, "plugin.init_failed",
                              "Plugin initialization function returned non-zero code");
    }

    if (exit_code != 0 || response_acc.size() < sizeof(int)) {
      res.success = false;
      res.exit_code = exit_code;
      res.error_code = "plugin.worker_failed";
      res.error_message = "Plugin worker exited with non-zero code " + std::to_string(exit_code);
      return res;
    }

    int exec_rc = 0;
    std::memcpy(&exec_rc, response_acc.data(), sizeof(exec_rc));

    res.exit_code = exec_rc;
    if (exec_rc == 0) {
      if (response_acc.size() < sizeof(int) + sizeof(uint32_t)) {
        res.success = false;
        res.error_code = "plugin.ipc_error";
        res.error_message = "Plugin worker response header was truncated";
        return res;
      }

      uint32_t out_len = 0;
      std::memcpy(&out_len, response_acc.data() + sizeof(int), sizeof(out_len));
      const size_t payload_len = response_acc.size() - sizeof(int) - sizeof(uint32_t);
      if (payload_len != static_cast<size_t>(out_len)) {
        res.success = false;
        res.error_code = "plugin.ipc_error";
        res.error_message = "Plugin worker response payload length mismatch (expected " +
                            std::to_string(out_len) + " bytes, received " +
                            std::to_string(payload_len) + " bytes)";
        return res;
      }

      res.success = true;
      res.output_json.assign(response_acc.data() + sizeof(int) + sizeof(uint32_t), out_len);
    } else {
      res.success = false;
      res.error_code = "plugin.execution_failed";
      res.error_message = "Plugin execute() returned code " + std::to_string(exec_rc);
    }
    return res;
  }

  res.success = false;
  res.error_code = "plugin.abnormal_exit";
  res.error_message = "Plugin worker exited abnormally";
  return res;
}

}  // namespace donkey

#endif
