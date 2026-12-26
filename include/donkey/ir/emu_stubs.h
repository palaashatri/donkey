#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "donkey/ir/eval.h"

namespace donkey {

/// Resource limits and synthetic values for pure-memory emulation import stubs (#268 slice 2).
struct EmuStubOptions {
  /// Maximum bytes scanned/copied by string or memory stub functions.
  std::size_t max_string_len = 65'536;
  /// Maximum single allocation permitted by `malloc`/`calloc`/`strdup`.
  std::size_t max_alloc_size = 16U * 1024U * 1024U;
  /// Deterministic value returned by `getpid` / `GetCurrentProcessId`.
  std::uint64_t synthetic_pid = 1000;
};

/// Reads ABI argument `index` from `ctx.arguments` when present, otherwise from the canonical
/// argument register in `ctx.registers`. Returns `std::nullopt` when unavailable.
[[nodiscard]] std::optional<std::uint64_t> read_abi_arg(const IrImportHookContext& ctx,
                                                        IrCallingConvention convention,
                                                        std::size_t index);

/// Builds a deterministic, pure-memory `IrImportHook` covering common CRT/OS helpers:
/// `malloc`, `calloc`, `free`, `strcpy`, `strncpy`, `strdup`, `strcmp`, `strncmp`, `memcmp`,
/// `getpid`, `GetCurrentProcessId`, and `getenv`.
/// A call is answered only when its target is an import (`IrImportHookContext::imported`). A copy
/// or allocation that does not fit the step budget, or a copy that would leave writable memory,
/// changes nothing.
/// Zero host syscalls, I/O, or environment reads occur; unmapped memory accesses, limit breaches,
/// and unrecognized imports return `std::nullopt` so the interpreter stops honestly.
[[nodiscard]] IrImportHook make_standard_import_stubs(IrCallingConvention convention,
                                                      const EmuStubOptions& options = {});

}  // namespace donkey
