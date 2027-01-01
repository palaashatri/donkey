// Windows out-of-process plugin worker (#269 / M9).
//
// Reads one length-prefixed request from stdin (inspect manifest or execute
// plugin), loads the untrusted DLL in this isolated child process (supervised
// by a Job Object with memory, active-process and wall-clock limits), and
// writes one length-prefixed framed response to stdout.

#if !defined(_WIN32)
int main() {
  return 1;
}
#else

#define WIN32_LEAN_AND_MEAN
#include <fcntl.h>
#include <io.h>
#include <windows.h>

#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "donkey/plugin/plugin.h"
#include "donkey/plugin/plugin_abi.h"

namespace {

constexpr uint32_t kMaxPathBytes = 32U * 1024U;
constexpr uint32_t kMaxInputBytes = 16U * 1024U * 1024U;
constexpr size_t kExecuteOutputBytes = 65536U;
constexpr DWORD kCrashExitCode = 0xC0000005U;

LONG WINAPI crash_exception_filter(EXCEPTION_POINTERS*) {
  TerminateProcess(GetCurrentProcess(), kCrashExitCode);
  return EXCEPTION_EXECUTE_HANDLER;
}

void crash_signal_handler(int) {
  TerminateProcess(GetCurrentProcess(), kCrashExitCode);
}

bool read_exact(HANDLE handle, void* dest, size_t size) {
  char* ptr = static_cast<char*>(dest);
  size_t done = 0;
  while (done < size) {
    const size_t chunk = size - done > 65536U ? 65536U : (size - done);
    DWORD got = 0;
    if (!ReadFile(handle, ptr + done, static_cast<DWORD>(chunk), &got, nullptr) || got == 0) {
      return false;
    }
    done += static_cast<size_t>(got);
  }
  return true;
}

bool write_exact(HANDLE handle, const void* src, size_t size) {
  const char* ptr = static_cast<const char*>(src);
  size_t done = 0;
  while (done < size) {
    const size_t chunk = size - done > 65536U ? 65536U : (size - done);
    DWORD written = 0;
    if (!WriteFile(handle, ptr + done, static_cast<DWORD>(chunk), &written, nullptr) ||
        written == 0) {
      return false;
    }
    done += static_cast<size_t>(written);
  }
  return true;
}

bool read_string(HANDLE handle, std::string& out, uint32_t max_bytes) {
  uint32_t len = 0;
  if (!read_exact(handle, &len, sizeof(len)) || len > max_bytes) {
    return false;
  }
  out.resize(len);
  return len == 0 || read_exact(handle, out.data(), len);
}

bool write_string(HANDLE handle, const std::string& value) {
  const uint32_t len = static_cast<uint32_t>(value.size());
  return write_exact(handle, &len, sizeof(len)) &&
         (len == 0 || write_exact(handle, value.data(), len));
}

bool write_error(HANDLE out, donkey::Status status, const std::string& code,
                 const std::string& message) {
  const uint8_t tag = 1;
  const int32_t st = static_cast<int32_t>(status);
  return write_exact(out, &tag, 1) && write_exact(out, &st, sizeof(st)) &&
         write_string(out, code) && write_string(out, message);
}

int handle_inspect(HANDLE out, const std::string& path) {
  auto manifest_res = donkey::PluginHost::inspect_manifest(path);
  if (!manifest_res) {
    return write_error(out, manifest_res.diagnostic().status, manifest_res.diagnostic().code,
                       manifest_res.diagnostic().message)
               ? 0
               : 3;
  }
  const uint8_t tag = 0;
  const auto& m = manifest_res.value();
  const bool ok = write_exact(out, &tag, 1) && write_string(out, m.id) &&
                  write_string(out, m.name) && write_string(out, m.version) &&
                  write_string(out, m.author) && write_string(out, m.description) &&
                  write_exact(out, &m.abi_version_major, sizeof(m.abi_version_major)) &&
                  write_exact(out, &m.abi_version_minor, sizeof(m.abi_version_minor)) &&
                  write_exact(out, &m.requested_capabilities, sizeof(m.requested_capabilities));
  return ok ? 0 : 3;
}

int handle_execute(HANDLE out, const std::string& path, uint64_t granted_caps,
                   const std::string& input_json) {
  HMODULE handle = nullptr;
  const int wide_len =
      MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, nullptr, 0);
  if (wide_len > 0) {
    std::wstring wide_path(static_cast<std::size_t>(wide_len), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, wide_path.data(),
                            wide_len) == wide_len) {
      handle = LoadLibraryW(wide_path.c_str());
    }
  }
  if (!handle) {
    return write_error(out, donkey::Status::InvalidInput, "plugin.load_failed",
                       "Failed to load plugin DLL in isolated worker")
               ? 0
               : 3;
  }

  FARPROC sym = GetProcAddress(handle, DONKEY_PLUGIN_ENTRY_SYMBOL);
  if (!sym) {
    FreeLibrary(handle);
    return write_error(out, donkey::Status::InvalidInput, "plugin.missing_entry",
                       "Plugin does not export donkey_plugin_entry symbol")
               ? 0
               : 3;
  }

  DonkeyPluginEntryFn entry_fn = nullptr;
  std::memcpy(&entry_fn, &sym, sizeof(entry_fn));
  const DonkeyPluginDescriptor* desc = entry_fn();
  if (!desc || desc->struct_size != sizeof(DonkeyPluginDescriptor) ||
      desc->abi_version_major != DONKEY_PLUGIN_ABI_VERSION_MAJOR) {
    FreeLibrary(handle);
    return write_error(out, donkey::Status::InvalidInput, "plugin.abi_version_mismatch",
                       "Plugin ABI version mismatch or invalid descriptor")
               ? 0
               : 3;
  }

  if ((desc->requested_capabilities & ~granted_caps) != 0) {
    FreeLibrary(handle);
    return write_error(out, donkey::Status::PermissionDenied, "plugin.capability_denied",
                       "Plugin requested capabilities that have not been granted by user")
               ? 0
               : 3;
  }

  if (desc->init) {
    const int init_rc = desc->init();
    if (init_rc != 0) {
      FreeLibrary(handle);
      return write_error(out, donkey::Status::InvalidInput, "plugin.init_failed",
                         "Plugin initialization function returned non-zero code")
                 ? 0
                 : 3;
    }
  }

  std::vector<char> out_buf(kExecuteOutputBytes, 0);
  int exec_rc = 0;
  if (desc->execute) {
    exec_rc = desc->execute(input_json.c_str(), out_buf.data(), out_buf.size());
  }

  if (desc->shutdown) {
    desc->shutdown();
  }
  FreeLibrary(handle);

  const void* null_pos = std::memchr(out_buf.data(), '\0', out_buf.size());
  const uint32_t out_len =
      null_pos ? static_cast<uint32_t>(static_cast<const char*>(null_pos) - out_buf.data())
               : static_cast<uint32_t>(out_buf.size());

  const uint8_t tag = 0;
  bool ok = write_exact(out, &tag, 1) && write_exact(out, &exec_rc, sizeof(exec_rc)) &&
            write_exact(out, &out_len, sizeof(out_len));
  if (ok && out_len > 0) {
    ok = write_exact(out, out_buf.data(), out_len);
  }
  return ok ? 0 : 3;
}

}  // namespace

int main() {
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
  SetUnhandledExceptionFilter(crash_exception_filter);
  std::signal(SIGSEGV, crash_signal_handler);
  std::signal(SIGABRT, crash_signal_handler);
  std::signal(SIGFPE, crash_signal_handler);
  std::signal(SIGILL, crash_signal_handler);

  _setmode(_fileno(stdin), _O_BINARY);
  _setmode(_fileno(stdout), _O_BINARY);

  HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
  HANDLE raw_out = GetStdHandle(STD_OUTPUT_HANDLE);
  if (in == nullptr || in == INVALID_HANDLE_VALUE || raw_out == nullptr ||
      raw_out == INVALID_HANDLE_VALUE) {
    return 2;
  }
  // Keep the IPC pipe off stdout so untrusted plugin output cannot corrupt frames.
  HANDLE out = nullptr;
  if (!DuplicateHandle(GetCurrentProcess(), raw_out, GetCurrentProcess(), &out, 0, FALSE,
                       DUPLICATE_SAME_ACCESS)) {
    return 2;
  }
  HANDLE nul_out = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (nul_out != INVALID_HANDLE_VALUE) {
    SetStdHandle(STD_OUTPUT_HANDLE, nul_out);
    int nul_fd = _open_osfhandle(reinterpret_cast<intptr_t>(nul_out), _O_WRONLY);
    if (nul_fd >= 0) {
      _dup2(nul_fd, _fileno(stdout));
      _close(nul_fd);
    } else {
      CloseHandle(nul_out);
    }
  }

  uint8_t op = 0;
  std::string path;
  if (!read_exact(in, &op, 1) || !read_string(in, path, kMaxPathBytes)) {
    return 2;
  }

  if (op == 1) {
    return handle_inspect(out, path);
  }
  if (op == 2) {
    uint64_t granted_caps = 0;
    std::string input_json;
    if (!read_exact(in, &granted_caps, sizeof(granted_caps)) ||
        !read_string(in, input_json, kMaxInputBytes)) {
      return 2;
    }
    return handle_execute(out, path, granted_caps, input_json);
  }
  return 2;
}

#endif
