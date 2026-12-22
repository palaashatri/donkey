// Native macOS debugger: Mach task ports plus BSD ptrace, for x86-64 and
// AArch64.
//
// Model, mirroring native_linux.cpp: the debugger owns a waitpid event loop
// for one traced process. ptrace supplies execution control and stop
// notification for a traced child (ptrace(2): PT_TRACE_ME stops the child at
// exec, PT_CONTINUE and PT_STEP resume it, and signal stops arrive through
// waitpid). Everything ptrace cannot do on Darwin comes from Mach: the task
// port from task_for_pid, mach_vm_read/write for memory, task_threads and
// thread_get_state/set_state for threads and registers, and mach_vm_region
// plus proc_regionfilename for the module map.
//
// Why not a Mach exception server, as the G14-T3 sketch first described?
// That additionally needs MIG-generated server stubs (not shipped in the SDK
// headers) and PT_THUPDATE forwarding for every Unix signal, while giving
// callers the same DebugAdapter contract. The ptrace stop model is the one
// ptrace(2) documents for traced children and is what keeps launch, attach,
// breakpoints, stepping and pause on one waitpid loop here. Attach uses
// PT_ATTACH (deprecated in favour of PT_ATTACHEXC, which delivers stops as
// Mach exceptions instead of waitpid statuses) for the same reason.
//
// task_for_pid needs the com.apple.security.cs.debugger entitlement (with
// Developer Tools permission) or root; see docs/USER_GUIDE.md. CI runs the
// NativeDebug tests with sudo. While the target is stopped the task is
// task_suspend()ed as well, so register and memory access never races a
// running thread; the suspend is balanced before every ptrace resume.

#if defined(__APPLE__) && (defined(__x86_64__) || defined(__arm64__) || defined(__aarch64__))

#include <libproc.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <mach/vm_region.h>
#if defined(__arm64__) || defined(__aarch64__)
#include <mach/arm/thread_status.h>
#endif
#include <signal.h>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "debug_internal.h"
#include "donkey/decode/decode.h"
#include "native_common.h"

extern "C" char** environ;

namespace donkey::debug {

namespace {

using native::SoftwareBreakpoint;

#if defined(__x86_64__)
using NativeRegs = x86_thread_state64_t;
constexpr std::array<std::byte, 1> kTrap{std::byte{0xcc}};
constexpr Architecture kHostArch = Architecture::X86_64;
constexpr thread_state_flavor_t kStateFlavor = x86_THREAD_STATE64;
constexpr mach_msg_type_number_t kStateCount = x86_THREAD_STATE64_COUNT;
#else
using NativeRegs = arm_thread_state64_t;
// BRK #0, little endian.
constexpr std::array<std::byte, 4> kTrap{std::byte{0x00}, std::byte{0x00}, std::byte{0x20},
                                         std::byte{0xd4}};
constexpr Architecture kHostArch = Architecture::AArch64;
constexpr thread_state_flavor_t kStateFlavor = ARM_THREAD_STATE64;
constexpr mach_msg_type_number_t kStateCount = ARM_THREAD_STATE64_COUNT;
#endif

constexpr int kStepTimeoutMs = 2000;
constexpr int kEntryTimeoutMs = 10000;
constexpr std::size_t kMaxFrames = 64;
constexpr std::size_t kMaxRead = 16 * 1024 * 1024;
constexpr int kMaxMappings = 100000;

std::uint64_t& reg_pc(NativeRegs& regs) {
#if defined(__x86_64__)
  return regs.__rip;
#else
  return regs.__pc;
#endif
}
// No const overload of reg_pc: every caller holds a non-const NativeRegs, so
// one would be unused (and -Werror would say so).
std::uint64_t reg_sp(const NativeRegs& regs) {
#if defined(__x86_64__)
  return regs.__rsp;
#else
  return regs.__sp;
#endif
}
std::uint64_t reg_fp(const NativeRegs& regs) {
#if defined(__x86_64__)
  return regs.__rbp;
#else
  return regs.__fp;
#endif
}
std::uint64_t reg_flags(const NativeRegs& regs) {
#if defined(__x86_64__)
  return regs.__rflags;
#else
  return static_cast<std::uint64_t>(regs.__cpsr);
#endif
}

#if defined(__x86_64__)
struct RegisterSlot {
  const char* name;
  std::uint64_t NativeRegs::* field;
};

constexpr RegisterSlot kRegisterSlots[] = {
    {"rax", &NativeRegs::__rax}, {"rbx", &NativeRegs::__rbx}, {"rcx", &NativeRegs::__rcx},
    {"rdx", &NativeRegs::__rdx}, {"rdi", &NativeRegs::__rdi}, {"rsi", &NativeRegs::__rsi},
    {"rbp", &NativeRegs::__rbp}, {"rsp", &NativeRegs::__rsp}, {"r8", &NativeRegs::__r8},
    {"r9", &NativeRegs::__r9},   {"r10", &NativeRegs::__r10}, {"r11", &NativeRegs::__r11},
    {"r12", &NativeRegs::__r12}, {"r13", &NativeRegs::__r13}, {"r14", &NativeRegs::__r14},
    {"r15", &NativeRegs::__r15}, {"rip", &NativeRegs::__rip}, {"rflags", &NativeRegs::__rflags},
    {"cs", &NativeRegs::__cs},   {"fs", &NativeRegs::__fs},   {"gs", &NativeRegs::__gs},
};
#endif

Result<bool> unsupported(const std::string& what) {
  return make_error<bool>(Status::Unsupported, "debug.unsupported", what);
}

Result<bool> errno_error(const std::string& code, const std::string& what) {
  const int saved = errno;
  const Status status =
      (saved == EPERM || saved == EACCES) ? Status::PermissionDenied : Status::InternalError;
  return make_error<bool>(status, code, what + ": " + std::strerror(saved));
}

std::string canonical_or_self(const std::string& path) {
  std::error_code ec;
  auto canonical = std::filesystem::canonical(path, ec);
  return ec ? path : canonical.string();
}

struct Mapping {
  std::uint64_t start = 0;
  std::uint64_t end = 0;
  std::uint64_t file_offset = 0;  ///< offset of `start` in the backing file (0 if none)
  bool executable = false;
  int protection = 0;
  std::string path;
};

/// How a raw_write ended. Written means the bytes are in the target and every
/// page it changed is back to its protection. WrittenUnrestored means the
/// bytes are in the target but a page's protection could not be put back, so
/// a caller must still treat the write as done (a trap written this way is
/// armed) and report the protection failure.
enum class WriteOutcome { Failed, Written, WrittenUnrestored };

}  // namespace

struct LocalDebugAdapter::Impl {
  SessionState state = SessionState::Disconnected;
  AddressTranslator translator;
  pid_t pid = -1;
  mach_port_t task = MACH_PORT_NULL;
  bool launched = false;  ///< we own the process: kill it on teardown
  std::string executable;
  native::StaticImage image;
  std::vector<SoftwareBreakpoint> breakpoints;
  std::uint64_t next_breakpoint_id = 1;
  StopInfo stop;
  int pending_signal = 0;  ///< signal to deliver to the target on resume
  bool stepping = false;
  // TEMPORARY (#244/#248): PC captured immediately before PT_STEP for DIAG logs.
  std::optional<std::uint64_t> diag_step_from_pc;
  // An enabled breakpoint could not be re-armed; execution must not continue past it.
  bool armed_incomplete = false;
  /// SIGSTOPs this debugger sent (attach, pause, detach) that no stop has
  /// consumed yet. A SIGSTOP stop is reported as a user pause only while one
  /// is outstanding; a pause that loses a race to another stop stays counted
  /// until its queued SIGSTOP arrives.
  int pause_stops_outstanding = 0;
  bool task_suspended = false;  ///< our task_suspend() is in effect while stopped
  std::uint64_t page_size = 4096;

  /// Pages whose protection could not be put back after a write, with the
  /// protection they had before it. The bytes are written and every
  /// breakpoint sharing them is still armed; the entry is retried before the
  /// next write and by detach/teardown, so a page left writable is not
  /// silently forgotten.
  std::map<std::uint64_t, int> unrestored_pages;

  /// A run (entry, step over, step out) whose temporary breakpoint outlived
  /// the call that placed it: its frame condition must still decide a late
  /// hit through poll_events() or wait_for_event().
  struct PendingRun {
    bool active = false;
    std::uint64_t address = 0;
    std::uint64_t min_sp = 0;
    bool frame_check = false;
    std::string tag;
  } pending_run;

  /// PT_ATTACH was sent and its initial stop has not initialized the target
  /// yet (thread selection, image and translator). A stop that arrives
  /// through a later poll completes the initialization.
  bool attach_pending = false;

  /// A pid that waitpid() can no longer wait for but which may still exist:
  /// wait() lost it while kill(pid, 0) could still succeed. terminate() keeps
  /// checking it, so a second Terminate cannot report success unverified.
  pid_t unreaped = -1;

  // Threads come from task_threads(). Mach reports a trapping thread by port
  // where ptrace reports only the process, so the trapping thread is the one
  // whose PC is on a breakpoint (or the stepping thread). That PC scan is
  // best-effort: it can misattribute when several threads sit at the same
  // breakpoint address (see identify_trap_thread). A Mach exception message
  // would name the trapping thread exactly; `exception_thread` holds such a
  // port when one has been received (borrowed, not owned here: the ptrace
  // path below never receives one, so it stays MACH_PORT_NULL there). The
  // main thread is reported with the pid, as on Linux where the leader's tid
  // is the pid; other threads get synthetic ids stable while they live.
  mach_port_t main_thread = MACH_PORT_NULL;
  mach_port_t current_thread = MACH_PORT_NULL;
  mach_port_t stepping_thread = MACH_PORT_NULL;
  mach_port_t exception_thread = MACH_PORT_NULL;
  std::set<mach_port_t> thread_ports;               ///< send rights we retain
  std::map<mach_port_t, std::uint64_t> thread_ids;  ///< synthetic ids, worker threads
  std::uint64_t next_thread_id = 0;

  Impl() {
    const long conf = ::sysconf(_SC_PAGESIZE);
    if (conf > 0) {
      page_size = static_cast<std::uint64_t>(conf);
    }
    // host_page_size takes a vm_size_t* (unsigned long), not a
    // mach_vm_size_t* (unsigned long long); the conversion to the uint64_t
    // page_size member below is the only widening needed.
    vm_size_t host_page = 0;
    if (::host_page_size(mach_host_self(), &host_page) == KERN_SUCCESS && host_page > 0) {
      page_size = static_cast<std::uint64_t>(host_page);
    }
  }

  ~Impl() { shutdown(); }

  /// Cleanup policy at destruction: retry the pages an earlier write could not
  /// restore, then release the session once. A detach that still fails is not
  /// reported (there is no caller) and not retried forever: the target stays
  /// traced by this dying process, and the kernel detaches it on exit.
  void shutdown() {
    if (task != MACH_PORT_NULL) {
      (void)retry_unrestored_pages();
    }
    (void)teardown();
  }

  // ---- task and threads ----------------------------------------------------

  /// task_for_pid for `pid`. The refusal is a PermissionDenied that names the
  /// remedy, because on macOS that (not a generic Mach failure) is the fix.
  Result<bool> acquire_task() {
    kern_return_t kr = ::task_for_pid(mach_task_self(), pid, &task);
    if (kr != KERN_SUCCESS) {
      task = MACH_PORT_NULL;
      return make_error<bool>(
          Status::PermissionDenied, "debug.permission_denied",
          "task_for_pid was refused for pid " + std::to_string(pid) +
              "; macOS debugging needs the com.apple.security.cs.debugger entitlement "
              "(signed debugger plus Developer Tools permission) or root: run the "
              "debugger with sudo");
    }
    return true;
  }

  void suspend_task() {
    if (task != MACH_PORT_NULL && !task_suspended && ::task_suspend(task) == KERN_SUCCESS) {
      task_suspended = true;
    }
  }

  void resume_task() {
    if (task_suspended) {
      (void)::task_resume(task);
      task_suspended = false;
    }
  }

  /// Kill the target so the kill actually takes effect, then let the caller
  /// reap it (bounded: see terminate()). Balancing our task_suspend() first
  /// matters: a Mach-suspended, ptrace-stopped target does not act on a
  /// pending SIGKILL until it runs again, so killing it while frozen leaves
  /// it alive and an unbounded reap waits forever (the first macos-15
  /// NativeDebug run hung exactly there). PT_CONTINUE then lets the fatal
  /// signal act on the ptrace stop. PT_KILL is deliberately not used: on
  /// macos-15 it left the target alive but no longer waitable (the reap saw
  /// ECHILD while kill(pid, 0) still succeeded).
  void kill_target() {
    if (pid <= 0) {
      return;
    }
    resume_task();
    (void)::kill(pid, SIGKILL);
    (void)::ptrace(PT_CONTINUE, pid, reinterpret_cast<caddr_t>(1), 0);
  }

  /// Best-effort guarantee that no process `target` exists any more, by pid:
  /// reap it if it is our zombie, otherwise keep signalling it by pid (which
  /// also works if it was detached and adopted). Bounded by `timeout_ms`.
  /// terminate()/teardown() use this so a reap that reports success without
  /// the process actually being gone (observed on macos-15: wait() took its
  /// lost-target path while kill(pid, 0) still succeeded) cannot slip past.
  bool ensure_dead(pid_t target, int timeout_ms) {
    if (target <= 0) {
      return true;
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (std::chrono::steady_clock::now() < deadline) {
      int reap_status = 0;
      (void)::waitpid(target, &reap_status, WNOHANG);
      if (::kill(target, 0) != 0 && errno == ESRCH) {
        return true;
      }
      (void)::kill(target, SIGKILL);
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return ::kill(target, 0) != 0 && errno == ESRCH;
  }

  void release_thread(mach_port_t thread) {
    thread_ports.erase(thread);
    thread_ids.erase(thread);
    if (main_thread == thread) {
      main_thread = MACH_PORT_NULL;
    }
    if (current_thread == thread) {
      current_thread = MACH_PORT_NULL;
    }
    if (stepping_thread == thread) {
      stepping_thread = MACH_PORT_NULL;
    }
    if (exception_thread == thread) {
      exception_thread = MACH_PORT_NULL;  // borrowed reference, cleared only
    }
    (void)::mach_port_deallocate(mach_task_self(), thread);
  }

  /// The task's thread ports: the first send right seen for a thread is
  /// retained in `thread_ports` so later calls keep working, a duplicate
  /// right for an already-owned port is deallocated at once (task_threads
  /// hands out a fresh send right per call, so keeping every one would leak
  /// a right per thread per refresh), and rights to threads that have gone
  /// are released.
  std::vector<mach_port_t> refresh_threads() {
    std::vector<mach_port_t> now;
    if (task == MACH_PORT_NULL) {
      return now;
    }
    thread_act_t* list = nullptr;
    mach_msg_type_number_t count = 0;
    if (::task_threads(task, &list, &count) != KERN_SUCCESS) {
      return now;
    }
    now.assign(list, list + count);
    (void)::vm_deallocate(mach_task_self(),
                          static_cast<vm_address_t>(reinterpret_cast<std::uintptr_t>(list)),
                          count * sizeof(thread_act_t));
    for (mach_port_t owned : std::vector<mach_port_t>(thread_ports.begin(), thread_ports.end())) {
      if (std::find(now.begin(), now.end(), owned) == now.end()) {
        release_thread(owned);
      }
    }
    if (next_thread_id == 0 && pid > 0) {
      next_thread_id = static_cast<std::uint64_t>(pid) + 1;
    }
    for (mach_port_t thread : now) {
      if (thread_ports.count(thread) != 0) {
        (void)::mach_port_deallocate(mach_task_self(), thread);
        continue;
      }
      thread_ports.insert(thread);
      if (thread != main_thread && thread_ids.count(thread) == 0) {
        thread_ids[thread] = next_thread_id++;
      }
    }
    return now;
  }

  [[nodiscard]] std::uint64_t thread_public_id(mach_port_t thread) const {
    if (thread == MACH_PORT_NULL) {
      return 0;
    }
    if (thread == main_thread) {
      return pid > 0 ? static_cast<std::uint64_t>(pid) : 0;
    }
    const auto it = thread_ids.find(thread);
    return it != thread_ids.end() ? it->second : static_cast<std::uint64_t>(thread);
  }

  // ---- registers -------------------------------------------------------------

  static bool get_regs_of(mach_port_t thread, NativeRegs& regs) {
    if (thread == MACH_PORT_NULL) {
      return false;
    }
    mach_msg_type_number_t count = kStateCount;
    return ::thread_get_state(thread, kStateFlavor, reinterpret_cast<thread_state_t>(&regs),
                              &count) == KERN_SUCCESS;
  }

  static bool set_regs_of(mach_port_t thread, NativeRegs& regs) {
    if (thread == MACH_PORT_NULL) {
      return false;
    }
    return ::thread_set_state(thread, kStateFlavor, reinterpret_cast<thread_state_t>(&regs),
                              kStateCount) == KERN_SUCCESS;
  }

  bool get_regs(NativeRegs& regs) const { return get_regs_of(current_thread, regs); }
  bool set_regs(NativeRegs& regs) const { return set_regs_of(current_thread, regs); }

  std::optional<std::uint64_t> pc() const {
    NativeRegs regs{};
    if (!get_regs(regs)) {
      return std::nullopt;
    }
    return reg_pc(regs);
  }

  std::optional<std::uint64_t> pc_of(mach_port_t thread) const {
    NativeRegs regs{};
    if (!get_regs_of(thread, regs)) {
      return std::nullopt;
    }
    return reg_pc(regs);
  }

  struct DiagMdscr {
    kern_return_t kr = KERN_FAILURE;
    std::uint64_t value = 0;
  };

  // TEMPORARY (#244/#248): read-only snapshot of ARM64 MDSCR_EL1.
  static DiagMdscr diag_mdscr(mach_port_t thread) {
    DiagMdscr out;
#if defined(__arm64__) || defined(__aarch64__)
    if (thread == MACH_PORT_NULL) {
      return out;
    }
    arm_debug_state64_t dbg{};
    mach_msg_type_number_t count = ARM_DEBUG_STATE64_COUNT;
    out.kr = ::thread_get_state(thread, ARM_DEBUG_STATE64, reinterpret_cast<thread_state_t>(&dbg),
                                &count);
    if (out.kr == KERN_SUCCESS) {
      out.value = dbg.__mdscr_el1;
    }
#else
    (void)thread;
#endif
    return out;
  }

  // TEMPORARY (#244/#248): read-only 4-byte peek for DIAG logs.
  void diag_bytes(std::uint64_t address, char* buf, std::size_t buf_size) const {
    std::array<std::uint8_t, 4> bytes{};
    if (raw_read(address, bytes.data(), bytes.size())) {
      std::snprintf(buf, buf_size, "%02x%02x%02x%02x", bytes[0], bytes[1], bytes[2], bytes[3]);
    } else {
      std::snprintf(buf, buf_size, "unreadable");
    }
  }

  // TEMPORARY (#244 Test A): explicitly write back ARM_DEBUG_STATE64 with
  // MDSCR_EL1.SS (bit 0) cleared to resync XNU's cached debug state.
  static kern_return_t clear_single_step_state(mach_port_t thread) {
#if defined(__arm64__) || defined(__aarch64__)
    if (thread == MACH_PORT_NULL) {
      return KERN_FAILURE;
    }
    arm_debug_state64_t dbg{};
    mach_msg_type_number_t count = ARM_DEBUG_STATE64_COUNT;
    kern_return_t kr = ::thread_get_state(thread, ARM_DEBUG_STATE64,
                                          reinterpret_cast<thread_state_t>(&dbg), &count);
    if (kr != KERN_SUCCESS) {
      return kr;
    }
    dbg.__mdscr_el1 &= ~std::uint64_t{1};
    return ::thread_set_state(thread, ARM_DEBUG_STATE64, reinterpret_cast<thread_state_t>(&dbg),
                              ARM_DEBUG_STATE64_COUNT);
#else
    (void)thread;
    return KERN_SUCCESS;
#endif
  }

  // ---- mappings --------------------------------------------------------------

  /// Every VM region of the target, in address order, with the file behind it
  /// from proc_regionfilename (empty for anonymous regions).
  std::vector<Mapping> regions() const {
    std::vector<Mapping> maps;
    if (task == MACH_PORT_NULL || pid <= 0) {
      return maps;
    }
    mach_vm_address_t address = 0;
    for (int index = 0; index < kMaxMappings; ++index) {
      mach_vm_address_t start = address;
      mach_vm_size_t size = 0;
      vm_region_basic_info_data_64_t info{};
      mach_msg_type_number_t info_count = VM_REGION_BASIC_INFO_COUNT_64;
      mach_port_t object_name = MACH_PORT_NULL;
      const kern_return_t kr =
          ::mach_vm_region(task, &start, &size, VM_REGION_BASIC_INFO_64,
                           reinterpret_cast<vm_region_info_t>(&info), &info_count, &object_name);
      if (object_name != MACH_PORT_NULL) {
        (void)::mach_port_deallocate(mach_task_self(), object_name);
      }
      if (kr != KERN_SUCCESS || size == 0) {
        break;
      }
      Mapping mapping;
      mapping.start = start;
      mapping.end = start + size;
      mapping.file_offset = static_cast<std::uint64_t>(info.offset);
      mapping.protection = info.protection;
      mapping.executable = (info.protection & VM_PROT_EXECUTE) != 0;
      char path[PATH_MAX] = {};
      const int length = ::proc_regionfilename(pid, start, path, sizeof(path));
      if (length > 0) {
        mapping.path.assign(path, static_cast<std::size_t>(length < PATH_MAX ? length : 0));
      }
      maps.push_back(std::move(mapping));
      if (mapping.end <= start) {
        break;
      }
      address = mapping.end;
    }
    return maps;
  }

  /// One image as dyld records it: its load address (the address of its Mach-O
  /// header, which is the image's runtime base) and its file path.
  struct DyldImage {
    std::uint64_t load_address = 0;
    std::string path;
  };

  /// Images dyld has loaded, read from the target's dyld_all_image_infos (the
  /// table lldb reads). Empty when the table is unavailable (before dyld has
  /// registered the images, or a non-64-bit target); callers then fall back to
  /// the mappings. A vm_region offset is not used here: on a packaged build
  /// it can report the same file offset for several segments of one image.
  std::vector<DyldImage> dyld_images() const {
    std::vector<DyldImage> images;
    if (task == MACH_PORT_NULL || pid <= 0) {
      return images;
    }
    task_dyld_info_data_t info{};
    mach_msg_type_number_t info_count = TASK_DYLD_INFO_COUNT;
    if (::task_info(task, TASK_DYLD_INFO, reinterpret_cast<task_info_t>(&info), &info_count) !=
            KERN_SUCCESS ||
        info.all_image_info_addr == 0 ||
        info.all_image_info_format != TASK_DYLD_ALL_IMAGE_INFO_64) {
      return images;
    }
    // dyld_all_image_infos (64-bit): uint32 version, uint32 infoArrayCount,
    // then a uint64 infoArray pointer.
    std::array<std::uint8_t, 16> head{};
    if (!raw_read(info.all_image_info_addr, head.data(), head.size())) {
      return images;
    }
    std::uint32_t count = 0;
    std::uint64_t array = 0;
    std::memcpy(&count, head.data() + 4, sizeof count);
    std::memcpy(&array, head.data() + 8, sizeof array);
    constexpr std::uint32_t kMaxDyldImages = 65536;
    if (array == 0 || count == 0 || count > kMaxDyldImages) {
      return images;
    }
    // dyld_image_info (64-bit): uint64 imageLoadAddress, imageFilePath
    // (a C string pointer), imageFileModDate.
    for (std::uint32_t index = 0; index < count; ++index) {
      std::array<std::uint64_t, 3> entry{};
      if (!raw_read(array + index * sizeof(entry), entry.data(), sizeof(entry))) {
        break;
      }
      DyldImage loaded;
      loaded.load_address = entry[0];
      loaded.path = read_c_string(entry[1]);
      images.push_back(std::move(loaded));
    }
    return images;
  }

  /// A NUL-terminated string in the target, read without crossing a page
  /// boundary in one read (an unmapped neighbour page would fail the read).
  std::string read_c_string(std::uint64_t address) const {
    std::string text;
    if (address == 0) {
      return text;
    }
    while (text.size() < static_cast<std::size_t>(PATH_MAX)) {
      const std::uint64_t at = address + text.size();
      const std::size_t room = 4096 - static_cast<std::size_t>(at % 4096);
      std::array<char, 256> chunk{};
      const std::size_t want = std::min(room, chunk.size());
      if (!raw_read(at, chunk.data(), want)) {
        break;
      }
      for (std::size_t i = 0; i < want; ++i) {
        if (chunk[i] == '\0') {
          return text;
        }
        text.push_back(chunk[i]);
        if (text.size() >= static_cast<std::size_t>(PATH_MAX)) {
          return text;
        }
      }
    }
    return text;
  }

  /// Protection of the region containing `address`, or -1 when unmapped.
  int protection_at(std::uint64_t address) const {
    if (task == MACH_PORT_NULL) {
      return -1;
    }
    mach_vm_address_t start = address;
    mach_vm_size_t size = 0;
    vm_region_basic_info_data_64_t info{};
    mach_msg_type_number_t info_count = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t object_name = MACH_PORT_NULL;
    const kern_return_t kr =
        ::mach_vm_region(task, &start, &size, VM_REGION_BASIC_INFO_64,
                         reinterpret_cast<vm_region_info_t>(&info), &info_count, &object_name);
    if (object_name != MACH_PORT_NULL) {
      (void)::mach_port_deallocate(mach_task_self(), object_name);
    }
    if (kr != KERN_SUCCESS || address < start || address - start >= size) {
      return -1;
    }
    return info.protection;
  }

  bool is_code_address(std::uint64_t address) const {
    for (const Mapping& mapping : regions()) {
      if (address >= mapping.start && address < mapping.end) {
        return mapping.executable;
      }
    }
    return false;
  }

  /// Runtime base = start of the executable's mapping of file offset 0;
  /// static base = the image's preferred base (image_base, the lowest
  /// file-backed segment VA), which is the static VA of that same mapping.
  /// image.lowest must not be used here on Mach-O: the __PAGEZERO segment
  /// (vmaddr 0, 4 GiB reservation) drags it to 0 while the runtime base is
  /// __TEXT's start (slide + preferred __TEXT vmaddr), which would double-add
  /// the preferred base into every translated address -- planted breakpoints
  /// then land in unrelated mappings and never fire (as the first macos-15
  /// NativeDebug run showed). Mirrors native_windows.cpp.
  void update_translator() {
    translator = AddressTranslator{};
    if (!image.image || pid <= 0) {
      return;
    }
    const std::string exe = canonical_or_self(executable);
    // dyld's own record of the executable's load address is authoritative;
    // the mapping heuristic below is the fallback when dyld has none.
    std::optional<std::uint64_t> dyld_base;
    for (const auto& dyld_image : dyld_images()) {
      if (canonical_or_self(dyld_image.path) == exe) {
        dyld_base = dyld_image.load_address;
        break;
      }
    }
    std::optional<std::uint64_t> runtime_base;
    std::uint64_t runtime_base_offset = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t runtime_end = 0;
    bool dyld_mapped = false;
    for (const Mapping& mapping : regions()) {
      if (mapping.path.empty() || canonical_or_self(mapping.path) != exe) {
        continue;
      }
      if (dyld_base && mapping.start == *dyld_base) {
        dyld_mapped = true;
      }
      // Runtime base = start of the file-offset-0 mapping (__TEXT), as in
      // modules(): the lowest same-path mapping need not be that segment,
      // and dyld can map the whole file at offset 0 below __TEXT as well, so
      // among minimal-offset mappings the highest start (__TEXT) wins.
      if (mapping.file_offset < runtime_base_offset ||
          (mapping.file_offset == runtime_base_offset && runtime_base &&
           mapping.start > *runtime_base)) {
        runtime_base = mapping.start;
        runtime_base_offset = mapping.file_offset;
      }
      runtime_end = std::max(runtime_end, mapping.end);
    }
    // dyld's address is trusted only when an OS mapping of the executable
    // starts there: a wrong dyld record must not move the translator.
    if (dyld_base && dyld_mapped) {
      runtime_base = dyld_base;
    }
    if (!runtime_base) {
      return;
    }
    translator.runtime_base = *runtime_base;
    translator.static_base = image.image->image_base != 0 ? image.image->image_base : image.lowest;
    translator.size = std::max<std::uint64_t>(
        image.highest > translator.static_base ? image.highest - translator.static_base : 0x1000,
        runtime_end > *runtime_base ? runtime_end - *runtime_base : 0);
  }

  // ---- memory ------------------------------------------------------------------

  bool raw_read(std::uint64_t address, void* out, std::size_t size) const {
    if (task == MACH_PORT_NULL || size == 0) {
      return size == 0;
    }
    mach_vm_size_t got = 0;  // the out-count is a mach_vm_size_t, not a message count
    // mach_vm_read_overwrite takes the destination as a mach_vm_address_t
    // (unsigned long long): go through uintptr_t with a static_cast, since a
    // reinterpret_cast between differently-sized integer types is ill-formed.
    const kern_return_t kr = ::mach_vm_read_overwrite(
        task, address, size, static_cast<mach_vm_address_t>(reinterpret_cast<std::uintptr_t>(out)),
        &got);
    return kr == KERN_SUCCESS && got == size;
  }

  /// Retry the page protections an earlier write could not put back. A page
  /// is forgotten only once its original protection is restored.
  bool retry_unrestored_pages() {
    if (task == MACH_PORT_NULL || page_size == 0) {
      // No target (or no page size) left to restore: the pages are gone with
      // the process, so nothing stays writable behind our back.
      unrestored_pages.clear();
      return true;
    }
    for (auto it = unrestored_pages.begin(); it != unrestored_pages.end();) {
      if (::mach_vm_protect(task, it->first, page_size, FALSE,
                            static_cast<vm_prot_t>(it->second)) == KERN_SUCCESS) {
        it = unrestored_pages.erase(it);
      } else {
        ++it;
      }
    }
    return unrestored_pages.empty();
  }

  WriteOutcome raw_write(std::uint64_t address, const void* data, std::size_t size) {
    if (size == 0) {
      return WriteOutcome::Written;
    }
    // mach_vm_write takes its byte count as a mach_msg_type_number_t; a larger
    // size would be truncated, so refuse it rather than write part of it.
    if (task == MACH_PORT_NULL || page_size == 0 || address + size < address ||
        size > std::numeric_limits<mach_msg_type_number_t>::max()) {
      if (task == MACH_PORT_NULL) {
        unrestored_pages.clear();
      }
      return WriteOutcome::Failed;
    }
    // A page whose restore failed earlier is retried first, so a later write
    // records (and eventually restores) its real original protection rather
    // than the writable protection it was left with.
    (void)retry_unrestored_pages();
    // Text pages are read/execute only: make each covering page that is not
    // already writable writable (a copy, so the file mapping is not written
    // through), write, then put each such page's own original protection
    // back. Protection is saved and restored per page: a write spanning a
    // region boundary (for example RX text into RW data) must not stamp the
    // first page's protection over its neighbours. Restoring execute
    // protection is also the point at which the kernel maintains the
    // instruction cache for the pages being patched.
    const std::uint64_t end = address + size;
    const std::uint64_t first_page = address & ~(page_size - 1);
    struct PageProtection {
      std::uint64_t page;
      int protection;
    };
    std::vector<PageProtection> pages;
    for (std::uint64_t page = first_page; page < end;) {
      const int protection = protection_at(page);
      if (protection < 0) {
        return WriteOutcome::Failed;  // unmapped: refuse before touching any protection
      }
      pages.push_back(PageProtection{page, protection});
      if (end - page <= page_size) {
        break;
      }
      page += page_size;
    }
    std::vector<PageProtection> changed;
    bool protect_ok = true;
    for (const PageProtection& entry : pages) {
      if ((entry.protection & VM_PROT_WRITE) != 0) {
        continue;  // already writable: leave its protection alone entirely
      }
      if (::mach_vm_protect(task, entry.page, page_size, FALSE,
                            VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY) != KERN_SUCCESS) {
        protect_ok = false;
        break;
      }
      changed.push_back(entry);
    }
    bool write_ok = false;
    if (protect_ok) {
      write_ok = ::mach_vm_write(task, address,
                                 static_cast<vm_offset_t>(reinterpret_cast<std::uintptr_t>(data)),
                                 size) == KERN_SUCCESS;
    }
    // Restore every changed page even when the write failed. A restore
    // failure after a committed write is reported as such, not as a failed
    // write: the caller must know the bytes are in the target.
    bool restored = true;
    for (auto it = changed.rbegin(); it != changed.rend(); ++it) {
      if (::mach_vm_protect(task, it->page, page_size, FALSE,
                            static_cast<vm_prot_t>(it->protection)) != KERN_SUCCESS) {
        // Keep the original protection: the page is writable now, and a later
        // uninsert must not mistake that for "was writable all along".
        unrestored_pages[it->page] = it->protection;
        restored = false;
      }
    }
    if (!protect_ok || !write_ok) {
      return WriteOutcome::Failed;
    }
    return restored && unrestored_pages.empty() ? WriteOutcome::Written
                                                : WriteOutcome::WrittenUnrestored;
  }

  bool insert(SoftwareBreakpoint& bp) {
    if (bp.inserted) {
      return true;
    }
    bp.original.assign(kTrap.size(), std::byte{0});
    if (!raw_read(bp.info.address, bp.original.data(), bp.original.size())) {
      return false;
    }
    if (raw_write(bp.info.address, kTrap.data(), kTrap.size()) == WriteOutcome::Failed) {
      return false;
    }
    // Read the trap back: a breakpoint that is not in the target would be
    // silently missed (the target runs past it), so refuse to report it armed.
    std::vector<std::byte> readback(kTrap.size(), std::byte{0});
    if (!raw_read(bp.info.address, readback.data(), readback.size()) ||
        std::memcmp(readback.data(), kTrap.data(), kTrap.size()) != 0) {
      // The trap may be in the target although it did not read back. Put the
      // original bytes back; if that fails too, the record keeps ownership
      // (inserted) so that uninsert and detach retry the restore.
      if (raw_write(bp.info.address, bp.original.data(), bp.original.size()) ==
          WriteOutcome::Failed) {
        bp.inserted = true;
      }
      return false;
    }
    bp.inserted = true;  // the trap is in memory even if a protection stayed changed
    return true;
  }

  bool uninsert(SoftwareBreakpoint& bp) {
    if (!bp.inserted) {
      return true;
    }
    if (raw_write(bp.info.address, bp.original.data(), bp.original.size()) ==
        WriteOutcome::Failed) {
      return false;
    }
    bp.inserted = false;
    return true;
  }

  // The breakpoint a trap at program counter `pc_value` belongs to. An x86-64
  // int3 leaves the pc one byte past it. On AArch64, BRK reports the BRK
  // address itself (ARM DDI 0487).
  std::uint64_t trap_address_for_pc(std::uint64_t pc_value) {
    if (kTrap.size() == 1) {
      return pc_value > 0 ? pc_value - 1 : 0;
    }
    return pc_value;
  }

  SoftwareBreakpoint* breakpoint_at(std::uint64_t address) {
    for (auto& bp : breakpoints) {
      if (bp.info.address == address && bp.inserted) {
        return &bp;
      }
    }
    return nullptr;
  }

  /// Remove temporary breakpoints. A user breakpoint at the same address
  /// shared the patched bytes, so it is re-armed afterwards. A temporary
  /// breakpoint whose original bytes could not be restored is kept: its
  /// record is the only copy of that instruction, and detach retries it.
  /// Returns false when one was kept or a re-arm failed.
  bool drop_internal_breakpoints() {
    std::vector<std::uint64_t> freed;
    bool ok = true;
    for (auto it = breakpoints.begin(); it != breakpoints.end();) {
      if (it->internal) {
        if (!uninsert(*it)) {
          ok = false;
          ++it;  // keep it: erasing would lose the only saved original bytes
          continue;
        }
        freed.push_back(it->info.address);
        it = breakpoints.erase(it);
      } else {
        ++it;
      }
    }
    for (auto& bp : breakpoints) {
      if (std::find(freed.begin(), freed.end(), bp.info.address) != freed.end()) {
        bp.inserted = false;
      }
      if (bp.info.enabled && !insert(bp)) {
        ok = false;
      }
    }
    return ok;
  }

  // Arms every enabled breakpoint that is not in memory. Returns false, and
  // keeps `armed_incomplete` set, when one still cannot be armed.
  bool reinsert_enabled() {
    bool all = true;
    for (auto& candidate : breakpoints) {
      // A record that kept its ownership after an unverified write is checked
      // against memory again, not skipped as if it were armed.
      if (candidate.info.enabled && !arm_kept_record(candidate)) {
        all = false;
      }
    }
    armed_incomplete = !all;
    return all;
  }

  // Refuses to run the target while an enabled breakpoint is not armed.
  Result<bool> ensure_armed(const char* action) {
    if (!armed_incomplete || reinsert_enabled()) {
      return true;
    }
    return make_error<bool>(
        Status::InvalidInput, "debug.breakpoint_failed",
        std::string("cannot ") + action + ": an enabled breakpoint could not be re-armed");
  }

  // Writes and verifies a kept record's trap. The original bytes it already
  // saved are kept; a trap that is already in memory is only verified.
  bool arm_kept_record(SoftwareBreakpoint& bp) {
    if (!bp.inserted) {
      return insert(bp);
    }
    std::vector<std::byte> now(kTrap.size(), std::byte{0});
    if (raw_read(bp.info.address, now.data(), now.size()) &&
        std::memcmp(now.data(), kTrap.data(), kTrap.size()) == 0) {
      return true;
    }
    if (raw_write(bp.info.address, kTrap.data(), kTrap.size()) == WriteOutcome::Failed) {
      return false;
    }
    std::vector<std::byte> readback(kTrap.size(), std::byte{0});
    return raw_read(bp.info.address, readback.data(), readback.size()) &&
           std::memcmp(readback.data(), kTrap.data(), kTrap.size()) == 0;
  }

  void forget_process() {
    for (mach_port_t thread : std::vector<mach_port_t>(thread_ports.begin(), thread_ports.end())) {
      (void)::mach_port_deallocate(mach_task_self(), thread);
    }
    thread_ports.clear();
    thread_ids.clear();
    next_thread_id = 0;
    main_thread = MACH_PORT_NULL;
    current_thread = MACH_PORT_NULL;
    stepping_thread = MACH_PORT_NULL;
    exception_thread = MACH_PORT_NULL;
    if (task != MACH_PORT_NULL) {
      (void)::mach_port_deallocate(mach_task_self(), task);
      task = MACH_PORT_NULL;
    }
    pid = -1;
    launched = false;
    task_suspended = false;
    stepping = false;
    diag_step_from_pc.reset();
    pause_stops_outstanding = 0;
    pending_signal = 0;
    pending_run = PendingRun{};
    attach_pending = false;
    breakpoints.erase(std::remove_if(breakpoints.begin(), breakpoints.end(),
                                     [](const SoftwareBreakpoint& bp) { return bp.internal; }),
                      breakpoints.end());
    for (auto& bp : breakpoints) {
      bp.inserted = false;
    }
  }

  /// Release the current session. Returns false when an attached target could
  /// not be detached (a breakpoint's original bytes could not be restored):
  /// the session is kept, so its breakpoint records are not lost and a caller
  /// can retry detach or terminate it. The destructor's policy is shutdown().
  bool teardown() {
    if (pid > 0 && launched) {
      // Bounded reap (see kill_target): a kill that never takes effect must
      // not hang teardown forever. forget_process() below drops our ports
      // either way, and the kernel removes the trace when this process exits.
      const pid_t target = pid;
      for (int round = 0; round < 3 && pid > 0; ++round) {
        kill_target();
        wait(kEntryTimeoutMs);
      }
      (void)ensure_dead(target, 2000);
    } else if (pid > 0) {
      auto detached = detach_now();
      if (!detached) {
        return false;  // keep the session: its traps are still in the target
      }
    }
    unreaped = -1;
    forget_process();
    return true;
  }

  /// Bounded cleanup of a launched child that never became a session.
  /// Returns true when its exit is confirmed (ownership is then cleared);
  /// false keeps the pid for a later terminate() instead of pretending the
  /// child is gone.
  bool abandon_child(pid_t child) {
    kill_target();
    wait(kEntryTimeoutMs);
    if (!ensure_dead(child, 2000)) {
      unreaped = child;
      return false;
    }
    unreaped = -1;
    pid = -1;
    launched = false;
    return true;
  }

  /// Release the previous session before a new launch or attach. A failed
  /// detach is returned, never swallowed: proceeding would start a second
  /// session while the old target stays traced with our traps in it.
  Result<bool> release_for_new_session() {
    if (!teardown()) {
      state = SessionState::Error;
      return make_error<bool>(Status::InternalError, "debug.detach_failed",
                              "the previous target could not be detached; retry detach or "
                              "terminate it before starting a new session");
    }
    return true;
  }

  // ---- waiting -------------------------------------------------------------------

  /// The thread a SIGTRAP stop belongs to: the stepping thread while stepping,
  /// else the thread named by a Mach exception when one was received, else the
  /// thread whose PC is on an inserted breakpoint, else the current thread.
  /// Scanning is needed because waitpid reports the process, and on macOS the
  /// thread that traps is not necessarily the main thread.
  ///
  /// The PC scan is best-effort and can misattribute: waitpid on this ptrace
  /// path carries no thread id, so if two threads sit at the same breakpoint
  /// address (a loop running in two threads, a thread parked at the same PC)
  /// the scan cannot tell which one trapped. A single PC match is
  /// unambiguous and wins; with several matches the current thread wins when
  /// it is among them, otherwise the first match in task_threads order, and
  /// the ambiguity is accepted and documented here rather than resolved by
  /// guessing a different rule.
  mach_port_t identify_trap_thread(bool was_stepping) {
    const std::vector<mach_port_t> ports = refresh_threads();
    if (was_stepping && stepping_thread != MACH_PORT_NULL &&
        thread_ports.count(stepping_thread) != 0) {
      return stepping_thread;
    }
    if (exception_thread != MACH_PORT_NULL && thread_ports.count(exception_thread) != 0) {
      return exception_thread;
    }
    std::vector<mach_port_t> matches;
    for (mach_port_t thread : ports) {
      const auto at = pc_of(thread);
      if (!at) {
        continue;
      }
      const std::uint64_t trap_address = trap_address_for_pc(*at);
      if (breakpoint_at(trap_address) != nullptr) {
        matches.push_back(thread);
      }
    }
    if (matches.size() == 1) {
      return matches.front();
    }
    if (!matches.empty()) {
      if (current_thread != MACH_PORT_NULL &&
          std::find(matches.begin(), matches.end(), current_thread) != matches.end()) {
        return current_thread;
      }
      return matches.front();
    }
    if (was_stepping && stepping_thread != MACH_PORT_NULL) {
      return stepping_thread;
    }
    if (current_thread != MACH_PORT_NULL) {
      return current_thread;
    }
    return ports.empty() ? MACH_PORT_NULL : ports.front();
  }

  /// One waitpid status. Returns true when the session stopped or ended (and
  /// `stop` says why).
  bool handle_stop(int status) {
    state = SessionState::Stopped;
    suspend_task();
    const int sig = WSTOPSIG(status);
    const bool was_stepping = stepping;
    stepping = false;
    if (was_stepping) {
      // A step whose wait timed out is still in flight; if it ends here, the
      // breakpoint that single_step lifted for it must be armed again.
      reinsert_enabled();
    }
    if (sig == SIGTRAP) {
      const mach_port_t trap_thread = identify_trap_thread(was_stepping);
      if (trap_thread != MACH_PORT_NULL) {
        current_thread = trap_thread;
      }
      if (!was_stepping) {
        // The thread identified above can be the wrong one when the trap
        // races with thread bookkeeping: its program counter is then not at
        // a breakpoint, and the stop was reported as a plain SIGTRAP. A
        // breakpoint trap is at the program counter of the thread that ran
        // it, so select the thread whose pc is at one.
        const auto trap_here = [this](mach_port_t thread) {
          const std::optional<std::uint64_t> thread_pc = pc_of(thread);
          if (!thread_pc) {
            return false;
          }
          const std::uint64_t addr = trap_address_for_pc(*thread_pc);
          return breakpoint_at(addr) != nullptr;
        };
        if (!trap_here(current_thread)) {
          for (const mach_port_t candidate : refresh_threads()) {
            if (trap_here(candidate)) {
              current_thread = candidate;
              break;
            }
          }
        }
      }
      NativeRegs regs{};
      const bool have_regs = get_regs(regs);
      std::uint64_t at = have_regs ? reg_pc(regs) : 0;
      // A software breakpoint traps after the int3 on x86-64 and at the BRK
      // on AArch64.
      const std::uint64_t trap_address = trap_address_for_pc(at);
      SoftwareBreakpoint* bp = breakpoint_at(trap_address);
      {
        // TEMPORARY (#244/#248): read-only stop classification diagnostics.
        const bool diag_exact = have_regs && breakpoint_at(at) != nullptr;
        const bool diag_minus4 = have_regs && kTrap.size() > 1 && at >= kTrap.size() &&
                                 breakpoint_at(at - kTrap.size()) != nullptr;
        const DiagMdscr diag_dbg = diag_mdscr(current_thread);
        const kern_return_t diag_set_kr = clear_single_step_state(current_thread);
        char diag_mem[32]{};
        if (have_regs) {
          diag_bytes(at, diag_mem, sizeof(diag_mem));
        } else {
          std::snprintf(diag_mem, sizeof(diag_mem), "no_regs");
        }
        std::fprintf(stderr,
                     "DIAG stop status=0x%x sig=%d stepping=%d susp=%d have_from=%d from_pc=0x%llx "
                     "pc=0x%llx trap=0x%llx exact=%d minus4=%d bp=%d flags=0x%llx "
                     "mdscr_kr=%d mdscr=0x%llx set_kr=%d bytes=%s\n",
                     status, sig, was_stepping ? 1 : 0, task_suspended ? 1 : 0,
                     diag_step_from_pc.has_value() ? 1 : 0,
                     static_cast<unsigned long long>(diag_step_from_pc.value_or(0)),
                     static_cast<unsigned long long>(at),
                     static_cast<unsigned long long>(trap_address), diag_exact ? 1 : 0,
                     diag_minus4 ? 1 : 0, bp != nullptr ? 1 : 0,
                     static_cast<unsigned long long>(have_regs ? reg_flags(regs) : 0),
                     static_cast<int>(diag_dbg.kr), static_cast<unsigned long long>(diag_dbg.value),
                     static_cast<int>(diag_set_kr), diag_mem);
        diag_step_from_pc.reset();
      }
      if (bp != nullptr && !was_stepping) {
        if (have_regs && trap_address != at) {
          reg_pc(regs) = trap_address;
          set_regs(regs);
        }
        at = trap_address;
        const SoftwareBreakpoint* internal_here = nullptr;
        for (const auto& candidate : breakpoints) {
          if (candidate.info.address == at && candidate.internal) {
            internal_here = &candidate;
            break;
          }
        }
        bool user_hit = false;
        for (auto& candidate : breakpoints) {
          if (candidate.info.address == at && !candidate.internal) {
            ++candidate.info.hit_count;
            user_hit = true;
          }
        }
        StopReason reason = StopReason::Breakpoint;
        std::string description = "breakpoint hit";
        if (!user_hit && internal_here != nullptr) {
          reason = internal_here->tag == "entry" ? StopReason::Entrypoint : StopReason::SingleStep;
          description =
              internal_here->tag == "entry" ? "stopped at program entry" : "step completed";
        }
        // A temporary breakpoint of a run that outlived its call (a step over
        // that timed out) keeps the run's frame condition: a hit from a deeper
        // activation is not the intended frame and must not end the run.
        bool keep_trap = false;
        if (!user_hit && internal_here != nullptr && pending_run.active &&
            pending_run.address == at) {
          NativeRegs here{};
          keep_trap =
              pending_run.frame_check && get_regs(here) && reg_sp(here) < pending_run.min_sp;
          if (!keep_trap) {
            pending_run.active = false;  // the intended frame (or no check)
          }
        } else if (pending_run.active) {
          pending_run.active = false;  // an unrelated stop ends the operation
        }
        if (keep_trap) {
          // Step past the trap and resume; the trap stays armed for the outer
          // frame, and wait() keeps waiting for the run's real stop.
          if (!single_step(kStepTimeoutMs)) {
            return true;  // report the step's own stop instead of guessing
          }
          if (auto resumed = continue_running(); !resumed) {
            stop = StopInfo{StopReason::SingleStep, thread_public_id(current_thread), at,
                            "step completed; the run could not be resumed", 0};
            return true;
          }
          return false;
        }
        (void)drop_internal_breakpoints();
        stop = StopInfo{reason, thread_public_id(current_thread), at, description, 0};
        return true;
      }
      if (was_stepping) {
        stop = StopInfo{StopReason::SingleStep, thread_public_id(current_thread), at, "single step",
                        0};
        return true;
      }
      // Not one of our traps: the target raised it, so it is delivered on resume.
      pending_signal = sig;
      stop = StopInfo{StopReason::Signal, thread_public_id(current_thread), at, "SIGTRAP", 0};
      return true;
    }
    const auto at = pc().value_or(0);
    {
      // TEMPORARY (#244/#248): read-only non-SIGTRAP stop diagnostics.
      const DiagMdscr diag_dbg = diag_mdscr(current_thread);
      const kern_return_t diag_set_kr = clear_single_step_state(current_thread);
      std::fprintf(stderr,
                   "DIAG stop_other status=0x%x sig=%d stepping=%d susp=%d have_from=%d "
                   "from_pc=0x%llx pc=0x%llx mdscr_kr=%d mdscr=0x%llx set_kr=%d\n",
                   status, sig, was_stepping ? 1 : 0, task_suspended ? 1 : 0,
                   diag_step_from_pc.has_value() ? 1 : 0,
                   static_cast<unsigned long long>(diag_step_from_pc.value_or(0)),
                   static_cast<unsigned long long>(at), static_cast<int>(diag_dbg.kr),
                   static_cast<unsigned long long>(diag_dbg.value), static_cast<int>(diag_set_kr));
      diag_step_from_pc.reset();
    }
    if (sig == SIGSTOP && pause_stops_outstanding > 0) {
      --pause_stops_outstanding;
      stop = StopInfo{StopReason::UserPause, thread_public_id(current_thread), at, "paused", 0};
      return true;
    }
    // Any other signal belongs to the target; deliver it when resumed.
    pending_signal = sig;
    stop = StopInfo{StopReason::Signal, thread_public_id(current_thread), at,
                    std::string("signal ") + strsignal(sig), sig};
    return true;
  }

  void handle_exit(int status) {
    const int code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    std::fprintf(stderr, "DIAG exit status=0x%x code=%d have_from=%d from_pc=0x%llx\n", status,
                 code, diag_step_from_pc.has_value() ? 1 : 0,
                 static_cast<unsigned long long>(diag_step_from_pc.value_or(0)));
    const std::string description =
        WIFEXITED(status) ? "process exited with code " + std::to_string(code)
                          : std::string("process killed by signal ") + strsignal(WTERMSIG(status));
    stop = StopInfo{StopReason::Exited, thread_public_id(current_thread), 0, description, code};
    state = SessionState::Exited;
    unreaped = -1;  // the exit is confirmed: nothing is left to check
    forget_process();
  }

  /// Complete the initialization PT_ATTACH's stop needs. The initial SIGSTOP
  /// can arrive after attach() timed out (in a later poll), and it is recorded
  /// before the main thread, the image and the translator are known; this
  /// selects the thread and fills the stop's thread id and address from it.
  void finish_attach() {
    if (!attach_pending) {
      return;
    }
    const std::vector<mach_port_t> threads = refresh_threads();
    if (!threads.empty()) {
      main_thread = threads.front();
      if (current_thread == MACH_PORT_NULL) {
        current_thread = threads.front();
      }
    }
    if (stop.reason != StopReason::None) {
      stop.thread_id = thread_public_id(current_thread);
      NativeRegs regs{};
      if (get_regs(regs)) {
        stop.address = reg_pc(regs);
      }
    }
    char path[PATH_MAX] = {};
    if (pid > 0 && ::proc_pidpath(pid, path, sizeof(path)) > 0) {
      executable = path;
    }
    if (!executable.empty()) {
      image.load(executable, page_size, kHostArch);
    }
    update_translator();
    attach_pending = false;
  }

  /// Wait up to `timeout_ms` (negative: forever) for the traced process to
  /// stop or exit. Returns false on timeout.
  bool wait(int timeout_ms) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (true) {
      if (pid <= 0) {
        return true;
      }
      int status = 0;
      const pid_t result = ::waitpid(pid, &status, WNOHANG);
      if (result == pid) {
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
          handle_exit(status);
          return true;
        }
        if (WIFSTOPPED(status)) {
          if (!handle_stop(status)) {
            continue;  // a rejected frame was stepped over and the run resumed
          }
          if (attach_pending) {
            finish_attach();
          }
          return true;
        }
        continue;
      }
      if (result < 0 && errno != EINTR) {
        // The pid is no longer waitable, which does not mean it no longer
        // exists. Remember it so terminate() keeps checking instead of
        // reporting success for a process it never confirmed dead.
        unreaped = pid;
        stop = StopInfo{StopReason::Exited, 0, 0,
                        std::string("lost the target: ") + std::strerror(errno), 0};
        state = SessionState::Exited;
        forget_process();
        return true;
      }
      if (timeout_ms >= 0 && std::chrono::steady_clock::now() >= deadline) {
        return false;
      }
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
  }

  // ---- execution control ---------------------------------------------------------

  /// Execute exactly one instruction from the current PC, stepping over a
  /// breakpoint that sits there. Leaves `stop` describing the result.
  /// Returns true when the step finished within `timeout_ms`, false when it is
  /// still running (its stop is then reported through poll_events), and an
  /// error when the step could not be started.
  Result<bool> single_step(int timeout_ms) {
    // PT_STEP steps the first thread of the task (XNU's get_firstthread), not
    // the thread the debugger selected. Refuse rather than report a step of
    // the wrong thread.
    if (main_thread != MACH_PORT_NULL && current_thread != MACH_PORT_NULL &&
        current_thread != main_thread) {
      return unsupported(
          "stepping a thread other than the first thread is not supported on macOS: "
          "PT_STEP steps the first thread");
    }
    auto here = pc();
    if (!here) {
      return make_error<bool>(Status::InternalError, "debug.step_failed",
                              "could not read the program counter");
    }
    SoftwareBreakpoint* lifted = breakpoint_at(*here);
    if (lifted != nullptr) {
      if (!uninsert(*lifted)) {
        return make_error<bool>(Status::InternalError, "debug.step_failed",
                                "could not restore the original instruction under the breakpoint");
      }
    }
    stepping = true;
    stepping_thread = current_thread;
    {
      // TEMPORARY (#244/#248): read-only snapshot right before PT_STEP.
      NativeRegs diag_regs{};
      const bool have_diag_regs = get_regs(diag_regs);
      const DiagMdscr diag_dbg = diag_mdscr(current_thread);
      char diag_mem[32]{};
      diag_bytes(*here, diag_mem, sizeof(diag_mem));
      std::fprintf(
          stderr,
          "DIAG step_begin before_pc=0x%llx lifted=%d susp=%d flags=0x%llx "
          "mdscr_kr=%d mdscr=0x%llx bytes=%s\n",
          static_cast<unsigned long long>(*here), lifted != nullptr ? 1 : 0, task_suspended ? 1 : 0,
          static_cast<unsigned long long>(have_diag_regs ? reg_flags(diag_regs) : 0),
          static_cast<int>(diag_dbg.kr), static_cast<unsigned long long>(diag_dbg.value), diag_mem);
      diag_step_from_pc = *here;
    }
    resume_task();
    if (::ptrace(PT_STEP, pid, reinterpret_cast<caddr_t>(1), pending_signal) != 0) {
      const int saved_errno = errno;
      std::fprintf(stderr, "DIAG step_pt_fail errno=%d\n", saved_errno);
      errno = saved_errno;
      Result<bool> failed = errno_error("debug.step_failed", "could not single-step the target");
      diag_step_from_pc.reset();
      stepping = false;
      stepping_thread = MACH_PORT_NULL;
      suspend_task();
      // The step was refused, so the trap that was lifted for it must be
      // armed again; otherwise the next continue runs past the breakpoint
      // because breakpoint_at() only finds inserted traps.
      if (lifted != nullptr && !insert(*lifted)) {
        return make_error<bool>(Status::InternalError, "debug.step_failed",
                                "could not single-step the target, and the breakpoint lifted for "
                                "it could not be re-armed");
      }
      return failed;
    }
    pending_signal = 0;
    state = SessionState::Running;
    const bool finished = wait(timeout_ms);
    if (pid > 0 && state == SessionState::Stopped) {
      reinsert_enabled();
    }
    {
      // TEMPORARY (#244/#248): read-only snapshot right after PT_STEP wait.
      const bool stopped = pid > 0 && state == SessionState::Stopped;
      const std::uint64_t after_pc = stopped ? pc().value_or(0) : 0;
      const DiagMdscr diag_dbg = stopped ? diag_mdscr(current_thread) : DiagMdscr{};
      char diag_mem[32]{};
      if (stopped) {
        diag_bytes(*here, diag_mem, sizeof(diag_mem));
      } else {
        std::snprintf(diag_mem, sizeof(diag_mem), "not_stopped");
      }
      std::fprintf(stderr,
                   "DIAG step_end finished=%d state=%d susp=%d before_pc=0x%llx after_pc=0x%llx "
                   "reason=%d mdscr_kr=%d mdscr=0x%llx bytes_at_before=%s\n",
                   finished ? 1 : 0, static_cast<int>(state), task_suspended ? 1 : 0,
                   static_cast<unsigned long long>(*here),
                   static_cast<unsigned long long>(after_pc), static_cast<int>(stop.reason),
                   static_cast<int>(diag_dbg.kr), static_cast<unsigned long long>(diag_dbg.value),
                   diag_mem);
    }
    return finished;
  }

  Result<bool> continue_running() {
    auto here = pc();
    const bool stepped_off = here && breakpoint_at(*here) != nullptr;
    if (stepped_off) {
      // Step off the breakpoint first so it stays armed for the next pass.
      auto stepped = single_step(kStepTimeoutMs);
      if (!stepped) {
        return stepped;  // the breakpoint could not be stepped over: do not resume into it
      }
      if (pid <= 0 || state != SessionState::Stopped) {
        return true;  // exited or still running the stepped instruction
      }
      if (stop.reason == StopReason::Breakpoint || stop.reason == StopReason::Signal ||
          stop.reason == StopReason::Exception) {
        return true;  // something more interesting happened during the step
      }
    }
    // A breakpoint that could not be re-armed during the step must not be run past.
    if (armed_incomplete && !reinsert_enabled()) {
      return make_error<bool>(Status::InvalidInput, "debug.breakpoint_failed",
                              "cannot resume: an enabled breakpoint could not be re-armed");
    }
    {
      // TEMPORARY (#244/#248): read-only snapshot right before PT_CONTINUE.
      const std::uint64_t cont_pc = pc().value_or(0);
      const DiagMdscr diag_dbg = diag_mdscr(current_thread);
      char diag_mem[32]{};
      diag_bytes(cont_pc, diag_mem, sizeof(diag_mem));
      std::fprintf(stderr,
                   "DIAG cont_begin stepped_off=%d pc=0x%llx susp=%d pending_sig=%d "
                   "armed_inc=%d mdscr_kr=%d mdscr=0x%llx bytes=%s\n",
                   stepped_off ? 1 : 0, static_cast<unsigned long long>(cont_pc),
                   task_suspended ? 1 : 0, pending_signal, armed_incomplete ? 1 : 0,
                   static_cast<int>(diag_dbg.kr), static_cast<unsigned long long>(diag_dbg.value),
                   diag_mem);
    }
    resume_task();
    if (::ptrace(PT_CONTINUE, pid, reinterpret_cast<caddr_t>(1), pending_signal) != 0) {
      return errno_error("debug.resume_failed", "could not resume the target");
    }
    pending_signal = 0;
    state = SessionState::Running;
    stop = StopInfo{};
    return true;
  }

  /// Run until `address` is reached by the frame that started this call. With
  /// `frame_check`, a stop at the address that comes from a deeper activation
  /// (recursion reaching the same return address with the stack pointer still
  /// below the starting one) is passed over and the run continues.
  Result<bool> run_to(std::uint64_t address, const char* tag, int timeout_ms, bool frame_check) {
    std::uint64_t min_sp = 0;
    if (frame_check) {
      NativeRegs start{};
      if (get_regs(start)) {
        min_sp = reg_sp(start);
      }
    }
    SoftwareBreakpoint temp;
    temp.info.address = address;
    temp.internal = true;
    temp.tag = tag;
    if (SoftwareBreakpoint* existing = breakpoint_at(address)) {
      // Share the user's trap; its saved bytes are the real originals.
      temp.original = existing->original;
      temp.inserted = true;
      breakpoints.push_back(temp);
    } else {
      breakpoints.push_back(temp);
      if (!insert(breakpoints.back())) {
        if (breakpoints.back().inserted) {
          // The trap could not be taken back out: keep the record so detach
          // restores it, and never arm it again.
          breakpoints.back().info.enabled = false;
        } else {
          breakpoints.pop_back();
        }
        return make_error<bool>(Status::InvalidInput, "debug.breakpoint_failed",
                                "could not place a temporary breakpoint");
      }
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    // If the run outlives this call, the trap and its frame condition must
    // outlive it too: a later poll applies the same check (see handle_stop).
    pending_run = PendingRun{true, address, min_sp, frame_check, tag};
    auto resumed = continue_running();
    if (!resumed) {
      pending_run.active = false;
      (void)drop_internal_breakpoints();
      return resumed;
    }
    while (true) {
      if (state == SessionState::Running) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - std::chrono::steady_clock::now());
        if (!wait(static_cast<int>(std::max<std::int64_t>(left.count(), 0)))) {
          break;  // still running at the deadline; the temporary breakpoint stays for poll_events
        }
      }
      if (state != SessionState::Stopped || stop.reason != StopReason::SingleStep ||
          stop.address != address) {
        break;  // some other stop (or exit): report it
      }
      NativeRegs here{};
      if (!frame_check || !get_regs(here) || reg_sp(here) >= min_sp) {
        break;
      }
      // A deeper activation reached the address: keep going to the outer one.
      resumed = continue_running();
      if (!resumed) {
        pending_run.active = false;
        (void)drop_internal_breakpoints();
        return resumed;
      }
    }
    if (state != SessionState::Running) {
      // The stop may have come from something else (a signal, a user breakpoint,
      // exit): a temporary breakpoint must not outlive the run that placed it.
      pending_run.active = false;
      (void)drop_internal_breakpoints();
    }
    return true;
  }

  Result<bool> detach_now() {
    if (pid <= 0) {
      unreaped = -1;  // the user gives up the target: no later terminate check
      return true;
    }
    if (state == SessionState::Running) {
      if (::kill(pid, SIGSTOP) == 0) {
        ++pause_stops_outstanding;
      }
      if (!wait(kStepTimeoutMs) || pid <= 0) {
        return pid <= 0 ? Result<bool>(true)
                        : make_error<bool>(Status::InternalError, "debug.detach_failed",
                                           "target did not stop for detach");
      }
    }
    bool restored = true;
    for (auto& bp : breakpoints) {
      if (!uninsert(bp)) {
        restored = false;
      }
    }
    if (!restored) {
      // Detaching now would leave a trap in the target that nothing reports.
      return make_error<bool>(Status::InternalError, "debug.detach_failed",
                              "could not restore the original bytes of a breakpoint; the target "
                              "was not detached");
    }
    resume_task();
    if (::ptrace(PT_DETACH, pid, reinterpret_cast<caddr_t>(1), 0) != 0) {
      return errno_error("debug.detach_failed", "could not detach from the target");
    }
    unreaped = -1;
    forget_process();
    return true;
  }

  /// If the PC is inside its function's prologue, before the frame pointer
  /// has been set up, find the return address from the stack pointer by
  /// replaying the prologue instructions already executed. Returns nullopt
  /// when the frame pointer is already established (or nothing is known).
  std::optional<std::uint64_t> prologue_return_address(NativeRegs& regs) const {
    const std::uint64_t here = reg_pc(regs);
    const std::uint64_t static_pc = translator.runtime_to_static(here);
    if (static_pc == here && translator.runtime_base != translator.static_base) {
      return std::nullopt;
    }
    const auto start_static = image.function_start(static_pc);
    if (!start_static || static_pc - *start_static > 64) {
      return std::nullopt;
    }
    const std::uint64_t start = translator.static_to_runtime(*start_static);
    std::vector<std::byte> code(static_cast<std::size_t>(here - start));
    if (!code.empty() && !raw_read(start, code.data(), code.size())) {
      return std::nullopt;
    }
    native::hide_breakpoints(breakpoints, start, code);
    auto decoder = Decoder::create(kHostArch, Endian::Little);
    if (!decoder) {
      return std::nullopt;
    }
#if defined(__x86_64__)
    std::uint64_t sp_delta = 0;  // bytes pushed since entry
#else
    // Stack pointer minus the entry stack pointer, after the replayed
    // instructions, and the entry-relative address of the stored x30.
    std::int64_t sp_delta = 0;
    std::optional<std::int64_t> link_slot;
#endif
    std::size_t offset = 0;
    while (offset < code.size()) {
      auto insn = decoder.value().decode_one(std::span<const std::byte>(code).subspan(offset),
                                             start + offset);
      if (!insn || insn.value().length == 0) {
        return std::nullopt;
      }
      const auto& i = insn.value();
      const auto& ops = i.structured_operands;
#if defined(__x86_64__)
      if (i.mnemonic == "push") {
        sp_delta += 8;
      } else if (i.mnemonic == "sub" && ops.size() == 2 && ops[0].reg == "rsp" &&
                 ops[1].kind == OperandKind::Immediate) {
        sp_delta += static_cast<std::uint64_t>(ops[1].immediate);
      } else if (i.mnemonic == "mov" && ops.size() == 2 && ops[0].reg == "rbp" &&
                 ops[1].reg == "rsp") {
        return std::nullopt;  // frame established: [rbp + 8] is right
      }
#else
      if (i.mnemonic == "stp" && ops.size() >= 3 && ops[0].reg == "x29" && ops[1].reg == "x30" &&
          ops[2].kind == OperandKind::Memory && ops[2].memory.base == "sp") {
        // x30 sits at (sp before the store) + displacement + 8. A pre-indexed
        // form (`[sp, #-16]!`) moves sp first; the store address is then the
        // new sp, which is the same entry-relative slot. Post-indexed stores
        // are not replayed.
        if (ops[2].memory.post_index) {
          return std::nullopt;
        }
        link_slot = sp_delta + ops[2].memory.displacement + 8;
        if (ops[2].memory.writeback) {
          sp_delta += ops[2].memory.displacement;
        }
      } else if (i.mnemonic == "sub" && ops.size() == 3 && ops[0].reg == "sp" &&
                 ops[1].reg == "sp" && ops[2].kind == OperandKind::Immediate) {
        sp_delta -= ops[2].immediate;
      } else if (i.mnemonic == "mov" && i.operands.find("x29, sp") != std::string::npos) {
        return std::nullopt;
      }
#endif
      offset += i.length;
    }
    std::uint64_t value = 0;
#if defined(__x86_64__)
    if (!raw_read(reg_sp(regs) + sp_delta, &value, sizeof(value))) {
      return std::nullopt;
    }
#else
    if (link_slot) {
      // The entry stack pointer is the current one minus what the replayed
      // prologue moved it by; the saved x30 lives at its entry-relative slot.
      const auto entry_sp =
          static_cast<std::uint64_t>(static_cast<std::int64_t>(reg_sp(regs)) - sp_delta);
      const std::uint64_t slot = entry_sp + static_cast<std::uint64_t>(*link_slot);
      if (!raw_read(slot, &value, sizeof(value))) {
        return std::nullopt;
      }
    } else {
      value = regs.__lr;
    }
#endif
    // Process entry points (_start) have no caller: what sits at [sp] is argc.
    return is_code_address(value) ? std::optional<std::uint64_t>(value) : std::nullopt;
  }

  /// Where the current function returns to: from the prologue replay when
  /// the frame is not set up yet, else [fp + 8] (both ABIs). Code without
  /// frame pointers has no reliable answer.
  std::optional<std::uint64_t> return_address(NativeRegs& regs) const {
    if (auto early = prologue_return_address(regs)) {
      return early;
    }
    std::uint64_t value = 0;
    const std::uint64_t fp = reg_fp(regs);
    if (fp == 0 || !raw_read(fp + 8, &value, sizeof(value)) || !is_code_address(value)) {
      return std::nullopt;
    }
    return value;
  }

  Result<bool> require_stopped(const char* action) const {
    if (pid <= 0 || state != SessionState::Stopped) {
      return native::invalid_state(std::string("cannot ") + action +
                                   " unless the target is stopped");
    }
    return true;
  }
};

LocalDebugAdapter::LocalDebugAdapter() : impl_(std::make_unique<Impl>()) {}
LocalDebugAdapter::~LocalDebugAdapter() = default;

SessionState LocalDebugAdapter::state() const noexcept {
  return impl_->state;
}

const AddressTranslator& LocalDebugAdapter::address_translator() const noexcept {
  return impl_->translator;
}

DebugCapabilities LocalDebugAdapter::capabilities() const noexcept {
  DebugCapabilities caps;
  caps.can_launch = true;
  caps.can_attach = true;
  caps.can_step = true;
  caps.can_read_memory = true;
  caps.can_write_memory = true;
  caps.can_software_breakpoints = true;
  caps.can_hardware_breakpoints = false;
  caps.can_hardware_watchpoints = false;
  return caps;
}

Result<bool> LocalDebugAdapter::launch(const LaunchConfig& config) {
  Impl& d = *impl_;
  if (auto released = d.release_for_new_session(); !released) {
    return released;
  }
  d.stop = StopInfo{};
  if (config.binary_path.empty()) {
    d.state = SessionState::Error;
    return make_error<bool>(Status::InvalidInput, "debug.invalid_path",
                            "binary path cannot be empty");
  }
  if (::access(config.binary_path.c_str(), X_OK) != 0) {
    d.state = SessionState::Error;
    return make_error<bool>(Status::InvalidInput, "debug.file_not_executable",
                            "binary file not found or not executable: " + config.binary_path);
  }
  // A universal (fat) binary is loaded as its host slice, so the architecture
  // check below compares the slice that actually runs.
  d.image.load(config.binary_path, d.page_size, kHostArch);
  if (d.image.image && d.image.image->architecture != kHostArch) {
    d.state = SessionState::Error;
    return make_error<bool>(Status::Unsupported, "debug.architecture_mismatch",
                            "the binary's architecture does not match this host");
  }

  // Everything the child needs is prepared before fork(): after it only
  // async-signal-safe calls are allowed.
  std::vector<std::string> env_storage;
  for (const auto& [key, value] : config.environment) {
    env_storage.push_back(key + "=" + value);
  }
  std::vector<char*> argv;
  argv.push_back(const_cast<char*>(config.binary_path.c_str()));
  for (const auto& arg : config.arguments) {
    argv.push_back(const_cast<char*>(arg.c_str()));
  }
  argv.push_back(nullptr);
  std::vector<char*> envp;
  for (char** e = environ; e != nullptr && *e != nullptr; ++e) {
    // A configured variable replaces an inherited one: getenv in the target
    // returns the first match, so the inherited copy must not survive.
    const std::string inherited(*e);
    const std::string key = inherited.substr(0, inherited.find('='));
    const bool replaced = std::any_of(config.environment.begin(), config.environment.end(),
                                      [&](const auto& setting) { return setting.first == key; });
    if (!replaced) {
      envp.push_back(*e);
    }
  }
  for (auto& entry : env_storage) {
    envp.push_back(entry.data());
  }
  envp.push_back(nullptr);
  const char* cwd = config.working_directory.empty() ? nullptr : config.working_directory.c_str();
  // The child changes directory before exec, so the program is named by its
  // absolute path (a relative one would no longer resolve after the chdir).
  std::error_code path_ec;
  const std::filesystem::path absolute_binary =
      std::filesystem::absolute(config.binary_path, path_ec);
  const std::string exec_path = path_ec ? config.binary_path : absolute_binary.string();

  d.state = SessionState::Launching;
  const pid_t child = ::fork();
  if (child < 0) {
    d.state = SessionState::Error;
    return errno_error("debug.fork_failed", "could not fork");
  }
  if (child == 0) {
    if (::ptrace(PT_TRACE_ME, 0, nullptr, 0) != 0) {
      ::_exit(126);
    }
    if (cwd != nullptr && ::chdir(cwd) != 0) {
      ::_exit(126);
    }
    ::execve(exec_path.c_str(), argv.data(), envp.data());
    ::_exit(127);
  }

  d.pid = child;
  d.launched = true;
  d.executable = config.binary_path;
  int status = 0;
  bool reported = false;
  {
    // Bounded wait for the exec stop: a child that never reports one must
    // fail the launch instead of hanging it (and must not be left behind
    // traced, which the kill + bounded reap below takes care of).
    const auto deadline =
        std::chrono::steady_clock::now() + std::chrono::milliseconds(kEntryTimeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
      const pid_t result = ::waitpid(child, &status, WNOHANG);
      if (result == child) {
        reported = true;
        break;
      }
      if (result < 0 && errno != EINTR) {
        break;
      }
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
  }
  if (!reported || !WIFSTOPPED(status) || WSTOPSIG(status) != SIGTRAP) {
    // The child exited before the exec stop (for example execve failed), or
    // never reported one within the deadline.
    const int code = reported && WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    const bool gone = d.abandon_child(child);
    d.state = SessionState::Error;
    return make_error<bool>(
        Status::InternalError, "debug.launch_failed",
        "the target did not reach exec (exit status " + std::to_string(code) + ")" +
            (gone ? std::string() : "; the child is still alive, terminate it"));
  }
  // PT_TRACE_ME stops the child before the new image's first instruction
  // (in dyld), already mapped. The Mach task port is what lets us read,
  // patch and inspect it from here on.
  if (auto acquired = d.acquire_task(); !acquired) {
    const bool gone = d.abandon_child(child);
    d.state = SessionState::Error;
    if (gone) {
      return Result<bool>(acquired.diagnostic());
    }
    return make_error<bool>(
        Status::InternalError, "debug.launch_failed",
        acquired.diagnostic().message + "; the child is still alive, terminate it");
  }
  d.state = SessionState::Stopped;
  d.suspend_task();
  std::vector<mach_port_t> threads = d.refresh_threads();
  // At the exec stop only the main thread exists; if task_threads has not
  // settled yet, retry briefly rather than leaving main/current unset
  // (threads() would then report the main thread under a synthetic id and
  // callers taking its front() entry would get the wrong process id).
  for (int attempt = 0; threads.empty() && attempt < 20; ++attempt) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    threads = d.refresh_threads();
  }
  if (!threads.empty()) {
    d.main_thread = threads.front();
    d.current_thread = threads.front();
  }
  d.update_translator();

  const std::uint64_t entry = d.image.image && d.image.image->has_entry_point()
                                  ? d.translator.static_to_runtime(d.image.image->entry_point)
                                  : 0;
  if (entry == 0) {
    // Without a known entry, stop where exec left us (in dyld).
    d.stop = StopInfo{StopReason::Entrypoint, d.thread_public_id(d.current_thread),
                      d.pc().value_or(0), "stopped after exec (program entry unknown)", 0};
    if (!config.stop_at_entry) {
      return d.continue_running();
    }
    return true;
  }
  if (const auto exec_pc = d.pc(); exec_pc && *exec_pc == entry) {
    // exec stopped already at the program entry: that is the entry stop.
    d.stop = StopInfo{StopReason::Entrypoint, d.thread_public_id(d.current_thread), entry,
                      "stopped at program entry", 0};
    if (!config.stop_at_entry) {
      return d.continue_running();
    }
    return true;
  }
  if (!config.stop_at_entry) {
    return d.continue_running();
  }
  auto ran = d.run_to(entry, "entry", kEntryTimeoutMs, false);
  if (!ran) {
    return ran;
  }
  if (d.state == SessionState::Running) {
    return make_error<bool>(Status::InternalError, "debug.entry_timeout",
                            "the target did not reach its entry point; it is still running");
  }
  if (d.state == SessionState::Exited) {
    return make_error<bool>(
        Status::InternalError, "debug.exited_before_entry",
        "the target exited before reaching its entry point: " + d.stop.description);
  }
  if (d.stop.reason != StopReason::Entrypoint) {
    // Something else stopped the target first (a signal, a breakpoint). The
    // session stays stopped so the caller can inspect it; this is not a
    // successful stop at the entry point.
    return make_error<bool>(Status::InternalError, "debug.entry_interrupted",
                            "the target stopped before its entry point: " + d.stop.description);
  }
  return true;
}

Result<bool> LocalDebugAdapter::attach(std::uint32_t pid) {
  Impl& d = *impl_;
  if (auto released = d.release_for_new_session(); !released) {
    return released;
  }
  d.stop = StopInfo{};
  // The previous session's image and path must not describe this target: an
  // attach that cannot name its executable then has no image, not a stale one.
  d.executable.clear();
  d.image = native::StaticImage{};
  if (pid == 0) {
    d.state = SessionState::Error;
    return make_error<bool>(Status::InvalidInput, "debug.invalid_pid", "cannot attach to pid 0");
  }
  if (static_cast<pid_t>(pid) == ::getpid()) {
    d.state = SessionState::Error;
    return make_error<bool>(Status::InvalidInput, "debug.invalid_pid",
                            "cannot attach to the debugger itself");
  }
  d.state = SessionState::Attaching;
  d.pid = static_cast<pid_t>(pid);
  if (auto acquired = d.acquire_task(); !acquired) {
    d.pid = -1;
    d.state = SessionState::Error;
    return Result<bool>(acquired.diagnostic());
  }
  d.launched = false;
  d.pause_stops_outstanding = 1;  // PT_ATTACH stops the target with SIGSTOP
  int attach_result = 0;
  {
    // PT_ATTACH is deprecated in favour of PT_ATTACHEXC, which delivers stops
    // as Mach exceptions; this backend consumes waitpid stops (see the file
    // header), so the deprecated request is used deliberately here.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    attach_result = ::ptrace(PT_ATTACH, d.pid, nullptr, 0);
#pragma clang diagnostic pop
  }
  if (attach_result == 0) {
    d.attach_pending = true;
  } else {
    const int saved = errno;
    (void)::mach_port_deallocate(mach_task_self(), d.task);
    d.task = MACH_PORT_NULL;
    d.pid = -1;
    d.pause_stops_outstanding = 0;
    d.state = SessionState::Error;
    if (saved == EPERM || saved == EACCES) {
      return make_error<bool>(
          Status::PermissionDenied, "debug.permission_denied",
          "ptrace attach was refused; attaching on macOS needs the same user id and "
          "the com.apple.security.cs.debugger entitlement or root (sudo)");
    }
    errno = saved;
    return errno_error("debug.attach_failed", "could not attach");
  }
  if (!d.wait(kEntryTimeoutMs)) {
    // The target is attached (and will stop with the SIGSTOP PT_ATTACH sent),
    // so the session stays recoverable: poll for the stop, then detach or
    // terminate. Forgetting the process here would leave it traced and unowned.
    d.state = SessionState::Running;
    return make_error<bool>(Status::InternalError, "debug.attach_pending",
                            "attached, but the target has not stopped yet; poll for the stop, "
                            "then detach or terminate");
  }
  if (d.pid <= 0) {
    d.attach_pending = false;
    d.state = SessionState::Error;
    return make_error<bool>(Status::InternalError, "debug.attach_failed",
                            "the target exited during attach");
  }
  // The initial stop was recorded before the main thread was known, so its
  // thread id was synthetic and its address possibly zero: finish it now,
  // exactly as a stop that arrives through a later poll is finished.
  d.finish_attach();
  return true;
}

Result<bool> LocalDebugAdapter::detach() {
  Impl& d = *impl_;
  if (d.pid <= 0) {
    d.state = SessionState::Detached;
    return true;
  }
  auto detached = d.detach_now();
  if (!detached) {
    return detached;
  }
  d.state = SessionState::Detached;
  d.stop = StopInfo{};
  return true;
}

Result<bool> LocalDebugAdapter::terminate() {
  Impl& d = *impl_;
  // The pid this call owns, read before the kill loop: wait() may clear `pid`
  // (a lost target, or a reaped exit), and a cleared pid is not evidence that
  // the process is gone. `unreaped` carries one a previous call could not
  // confirm, so a retry keeps checking it.
  const pid_t owned = d.pid > 0 ? d.pid : d.unreaped;
  if (owned > 0) {
    d.state = SessionState::Terminating;
    // Bounded rounds of kill + reap: an unbounded wait(-1) here hangs the
    // caller forever if the kill does not take effect on a stopped target
    // (see Impl::kill_target). Three rounds also cover a target that stops
    // again (for example at a signal) instead of dying on the first kill.
    for (int round = 0; round < 3 && d.pid > 0; ++round) {
      d.kill_target();
      d.wait(kEntryTimeoutMs);
    }
    // Only claim Exited once the process owned at entry is actually gone: a
    // stop left it a zombie or alive while `pid` was already cleared. On
    // failure the pid is kept, so a later terminate can retry.
    if (!d.ensure_dead(owned, 2000)) {
      d.unreaped = owned;
      d.state = SessionState::Error;
      return make_error<bool>(Status::InternalError, "debug.kill_failed",
                              "target " + std::to_string(owned) + " did not die after SIGKILL");
    }
    d.unreaped = -1;
    d.forget_process();
  }
  d.state = SessionState::Exited;
  return true;
}

Result<bool> LocalDebugAdapter::resume() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("resume"); !ok) {
    return ok;
  }
  if (auto ok = d.ensure_armed("resume"); !ok) {
    return ok;
  }
  return d.continue_running();
}

Result<bool> LocalDebugAdapter::pause() {
  Impl& d = *impl_;
  if (d.pid <= 0 || d.state != SessionState::Running) {
    return native::invalid_state("cannot pause unless the target is running");
  }
  if (::kill(d.pid, SIGSTOP) != 0) {
    return errno_error("debug.pause_failed", "could not stop the target");
  }
  ++d.pause_stops_outstanding;
  d.wait(kStepTimeoutMs);
  if (d.state == SessionState::Running) {
    // The SIGSTOP is queued and stays counted: its stop is reported as a user
    // pause by a later poll_events or wait_for_event.
    return make_error<bool>(Status::InternalError, "debug.pause_pending",
                            "pause was sent; the target has not stopped yet");
  }
  return true;
}

Result<bool> LocalDebugAdapter::step_into() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("step"); !ok) {
    return ok;
  }
  if (auto ok = d.ensure_armed("step"); !ok) {
    return ok;
  }
  auto stepped = d.single_step(kStepTimeoutMs);
  if (!stepped) {
    return stepped;
  }
  return true;
}

Result<bool> LocalDebugAdapter::step_over() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("step"); !ok) {
    return ok;
  }
  if (auto ok = d.ensure_armed("step"); !ok) {
    return ok;
  }
  const auto here = d.pc();
  if (!here) {
    return errno_error("debug.step_failed", "could not read the program counter");
  }
  std::array<std::byte, 16> bytes{};
  if (!d.raw_read(*here, bytes.data(), bytes.size())) {
    return step_into();
  }
  std::vector<std::byte> visible(bytes.begin(), bytes.end());
  native::hide_breakpoints(d.breakpoints, *here, visible);
  auto decoder = Decoder::create(kHostArch, Endian::Little);
  if (!decoder) {
    return step_into();
  }
  auto instruction = decoder.value().decode_one(visible, *here);
  if (!instruction || instruction.value().classification != InstructionClass::Call) {
    return step_into();
  }
  return d.run_to(*here + instruction.value().length, "step", kStepTimeoutMs, true);
}

Result<bool> LocalDebugAdapter::step_out() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("step out"); !ok) {
    return ok;
  }
  if (auto ok = d.ensure_armed("step out"); !ok) {
    return ok;
  }
  NativeRegs regs{};
  if (!d.get_regs(regs)) {
    return errno_error("debug.step_failed", "could not read registers");
  }
  auto return_address = d.return_address(regs);
  if (!return_address) {
    return unsupported("step out needs a frame pointer chain; none was found at this location");
  }
  return d.run_to(*return_address, "step", kStepTimeoutMs, true);
}

Result<Breakpoint> LocalDebugAdapter::set_breakpoint(std::uint64_t address) {
  Impl& d = *impl_;
  for (auto& bp : d.breakpoints) {
    if (!bp.internal && bp.info.address == address) {
      if (!bp.info.enabled) {
        // A record kept after its arm failed: success is reported only once it
        // is armed and verified, otherwise the record keeps its ownership.
        if (d.pid > 0 && d.arm_kept_record(bp)) {
          bp.info.enabled = true;
          return bp.info;
        }
        return make_error<Breakpoint>(Status::InvalidInput, "debug.breakpoint_failed",
                                      "a breakpoint at that address is kept but could not be "
                                      "armed; remove it and set it again");
      }
      // A breakpoint kept from an earlier session (or lifted by a failed step)
      // is armed again here, not just reported.
      if (!bp.inserted && d.pid > 0 && !d.insert(bp)) {
        return make_error<Breakpoint>(Status::InvalidInput, "debug.breakpoint_failed",
                                      "could not write a breakpoint at that address (unmapped?)");
      }
      return bp.info;
    }
  }
  if (d.pid <= 0) {
    return make_error<Breakpoint>(Status::InvalidInput, "debug.invalid_state",
                                  "no target is running; launch or attach first");
  }
  if (kTrap.size() == 4 && (address & 3U) != 0) {
    // AArch64 instructions are word-aligned; a BRK planted mid-instruction
    // would corrupt the code around it.
    return make_error<Breakpoint>(Status::InvalidInput, "debug.breakpoint_unaligned",
                                  "AArch64 breakpoints must be 4-byte aligned");
  }
  SoftwareBreakpoint bp;
  bp.info.id = d.next_breakpoint_id++;
  bp.info.address = address;
  bp.info.enabled = true;
  // An internal breakpoint may already have patched this address.
  SoftwareBreakpoint* existing = d.breakpoint_at(address);
  if (existing != nullptr) {
    bp.original = existing->original;
    bp.inserted = true;
  } else if (!d.insert(bp)) {
    if (bp.inserted) {
      // The trap could not be taken back out: keep the record so detach
      // restores it, and never arm it again.
      bp.info.enabled = false;
      d.breakpoints.push_back(bp);
    }
    return make_error<Breakpoint>(Status::InvalidInput, "debug.breakpoint_failed",
                                  "could not write a breakpoint at that address (unmapped?)");
  }
  d.breakpoints.push_back(bp);
  return bp.info;
}

Result<bool> LocalDebugAdapter::remove_breakpoint(std::uint64_t id_or_address) {
  Impl& d = *impl_;
  for (auto it = d.breakpoints.begin(); it != d.breakpoints.end(); ++it) {
    if (it->internal || (it->info.id != id_or_address && it->info.address != id_or_address)) {
      continue;
    }
    const std::uint64_t address = it->info.address;
    bool shared = false;
    for (const auto& other : d.breakpoints) {
      if (&other != &*it && other.info.address == address && other.inserted) {
        shared = true;
      }
    }
    if (!shared && d.pid > 0 && !d.uninsert(*it)) {
      return errno_error("debug.breakpoint_failed", "could not restore the original bytes");
    }
    d.breakpoints.erase(it);
    return true;
  }
  return make_error<bool>(Status::InvalidInput, "debug.breakpoint_not_found",
                          "breakpoint does not exist");
}

Result<std::vector<std::byte>> LocalDebugAdapter::read_memory(std::uint64_t address,
                                                              std::size_t size) {
  Impl& d = *impl_;
  if (d.pid <= 0 || d.state != SessionState::Stopped) {
    return make_error<std::vector<std::byte>>(Status::InvalidInput, "debug.invalid_state",
                                              "memory can only be read while stopped");
  }
  if (size > kMaxRead) {
    return make_error<std::vector<std::byte>>(Status::ResourceLimit, "debug.read_too_large",
                                              "memory reads are limited to 16 MiB");
  }
  std::vector<std::byte> bytes(size);
  if (size != 0 && !d.raw_read(address, bytes.data(), size)) {
    return make_error<std::vector<std::byte>>(Status::InvalidInput, "debug.memory_unreadable",
                                              "the address range is not readable in the target");
  }
  native::hide_breakpoints(d.breakpoints, address, bytes);
  return bytes;
}

Result<std::size_t> LocalDebugAdapter::write_memory(std::uint64_t address,
                                                    std::span<const std::byte> data) {
  Impl& d = *impl_;
  if (d.pid <= 0 || d.state != SessionState::Stopped) {
    return make_error<std::size_t>(Status::InvalidInput, "debug.invalid_state",
                                   "memory can only be written while stopped");
  }
  const WriteOutcome outcome = d.raw_write(address, data.data(), data.size());
  if (outcome == WriteOutcome::Failed) {
    return make_error<std::size_t>(Status::InvalidInput, "debug.memory_unwritable",
                                   "the address range is not writable in the target");
  }
  const std::vector<std::byte> written(data.begin(), data.end());
  bool rearmed = true;
  for (std::size_t index : native::absorb_write(d.breakpoints, address, written)) {
    SoftwareBreakpoint& bp = d.breakpoints[index];
    if (d.raw_write(bp.info.address, kTrap.data(), kTrap.size()) == WriteOutcome::Failed) {
      // The breakpoint now holds the user's bytes as its originals and is no
      // longer armed; say so rather than claiming it still stops the target.
      bp.inserted = false;
      rearmed = false;
    }
  }
  if (!rearmed) {
    return make_error<std::size_t>(Status::InternalError, "debug.breakpoint_rearm_failed",
                                   "the memory was written, but a breakpoint overlapping it "
                                   "could not be armed again");
  }
  if (outcome == WriteOutcome::WrittenUnrestored) {
    return make_error<std::size_t>(Status::InternalError, "debug.protection_restore_failed",
                                   "the memory was written, but the page protection could not "
                                   "be restored");
  }
  return data.size();
}

Result<std::vector<RegisterValue>> LocalDebugAdapter::read_registers() {
  Impl& d = *impl_;
  if (d.pid <= 0 || d.state != SessionState::Stopped) {
    return make_error<std::vector<RegisterValue>>(Status::InvalidInput, "debug.invalid_state",
                                                  "registers can only be read while stopped");
  }
  NativeRegs regs{};
  if (!d.get_regs(regs)) {
    return make_error<std::vector<RegisterValue>>(Status::InternalError, "debug.registers_failed",
                                                  "thread_get_state failed");
  }
  std::vector<RegisterValue> out;
#if defined(__x86_64__)
  for (const RegisterSlot& slot : kRegisterSlots) {
    out.push_back(RegisterValue{slot.name, regs.*slot.field, 8});
  }
#else
  for (int i = 0; i < 29; ++i) {
    out.push_back(RegisterValue{"x" + std::to_string(i), regs.__x[i], 8});
  }
  out.push_back(RegisterValue{"x29", regs.__fp, 8});
  out.push_back(RegisterValue{"x30", regs.__lr, 8});
  out.push_back(RegisterValue{"sp", regs.__sp, 8});
  out.push_back(RegisterValue{"pc", regs.__pc, 8});
  // Mach calls this field cpsr; the Linux backend reports it as pstate.
  out.push_back(RegisterValue{"pstate", regs.__cpsr, 8});
#endif
  return out;
}

Result<bool> LocalDebugAdapter::write_register(const std::string& name, std::uint64_t value) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("write registers"); !ok) {
    return ok;
  }
  NativeRegs regs{};
  if (!d.get_regs(regs)) {
    return make_error<bool>(Status::InternalError, "debug.registers_failed",
                            "thread_get_state failed");
  }
  bool found = false;
#if defined(__x86_64__)
  for (const RegisterSlot& slot : kRegisterSlots) {
    if (name == slot.name) {
      regs.*slot.field = value;
      found = true;
    }
  }
#else
  if (name == "sp") {
    regs.__sp = value;
    found = true;
  } else if (name == "pc") {
    regs.__pc = value;
    found = true;
  } else if (name == "pstate") {
    regs.__cpsr = value;
    found = true;
  } else if (name == "x29") {
    regs.__fp = value;
    found = true;
  } else if (name == "x30") {
    regs.__lr = value;
    found = true;
  } else if (name.size() >= 2 && name.size() <= 3 && name[0] == 'x' &&
             std::all_of(name.begin() + 1, name.end(),
                         [](char c) { return c >= '0' && c <= '9'; })) {
    // The length is bounded first, so the conversion cannot overflow.
    const int index = std::atoi(name.c_str() + 1);
    if (index >= 0 && index < 29 && name == "x" + std::to_string(index)) {
      regs.__x[index] = value;
      found = true;
    }
  }
#endif
  if (!found) {
    return make_error<bool>(Status::InvalidInput, "debug.unknown_register",
                            "unknown register '" + name + "'");
  }
  if (!d.set_regs(regs)) {
    return make_error<bool>(Status::InternalError, "debug.registers_failed",
                            "thread_set_state failed");
  }
  return true;
}

Result<std::vector<StackFrame>> LocalDebugAdapter::call_stack() {
  Impl& d = *impl_;
  if (d.pid <= 0 || d.state != SessionState::Stopped) {
    return make_error<std::vector<StackFrame>>(Status::InvalidInput, "debug.invalid_state",
                                               "the call stack can only be read while stopped");
  }
  NativeRegs regs{};
  if (!d.get_regs(regs)) {
    return make_error<std::vector<StackFrame>>(Status::InternalError, "debug.registers_failed",
                                               "thread_get_state failed");
  }
  const auto maps = d.regions();
  auto module_of = [&](std::uint64_t address) {
    for (const Mapping& mapping : maps) {
      if (address >= mapping.start && address < mapping.end) {
        return std::filesystem::path(mapping.path).filename().string();
      }
    }
    return std::string();
  };
  auto make_frame = [&](std::uint32_t index, std::uint64_t ip, std::uint64_t sp, std::uint64_t fp) {
    StackFrame frame;
    frame.index = index;
    frame.instruction_pointer = ip;
    frame.stack_pointer = sp;
    frame.frame_pointer = fp;
    frame.module_name = module_of(ip);
    frame.static_address = d.translator.runtime_to_static(ip);
    if (frame.static_address != ip || d.translator.runtime_base == d.translator.static_base) {
      frame.function_name = d.image.function_at(frame.static_address);
    } else if (auto resolved = resolve_address(ip)) {
      // A shared library (also one loaded with dlopen after launch): name the
      // frame from that library's own symbols.
      frame.static_address = resolved.value().static_address;
      frame.function_name = resolved.value().function_name;
    }
    return frame;
  };

  // The walk checks return addresses against the same region snapshot the
  // module names come from, rather than re-reading every region per frame.
  auto code_in_snapshot = [&](std::uint64_t address) {
    for (const Mapping& mapping : maps) {
      if (address >= mapping.start && address < mapping.end) {
        return mapping.executable;
      }
    }
    return false;
  };

  std::vector<StackFrame> frames;
  std::uint64_t fp = reg_fp(regs);
  frames.push_back(make_frame(0, reg_pc(regs), reg_sp(regs), fp));
  if (auto caller = d.prologue_return_address(regs)) {
    // No frame of its own yet: the caller's return address comes first and
    // the frame pointer still describes the caller.
    frames.push_back(make_frame(1, *caller, reg_sp(regs), fp));
  }
  // Frame-pointer walk: [fp] = caller's fp, [fp + 8] = return address (the
  // AArch64 stp x29, x30 layout and the x86-64 push rbp layout). Stops at a
  // null or non-increasing fp, an unreadable frame or kMaxFrames.
  while (fp != 0 && frames.size() < kMaxFrames) {
    std::uint64_t pair[2] = {0, 0};
    if (!d.raw_read(fp, pair, sizeof(pair)) || !code_in_snapshot(pair[1])) {
      break;
    }
    frames.push_back(
        make_frame(static_cast<std::uint32_t>(frames.size()), pair[1], fp + 16, pair[0]));
    if (pair[0] <= fp) {
      break;
    }
    fp = pair[0];
  }
  return frames;
}

Result<std::vector<DebugThread>> LocalDebugAdapter::threads() {
  Impl& d = *impl_;
  std::vector<DebugThread> list;
  if (d.pid <= 0) {
    return list;
  }
  for (mach_port_t thread : d.refresh_threads()) {
    DebugThread info;
    info.id = d.thread_public_id(thread);
    info.name = "thread " + std::to_string(info.id);
    info.is_current = thread == d.current_thread;
    info.stop_reason = info.is_current ? d.stop.reason : StopReason::None;
    list.push_back(info);
  }
  if (list.empty() && d.main_thread != MACH_PORT_NULL) {
    DebugThread info;
    info.id = d.thread_public_id(d.main_thread);
    info.name = "thread " + std::to_string(info.id);
    info.is_current = d.main_thread == d.current_thread;
    info.stop_reason = info.is_current ? d.stop.reason : StopReason::None;
    list.push_back(info);
  }
  // The main thread (id == pid) first, then the rest by id, as on Linux
  // where the leader sorts first among the tids a caller sees.
  std::sort(list.begin(), list.end(), [&](const DebugThread& a, const DebugThread& b) {
    const bool a_main = a.id == static_cast<std::uint64_t>(d.pid);
    const bool b_main = b.id == static_cast<std::uint64_t>(d.pid);
    if (a_main != b_main) {
      return a_main;
    }
    return a.id < b.id;
  });
  return list;
}

Result<std::vector<DebugModule>> LocalDebugAdapter::modules() {
  Impl& d = *impl_;
  std::vector<DebugModule> list;
  if (d.pid <= 0) {
    return list;
  }
  // A module's base must be the runtime address of its static origin (the
  // lowest file-backed segment, at file offset 0 in Mach-O/ELF/PE), not
  // merely the lowest mapping carrying its path: dyld can map other parts of
  // the same file below __TEXT (observed on macos-15: a dlopen'ed dylib had a
  // same-path mapping 0x50000 below its __TEXT, shifting every resolved
  // address by that much). Prefer the mapping at file offset 0 (among
  // minimal-offset mappings the highest start wins: dyld can also map the
  // whole file at offset 0 below __TEXT), else the smallest file offset.
  struct ModuleAccum {
    DebugModule module;
    std::uint64_t base_file_offset = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t base_span = 0;
    std::uint64_t max_end = 0;
    std::vector<std::uint64_t> starts;  // every mapping start of this path
  };
  std::map<std::string, ModuleAccum> by_path;
  for (const Mapping& mapping : d.regions()) {
    if (mapping.path.empty() || mapping.path.front() != '/') {
      continue;
    }
    // Libraries in the dyld shared cache have no standalone file image to
    // resolve addresses against; they are not reported as modules.
    if (mapping.path.find("dyld_shared_cache") != std::string::npos) {
      continue;
    }
    auto [it, inserted] = by_path.try_emplace(mapping.path);
    ModuleAccum& acc = it->second;
    if (inserted) {
      acc.module.path = mapping.path;
      acc.module.name = std::filesystem::path(mapping.path).filename().string();
    }
    acc.max_end = std::max(acc.max_end, mapping.end);
    acc.starts.push_back(mapping.start);
    const std::uint64_t span = mapping.end - mapping.start;
    if (mapping.file_offset < acc.base_file_offset ||
        (mapping.file_offset == acc.base_file_offset && mapping.start > acc.module.base_address)) {
      acc.base_file_offset = mapping.file_offset;
      acc.base_span = span;
      acc.module.base_address = mapping.start;
    }
  }
  // dyld's load address is the image's runtime base, but only where an OS
  // mapping of the same path starts there (a wrong dyld record must not
  // shift or widen a module).
  std::map<std::string, std::uint64_t> dyld_bases;
  for (const auto& dyld_image : d.dyld_images()) {
    dyld_bases.try_emplace(dyld_image.path, dyld_image.load_address);
  }
  for (auto& entry : by_path) {
    DebugModule module = entry.second.module;
    const auto known = dyld_bases.find(module.path);
    if (known != dyld_bases.end() &&
        std::find(entry.second.starts.begin(), entry.second.starts.end(), known->second) !=
            entry.second.starts.end()) {
      module.base_address = known->second;
    }
    module.size = entry.second.max_end > module.base_address
                      ? entry.second.max_end - module.base_address
                      : entry.second.base_span;
    list.push_back(module);
  }
  std::sort(list.begin(), list.end(), [](const DebugModule& a, const DebugModule& b) {
    return a.base_address < b.base_address;
  });
  return list;
}

Result<StopInfo> LocalDebugAdapter::poll_events() {
  Impl& d = *impl_;
  if (d.pid > 0 && d.state == SessionState::Running) {
    if (!d.wait(0)) {
      return StopInfo{};
    }
  }
  return d.stop;
}

Result<StopInfo> LocalDebugAdapter::wait_for_event(int timeout_ms) {
  Impl& d = *impl_;
  if (d.pid > 0 && d.state == SessionState::Running) {
    if (!d.wait(timeout_ms)) {
      return StopInfo{};
    }
  }
  return d.stop;
}

}  // namespace donkey::debug

#endif
