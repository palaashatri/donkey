#include "donkey/ir/emu_stubs.h"

#include <array>
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

std::string normalize_import_name(std::string_view raw) {
  if (raw.size() >= 4 && raw.substr(raw.size() - 4) == "@plt") {
    raw.remove_suffix(4);
  }
  if (raw.size() >= 6 && raw.substr(0, 6) == "__imp_") {
    raw.remove_prefix(6);
  }
  if (!raw.empty() && raw.front() == '_') {
    raw.remove_prefix(1);
  }
  return std::string(raw);
}

std::optional<std::uint64_t> find_reg(const std::vector<IrRegisterValue>& regs,
                                      std::string_view name) {
  for (const IrRegisterValue& r : regs) {
    if (r.name == name) {
      return r.value;
    }
  }
  return std::nullopt;
}

std::optional<std::uint8_t> read_u8(const IrEvalMemory& mem, std::uint64_t addr) {
  std::uint64_t v = 0;
  if (!mem.read(addr, 1, v)) {
    return std::nullopt;
  }
  return static_cast<std::uint8_t>(v & 0xFFU);
}

bool write_u8(IrEvalMemory& mem, std::uint64_t addr, std::uint8_t byte) {
  return mem.write(addr, 1, byte);
}

// All of `bytes` or nothing: a copy that would leave writable memory changes no byte.
bool write_all(IrEvalMemory& mem, std::uint64_t address, const std::vector<std::uint8_t>& bytes) {
  if (bytes.empty()) {
    return true;
  }
  std::uint64_t last = 0;
  if (checked::add_overflow(address, bytes.size() - 1, last)) {
    return false;
  }
  std::vector<std::uint8_t> before;
  before.reserve(bytes.size());
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    const auto old = read_u8(mem, address + i);
    if (!old || !write_u8(mem, address + i, bytes[i])) {
      for (std::size_t j = 0; j < before.size(); ++j) {
        (void)write_u8(mem, address + j, before[j]);
      }
      return false;
    }
    before.push_back(*old);
  }
  return true;
}

std::uint64_t cmp_result(std::uint8_t a, std::uint8_t b) {
  if (a < b) {
    return UINT64_MAX;
  }
  return a > b ? 1ULL : 0ULL;
}

}  // namespace

std::optional<std::uint64_t> read_abi_arg(const IrImportHookContext& ctx,
                                          IrCallingConvention convention, std::size_t index) {
  if (index < ctx.arguments.size()) {
    return ctx.arguments[index];
  }
  switch (convention) {
    case IrCallingConvention::SysV64: {
      static constexpr std::array<std::string_view, 6> kRegs = {"rdi", "rsi", "rdx",
                                                                "rcx", "r8",  "r9"};
      if (index < kRegs.size()) {
        return find_reg(ctx.registers, kRegs[index]);
      }
      return std::nullopt;
    }
    case IrCallingConvention::Win64: {
      static constexpr std::array<std::string_view, 4> kRegs = {"rcx", "rdx", "r8", "r9"};
      if (index < kRegs.size()) {
        return find_reg(ctx.registers, kRegs[index]);
      }
      return std::nullopt;
    }
    case IrCallingConvention::Aapcs64: {
      static constexpr std::array<std::string_view, 8> kRegs = {"x0", "x1", "x2", "x3",
                                                                "x4", "x5", "x6", "x7"};
      if (index < kRegs.size()) {
        return find_reg(ctx.registers, kRegs[index]);
      }
      return std::nullopt;
    }
    case IrCallingConvention::Cdecl32:
      return std::nullopt;
  }
  return std::nullopt;
}

IrImportHook make_standard_import_stubs(IrCallingConvention convention,
                                        const EmuStubOptions& options) {
  return
      [convention, options](const IrImportHookContext& ctx) -> std::optional<IrImportHookResult> {
        if (ctx.name.empty() || !ctx.imported) {
          return std::nullopt;
        }
        const std::string name = normalize_import_name(ctx.name);
        auto arg = [&](std::size_t idx) { return read_abi_arg(ctx, convention, idx); };
        const std::size_t budget = ctx.max_steps > ctx.steps ? ctx.max_steps - ctx.steps : 0;
        // Charged but not done: the evaluator reports its step limit and the run's memory is as it
        // was.
        auto over_budget = [](std::size_t steps) { return IrImportHookResult{0, {}, steps}; };

        if (name == "free") {
          return IrImportHookResult{0, {}, 1};
        }

        if (name == "getpid" || name == "GetCurrentProcessId") {
          return IrImportHookResult{options.synthetic_pid, {}, 1};
        }

        if (name == "getenv") {
          // Deterministic miss: never leaks host environment variables.
          return IrImportHookResult{0, {}, 1};
        }

        if (name == "malloc") {
          auto sz = arg(0);
          if (!sz || !ctx.allocate) {
            return std::nullopt;
          }
          const std::uint64_t req = *sz == 0 ? 1ULL : *sz;
          if (req > options.max_alloc_size) {
            return std::nullopt;  // the configured limit stops the run
          }
          const auto addr = ctx.allocate(static_cast<std::size_t>(req), 16);
          return IrImportHookResult{addr.value_or(0), {}, 1};
        }

        if (name == "calloc") {
          auto nmemb = arg(0);
          auto sz = arg(1);
          if (!nmemb || !sz || !ctx.allocate) {
            return std::nullopt;
          }
          std::uint64_t total = 0;
          if (checked::mul_overflow(*nmemb, *sz, total)) {
            return IrImportHookResult{0, {}, 1};
          }
          const std::uint64_t req = total == 0 ? 1ULL : total;
          if (req > options.max_alloc_size) {
            return std::nullopt;  // the configured limit stops the run
          }
          const std::size_t steps = 1 + static_cast<std::size_t>(total);
          if (steps > budget) {
            return over_budget(steps);
          }
          const auto addr = ctx.allocate(static_cast<std::size_t>(req), 16);
          if (!addr) {
            return IrImportHookResult{0, {}, 1};
          }
          for (std::uint64_t i = 0; i < total; ++i) {
            if (!write_u8(ctx.memory, *addr + i, 0)) {
              return std::nullopt;
            }
          }
          return IrImportHookResult{*addr, {}, 1 + static_cast<std::size_t>(total)};
        }

        if (name == "strcpy") {
          auto dst = arg(0);
          auto src = arg(1);
          if (!dst || !src) {
            return std::nullopt;
          }
          std::vector<std::uint8_t> out;
          for (std::size_t i = 0; i < options.max_string_len; ++i) {
            std::uint64_t src_addr = 0;
            if (checked::add_overflow(*src, i, src_addr)) {
              return std::nullopt;
            }
            auto byte = read_u8(ctx.memory, src_addr);
            if (!byte) {
              return std::nullopt;
            }
            out.push_back(*byte);
            if (*byte == 0) {
              if (out.size() > budget) {
                return over_budget(out.size());
              }
              if (!write_all(ctx.memory, *dst, out)) {
                return std::nullopt;
              }
              return IrImportHookResult{*dst, {}, out.size()};
            }
          }
          return std::nullopt;
        }

        if (name == "strncpy") {
          auto dst = arg(0);
          auto src = arg(1);
          auto n = arg(2);
          if (!dst || !src || !n || *n > options.max_string_len) {
            return std::nullopt;
          }
          const auto count = static_cast<std::size_t>(*n);
          if (count + 1 > budget) {
            return over_budget(count + 1);
          }
          std::vector<std::uint8_t> out(count, 0);
          for (std::size_t i = 0; i < count; ++i) {
            std::uint64_t src_addr = 0;
            if (checked::add_overflow(*src, i, src_addr)) {
              return std::nullopt;
            }
            auto byte = read_u8(ctx.memory, src_addr);
            if (!byte) {
              return std::nullopt;
            }
            out[i] = *byte;
            if (*byte == 0) {
              break;  // the rest stays zero
            }
          }
          if (!write_all(ctx.memory, *dst, out)) {
            return std::nullopt;
          }
          return IrImportHookResult{*dst, {}, count + 1};
        }

        if (name == "strdup") {
          auto src = arg(0);
          if (!src || !ctx.allocate) {
            return std::nullopt;
          }
          std::vector<std::uint8_t> buf;
          bool terminated = false;
          for (std::size_t i = 0; i < options.max_string_len; ++i) {
            std::uint64_t src_addr = 0;
            if (checked::add_overflow(*src, i, src_addr)) {
              return std::nullopt;
            }
            auto byte = read_u8(ctx.memory, src_addr);
            if (!byte) {
              return std::nullopt;
            }
            buf.push_back(*byte);
            if (*byte == 0) {
              terminated = true;
              break;
            }
          }
          if (!terminated || buf.size() > options.max_alloc_size) {
            return std::nullopt;
          }
          if (buf.size() + 1 > budget) {
            return over_budget(buf.size() + 1);
          }
          const auto addr = ctx.allocate(buf.size(), 16);  // aligned as malloc's
          if (!addr) {
            return IrImportHookResult{0, {}, buf.size()};
          }
          for (std::size_t i = 0; i < buf.size(); ++i) {
            if (!write_u8(ctx.memory, *addr + i, buf[i])) {
              return std::nullopt;
            }
          }
          return IrImportHookResult{*addr, {}, buf.size() + 1};
        }

        if (name == "strcmp") {
          auto a = arg(0);
          auto b = arg(1);
          if (!a || !b) {
            return std::nullopt;
          }
          for (std::size_t i = 0; i < options.max_string_len; ++i) {
            std::uint64_t pa = 0;
            std::uint64_t pb = 0;
            if (checked::add_overflow(*a, i, pa) || checked::add_overflow(*b, i, pb)) {
              return std::nullopt;
            }
            auto ba = read_u8(ctx.memory, pa);
            auto bb = read_u8(ctx.memory, pb);
            if (!ba || !bb) {
              return std::nullopt;
            }
            if (*ba != *bb) {
              return IrImportHookResult{cmp_result(*ba, *bb), {}, i + 1};
            }
            if (*ba == 0) {
              return IrImportHookResult{0, {}, i + 1};
            }
          }
          return std::nullopt;
        }

        if (name == "strncmp") {
          auto a = arg(0);
          auto b = arg(1);
          auto n = arg(2);
          if (!a || !b || !n || *n > options.max_string_len) {
            return std::nullopt;
          }
          const auto count = static_cast<std::size_t>(*n);
          for (std::size_t i = 0; i < count; ++i) {
            std::uint64_t pa = 0;
            std::uint64_t pb = 0;
            if (checked::add_overflow(*a, i, pa) || checked::add_overflow(*b, i, pb)) {
              return std::nullopt;
            }
            auto ba = read_u8(ctx.memory, pa);
            auto bb = read_u8(ctx.memory, pb);
            if (!ba || !bb) {
              return std::nullopt;
            }
            if (*ba != *bb) {
              return IrImportHookResult{cmp_result(*ba, *bb), {}, i + 1};
            }
            if (*ba == 0) {
              return IrImportHookResult{0, {}, i + 1};
            }
          }
          return IrImportHookResult{0, {}, count + 1};
        }

        if (name == "memcmp") {
          auto a = arg(0);
          auto b = arg(1);
          auto n = arg(2);
          if (!a || !b || !n || *n > options.max_string_len) {
            return std::nullopt;
          }
          const auto count = static_cast<std::size_t>(*n);
          for (std::size_t i = 0; i < count; ++i) {
            std::uint64_t pa = 0;
            std::uint64_t pb = 0;
            if (checked::add_overflow(*a, i, pa) || checked::add_overflow(*b, i, pb)) {
              return std::nullopt;
            }
            auto ba = read_u8(ctx.memory, pa);
            auto bb = read_u8(ctx.memory, pb);
            if (!ba || !bb) {
              return std::nullopt;
            }
            if (*ba != *bb) {
              return IrImportHookResult{cmp_result(*ba, *bb), {}, i + 1};
            }
          }
          return IrImportHookResult{0, {}, count + 1};
        }

        return std::nullopt;
      };
}

}  // namespace donkey
