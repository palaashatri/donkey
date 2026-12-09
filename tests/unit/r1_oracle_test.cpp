// G20-T4: the pure-function oracle. `tools/r1/pure.json` lists functions of the R1 binaries that
// can be called in isolation (integer arguments, or pointers to buffers the caller provides, no
// global state, and every call they make can be modelled by the interpreter). For each one this
// test loads its binary, calls the compiled function natively (LoadLibrary on Windows, dlopen
// elsewhere), lifts the same function with Donkey, runs the IR in the interpreter
// (donkey/ir/eval.h) on the same inputs, and compares the results and the buffers. A Complete
// function that computes anything different fails with both values printed.
//
// The harness is tested without R1: tests/fixtures/r1/pure_fixture.c is built as a small shared
// library here, and trivial pure functions are compared the same way
// (R1Oracle.HarnessAgreesOnAFixture).

// dladdr, the image address of a runtime symbol, is a GNU extension on glibc.
#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/json.h"
#include "donkey/core/result.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace {

using donkey::Architecture;
using donkey::IrCallingConvention;
using donkey::JsonValue;

/// Bounds of the manifest, and of one run. A pure function is small: a bound that a real entry
/// cannot reach is a schema fault, not a reason to read more.
constexpr std::size_t kMaxManifestFunctions = 128;
constexpr std::size_t kMaxArguments = 8;
constexpr std::size_t kMaxBufferBytes = 64 * 1024;
constexpr int kVectorCount = 24;
/// Where an argument buffer is mapped for the IR. The stack is far above, and an ELF image is far
/// below; a region that overlaps the image is refused, never silently merged.
constexpr std::uint64_t kBufferBase = 0x2000'0000ULL;
constexpr std::uint64_t kBufferStride = 0x1'0000ULL;

std::uint64_t width_mask(std::uint8_t width) {
  return width >= 64 ? ~0ULL : (1ULL << width) - 1;
}

struct PureArgument {
  std::uint8_t width = 64;
  /// Nonzero: a pointer to a writable buffer of this many bytes, not an integer.
  std::size_t buffer = 0;
  /// The largest value an integer argument takes (only when `has_max`).
  std::uint64_t max = ~0ULL;
  bool has_max = false;
};

struct PureFunction {
  std::string binary;
  std::string symbol;
  std::vector<PureArgument> arguments;
  std::uint8_t result = 64;
};

donkey::Result<std::vector<PureFunction>> bad_manifest(std::string message) {
  return donkey::make_error<std::vector<PureFunction>>(donkey::Status::InvalidInput,
                                                       "r1.bad_pure_manifest", std::move(message));
}

donkey::JsonLimits limits_for(std::size_t size) {
  donkey::JsonLimits limits;
  limits.max_bytes = std::max<std::size_t>(size, 1);
  limits.max_nodes = std::max<std::size_t>(size, 1);
  limits.max_depth = 16;
  return limits;
}

bool only_keys(const JsonValue& object, std::initializer_list<std::string_view> allowed) {
  return std::all_of(object.keys.begin(), object.keys.end(), [&](const std::string& key) {
    return std::any_of(allowed.begin(), allowed.end(),
                       [&](std::string_view name) { return key == name; });
  });
}

bool has_keys(const JsonValue& object, std::initializer_list<std::string_view> required) {
  return std::all_of(required.begin(), required.end(),
                     [&](std::string_view name) { return object.find(name) != nullptr; });
}

/// A JSON integer: digits only, no fraction or exponent, and inside 64 bits.
bool parse_integer(const JsonValue& value, std::uint64_t& out) {
  if (!value.is_number() || value.text.empty() || value.text.size() > 20 ||
      !std::all_of(value.text.begin(), value.text.end(),
                   [](char c) { return c >= '0' && c <= '9'; })) {
    return false;
  }
  try {
    out = std::stoull(value.text);
  } catch (const std::exception&) {
    return false;
  }
  return true;
}

std::optional<std::uint8_t> parse_width(const JsonValue& value) {
  std::uint64_t number = 0;
  if (!parse_integer(value, number)) {
    return std::nullopt;
  }
  if (number != 8 && number != 16 && number != 32 && number != 64) {
    return std::nullopt;
  }
  return static_cast<std::uint8_t>(number);
}

/// A plain file name: one path component, never `.` or `..`.
bool plain_name(const std::string& name) {
  return !name.empty() && name != "." && name != ".." && name.find('/') == std::string::npos &&
         name.find('\\') == std::string::npos;
}

/// `tools/r1/pure.json`: schema 1, a list of pure functions. Every object carries exactly its own
/// keys; every width, buffer and bound is checked against the limits above.
donkey::Result<std::vector<PureFunction>> read_pure_manifest(std::string_view json) {
  auto parsed = donkey::parse_json(json, limits_for(json.size()));
  if (!parsed) {
    return bad_manifest("pure.json is not JSON: " + parsed.diagnostic().message);
  }
  const JsonValue& root = parsed.value();
  if (!root.is_object() || !only_keys(root, {"schema", "functions"})) {
    return bad_manifest("pure.json is not an object with a schema and functions");
  }
  const JsonValue* schema = root.find("schema");
  const JsonValue* functions = root.find("functions");
  std::uint64_t schema_number = 0;
  if (schema == nullptr || !parse_integer(*schema, schema_number) || schema_number != 1 ||
      functions == nullptr || !functions->is_array()) {
    return bad_manifest("pure.json is not a schema 1 list of functions");
  }
  if (functions->items.empty() || functions->items.size() > kMaxManifestFunctions) {
    return bad_manifest("pure.json lists no function, or more than " +
                        std::to_string(kMaxManifestFunctions));
  }
  std::vector<PureFunction> out;
  for (const JsonValue& item : functions->items) {
    if (!item.is_object() || !only_keys(item, {"binary", "symbol", "arguments", "result"}) ||
        !has_keys(item, {"binary", "symbol", "arguments", "result"})) {
      return bad_manifest(
          "an entry of pure.json is not an object with binary, symbol, "
          "arguments and result");
    }
    PureFunction entry;
    const JsonValue* binary = item.find("binary");
    const JsonValue* symbol = item.find("symbol");
    const JsonValue* arguments = item.find("arguments");
    if (!binary->is_string() || !plain_name(binary->text) || !symbol->is_string() ||
        symbol->text.empty() || !arguments->is_array() || arguments->items.size() > kMaxArguments) {
      return bad_manifest(
          "an entry of pure.json has an unsafe binary, an empty symbol, or too "
          "many arguments");
    }
    entry.binary = binary->text;
    entry.symbol = symbol->text;
    const auto result_width = parse_width(*item.find("result"));
    if (!result_width) {
      return bad_manifest(entry.symbol + ": the result width is not 8, 16, 32 or 64");
    }
    entry.result = *result_width;
    for (const JsonValue& argument : arguments->items) {
      if (!argument.is_object() || !only_keys(argument, {"width", "buffer", "max"}) ||
          argument.find("width") == nullptr) {
        return bad_manifest(entry.symbol + ": an argument is not an object with a width");
      }
      PureArgument read;
      const auto width = parse_width(*argument.find("width"));
      if (!width) {
        return bad_manifest(entry.symbol + ": an argument width is not 8, 16, 32 or 64");
      }
      read.width = *width;
      if (const JsonValue* buffer = argument.find("buffer")) {
        std::uint64_t size = 0;
        if (read.width != 64 || !parse_integer(*buffer, size) || size == 0 ||
            size > kMaxBufferBytes) {
          return bad_manifest(entry.symbol + ": a buffer argument is a 64-bit pointer to 1 to " +
                              std::to_string(kMaxBufferBytes) + " bytes");
        }
        read.buffer = static_cast<std::size_t>(size);
      }
      if (const JsonValue* max = argument.find("max")) {
        std::uint64_t value = 0;
        if (read.buffer != 0 || !parse_integer(*max, value) || value > width_mask(read.width)) {
          return bad_manifest(entry.symbol +
                              ": max needs an integer argument and must fit its width");
        }
        read.max = value;
        read.has_max = true;
      }
      entry.arguments.push_back(read);
    }
    for (const PureFunction& seen : out) {
      if (seen.binary == entry.binary && seen.symbol == entry.symbol) {
        return bad_manifest(entry.binary + ":" + entry.symbol + " is listed twice");
      }
    }
    out.push_back(std::move(entry));
  }
  return out;
}

class Rng {
 public:
  explicit Rng(std::uint64_t seed) : state_(seed) {}
  std::uint64_t next() {
    state_ ^= state_ << 13U;
    state_ ^= state_ >> 7U;
    state_ ^= state_ << 17U;
    return state_;
  }

 private:
  std::uint64_t state_;
};

/// A value for one integer argument: small edges first, then the generator, cut to `max` and to
/// the argument's width. Both runs get the same value.
std::uint64_t argument_value(const PureArgument& argument, Rng& rng, int vector) {
  static constexpr std::uint64_t kEdges[] = {
      0,  1,   2,   3,   7,   8,    15,   16,         31,         32,          63,
      64, 127, 128, 255, 256, 1000, 4096, 0x7fffffff, 0xffffffff, 0x100000000, ~0ULL};
  std::uint64_t value = vector < static_cast<int>(std::size(kEdges)) ? kEdges[vector] : rng.next();
  if (argument.has_max && argument.max != ~0ULL) {
    value %= argument.max + 1;
  }
  return value & width_mask(argument.width);
}

/// One input vector: the buffer arguments' bytes, and the argument values as the compiled
/// function and as the IR receive them. Both arrays hold the nine registers the uniform native
/// signature passes; the entries past the function's arguments are zero.
struct Vector {
  std::vector<std::vector<std::uint8_t>> buffers;
  std::array<std::uint64_t, 9> native_args{};
  std::array<std::uint64_t, 9> ir_args{};
};

Vector make_vector(const PureFunction& entry, Rng& rng, int index) {
  Vector out;
  for (const PureArgument& argument : entry.arguments) {
    if (argument.buffer == 0) {
      continue;
    }
    std::vector<std::uint8_t> bytes(argument.buffer);
    for (std::uint8_t& byte : bytes) {
      byte = static_cast<std::uint8_t>(rng.next());
    }
    out.buffers.push_back(std::move(bytes));
  }
  std::size_t buffer = 0;
  for (std::size_t i = 0; i < entry.arguments.size(); ++i) {
    const PureArgument& argument = entry.arguments[i];
    if (argument.buffer == 0) {
      out.native_args[i] = argument_value(argument, rng, index);
      out.ir_args[i] = out.native_args[i];
    } else {
      out.native_args[i] = reinterpret_cast<std::uintptr_t>(out.buffers[buffer].data());
      out.ir_args[i] = kBufferBase + buffer * kBufferStride;
      ++buffer;
    }
  }
  return out;
}

void* open_library(const std::string& path) {
#if defined(_WIN32)
  return reinterpret_cast<void*>(LoadLibraryA(path.c_str()));
#else
  return dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
}

void close_library(void* library) {
#if defined(_WIN32)
  (void)FreeLibrary(static_cast<HMODULE>(library));
#else
  (void)dlclose(library);
#endif
}

void* find_symbol(void* library, const std::string& name) {
#if defined(_WIN32)
  return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(library), name.c_str()));
#else
  return dlsym(library, name.c_str());
#endif
}

/// The image address of a runtime symbol: the address the image itself gives it (a PE's
/// preferred base plus its RVA), not where the loader put it.
std::optional<std::uint64_t> image_address(void* library, void* symbol, std::uint64_t image_base) {
  void* runtime_symbol = symbol;
#if defined(_WIN32)
  const auto base = reinterpret_cast<std::uintptr_t>(library);
#else
  (void)library;
#if defined(__APPLE__) && (defined(__arm64__) || defined(__aarch64__))
  // An arm64e function pointer from dlsym may carry pointer-authentication bits above the
  // 48-bit virtual address; they are not part of the address dyld mapped.
  runtime_symbol =
      reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(symbol) & 0x0000'FFFF'FFFF'FFFFULL);
#endif
  Dl_info info{};
  if (dladdr(runtime_symbol, &info) == 0 || info.dli_fbase == nullptr) {
    return std::nullopt;
  }
  const auto base = reinterpret_cast<std::uintptr_t>(info.dli_fbase);
#endif
  const auto address = reinterpret_cast<std::uintptr_t>(runtime_symbol);
  if (address < base) {
    return std::nullopt;
  }
  return image_base + (address - base);
}

Architecture host_architecture() {
#if defined(__x86_64__) || defined(_M_X64)
  return Architecture::X86_64;
#elif defined(__aarch64__) || defined(_M_ARM64)
  return Architecture::AArch64;
#else
  return Architecture::Unknown;
#endif
}

IrCallingConvention host_convention() {
  // Windows on Arm uses AAPCS64 for integer arguments; only Windows x64 has its own.
#if defined(__aarch64__) || defined(_M_ARM64)
  return IrCallingConvention::Aapcs64;
#elif defined(_WIN32)
  return IrCallingConvention::Win64;
#else
  return IrCallingConvention::SysV64;
#endif
}

/// The stack-protector canary of this thread, as the compiled code reads it. The interpreter is
/// given the same value, so a canary function runs on both sides.
std::optional<std::uint64_t> host_thread_canary() {
#if defined(__linux__) && defined(__x86_64__)
  std::uint64_t value = 0;
  __asm__ volatile("movq %%fs:0x28, %0" : "=r"(value));
  return value;
#else
  return std::nullopt;
#endif
}

/// The program whose imports the analysed library binds to (G24-T3): this test executable.
donkey::AnalysisOptions host_analysis_options() {
  donkey::AnalysisOptions options;
#if defined(_WIN32)
  std::vector<char> path(MAX_PATH);
  DWORD length = GetModuleFileNameA(nullptr, path.data(), static_cast<DWORD>(path.size()));
  while (length == path.size() && path.size() < 32768) {
    path.resize(path.size() * 2);
    length = GetModuleFileNameA(nullptr, path.data(), static_cast<DWORD>(path.size()));
  }
  if (length != 0 && length < path.size()) {
    options.library_search.program = std::string(path.data(), length);
  }
#else
  std::error_code error;
  const std::filesystem::path self = std::filesystem::canonical("/proc/self/exe", error);
  if (!error) {
    options.library_search.program = self.string();
  } else if (!testing::internal::GetArgvs().empty()) {
    options.library_search.program =
        std::filesystem::absolute(testing::internal::GetArgvs().front(), error).string();
  }
#endif
  return options;
}

const donkey::Function* function_at(const donkey::AnalysisResult& analysis, std::uint64_t address) {
  for (const donkey::Function& function : analysis.functions) {
    if (function.address == address) {
      return &function;
    }
  }
  return nullptr;
}

/// Lifts each callee once, on demand: the interpreter runs a resolved call's callee from its own
/// IR, as the compiled call runs the compiled callee.
class CalleeResolver {
 public:
  CalleeResolver(const donkey::BinaryImage& image, const donkey::AnalysisResult& analysis)
      : image_(image),
        analysis_(analysis),
        resolve_([this](std::uint64_t address) { return lookup(address); }) {
    options_.call_summaries = std::make_shared<donkey::CallSummaryCache>();
  }
  CalleeResolver(const CalleeResolver&) = delete;
  CalleeResolver& operator=(const CalleeResolver&) = delete;

  [[nodiscard]] const std::function<const donkey::IrFunction*(std::uint64_t)>* get() const {
    return &resolve_;
  }

 private:
  const donkey::IrFunction* lookup(std::uint64_t address) {
    if (const auto known = lifted_.find(address); known != lifted_.end()) {
      return &known->second;
    }
    for (const donkey::Function& candidate : analysis_.functions) {
      if (candidate.address == address) {
        auto callee = donkey::lift_function(image_, analysis_, candidate, options_);
        if (!callee) {
          return nullptr;
        }
        return &(lifted_[address] = std::move(callee.value()));
      }
    }
    return nullptr;
  }

  const donkey::BinaryImage& image_;
  const donkey::AnalysisResult& analysis_;
  donkey::LiftOptions options_;
  std::map<std::uint64_t, donkey::IrFunction> lifted_;
  std::function<const donkey::IrFunction*(std::uint64_t)> resolve_;
};

// Every pure function has integer-class arguments only, so on SysV, Win64 and AAPCS64 a call
// through this uniform 64-bit signature passes each argument in the register (or stack slot) the
// real prototype uses.
using Native = std::uint64_t (*)(std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t,
                                 std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t,
                                 std::uint64_t);

struct Outcome {
  std::string name;     ///< "<binary>:<symbol>", or the fixture symbol
  std::string lift;     ///< Complete, Partial, Unsupported, Rejected, Missing or Foreign
  std::string verdict;  ///< verified, agrees, differs, WRONG or not-evaluated
  int vectors = 0;
  std::string detail;
};

/// Loads `library_path`, lifts and interprets each listed function of `entries` and calls the
/// compiled one on the same inputs. All entries name the same image, which is analysed once.
std::vector<Outcome> run_functions(const std::string& library_path, const std::string& binary,
                                   const std::vector<PureFunction>& entries) {
  std::vector<Outcome> outcomes;
  auto loaded = donkey::load_binary(library_path);
  void* library = loaded ? open_library(library_path) : nullptr;
  std::optional<donkey::AnalysisResult> analysis;
  std::unique_ptr<CalleeResolver> callees;
  if (loaded && library != nullptr && loaded.value().image.architecture == host_architecture() &&
      host_architecture() != Architecture::Unknown) {
    auto analysed =
        donkey::analyze(loaded.value().image, loaded.value().data, host_analysis_options());
    if (analysed) {
      analysis = std::move(analysed.value());
      callees = std::make_unique<CalleeResolver>(loaded.value().image, *analysis);
    }
  }
  for (const PureFunction& entry : entries) {
    Outcome outcome;
    outcome.name = (binary.empty() ? "" : binary + ":") + entry.symbol;
    if (!loaded) {
      outcome.lift = "Missing";
      outcome.verdict = "not-evaluated";
      outcome.detail = loaded.diagnostic().message;
    } else if (loaded.value().image.architecture != host_architecture() ||
               host_architecture() == Architecture::Unknown) {
      outcome.lift = "Foreign";
      outcome.verdict = "not-evaluated";
      outcome.detail = "the binary's architecture cannot be called on this host";
    } else if (library == nullptr) {
      outcome.lift = "Missing";
      outcome.verdict = "not-evaluated";
      outcome.detail = "the library does not load";
    } else if (!analysis) {
      outcome.lift = "Missing";
      outcome.verdict = "not-evaluated";
      outcome.detail = "the analysis failed";
    } else {
      const donkey::BinaryImage& image = loaded.value().image;
      void* symbol = find_symbol(library, entry.symbol);
      const std::optional<std::uint64_t> address =
          symbol == nullptr ? std::nullopt : image_address(library, symbol, image.image_base);
      const donkey::Function* function = address ? function_at(*analysis, *address) : nullptr;
      if (symbol == nullptr) {
        outcome.lift = "Missing";
        outcome.verdict = "not-evaluated";
        outcome.detail = "the symbol is not exported";
      } else if (!address) {
        outcome.lift = "Missing";
        outcome.verdict = "not-evaluated";
        outcome.detail = "the exported symbol has no image address";
      } else if (function == nullptr) {
        outcome.lift = "Missing";
        outcome.verdict = "not-evaluated";
        char text[256];
        std::snprintf(text, sizeof(text),
                      "the analysis found no function at the symbol's address 0x%llx "
                      "(image base 0x%llx)",
                      static_cast<unsigned long long>(*address),
                      static_cast<unsigned long long>(image.image_base));
        outcome.detail = text;
      } else {
        auto lifted = donkey::lift_function(image, *analysis, *function);
        if (!lifted) {
          outcome.lift = "Unsupported";
          outcome.verdict = "not-evaluated";
          outcome.detail = lifted.diagnostic().code;
        } else if (auto verified = donkey::verify_ir(lifted.value()); !verified) {
          outcome.lift = "Rejected";
          outcome.verdict = "not-evaluated";
          outcome.detail = verified.diagnostic().code + ": " + verified.diagnostic().message;
        } else {
          outcome.lift = lifted.value().partial ? "Partial" : "Complete";
          donkey::IrEvalOptions options;
          options.architecture = image.architecture;
          options.convention = host_convention();
          options.thread_canary = host_thread_canary();
          options.callees = callees->get();
          const auto native = reinterpret_cast<Native>(symbol);
          Rng rng(0x5EEDULL ^ std::hash<std::string>{}(entry.symbol));
          std::string eval_error;
          bool mismatch = false;
          for (int vector = 0; vector < kVectorCount && !mismatch && eval_error.empty(); ++vector) {
            Vector in = make_vector(entry, rng, vector);
            donkey::IrEvalMemory memory(image, loaded.value().data);
            bool mapped = true;
            for (std::size_t i = 0; i < in.buffers.size() && mapped; ++i) {
              mapped = memory.add_region(kBufferBase + i * kBufferStride, in.buffers[i]);
            }
            if (!mapped) {
              eval_error = "an argument buffer overlaps the image";
              break;
            }
            auto result = donkey::evaluate_ir(
                lifted.value(),
                std::span<const std::uint64_t>(in.ir_args.data(), entry.arguments.size()), memory,
                options);
            if (!result) {
              eval_error = result.diagnostic().code + ": " + result.diagnostic().message;
              break;
            }
            const std::uint64_t got_native =
                native(in.native_args[0], in.native_args[1], in.native_args[2], in.native_args[3],
                       in.native_args[4], in.native_args[5], in.native_args[6], in.native_args[7],
                       in.native_args[8]);
            ++outcome.vectors;
            const std::uint64_t mask = width_mask(entry.result);
            if ((result.value().return_value & mask) != (got_native & mask)) {
              mismatch = true;
              char text[200];
              std::snprintf(text, sizeof(text),
                            "vector %d: IR returned 0x%llx, compiled code 0x%llx (width %u)",
                            vector,
                            static_cast<unsigned long long>(result.value().return_value & mask),
                            static_cast<unsigned long long>(got_native & mask),
                            static_cast<unsigned>(entry.result));
              outcome.detail = text;
            }
            for (std::size_t i = 0; i < in.buffers.size() && !mismatch; ++i) {
              const std::vector<std::uint8_t>* region =
                  memory.region(kBufferBase + i * kBufferStride);
              if (region == nullptr || *region != in.buffers[i]) {
                mismatch = true;
                outcome.detail = "vector " + std::to_string(vector) + ": argument buffer " +
                                 std::to_string(i) + " differs after the call";
              }
            }
          }
          if (!eval_error.empty()) {
            outcome.verdict = "not-evaluated";
            outcome.detail = eval_error;
          } else if (mismatch) {
            outcome.verdict = outcome.lift == "Complete" ? "WRONG" : "differs";
          } else {
            outcome.verdict = outcome.lift == "Complete" ? "verified" : "agrees";
            if (outcome.lift == "Partial" && !lifted.value().notes.empty()) {
              outcome.detail = lifted.value().notes.back();
            }
          }
        }
      }
    }
    outcomes.push_back(std::move(outcome));
  }
  if (library != nullptr) {
    close_library(library);
  }
  return outcomes;
}

void print_outcomes(const std::vector<Outcome>& outcomes) {
  for (const Outcome& outcome : outcomes) {
    std::printf("[R1Oracle] %-52s %-11s %-13s %2d vectors  %s\n", outcome.name.c_str(),
                outcome.lift.c_str(), outcome.verdict.c_str(), outcome.vectors,
                outcome.detail.c_str());
  }
}

struct Summary {
  int verified = 0;    ///< Complete, executed, and the same result as the compiled code
  int unverified = 0;  ///< Complete, but the interpreter could not run it
  int partial = 0;
  int other = 0;
};

Summary summarize(const std::vector<Outcome>& outcomes) {
  Summary summary;
  for (const Outcome& outcome : outcomes) {
    if (outcome.lift == "Complete" && outcome.verdict == "verified") {
      ++summary.verified;
    } else if (outcome.lift == "Complete") {
      ++summary.unverified;
    } else if (outcome.lift == "Partial") {
      ++summary.partial;
    } else if (outcome.lift != "Foreign") {
      ++summary.other;
    }
  }
  std::printf("[R1Oracle] verified Complete: %d, unverified Complete: %d, Partial: %d, other: %d\n",
              summary.verified, summary.unverified, summary.partial, summary.other);
  return summary;
}

}  // namespace

TEST(R1Oracle, ManifestSchema) {
  const std::string good =
      R"({"schema": 1, "functions": [
           {"binary": "libz-x86_64-glibc-O0.so", "symbol": "adler32",
            "arguments": [{"width": 64}, {"width": 64, "buffer": 256}, {"width": 32, "max": 256}],
            "result": 64}]})";
  auto read = read_pure_manifest(good);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().size(), 1U);
  EXPECT_EQ(read.value()[0].binary, "libz-x86_64-glibc-O0.so");
  EXPECT_EQ(read.value()[0].arguments.size(), 3U);
  EXPECT_EQ(read.value()[0].arguments[1].buffer, 256U);
  EXPECT_TRUE(read.value()[0].arguments[2].has_max);

  for (const std::string& bad : {std::string("[]"), std::string("not json"),
                                 std::string(R"({"schema": 2, "functions": []})"),
                                 std::string(R"({"schema": 1, "functions": []})"),
                                 std::string(R"({"schema": 1, "functions": [
                          {"binary": "../libz.so", "symbol": "f", "arguments": [], "result": 64}]})"),
                                 std::string(R"({"schema": 1, "functions": [
                          {"binary": "libz.so", "symbol": "f", "arguments": [], "result": 7}]})"),
                                 std::string(R"({"schema": 1, "functions": [
                          {"binary": "libz.so", "symbol": "f",
                           "arguments": [{"width": 32, "buffer": 16}], "result": 64}]})"),
                                 std::string(R"({"schema": 1, "functions": [
                          {"binary": "libz.so", "symbol": "f",
                           "arguments": [{"width": 32, "max": 4294967296}], "result": 64}]})"),
                                 std::string(R"({"schema": 1, "functions": [
                          {"binary": "libz.so", "symbol": "f", "arguments": [], "result": 64,
                           "extra": 1}]})"),
                                 std::string(R"({"schema": 1, "functions": [
                          {"binary": "libz.so", "symbol": "f", "arguments": [], "result": 64},
                          {"binary": "libz.so", "symbol": "f", "arguments": [], "result": 64}]})")}) {
    auto refused = read_pure_manifest(bad);
    ASSERT_FALSE(refused.has_value()) << bad;
    EXPECT_EQ(refused.diagnostic().code, "r1.bad_pure_manifest") << bad;
  }
}

// The R1 half: runs only where R1 has been built (the `r1` CI job, or a developer's R1 work
// directory). A skipped test is not evidence, so the job sets DONKEY_R1_REQUIRED=1 and a skip
// fails there.
TEST(R1Oracle, PureFunctionsAgree) {
  const char* directory = std::getenv("DONKEY_R1_DIR");
  const char* required_env = std::getenv("DONKEY_R1_REQUIRED");
  const bool required = required_env != nullptr && std::string_view(required_env) == "1";
  if (directory == nullptr || *directory == '\0') {
    if (required) {
      FAIL() << "DONKEY_R1_REQUIRED is set, but DONKEY_R1_DIR is not";
    }
    GTEST_SKIP() << "R1 is not built here: set DONKEY_R1_DIR to the R1 work directory "
                    "(cmake -DR1_WORK=... -P tools/r1/build.cmake) to run this";
  }
  std::ifstream file(DONKEY_R1_PURE_MANIFEST, std::ios::binary);
  ASSERT_TRUE(file) << "cannot open " << DONKEY_R1_PURE_MANIFEST;
  std::ostringstream text;
  text << file.rdbuf();
  auto manifest = read_pure_manifest(text.str());
  ASSERT_TRUE(manifest.has_value()) << manifest.diagnostic().message;
  // One analysis per binary: the entries are grouped by the image they call.
  std::map<std::string, std::vector<PureFunction>> by_binary;
  for (const PureFunction& entry : manifest.value()) {
    by_binary[entry.binary].push_back(entry);
  }
  std::vector<Outcome> outcomes;
  std::size_t foreign = 0;
  for (const auto& [binary, entries] : by_binary) {
    const std::filesystem::path library = std::filesystem::path(directory) / "out" / binary;
    ASSERT_TRUE(std::filesystem::exists(library))
        << library << " is missing: the R1 build does not hold " << binary;
    std::vector<Outcome> run = run_functions(library.string(), binary, entries);
    for (const Outcome& outcome : run) {
      if (outcome.lift == "Foreign") {
        ++foreign;
      } else if (outcome.lift == "Missing") {
        ADD_FAILURE() << outcome.name << ": " << outcome.detail;
      } else if (outcome.verdict == "WRONG") {
        ADD_FAILURE() << outcome.name
                      << " is reported Complete but computes something else: " << outcome.detail;
      }
    }
    outcomes.insert(outcomes.end(), std::make_move_iterator(run.begin()),
                    std::make_move_iterator(run.end()));
  }
  print_outcomes(outcomes);
  const Summary summary = summarize(outcomes);
  if (summary.verified == 0) {
    std::printf(
        "[R1Oracle] no listed function lifted Complete and executed: nothing was "
        "verified in this run\n");
  }
  EXPECT_EQ(outcomes.size(), manifest.value().size());
  EXPECT_EQ(foreign, 0U) << "pure.json lists binaries this host cannot call";
}

// The self-contained case: without R1, the harness is tested on a tiny library built here.
TEST(R1Oracle, HarnessAgreesOnAFixture) {
#if !defined(DONKEY_R1_PURE_FIXTURE_PATH)
  GTEST_SKIP() << "the fixture library is built on GCC and Clang hosts only";
#else
  const std::vector<PureFunction> entries = {
      {"", "fixture_add", {{32, 0, ~0ULL, false}, {32, 0, ~0ULL, false}}, 32},
      {"", "fixture_fib", {{32, 0, 64, true}}, 64},
      {"", "fixture_sum", {{64, 256, ~0ULL, false}, {32, 0, 64, true}}, 32},
      // A buffer after an integer argument, so the buffer is not argument 0.
      {"",
       "fixture_weighted",
       {{32, 0, ~0ULL, false}, {64, 256, ~0ULL, false}, {32, 0, 64, true}},
       32},
  };
  const std::vector<Outcome> outcomes = run_functions(DONKEY_R1_PURE_FIXTURE_PATH, "", entries);
  print_outcomes(outcomes);
  ASSERT_EQ(outcomes.size(), entries.size());
  for (const Outcome& outcome : outcomes) {
    EXPECT_NE(outcome.lift, "Foreign") << outcome.name;
    EXPECT_NE(outcome.lift, "Missing") << outcome.name << ": " << outcome.detail;
    EXPECT_NE(outcome.verdict, "WRONG") << outcome.name << ": " << outcome.detail;
    EXPECT_NE(outcome.verdict, "differs") << outcome.name << ": " << outcome.detail;
    EXPECT_NE(outcome.verdict, "not-evaluated") << outcome.name << ": " << outcome.detail;
    EXPECT_EQ(outcome.vectors, kVectorCount) << outcome.name;
  }
  summarize(outcomes);
#endif
}
