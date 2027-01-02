// M8 differential decompiler test. tests/corpus/corpus.c is built at -O0,
// -O2 and -O3 with the host compiler. For every corpus function this test
// lifts it from the built library, runs the IR in the interpreter
// (donkey/ir/eval.h) and calls the compiled function itself with the same
// inputs. A function the decompiler reports Complete that computes anything
// different is a failure. The full outcome matrix is written to
// decompiler-corpus-report.json in the build tree and printed.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <regex>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/ir/debug_names.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/prototype.h"
#include "donkey/project/types.h"
#include "ir_internal.h"
#include "lift_internal.h"
#include "registers.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#endif

namespace {

using donkey::IrCallingConvention;

/// Argument kinds: i int32, u uint32, l int64, U uint64, c int8, s int16,
/// b uint8, w uint16, n element count (0..64), P/Q pointers to 64 input
/// ints, B pointer to 256 input bytes, O pointer to 64 output ints, S pointer
/// to a struct corpus_point (read and written), Z pointer to 256 bytes of text
/// with a NUL inside (read and written), Y pointer to a short NUL-terminated
/// set of text characters, a a text character or 0 (G21-T7). Return: i u l U
/// or v (void).
struct CorpusFunction {
  const char* name;
  char returns;
  const char* arguments;
};

constexpr CorpusFunction kCorpus[] = {
    {"c_add3", 'i', "iii"},
    {"c_add64", 'l', "ll"},
    {"c_sub_mul", 'i', "ii"},
    {"c_mul_add", 'i', "iii"},
    {"c_mix", 'u', "u"},
    {"c_mix64", 'U', "U"},
    {"c_neg", 'i', "i"},
    {"c_not", 'u', "u"},
    {"c_shifts", 'i', "ii"},
    {"c_ushift", 'u', "uu"},
    {"c_rotl5", 'u', "u"},
    {"c_trunc8", 'i', "i"},
    {"c_zext16", 'u', "u"},
    {"c_sext32", 'l', "i"},
    {"c_lea_like", 'i', "ii"},
    {"c_abs", 'i', "i"},
    {"c_max", 'i', "ii"},
    {"c_umin", 'u', "uu"},
    {"c_clamp", 'i', "iii"},
    {"c_sign", 'i', "i"},
    {"c_classify", 'i', "u"},
    {"c_both", 'i', "ii"},
    {"c_popcount", 'u', "u"},
    {"c_fib", 'u', "u"},
    {"c_sum_to", 'i', "i"},
    {"c_collatz_steps", 'u', "u"},
    {"c_sum_array", 'u', "Pn"},
    {"c_dot", 'i', "PQn"},
    {"c_count_eq", 'i', "Pni"},
    {"c_index_of_max", 'i', "Pn"},
    {"c_bytes_sum", 'u', "Bn"},
    {"c_store_pair", 'v', "Oii"},
    {"c_fill", 'v', "Oni"},
    {"c_point_sum", 'l', "S"},
    {"c_point_move", 'v', "Si"},
    {"c_switch_dense", 'i', "i"},
    {"c_switch_sparse", 'i', "i"},
    {"c_call_add2", 'i', "ii"},
    {"c_call_six", 'i', "iiiiii"},
    {"c_call_unused", 'i', "i"},
    {"c_call_loop", 'i', "n"},
    {"c_call_wide", 'l', "ll"},
    {"c_call_chain", 'i', "ii"},
    {"c_call_nested", 'i', "ii"},
    {"c_call_stack", 'l', "llllllll"},
    {"c_call_table", 'i', "U"},
    {"c_call_choice", 'i', "ii"},
    {"c_call_unbounded", 'i', "ui"},
    {"c_call_mixed", 'i', "ui"},
    {"c_lib_strlen", 'U', "Z"},
    {"c_lib_strlen_scaled", 'l', "Zl"},
    {"c_lib_strchr_index", 'l', "Za"},
    {"c_lib_strrchr_index", 'l', "Za"},
    {"c_lib_memchr_index", 'l', "Zan"},
    {"c_lib_strspn", 'U', "ZY"},
    {"c_lib_strcspn", 'U', "ZY"},
    {"c_lib_count_words", 'U', "Z"},
    {"c_lib_memcpy_sum", 'l', "OPn"},
    {"c_lib_memset_first", 'i', "Oin"},
    {"c_lib_memmove_shift", 'i', "Zn"},
    {"c_sign_streq", 'i', "ZY"},
    {"c_sign_order", 'i', "ZY"},
    {"c_sign_prefix", 'i', "ZY"},
    {"c_sign_memcmp", 'i', "ZY"},
    {"c_sign_loop", 'i', "ZY"},
    {"c_sign_raw", 'i', "ZY"},
    {"c_sign_raw_sum", 'i', "ZY"},
    {"c_sign_biased", 'i', "ZY"},
    {"c_many_args", 'l', "lllllllll"},
    {"c_narrow_args", 'i', "csbw"},
    {"c_add128_hi", 'U', "UUUU"},
    {"c_sub128_hi", 'U', "UUUU"},
    {"c_add_wraps", 'i', "UU"},
    {"c_mulhi_u64", 'U', "UU"},
    {"c_mulhi_s64", 'U', "UU"},
    {"c_udiv32", 'u', "uu"},
    {"c_urem32", 'u', "uu"},
    {"c_sdiv32", 'i', "ii"},
    {"c_srem32", 'i', "ii"},
    {"c_udiv64", 'U', "UU"},
    {"c_urem64", 'U', "UU"},
    {"c_sdiv64", 'U', "UU"},
    {"c_srem64", 'U', "UU"},
    {"c_div10", 'U', "U"},
    {"c_popcount64", 'u', "U"},
    {"c_ctz64_guarded", 'u', "U"},
    {"c_clz64_guarded", 'u', "U"},
    {"c_bswap32", 'u', "u"},
    {"c_bswap64", 'U', "U"},
    {"c_bit_test", 'i', "Uu"},
};

struct Library {
  const char* level;
  const char* path;
};

const Library kLibraries[] = {
    {"O0", DONKEY_CORPUS_O0_PATH},
    {"O2", DONKEY_CORPUS_O2_PATH},
    {"O3", DONKEY_CORPUS_O3_PATH},
#ifdef DONKEY_CORPUS_O3_V2_PATH
    {"O3-x86-64-v2", DONKEY_CORPUS_O3_V2_PATH},
#endif
// The same source with the stack protector in every function (G21-T8).
#ifdef DONKEY_CORPUS_CANARY_O0_PATH
    {"O0-canary", DONKEY_CORPUS_CANARY_O0_PATH},
    {"O2-canary", DONKEY_CORPUS_CANARY_O2_PATH},
    {"O3-canary", DONKEY_CORPUS_CANARY_O3_PATH},
#endif
};

/// The stack-protector canary of this thread, as the compiled code reads it (`mov %fs:0x28`).
/// The interpreter is given the same value, so a canary function runs on both sides with it.
std::optional<std::uint64_t> host_thread_canary() {
#if defined(__linux__) && defined(__x86_64__)
  std::uint64_t value = 0;
  __asm__ volatile("movq %%fs:0x28, %0" : "=r"(value));
  return value;
#else
  return std::nullopt;
#endif
}

constexpr std::uint64_t kP = 0x10000000ULL;
constexpr std::uint64_t kQ = 0x10010000ULL;
constexpr std::uint64_t kB = 0x10020000ULL;
constexpr std::uint64_t kO = 0x10030000ULL;
constexpr std::uint64_t kS = 0x10040000ULL;
constexpr std::uint64_t kZ = 0x10050000ULL;
constexpr std::uint64_t kY = 0x10060000ULL;

struct CorpusPoint {  // must match struct corpus_point
  std::int32_t x;
  std::int32_t y;
  std::int64_t z;
  std::uint8_t tag;
};

std::uint64_t width_mask(char kind) {
  switch (kind) {
    case 'i':
    case 'u':
      return 0xffffffffULL;
    case 'l':
    case 'U':
      return ~0ULL;
    default:
      return 0;
  }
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

/// A value of an argument kind, already extended to 64 bits the way a
/// caller passes it in a register.
std::uint64_t scalar(char kind, Rng& rng, int vector) {
  static const std::int64_t kEdges[] = {
      0, 1, -1, 2, 7, -8, 63, 64, 127, -128, 255, 4096, 0x7fffffff, -0x7fffffff - 1, 1000, 100, 10};
  const bool edge = vector < static_cast<int>(std::size(kEdges));
  const std::int64_t e = edge ? kEdges[vector] : 0;
  switch (kind) {
    case 'i':
      return static_cast<std::uint64_t>(
          static_cast<std::int64_t>(static_cast<std::int32_t>(edge ? e : rng.next())));
    case 'u':
      return static_cast<std::uint32_t>(edge ? e : rng.next());
    case 'l':
      return edge ? static_cast<std::uint64_t>(e) : rng.next();
    case 'U':
      return edge ? static_cast<std::uint64_t>(e) : rng.next();
    case 'c':
      return static_cast<std::uint64_t>(
          static_cast<std::int64_t>(static_cast<std::int8_t>(edge ? e : rng.next())));
    case 's':
      return static_cast<std::uint64_t>(
          static_cast<std::int64_t>(static_cast<std::int16_t>(edge ? e : rng.next())));
    case 'b':
      return static_cast<std::uint8_t>(edge ? e : rng.next());
    case 'w':
      return static_cast<std::uint16_t>(edge ? e : rng.next());
    case 'n':
      return rng.next() % 65;
    case 'a':
      return static_cast<std::uint8_t>(" abcd\0"[rng.next() % 6]);
    default:
      return 0;
  }
}

void* open_library(const char* path) {
#if defined(_WIN32)
  return reinterpret_cast<void*>(LoadLibraryA(path));
#else
  return dlopen(path, RTLD_NOW | RTLD_LOCAL);
#endif
}

void close_library(void* library) {
  if (library == nullptr) {
    return;
  }
#if defined(_WIN32)
  FreeLibrary(static_cast<HMODULE>(library));
#else
  dlclose(library);
#endif
}

void* find_symbol(void* library, const char* name) {
#if defined(_WIN32)
  return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(library), name));
#else
  return dlsym(library, name);
#endif
}

// Every corpus argument and return value is of integer class, so on SysV,
// Win64 and AAPCS64 a call through this uniform 64-bit signature passes
// each argument in the register (or stack slot) the real prototype uses.
using Native = std::uint64_t (*)(std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t,
                                 std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t,
                                 std::uint64_t);

struct Outcome {
  std::string level;
  std::string function;
  std::string lift;     ///< Complete / Partial / Unsupported / Missing
  std::string verdict;  ///< verified / WRONG / agrees / differs / not-evaluated
  std::string detail;
  int vectors = 0;
};

/// Analysis options for a corpus library. Each library is a shared library this test process
/// loads, so its imports bind first in this program's scope (G24-T3): the program is this test
/// executable. Where its path is not known the C library bindings are unknown, and the calls stay
/// Partial.
donkey::AnalysisOptions corpus_analysis_options() {
  donkey::AnalysisOptions options;
  std::error_code error;
  const std::filesystem::path self = std::filesystem::canonical("/proc/self/exe", error);
  if (!error) {
    options.library_search.program = self.string();
  } else if (!testing::internal::GetArgvs().empty()) {
    options.library_search.program =
        std::filesystem::absolute(testing::internal::GetArgvs().front(), error).string();
  }
  return options;
}

IrCallingConvention host_convention() {
  // Windows on Arm uses AAPCS64 for integer arguments, like every other
  // AArch64 platform; only Windows x64 has its own convention.
#if defined(__aarch64__) || defined(_M_ARM64)
  return IrCallingConvention::Aapcs64;
#elif defined(_WIN32)
  return IrCallingConvention::Win64;
#else
  return IrCallingConvention::SysV64;
#endif
}

// The number of input vectors per function. The compiled and interpreted runs
// use the same inputs.
constexpr int kVectorCount = 48;

/// The inputs of one vector. The compiled function gets them as real pointers
/// and the IR gets the addresses of the mapped regions (kP, kQ, ...).
struct VectorInputs {
  std::vector<std::int32_t> p = std::vector<std::int32_t>(64);
  std::vector<std::int32_t> q = std::vector<std::int32_t>(64);
  std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>(256);
  std::vector<std::int32_t> out = std::vector<std::int32_t>(64, -7);
  CorpusPoint point{};
  std::vector<std::uint8_t> text = std::vector<std::uint8_t>(256);
  std::vector<std::uint8_t> set = std::vector<std::uint8_t>(256);
  std::size_t count = 0;
  std::uint64_t native_args[9] = {};
  std::uint64_t ir_args[9] = {};
};

// Fills `in` for one vector. The random draws happen in a fixed order, so
// vector N of a function always receives the same inputs.
void fill_vector_inputs(VectorInputs& in, const CorpusFunction& entry, Rng& rng, int vector) {
  for (auto& v : in.p) {
    v = static_cast<std::int32_t>(rng.next() % 2001) - 1000;
  }
  for (auto& v : in.q) {
    v = static_cast<std::int32_t>(rng.next() % 2001) - 1000;
  }
  for (auto& v : in.bytes) {
    v = static_cast<std::uint8_t>(rng.next());
  }
  if (vector % 3 == 0) {
    in.p[5] = in.p[9] = 17;  // something for count_eq to find
  }
  in.point = CorpusPoint{static_cast<std::int32_t>(rng.next() % 1000),
                         static_cast<std::int32_t>(rng.next() % 1000),
                         static_cast<std::int64_t>(rng.next() % 100000), 250};
  in.count = std::strlen(entry.arguments);
  for (std::size_t i = 0; i < in.count; ++i) {
    const char kind = entry.arguments[i];
    switch (kind) {
      case 'P':
        in.native_args[i] = reinterpret_cast<std::uintptr_t>(in.p.data());
        in.ir_args[i] = kP;
        break;
      case 'Q':
        in.native_args[i] = reinterpret_cast<std::uintptr_t>(in.q.data());
        in.ir_args[i] = kQ;
        break;
      case 'B':
        in.native_args[i] = reinterpret_cast<std::uintptr_t>(in.bytes.data());
        in.ir_args[i] = kB;
        break;
      case 'O':
        in.native_args[i] = reinterpret_cast<std::uintptr_t>(in.out.data());
        in.ir_args[i] = kO;
        break;
      case 'S':
        in.native_args[i] = reinterpret_cast<std::uintptr_t>(&in.point);
        in.ir_args[i] = kS;
        break;
      case 'Z': {
        // Text of up to 120 characters, then a NUL, then more text: every string a function reads
        // ends inside the buffer, and a function bounded by a count may read past the NUL.
        for (auto& v : in.text) {
          v = static_cast<std::uint8_t>(" abcd"[rng.next() % 5]);
        }
        in.text[rng.next() % 121] = 0;
        in.text.back() = 0;
        in.native_args[i] = reinterpret_cast<std::uintptr_t>(in.text.data());
        in.ir_args[i] = kZ;
        break;
      }
      case 'Y': {
        const std::size_t length = rng.next() % 4;
        for (std::size_t j = 0; j < length; ++j) {
          in.set[j] = static_cast<std::uint8_t>(" abcd"[rng.next() % 5]);
        }
        in.native_args[i] = reinterpret_cast<std::uintptr_t>(in.set.data());
        in.ir_args[i] = kY;
        break;
      }
      default:
        in.native_args[i] = in.ir_args[i] = scalar(kind, rng, vector);
    }
  }
}

std::vector<std::uint8_t> bytes_of(const void* data, std::size_t size) {
  const auto* b = static_cast<const std::uint8_t*>(data);
  return std::vector<std::uint8_t>(b, b + size);
}

/// Mapped memory for one vector: the image, plus copies of the pointer
/// arguments so that the IR's writes can be read back afterwards.
donkey::IrEvalMemory vector_memory(const donkey::BinaryImage& image,
                                   std::span<const std::byte> file, const VectorInputs& in) {
  donkey::IrEvalMemory memory(image, file);
  memory.add_region(kP, bytes_of(in.p.data(), in.p.size() * 4));
  memory.add_region(kQ, bytes_of(in.q.data(), in.q.size() * 4));
  memory.add_region(kB, bytes_of(in.bytes.data(), in.bytes.size()));
  memory.add_region(kO, bytes_of(in.out.data(), in.out.size() * 4));
  memory.add_region(kS, bytes_of(&in.point, sizeof(in.point)));
  memory.add_region(kZ, in.text);
  memory.add_region(kY, in.set);
  return memory;
}

/// The function the analysis names `name`, with or without the Mach-O leading
/// underscore. The last match wins.
const donkey::Function* find_corpus_function(const donkey::AnalysisResult& analysis,
                                             const char* name) {
  const donkey::Function* found = nullptr;
  for (const auto& f : analysis.functions) {
    if (f.name == name || f.name == std::string("_") + name) {
      found = &f;
    }
  }
  return found;
}

/// One version of a function: the lifter's output ("lift") or the function as
/// a pass left it.
struct PassSnapshot {
  std::string pass;
  donkey::IrFunction function;
};

/// Everything a caller can see of one run: whether the IR verifies, the outcome
/// (a return value or an error code), and every mapped region afterwards. Two
/// versions of a function agree when these are equal.
struct Observation {
  bool verified = false;
  bool partial = false;  ///< IrFunction::partial, which decides how the result is reported
  bool evaluated = false;
  std::string error;  ///< error code when not evaluated
  std::uint64_t return_value = 0;
  std::vector<std::vector<std::uint8_t>> regions;  ///< kP, kQ, kB, kO, kS, kZ, kY
  bool operator==(const Observation&) const = default;
};

Observation observe(const donkey::IrFunction& function, bool verified, const VectorInputs& in,
                    const donkey::BinaryImage& image, std::span<const std::byte> file,
                    const donkey::IrEvalOptions& options) {
  Observation observation;
  observation.verified = verified;
  observation.partial = function.partial;
  donkey::IrEvalMemory memory = vector_memory(image, file, in);
  auto result = donkey::evaluate_ir(function, std::span(in.ir_args, in.count), memory, options);
  if (result) {
    observation.evaluated = true;
    observation.return_value = result.value().return_value;
  } else {
    observation.error = result.diagnostic().code;
  }
  for (const std::uint64_t base : {kP, kQ, kB, kO, kS, kZ, kY}) {
    const auto* bytes = memory.region(base);
    observation.regions.push_back(bytes != nullptr ? *bytes : std::vector<std::uint8_t>{});
  }
  return observation;
}

std::string outcome_text(const Observation& observation) {
  if (!observation.evaluated) {
    return "error " + observation.error;
  }
  char text[40];
  std::snprintf(text, sizeof(text), "returned 0x%llx",
                static_cast<unsigned long long>(observation.return_value));
  return text;
}

std::string describe_difference(const Observation& before, const Observation& after) {
  if (before.verified != after.verified) {
    return "changed whether the IR verifies";
  }
  if (before.partial != after.partial) {
    return "changed whether the function is reported Partial";
  }
  if (before.evaluated != after.evaluated || before.error != after.error ||
      before.return_value != after.return_value) {
    return "changed the outcome from " + outcome_text(before) + " to " + outcome_text(after);
  }
  return "left a mapped region with different contents";
}

/// Compares every version with the first (the lifter's output) on all corpus
/// vectors. Returns "" when they all agree, otherwise a description of the
/// first difference.
/// The callees of a call-heavy function, lifted on demand from the library under test (G21-T1):
/// the interpreter runs a resolved call's callee from its own IR. The object hands out a pointer to
/// its resolver, so it is neither copied nor moved.
/// Lifts each callee once, on demand. The resolver fills its cache as calls are run, so instances
/// are not const.
class CalleeResolver {
 public:
  CalleeResolver(const donkey::BinaryImage& image, const donkey::AnalysisResult& analysis)
      : image_(image),
        analysis_(analysis),
        resolve_([this](std::uint64_t address) { return lookup(address); }) {
    // One cache of callee summaries for every callee of this image (G21-T2).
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

std::string first_difference(const std::vector<PassSnapshot>& versions, const CorpusFunction& entry,
                             const donkey::BinaryImage& image, std::span<const std::byte> file,
                             const donkey::IrEvalOptions& options) {
  std::vector<bool> verified;
  for (const PassSnapshot& version : versions) {
    verified.push_back(donkey::verify_ir(version.function).has_value());
  }
  Rng rng(0x5EEDULL ^ std::hash<std::string>{}(entry.name));
  for (int vector = 0; vector < kVectorCount; ++vector) {
    VectorInputs in;
    fill_vector_inputs(in, entry, rng, vector);
    const Observation expected =
        observe(versions.front().function, verified.front(), in, image, file, options);
    for (std::size_t i = 1; i < versions.size(); ++i) {
      const Observation got = observe(versions[i].function, verified[i], in, image, file, options);
      if (got != expected) {
        return "vector " + std::to_string(vector) + ": after the '" + versions[i].pass +
               "' pass the IR " + describe_difference(expected, got);
      }
    }
  }
  return "";
}

/// The pseudocode of a function, or the error code that rendering reported.
std::string render_or_error(const donkey::IrFunction& function) {
  auto text = donkey::format_pseudocode(function);
  return text.has_value() ? text.value() : "error " + text.diagnostic().code;
}

TEST(DecompilerCorpus, CompleteResultsAgreeWithTheCompiledCode) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  std::vector<Outcome> outcomes;
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    donkey::AnalysisOptions analysis_options = corpus_analysis_options();
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data, analysis_options);
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    void* handle = open_library(library.path);
    ASSERT_NE(handle, nullptr) << "cannot load " << library.path;

    donkey::IrEvalOptions eval_options;
    eval_options.architecture = loaded.value().image.architecture;
    eval_options.convention = host_convention();
    eval_options.thread_canary = host_thread_canary();
    // The interpreter runs a callee's own IR; the native call runs the compiled code.
    CalleeResolver callees(loaded.value().image, analysis.value());
    eval_options.callees = callees.get();

    for (const CorpusFunction& entry : kCorpus) {
      Outcome outcome;
      outcome.level = library.level;
      outcome.function = entry.name;
      const donkey::Function* function = nullptr;
      for (const auto& f : analysis.value().functions) {
        if (f.name == entry.name || f.name == std::string("_") + entry.name) {
          function = &f;
        }
      }
      void* symbol = find_symbol(handle, entry.name);
      if (function == nullptr || symbol == nullptr) {
        outcome.lift = "Missing";
        outcome.verdict = "not-evaluated";
        outcome.detail = function == nullptr ? "not found by analysis" : "not exported";
        outcomes.push_back(outcome);
        continue;
      }
      auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
      if (!lifted) {
        outcome.lift = "Unsupported";
        outcome.verdict = "not-evaluated";
        outcome.detail = lifted.diagnostic().code;
        outcomes.push_back(outcome);
        continue;
      }
      // Only verified IR is ever shown: IR the verifier rejects is not a
      // decompilation, and must never be counted as one.
      auto verified = donkey::verify_ir(lifted.value());
      if (!verified.has_value()) {
        outcome.lift = "Rejected";
        outcome.verdict = "not-evaluated";
        outcome.detail = verified.diagnostic().code + ": " + verified.diagnostic().message;
        outcomes.push_back(outcome);
        continue;
      }
      const bool complete = !lifted.value().partial;
      outcome.lift = complete ? "Complete" : "Partial";
      if (complete) {
        // #400: no Complete function may print an operand-less condition such as `if (flags >)`.
        auto rendered = donkey::format_pseudocode_lines(lifted.value());
        ASSERT_TRUE(rendered.has_value())
            << library.level << " " << entry.name << ": " << rendered.diagnostic().message;
        for (const donkey::PseudocodeLine& pl : rendered.value().lines) {
          std::string_view code = pl.text;
          if (const std::size_t slash = code.find("//"); slash != std::string_view::npos) {
            code = code.substr(0, slash);
          }
          if (const std::size_t blk = code.find("/*"); blk != std::string_view::npos) {
            code = code.substr(0, blk);
          }
          EXPECT_EQ(code.find("flags "), std::string_view::npos)
              << library.level << " " << entry.name
              << " printed operand-less condition: " << pl.text;
        }
      }
      const auto native = reinterpret_cast<Native>(symbol);

      Rng rng(0x5EEDULL ^ std::hash<std::string>{}(entry.name));
      bool mismatch = false;
      std::string eval_error;
      for (int vector = 0; vector < kVectorCount && !mismatch && eval_error.empty(); ++vector) {
        VectorInputs in;
        fill_vector_inputs(in, entry, rng, vector);
        donkey::IrEvalMemory memory = vector_memory(loaded.value().image, loaded.value().data, in);

        auto ir = donkey::evaluate_ir(lifted.value(), std::span(in.ir_args, in.count), memory,
                                      eval_options);
        const std::uint64_t got_native =
            native(in.native_args[0], in.native_args[1], in.native_args[2], in.native_args[3],
                   in.native_args[4], in.native_args[5], in.native_args[6], in.native_args[7],
                   in.native_args[8]);
        if (!ir) {
          eval_error = ir.diagnostic().code + ": " + ir.diagnostic().message;
          break;
        }
        ++outcome.vectors;
        const std::uint64_t m = width_mask(entry.returns);
        if ((ir.value().return_value & m) != (got_native & m)) {
          mismatch = true;
          char text[160];
          std::snprintf(text, sizeof(text), "vector %d: IR returned 0x%llx, compiled code 0x%llx",
                        vector, static_cast<unsigned long long>(ir.value().return_value & m),
                        static_cast<unsigned long long>(got_native & m));
          outcome.detail = text;
        }
        // Memory written through pointer arguments must match too.
        if (std::strchr(entry.arguments, 'O') != nullptr &&
            *memory.region(kO) != bytes_of(in.out.data(), in.out.size() * 4)) {
          mismatch = true;
          outcome.detail = "vector " + std::to_string(vector) + ": output buffer differs";
        }
        if (std::strchr(entry.arguments, 'S') != nullptr &&
            *memory.region(kS) != bytes_of(&in.point, sizeof(in.point))) {
          mismatch = true;
          outcome.detail = "vector " + std::to_string(vector) + ": struct contents differ";
        }
        if (std::strchr(entry.arguments, 'Z') != nullptr && *memory.region(kZ) != in.text) {
          mismatch = true;
          outcome.detail = "vector " + std::to_string(vector) + ": text buffer differs";
        }
      }
      if (!eval_error.empty()) {
        outcome.verdict = "not-evaluated";
        outcome.detail = eval_error;
      } else if (mismatch) {
        outcome.verdict = complete ? "WRONG" : "differs";
      } else {
        outcome.verdict = complete ? "verified" : "agrees";
        if (!complete && !lifted.value().notes.empty()) {
          outcome.detail = lifted.value().notes.back();  // why it is Partial
        }
      }
      outcomes.push_back(outcome);
    }
  }

  // Report: matrix by optimisation level.
  std::map<std::string, std::map<std::string, int>> totals;
  std::string json = "{\n  \"schema\": \"donkey.decompiler_corpus.v1\",\n";
  json += "  \"compiler\": \"" DONKEY_CORPUS_COMPILER "\",\n";
  json += "  \"outcomes\": [";
  bool first = true;
  for (const Outcome& o : outcomes) {
    ++totals[o.level][o.lift + "/" + o.verdict];
    std::string detail;
    for (char ch : o.detail) {
      if (ch == '"' || ch == '\\') {
        detail.push_back('\\');
      }
      detail.push_back(ch);
    }
    json += std::string(first ? "\n" : ",\n") + "    {\"level\": \"" + o.level +
            "\", \"function\": \"" + o.function + "\", \"lift\": \"" + o.lift +
            "\", \"verdict\": \"" + o.verdict + "\", \"vectors\": " + std::to_string(o.vectors) +
            ", \"detail\": \"" + detail + "\"}";
    first = false;
  }
  json += "\n  ]\n}\n";
  std::ofstream(DONKEY_CORPUS_REPORT, std::ios::binary | std::ios::trunc) << json;
  for (const auto& [level, counts] : totals) {
    std::printf("[corpus %s]", level.c_str());
    for (const auto& [kind, n] : counts) {
      std::printf(" %s=%d", kind.c_str(), n);
    }
    std::printf("\n");
  }
  for (const Outcome& o : outcomes) {
    if (o.verdict != "verified") {
      std::printf("  %s %-18s %-11s %-13s %s\n", o.level.c_str(), o.function.c_str(),
                  o.lift.c_str(), o.verdict.c_str(), o.detail.c_str());
    }
  }

  for (const Outcome& o : outcomes) {
    EXPECT_NE(o.lift, "Rejected") << o.level << " " << o.function
                                  << ": the lifter produced IR its verifier rejects: " << o.detail;
    EXPECT_NE(o.verdict, "WRONG") << o.level << " " << o.function
                                  << " is reported Complete but computes something else: "
                                  << o.detail;
  }

  // The carry-chain functions are Complete under Clang 18.1 on x86-64 at every level. The
  // double-width multiply and divide functions are Complete under Clang 18.1 and under GCC 13.3
  // on Linux x86-64 at every level. A fall back to Partial would hide a wrong carry or quotient,
  // so it must fail here. Other compilers and hosts are not measured for these functions.
#if defined(__x86_64__) || defined(_M_X64)
  const bool clang18 = std::strstr(DONKEY_CORPUS_COMPILER, "Clang 18") != nullptr;
  bool gcc13_linux = false;
#if defined(__linux__)
  gcc13_linux = std::strstr(DONKEY_CORPUS_COMPILER, "GNU 13") != nullptr;
#endif
  if (clang18 || gcc13_linux) {
    for (const Outcome& o : outcomes) {
      const bool carry = clang18 && (o.function == "c_add128_hi" || o.function == "c_sub128_hi" ||
                                     o.function == "c_add_wraps");
      const bool wide = o.function == "c_mulhi_u64" || o.function == "c_mulhi_s64" ||
                        o.function == "c_udiv32" || o.function == "c_sdiv32" ||
                        o.function == "c_udiv64" || o.function == "c_sdiv64" ||
                        o.function == "c_div10";
      if (!carry && !wide) {
        continue;
      }
      EXPECT_EQ(o.lift, "Complete") << o.level << " " << o.function;
      EXPECT_EQ(o.verdict, "verified") << o.level << " " << o.function << ": " << o.detail;
      EXPECT_EQ(o.vectors, kVectorCount) << o.level << " " << o.function;
    }
  }
  // A call chain two levels deep (G21-T2): the helper's own calls resolve first, so the caller's
  // call resolves and the interpreter runs both levels. Measured Complete at every level under
  // Clang 18.1 and GCC 13.3 where calls resolve (System V); before call summaries it was Partial.
  if ((clang18 || gcc13_linux) && host_convention() == donkey::IrCallingConvention::SysV64) {
    bool seen = false;
    for (const Outcome& o : outcomes) {
      if (o.function != "c_call_nested") {
        continue;
      }
      seen = true;
      EXPECT_EQ(o.lift, "Complete") << o.level << " " << o.function << ": " << o.detail;
      EXPECT_EQ(o.verdict, "verified") << o.level << " " << o.function << ": " << o.detail;
      EXPECT_EQ(o.vectors, kVectorCount) << o.level << " " << o.function;
    }
    EXPECT_TRUE(seen) << "c_call_nested is missing from the corpus";
  }
  // Win64 calls (G21-T2): on PE x86-64 the integer arguments are rcx, rdx, r8 and r9, the 32-byte
  // shadow space comes before the stack arguments, and the result is rax. Every call-heavy
  // function resolves and agrees with the compiled code. Measured on Windows x86-64 with
  // MinGW-w64 GCC 16.2 at -O0, -O2, -O3 and -O3 -march=x86-64-v2 (8 functions, 4 levels); before
  // Win64 call summaries all were Partial there.
  if (host_convention() == donkey::IrCallingConvention::Win64 &&
      std::strstr(DONKEY_CORPUS_COMPILER, "GNU") != nullptr) {
    std::size_t seen = 0;
    for (const Outcome& o : outcomes) {
      if (std::string_view(o.function).rfind("c_call_", 0) != 0) {
        continue;
      }
      // Indirect call sites (G21-T6) follow a different rule: the function is Complete
      // only when the joined target record is, so they are not asserted here (the S6/S7
      // corpus tests govern them).
      if (o.function == "c_call_table" || o.function == "c_call_choice" ||
          o.function == "c_call_unbounded" || o.function == "c_call_mixed") {
        continue;
      }
      ++seen;
      EXPECT_EQ(o.lift, "Complete") << o.level << " " << o.function << ": " << o.detail;
      EXPECT_EQ(o.verdict, "verified") << o.level << " " << o.function << ": " << o.detail;
      EXPECT_EQ(o.vectors, kVectorCount) << o.level << " " << o.function;
    }
    EXPECT_GT(seen, 0U) << "the call-heavy functions are missing from the corpus";
  }
  // Calls of C library functions with executable models (G21-T7): the import binds to the C
  // library in this program's scope, the call carries the function's prototype, and the
  // interpreter runs the model. Measured Complete and verified under GCC 13.3 on Linux x86-64 at
  // every level: all 44 (11 functions, 4 levels). c_lib_memcpy_sum above -O0 zeroes a caller-saved
  // register with `xor ecx, ecx` after the call, which reads no value of ecx.
  if (gcc13_linux) {
    std::size_t checked = 0;
    for (const Outcome& o : outcomes) {
      if (std::string_view(o.function).rfind("c_lib_", 0) != 0) {
        continue;
      }
      ++checked;
      EXPECT_EQ(o.lift, "Complete") << o.level << " " << o.function << ": " << o.detail;
      EXPECT_EQ(o.verdict, "verified") << o.level << " " << o.function << ": " << o.detail;
      EXPECT_EQ(o.vectors, kVectorCount) << o.level << " " << o.function;
    }
    EXPECT_EQ(checked, 11U * std::size(kLibraries));
  }
  // Calls of strcmp, strncmp and memcmp, which have sign-only models (G21-T7): a caller that only
  // tests the result against zero is verified against the compiled code, whose C library returns a
  // different int with the same sign. A caller that returns the value, or adds to it, reads more
  // than its sign: it must be Partial (the model's -1 or 1 is not what the library gives). Other
  // callers (c_sign_order, c_sign_prefix, c_sign_memcmp) are Complete or Partial depending on how
  // the compiler tests the result: `cmp $1, %eax` then `sbb`, and a spill to the stack at -O0, are
  // not followed, so they are not asserted; the check of every result above still holds them.
  if (gcc13_linux && host_convention() == donkey::IrCallingConvention::SysV64) {
    std::size_t verified = 0;
    std::size_t partial = 0;
    for (const Outcome& o : outcomes) {
      const std::string_view name = o.function;
      if (name == "c_sign_raw" || name == "c_sign_raw_sum" || name == "c_sign_biased") {
        ++partial;
        EXPECT_EQ(o.lift, "Partial") << o.level << " " << o.function << ": " << o.detail;
      } else if (name == "c_sign_streq" || name == "c_sign_loop") {
        ++verified;
        EXPECT_EQ(o.lift, "Complete") << o.level << " " << o.function << ": " << o.detail;
        EXPECT_EQ(o.verdict, "verified") << o.level << " " << o.function << ": " << o.detail;
        EXPECT_EQ(o.vectors, kVectorCount) << o.level << " " << o.function;
      }
    }
    EXPECT_EQ(verified, 2U * std::size(kLibraries));
    EXPECT_EQ(partial, 3U * std::size(kLibraries));
  }
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
  {
    bool gcc13_linux = false;
#if defined(__linux__)
    gcc13_linux = std::strstr(DONKEY_CORPUS_COMPILER, "GNU 13") != nullptr;
#endif
    // AArch64 calls (G21-T1/T2 for AAPCS64): every call-heavy function, the tail calls of -O2 and
    // -O3 among them, resolves and agrees with the compiled code. Measured under GCC 13.3 on Linux
    // AArch64 (qemu-aarch64 and native) at every level; before AArch64 call summaries all were
    // Partial.
    if (gcc13_linux && host_convention() == donkey::IrCallingConvention::Aapcs64) {
      std::size_t seen = 0;
      for (const Outcome& o : outcomes) {
        if (o.function.rfind("c_call_", 0) != 0) {
          continue;
        }
        // The indirect dispatches (G21-T6-S6): the bounded table is checked by
        // IndirectCallsAgreeWithTheCompiledCode wherever the AArch64 resolver (G21-T6-S7)
        // produces a record; the others stay Partial and are asserted there. -O0 loads the
        // pointer from a stack slot, so no record is produced.
        if (o.function == "c_call_table" || o.function == "c_call_choice" ||
            o.function == "c_call_unbounded" || o.function == "c_call_mixed") {
          continue;
        }
        ++seen;
        EXPECT_EQ(o.lift, "Complete") << o.level << " " << o.function << ": " << o.detail;
        EXPECT_EQ(o.verdict, "verified") << o.level << " " << o.function << ": " << o.detail;
        EXPECT_EQ(o.vectors, kVectorCount) << o.level << " " << o.function;
      }
      EXPECT_GT(seen, 0U) << "the call-heavy functions are missing from the corpus";
    }
    // Calls of C library functions with executable models on AArch64 (G21-T7 for AAPCS64): the
    // arguments in x0-x2 (an int in w0-w2), the result in x0. Measured under GCC 13.3 on Linux
    // AArch64 (qemu-aarch64) at -O0, -O2 and -O3: all 33 (11 functions, 3 levels).
    if (gcc13_linux && host_convention() == donkey::IrCallingConvention::Aapcs64) {
      std::size_t checked = 0;
      for (const Outcome& o : outcomes) {
        if (o.function.rfind("c_lib_", 0) != 0) {
          continue;
        }
        ++checked;
        EXPECT_EQ(o.lift, "Complete") << o.level << " " << o.function << ": " << o.detail;
        EXPECT_EQ(o.verdict, "verified") << o.level << " " << o.function << ": " << o.detail;
        EXPECT_EQ(o.vectors, kVectorCount) << o.level << " " << o.function;
      }
      EXPECT_EQ(checked, 11U * std::size(kLibraries));
    }
  }
#endif
  // G21-T6-S6: a dispatch with no bound on its index, and one whose targets disagree on their
  // signature, are never Complete, at any level: a proven set there would be a guess. The two
  // tables are not read-only and the index is masked, so no record can prove them.
  for (const Outcome& o : outcomes) {
    if (o.function == "c_call_unbounded" || o.function == "c_call_mixed") {
      EXPECT_EQ(o.lift, "Partial") << o.level << " " << o.function << ": " << o.detail;
    }
  }
}

// A corpus library is a shared library: without the program that loads it, where its imports bind
// is not known (G24-T3), so no call of it runs a model and the callers stay Partial.
// G27-T1 differential: emulating a corpus function with the argument
// registers preset the way evaluate_ir would place them (named parameter
// registers for a floating-point signature, else the convention's table)
// gives the oracle's return value, step count and output regions, and stops
// with the oracle's code where the oracle fails. The compiled-code
// comparison itself stays with CompleteResultsAgreeWithTheCompiledCode.
TEST(DecompilerCorpus, EmulationMatchesTheOracle) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    auto analysis =
        donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

    donkey::IrEvalOptions eval_options;
    eval_options.architecture = loaded.value().image.architecture;
    eval_options.convention = host_convention();
    eval_options.thread_canary = host_thread_canary();
    CalleeResolver callees(loaded.value().image, analysis.value());
    eval_options.callees = callees.get();

    // The presets evaluate_ir's placement would make, and whether every
    // argument fits in them. Past the argument registers there is no register
    // to preset, so such a vector also passes its arguments positionally
    // (presets then re-apply the register ones, with the same values).
    const auto presets_for = [&](const donkey::IrFunction& function, const VectorInputs& in) {
      std::vector<donkey::IrRegisterValue> presets;
      const bool named_parameters = std::any_of(
          function.parameters.begin(), function.parameters.end(), [](const donkey::IrParameter& p) {
            return p.abi_register.rfind("xmm", 0) == 0 ||
                   donkey::internal::scalar_fp_width(p.abi_register) != 0 ||
                   donkey::internal::is_simd_register(p.abi_register);
          });
      const bool register_convention = eval_options.convention == IrCallingConvention::SysV64 ||
                                       eval_options.convention == IrCallingConvention::Win64 ||
                                       eval_options.convention == IrCallingConvention::Aapcs64;
      if (named_parameters && register_convention) {
        const std::size_t count = std::min<std::size_t>(in.count, function.parameters.size());
        for (std::size_t i = 0; i < count; ++i) {
          presets.push_back(donkey::IrRegisterValue{
              function.parameters[i].abi_register, in.ir_args[i],
              static_cast<std::uint8_t>(
                  function.parameters[i].width == 0 ? 8 : function.parameters[i].width)});
        }
        return std::pair{presets, in.count <= function.parameters.size()};
      }
      static const char* const kSysV[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
      static const char* const kWin64[] = {"rcx", "rdx", "r8", "r9"};
      static const char* const kAapcs[] = {"x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7"};
      const char* const* table = nullptr;
      std::size_t capacity = 0;
      switch (eval_options.convention) {
        case IrCallingConvention::SysV64:
          table = kSysV;
          capacity = 6;
          break;
        case IrCallingConvention::Win64:
          table = kWin64;
          capacity = 4;
          break;
        case IrCallingConvention::Aapcs64:
          table = kAapcs;
          capacity = 8;
          break;
        case IrCallingConvention::Cdecl32:
          break;
      }
      for (std::size_t i = 0; i < std::min(in.count, capacity); ++i) {
        presets.push_back(donkey::IrRegisterValue{table[i], in.ir_args[i], 8});
      }
      return std::pair{presets, in.count <= capacity};
    };

    std::size_t compared = 0;
    for (const CorpusFunction& entry : kCorpus) {
      const donkey::Function* function = find_corpus_function(analysis.value(), entry.name);
      if (function == nullptr) {
        continue;
      }
      auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
      if (!lifted || !donkey::verify_ir(lifted.value())) {
        continue;
      }
      ++compared;
      Rng rng(0x5EEDULL ^ std::hash<std::string>{}(entry.name));
      for (int vector = 0; vector < kVectorCount; ++vector) {
        VectorInputs in;
        fill_vector_inputs(in, entry, rng, vector);
        donkey::IrEvalMemory oracle_memory =
            vector_memory(loaded.value().image, loaded.value().data, in);
        auto oracle = donkey::evaluate_ir(lifted.value(), std::span(in.ir_args, in.count),
                                          oracle_memory, eval_options);
        donkey::IrEvalMemory memory = vector_memory(loaded.value().image, loaded.value().data, in);
        donkey::IrEmulationOptions emulate_options;
        emulate_options.eval = eval_options;
        const auto [presets, fits_registers] = presets_for(lifted.value(), in);
        emulate_options.initial_registers = presets;
        const std::span<const std::uint64_t> positional =
            fits_registers ? std::span<const std::uint64_t>{}
                           : std::span<const std::uint64_t>(in.ir_args, in.count);
        auto outcome = donkey::emulate_ir(lifted.value(), positional, memory, emulate_options);
        ASSERT_TRUE(outcome.has_value())
            << entry.name << " vector " << vector << ": " << outcome.diagnostic().code;
        const donkey::IrEmulationOutcome& result = outcome.value();
        if (oracle) {
          ASSERT_EQ(result.stop, donkey::IrEmulationStop::Returned)
              << entry.name << " vector " << vector << ": stopped " << result.code;
          ASSERT_TRUE(result.return_value.has_value());
          EXPECT_EQ(*result.return_value, oracle.value().return_value)
              << entry.name << " vector " << vector;
          EXPECT_EQ(result.steps, oracle.value().steps) << entry.name << " vector " << vector;
        } else {
          EXPECT_NE(result.stop, donkey::IrEmulationStop::Returned)
              << entry.name << " vector " << vector;
          EXPECT_EQ(result.code, oracle.diagnostic().code) << entry.name << " vector " << vector;
          EXPECT_FALSE(result.return_value.has_value());
        }
        for (const std::uint64_t base : {kP, kQ, kB, kO, kS, kZ, kY}) {
          ASSERT_NE(oracle_memory.region(base), nullptr);
          ASSERT_NE(memory.region(base), nullptr);
          EXPECT_EQ(*memory.region(base), *oracle_memory.region(base))
              << entry.name << " vector " << vector << " region 0x" << std::hex << base << std::dec;
        }
      }
    }
    EXPECT_GT(compared, 0U) << library.path << ": no corpus function compared";
  }
}

TEST(DecompilerCorpus, CLibraryCallsNeedTheProgramThatLoadsTheLibrary) {
#if !defined(__linux__) || !(defined(__x86_64__) || defined(_M_X64))
  GTEST_SKIP() << "measured on Linux x86-64";
#endif
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O2_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  const auto lifted_strlen = [&](const donkey::AnalysisOptions& options) {
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data, options);
    EXPECT_TRUE(analysis.has_value());
    const donkey::Function* function = find_corpus_function(analysis.value(), "c_lib_strlen");
    EXPECT_NE(function, nullptr);
    auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
    EXPECT_TRUE(lifted.has_value());
    return std::make_pair(analysis.value().c_library_imports.size(), std::move(lifted.value()));
  };
  const auto [alone_bound, alone] = lifted_strlen(donkey::AnalysisOptions{});
  EXPECT_EQ(alone_bound, 0U);
  EXPECT_TRUE(alone.partial);
  const auto [bound, with_program] = lifted_strlen(corpus_analysis_options());
  EXPECT_GT(bound, 0U);
  EXPECT_FALSE(with_program.partial);
  bool modelled = false;
  for (const donkey::IrBlock& block : with_program.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      modelled = modelled || statement.call_model == "strlen";
    }
  }
  EXPECT_TRUE(modelled);
}

// A17 and G03-T3: the recogniser is measured on the dedicated jump-table
// fixture, a 16-case switch whose cases depend on the second argument, built
// at -O2. The corpus' c_switch_dense is not a code jump table on every host
// toolchain (MinGW-w64 GCC: a compare chain at -O0, a table of 32-bit offsets
// at -O2; AArch64: a compare chain or a constant lookup), so it is not used.
TEST(DecompilerCorpus, JumpTableIsRecoveredWithEvidence) {
  auto corpus = donkey::load_binary(DONKEY_CORPUS_O0_PATH);
  ASSERT_TRUE(corpus.has_value());
  const donkey::Architecture architecture = corpus.value().image.architecture;
  if (architecture != donkey::Architecture::X86_64 &&
      architecture != donkey::Architecture::AArch64) {
    GTEST_SKIP() << "jump-table recovery is implemented for x86-64 and AArch64 only";
  }
  const char* name = "jt_dispatch16";
  auto loaded = donkey::load_binary(DONKEY_JUMP_TABLE_O2_PATH);
  ASSERT_TRUE(loaded.has_value());
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = nullptr;
  for (const auto& f : analysis.value().functions) {
    if (f.name == name || f.name == std::string("_") + name) {
      function = &f;
    }
  }
  ASSERT_NE(function, nullptr);
  const donkey::JumpTable* table = nullptr;
  for (const auto& candidate : analysis.value().cfg.jump_tables) {
    if (candidate.jump_address >= function->address &&
        candidate.jump_address < function->end_address) {
      table = &candidate;
    }
  }
  if (table == nullptr) {
    // Diagnostic for the failure: the function's bytes, so a run on another toolchain shows
    // the table lowering that was not recognised.
    std::string dump;
    const auto start = loaded.value().image.va_to_file_offset(function->address);
    if (start.has_value()) {
      for (std::uint64_t at = start.value();
           at < start.value() + (function->end_address - function->address) &&
           at < loaded.value().data.size();
           ++at) {
        char byte[4];
        std::snprintf(
            byte, sizeof(byte), "%02x",
            static_cast<unsigned>(std::to_integer<std::uint8_t>(loaded.value().data[at])));
        dump += byte;
      }
    }
    FAIL() << "no jump table recovered in " << name << "; function bytes " << dump;
  }
  EXPECT_EQ(table->targets.size(), 16U);
  for (const std::uint64_t target : table->targets) {
    EXPECT_GE(target, function->address);
    EXPECT_LT(target, function->end_address);
  }
  EXPECT_FALSE(function->estimated) << "a recovered table leaves no unknown successor";
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
  ASSERT_TRUE(lifted.has_value());
  EXPECT_FALSE(lifted.value().partial);
  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("switch ("), std::string::npos) << text.value();
}

// The jump-table fixture (G03-T3) is measured on its own, so that the corpus
// counts above stay as they are. It must lift Complete on every host with a
// code jump table, and the IR must agree with the compiled code on every
// input vector.
constexpr CorpusFunction kJumpTableFixture[] = {
    {"jt_dispatch16", 'i', "ii"},
};

TEST(DecompilerCorpus, JumpTableFixtureAgreesWithTheCompiledCode) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  auto loaded = donkey::load_binary(DONKEY_JUMP_TABLE_O2_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  void* handle = open_library(DONKEY_JUMP_TABLE_O2_PATH);
  ASSERT_NE(handle, nullptr) << "cannot load " << DONKEY_JUMP_TABLE_O2_PATH;

  donkey::IrEvalOptions eval_options;
  eval_options.architecture = loaded.value().image.architecture;
  eval_options.convention = host_convention();
  eval_options.thread_canary = host_thread_canary();

  for (const CorpusFunction& entry : kJumpTableFixture) {
    const donkey::Function* function = nullptr;
    for (const auto& f : analysis.value().functions) {
      if (f.name == entry.name || f.name == std::string("_") + entry.name) {
        function = &f;
      }
    }
    void* symbol = find_symbol(handle, entry.name);
    ASSERT_NE(function, nullptr) << entry.name << " not found by analysis";
    ASSERT_NE(symbol, nullptr) << entry.name << " not exported";
    auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
    ASSERT_TRUE(lifted.has_value()) << entry.name << ": " << lifted.diagnostic().code;
    auto verified = donkey::verify_ir(lifted.value());
    ASSERT_TRUE(verified.has_value()) << entry.name << ": " << verified.diagnostic().code << ": "
                                      << verified.diagnostic().message;
    EXPECT_FALSE(lifted.value().partial) << entry.name << " should lift Complete";

    const auto native = reinterpret_cast<Native>(symbol);
    Rng rng(0x5EEDULL ^ std::hash<std::string>{}(entry.name));
    for (int vector = 0; vector < kVectorCount; ++vector) {
      VectorInputs in;
      fill_vector_inputs(in, entry, rng, vector);
      donkey::IrEvalMemory memory = vector_memory(loaded.value().image, loaded.value().data, in);
      auto ir = donkey::evaluate_ir(lifted.value(), std::span(in.ir_args, in.count), memory,
                                    eval_options);
      ASSERT_TRUE(ir.has_value()) << entry.name << ": " << ir.diagnostic().code;
      const std::uint64_t got_native =
          native(in.native_args[0], in.native_args[1], in.native_args[2], in.native_args[3],
                 in.native_args[4], in.native_args[5], in.native_args[6], in.native_args[7],
                 in.native_args[8]);
      const std::uint64_t m = width_mask(entry.returns);
      EXPECT_EQ(ir.value().return_value & m, got_native & m) << entry.name << " vector " << vector;
    }
  }
}

// G21-T6-S6: the indirect-call oracle. For every corpus level and every dispatch case:
//  - a target set the analysis proved (a complete record, G21-T6-S2) is exactly the set the
//    lifted call statements claim, the function is Complete, and its IR runs;
//  - on every vector the native call runs the real function pointer, and the target it ran
//    (identified by the targets' distinct results) is the one the IR resolved at runtime, and
//    is in the proven set;
//  - every target of a proven set is executed by some vector: a claimed-but-never-executed
//    target fails the test;
//  - an indirect call the record does not prove leaves its function Partial, never Complete.
// The unbounded and disagreeing variants must be Partial at every level.
struct IndirectCorpusCase {
  const char* name;
  char returns;
  const char* arguments;
  int selector;         ///< the argument that selects the target
  int selector_values;  ///< in-range selector values, each forced on its own vector
  int bias;             ///< what the case adds to the target's result
  /// The result when the selector is out of range and no target runs, in the return width;
  /// nullopt when the dispatch always calls a target.
  std::optional<std::uint64_t> no_call_result;
};

const IndirectCorpusCase kIndirectCases[] = {
    {"c_call_table", 'i', "U", 0, 3, 1, 0xffffffffULL},
    {"c_call_choice", 'i', "ii", 0, 2, 1, std::nullopt},
    {"c_call_unbounded", 'i', "ui", 0, 4, 1, std::nullopt},
    {"c_call_mixed", 'i', "ui", 0, 2, 1, std::nullopt},
};

using TargetCall = std::uint64_t (*)(std::uint64_t);

/// The targets whose result (plus the case's bias) is `observed`. The corpus targets give
/// distinct results on purpose, so a vector with a call has exactly one.
std::vector<std::uint64_t> matching_targets(const std::map<std::uint64_t, TargetCall>& targets,
                                            std::uint64_t x, std::uint64_t observed, int bias) {
  std::vector<std::uint64_t> matches;
  for (const auto& [address, call] : targets) {
    if (call(x) + static_cast<std::uint64_t>(bias) == observed) {
      matches.push_back(address);
    }
  }
  return matches;
}

/// A symbol of a loaded corpus library by its analysis name, with or without the leading
/// underscore a Mach-O symbol table has.
void* find_export(void* library, const std::string& name) {
  const auto lookup = [library](const std::string& candidate) {
    return find_symbol(library, candidate.c_str());
  };
  if (void* symbol = lookup(name)) {
    return symbol;
  }
  if (!name.empty() && name.front() == '_') {
    if (void* symbol = lookup(name.substr(1))) {
      return symbol;
    }
  }
  return lookup("_" + name);
}

TEST(DecompilerCorpus, IndirectCallsAgreeWithTheCompiledCode) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    auto analysis =
        donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    void* handle = open_library(library.path);
    ASSERT_NE(handle, nullptr) << "cannot load " << library.path;

    donkey::IrEvalOptions eval_options;
    eval_options.architecture = loaded.value().image.architecture;
    eval_options.convention = host_convention();
    eval_options.thread_canary = host_thread_canary();
    CalleeResolver callees(loaded.value().image, analysis.value());
    eval_options.callees = callees.get();

    for (const IndirectCorpusCase& entry : kIndirectCases) {
      const donkey::Function* function = find_corpus_function(analysis.value(), entry.name);
      void* symbol = find_symbol(handle, entry.name);
      ASSERT_NE(function, nullptr) << library.level << " " << entry.name << " not analysed";
      ASSERT_NE(symbol, nullptr) << library.level << " " << entry.name << " not exported";
      auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
      ASSERT_TRUE(lifted.has_value()) << entry.name << ": " << lifted.diagnostic().code;
      auto verified = donkey::verify_ir(lifted.value());
      ASSERT_TRUE(verified.has_value()) << entry.name << ": " << verified.diagnostic().code << ": "
                                        << verified.diagnostic().message;

      // What the analysis proved: every target of a complete record at a site of this function.
      std::set<std::uint64_t> proven;
      for (const donkey::IndirectCallTargets& record : analysis.value().cfg.indirect_calls) {
        if (record.site >= function->address && record.site < function->end_address &&
            record.complete()) {
          proven.insert(record.targets.begin(), record.targets.end());
        }
      }
      // What the IR claims: the target sets its call statements carry, and whether the dispatch
      // is still indirect.
      std::set<std::uint64_t> claimed;
      bool indirect_call = false;
      for (const donkey::IrBlock& block : lifted.value().blocks) {
        for (const donkey::IrStatement& statement : block.statements) {
          if (statement.op != donkey::IrOp::Call) {
            continue;
          }
          indirect_call = indirect_call || statement.a.kind != donkey::IrOperandKind::Constant;
          claimed.insert(statement.indirect_targets.begin(), statement.indirect_targets.end());
        }
      }
      EXPECT_TRUE(std::includes(proven.begin(), proven.end(), claimed.begin(), claimed.end()))
          << library.level << " " << entry.name
          << ": the IR claims a target no complete record proved";
      if (indirect_call && claimed.empty()) {
        // No agreement signature: the call keeps its operand and the function stays Partial.
        EXPECT_TRUE(lifted.value().partial)
            << library.level << " " << entry.name << " is Complete with an unproven indirect call";
      }
      if (!claimed.empty()) {
        EXPECT_FALSE(lifted.value().partial)
            << library.level << " " << entry.name << " has a proven target set but is Partial: "
            << (lifted.value().notes.empty() ? std::string() : lifted.value().notes.back());
      }

      // The native functions the proven targets name, to identify which one ran from its result.
      std::map<std::uint64_t, TargetCall> target_calls;
      for (const std::uint64_t address : proven) {
        std::string name;
        for (const donkey::Function& candidate : analysis.value().functions) {
          if (candidate.address == address) {
            name = candidate.name;
          }
        }
        ASSERT_FALSE(name.empty()) << entry.name << ": no function at " << address;
        void* target_symbol = find_export(handle, name);
        ASSERT_NE(target_symbol, nullptr) << entry.name << ": target " << name << " not exported";
        target_calls.emplace(address, reinterpret_cast<TargetCall>(target_symbol));
      }

      const auto native = reinterpret_cast<Native>(symbol);
      const CorpusFunction corpus_entry{entry.name, entry.returns, entry.arguments};
      std::set<std::uint64_t> executed;
      const auto run = [&](const VectorInputs& in) {
        const std::uint64_t got_native =
            native(in.native_args[0], in.native_args[1], in.native_args[2], in.native_args[3],
                   in.native_args[4], in.native_args[5], in.native_args[6], in.native_args[7],
                   in.native_args[8]);
        donkey::IrEvalMemory memory = vector_memory(loaded.value().image, loaded.value().data, in);
        auto ir = donkey::evaluate_ir(lifted.value(), std::span(in.ir_args, in.count), memory,
                                      eval_options);
        if (!ir.has_value()) {
          EXPECT_TRUE(lifted.value().partial)
              << library.level << " " << entry.name
              << " is Complete but its IR does not run: " << ir.diagnostic().code;
          return;
        }
        const std::uint64_t mask = width_mask(entry.returns);
        EXPECT_EQ(ir.value().return_value & mask, got_native & mask)
            << library.level << " " << entry.name;
        if (target_calls.empty()) {
          return;  // no proven set on this level: nothing to identify
        }
        const std::uint64_t x = in.native_args[1];
        const std::uint64_t native_masked = got_native & mask;
        const std::vector<std::uint64_t> native_matches =
            matching_targets(target_calls, x, native_masked, entry.bias);
        if (native_matches.empty()) {
          ASSERT_TRUE(entry.no_call_result.has_value() &&
                      native_masked == (*entry.no_call_result & mask))
              << entry.name << ": the compiled code's result is no target's";
          return;  // the selector was out of range: no target ran
        }
        ASSERT_EQ(native_matches.size(), 1U) << entry.name << ": ambiguous target";
        const std::uint64_t native_target = native_matches.front();
        const std::vector<std::uint64_t> ir_matches =
            matching_targets(target_calls, x, ir.value().return_value & mask, entry.bias);
        ASSERT_EQ(ir_matches.size(), 1U) << entry.name << ": the IR's result is no target's";
        EXPECT_EQ(ir_matches.front(), native_target)
            << entry.name << ": the IR resolved a different target than the compiled code";
        EXPECT_TRUE(proven.contains(native_target))
            << entry.name << ": the compiled code called a target outside the proven set";
        executed.insert(native_target);
      };
      Rng rng(0x5EEDULL ^ std::hash<std::string>{}(entry.name));
      for (int vector = 0; vector < kVectorCount; ++vector) {
        VectorInputs in;
        fill_vector_inputs(in, corpus_entry, rng, vector);
        run(in);
      }
      // One vector per in-range selector value: every target of a proven set is reached.
      for (int forced = 0; forced < entry.selector_values; ++forced) {
        Rng forced_rng(0xF0CEDULL + static_cast<std::uint64_t>(forced));
        VectorInputs in;
        fill_vector_inputs(in, corpus_entry, forced_rng, forced);
        in.native_args[entry.selector] = in.ir_args[entry.selector] =
            static_cast<std::uint64_t>(forced);
        run(in);
      }
      if (!proven.empty()) {
        EXPECT_EQ(executed, proven)
            << library.level << " " << entry.name << ": a target of the proven set never ran";
      }
      // Measured on Windows x86-64 with MinGW GCC 16.2: at -O2, -O3 and -O3-x86-64-v2 the bounded
      // table dispatch of c_call_table (three targets) and the cmov dispatch of c_call_choice
      // (two targets) are proven, claimed and Complete. Recorded, not required on other hosts or
      // compilers until their resolvers and measurements land.
#if defined(_WIN32) && (defined(__x86_64__) || defined(_M_X64))
      if (std::strcmp(entry.name, "c_call_table") == 0 &&
          std::strstr(DONKEY_CORPUS_COMPILER, "GNU") != nullptr && library.level[1] != '0') {
        EXPECT_EQ(proven.size(), 3U) << library.level;
        EXPECT_EQ(claimed, proven) << library.level;
        EXPECT_FALSE(lifted.value().partial) << library.level;
      }
      if (std::strcmp(entry.name, "c_call_choice") == 0 &&
          std::strstr(DONKEY_CORPUS_COMPILER, "GNU") != nullptr && library.level[1] != '0') {
        EXPECT_EQ(proven.size(), 2U) << library.level;
        EXPECT_EQ(claimed, proven) << library.level;
        EXPECT_FALSE(lifted.value().partial) << library.level;
      }
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
      // G21-T6-S7: where the AArch64 resolver produces the bounded table's record, its three
      // targets agree, so the IR must claim exactly that set and the function must be
      // Complete. The level is recorded, not required, until the AArch64 corpus measures
      // which levels produce the record (-O0 loads the pointer from a stack slot).
      if (std::strcmp(entry.name, "c_call_table") == 0 && !proven.empty()) {
        EXPECT_EQ(claimed, proven) << library.level;
        EXPECT_FALSE(lifted.value().partial) << library.level;
      }
#endif
    }
  }
}

// M8 struct recovery: at -O2 c_point_sum reads every field of
// struct corpus_point through its untouched pointer argument; the inferred
// layout must be exactly the real one (offsets and widths).
TEST(DecompilerCorpus, StructLayoutRecoveredBehindAPointerArgument) {
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O2_PATH);
  ASSERT_TRUE(loaded.has_value());
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = nullptr;
  for (const auto& f : analysis.value().functions) {
    if (f.name == "c_point_sum" || f.name == "_c_point_sum") {
      function = &f;
    }
  }
  ASSERT_NE(function, nullptr);
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
  ASSERT_TRUE(lifted.has_value());
  ASSERT_EQ(lifted.value().pointer_structs.size(), 1U);
  const auto& fields = lifted.value().pointer_structs.front().fields;
  const std::vector<std::pair<std::int64_t, std::uint8_t>> real = {{0, 4}, {4, 4}, {8, 8}, {16, 1}};
  ASSERT_EQ(fields.size(), real.size());
  for (std::size_t i = 0; i < real.size(); ++i) {
    EXPECT_EQ(fields[i].offset, real[i].first) << "field " << i;
    EXPECT_EQ(fields[i].width, real[i].second) << "field " << i;
  }
  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("->f_8"), std::string::npos) << text.value();
}

// G04-T0: every pass that runs after lifting must keep the IR's meaning. Each
// corpus function is lifted with passes disabled, then the passes are run and
// the hook records the function after each one. Every version is interpreted
// on all corpus vectors and must give the same observation as the lifter's
// output, Partial functions included. The test also checks that the hook saw
// each pass, and that the pipeline matches what lift_function produces.
// G04-T2 measurement: the total number of pseudocode statement lines across the corpus,
// before and after the statement passes (the state after recover_pointer_structs is "before").
// The statement passes must make it smaller at every level.
TEST(DecompilerCorpus, StatementPassesShortenThePseudocode) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    auto analysis =
        donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

    std::vector<std::size_t> before_lines;
    std::vector<std::size_t> after_lines;
    for (const CorpusFunction& entry : kCorpus) {
      const donkey::Function* function = find_corpus_function(analysis.value(), entry.name);
      ASSERT_NE(function, nullptr) << entry.name;
      donkey::LiftOptions raw_options;
      raw_options.run_passes = false;
      auto raw =
          donkey::lift_function(loaded.value().image, analysis.value(), *function, raw_options);
      ASSERT_TRUE(raw.has_value()) << entry.name;

      donkey::PassOptions pass_options;
      pass_options.architecture = loaded.value().image.architecture;
      pass_options.format = loaded.value().image.format;
      donkey::IrFunction before;
      pass_options.after_pass = [&before](std::string_view pass, const donkey::IrFunction& after) {
        if (pass == "recover_pointer_structs") {
          before = after;
        }
      };
      donkey::IrFunction piped = raw.value();
      donkey::run_ir_passes(piped, pass_options);
      if (loaded.value().image.architecture == donkey::Architecture::X86_64) {
        // The raw lift ran the sign-only check before the passes; production runs it on the
        // final IR, so drop the raw note and let the shared post-pass steps re-add it.
        std::erase_if(piped.notes, [](const std::string& note) {
          return note.find("strcmp, strncmp or memcmp") != std::string::npos;
        });
      }
      // The steps lift_function runs after the passes (mixed-parameter note, call-clobber and
      // sign-only-result checks) run here too, through the same helper.
      donkey::internal::finish_lifted_function(piped, loaded.value().image.architecture,
                                               loaded.value().image.format);
      // Both sides: it adds the statements that keep a condition's operands (#400), which the
      // passes neither add nor remove.
      donkey::internal::finish_lifted_function(before, loaded.value().image.architecture,
                                               loaded.value().image.format);

      // Statement lines: the lines of the body that hold a C statement. Headers, notes,
      // labels and braces are not counted, so the measure does not depend on them.
      const auto count_lines = [](const donkey::IrFunction& f) -> std::size_t {
        auto text = donkey::format_pseudocode(f);
        if (!text.has_value()) {
          return 0;
        }
        std::size_t count = 0;
        std::size_t start = 0;
        const std::string& body = text.value();
        while (start < body.size()) {
          std::size_t end = body.find('\n', start);
          if (end == std::string::npos) {
            end = body.size();
          }
          const std::string_view line(body.data() + start, end - start);
          const std::size_t first = line.find_first_not_of(' ');
          if (first != std::string_view::npos && line.substr(first, 2) != "//" &&
              line.find(';') != std::string_view::npos) {
            ++count;
          }
          start = end + 1;
        }
        return count;
      };
      const std::size_t lines_before = count_lines(before);
      const std::size_t lines_after = count_lines(piped);
      if (lines_before == 0 || lines_after == 0) {
        continue;  // the function does not render; the other tests report it
      }
      before_lines.push_back(lines_before);
      after_lines.push_back(lines_after);
    }
    ASSERT_FALSE(before_lines.empty()) << library.level;
    // The assertion is on the total over the corpus. A median over 59 functions moves only
    // when half of them change, so it hid a drop of 54 lines at AArch64 O0.
    std::size_t total_before = 0;
    std::size_t total_after = 0;
    for (const std::size_t lines : before_lines) {
      total_before += lines;
    }
    for (const std::size_t lines : after_lines) {
      total_after += lines;
    }
    std::printf(
        "pseudocode statement lines, total over %zu functions at %s: before %zu, after %zu\n",
        before_lines.size(), library.level, total_before, total_after);
    EXPECT_LT(total_after, total_before) << library.level;
  }
}

// The replay in EveryPassPreservesSemantics must see the same post-pass IR production
// does. This pins the shared helper's mixed-parameter rule: a signature with both integer
// and floating-point parameters is Partial with its note (the source order is not
// recoverable from the registers), and an all-integer one is left alone. Linux corpus
// codegen infers such a signature for c_fill/c_count_eq/c_bytes_sum, which is where a
// replay missing this step failed (the note was in production but not in the replay).
TEST(DecompilerCorpus, ThePostPassStepsMarkMixedParametersPartial) {
  donkey::IrFunction mixed;
  mixed.parameters.push_back(donkey::IrParameter{"a0", 8, "rdi", false, "", ""});
  mixed.parameters.push_back(donkey::IrParameter{"a1", 8, "xmm0", true, "", ""});
  donkey::internal::finish_lifted_function(mixed, donkey::Architecture::X86_64);
  EXPECT_TRUE(mixed.partial);
  ASSERT_FALSE(mixed.notes.empty());
  EXPECT_NE(mixed.notes.back().find("integer and floating-point parameters"), std::string::npos)
      << mixed.notes.back();

  donkey::IrFunction integer_only;
  integer_only.parameters.push_back(donkey::IrParameter{"a0", 8, "rdi", false, "", ""});
  donkey::internal::finish_lifted_function(integer_only, donkey::Architecture::X86_64);
  EXPECT_FALSE(integer_only.partial);
  EXPECT_TRUE(integer_only.notes.empty());
}

TEST(DecompilerCorpus, EveryPassPreservesSemantics) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  std::size_t checked = 0;
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    auto analysis =
        donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

    donkey::IrEvalOptions eval_options;
    eval_options.architecture = loaded.value().image.architecture;
    eval_options.convention = host_convention();
    eval_options.thread_canary = host_thread_canary();
    // Without callees a resolved call fails in every snapshot alike, and a pass that changed the
    // code after the call would go unseen.
    CalleeResolver callees(loaded.value().image, analysis.value());
    eval_options.callees = callees.get();

    for (const CorpusFunction& entry : kCorpus) {
      const donkey::Function* function = find_corpus_function(analysis.value(), entry.name);
      ASSERT_NE(function, nullptr)
          << library.level << " " << entry.name << " was not found by the analysis";

      donkey::LiftOptions raw_options;
      raw_options.run_passes = false;
      auto raw =
          donkey::lift_function(loaded.value().image, analysis.value(), *function, raw_options);
      ASSERT_TRUE(raw.has_value())
          << library.level << " " << entry.name << ": " << raw.diagnostic().code;

      std::vector<PassSnapshot> versions{{"lift", raw.value()}};
      donkey::PassOptions pass_options;
      pass_options.architecture = loaded.value().image.architecture;
      pass_options.format = loaded.value().image.format;
      pass_options.after_pass = [&versions](std::string_view pass,
                                            const donkey::IrFunction& after) {
        versions.push_back({std::string(pass), after});
      };
      donkey::IrFunction piped = raw.value();
      donkey::run_ir_passes(piped, pass_options);
      if (loaded.value().image.architecture == donkey::Architecture::X86_64) {
        // The raw lift ran the sign-only check before the passes; production runs it on the
        // final IR, so drop the raw note and let the shared post-pass steps re-add it.
        std::erase_if(piped.notes, [](const std::string& note) {
          return note.find("strcmp, strncmp or memcmp") != std::string::npos;
        });
      }
      // The steps lift_function runs after the passes (mixed-parameter note, call-clobber and
      // sign-only-result checks) run here too, through the same helper.
      donkey::internal::finish_lifted_function(piped, loaded.value().image.architecture,
                                               loaded.value().image.format);

      std::vector<std::string> passes;
      for (const PassSnapshot& version : versions) {
        passes.push_back(version.pass);
      }
      EXPECT_EQ(passes, (std::vector<std::string>{
                            "lift", "infer_signature", "forward_slot_copies", "propagate_copies",
                            "recover_pointer_structs", "remove_dead_temporaries",
                            "remove_dead_register_writes", "remove_dead_temporaries",
                            "forward_compare_loads", "arrange_loop_tests"}))
          << library.level << " " << entry.name << ": the hook must see every pass, in order";

      auto production = donkey::lift_function(loaded.value().image, analysis.value(), *function);
      ASSERT_TRUE(production.has_value());
      EXPECT_EQ(render_or_error(piped), render_or_error(production.value()))
          << library.level << " " << entry.name
          << ": the passes checked here must be the ones lift_function runs";

      const std::string difference = first_difference(versions, entry, loaded.value().image,
                                                      loaded.value().data, eval_options);
      EXPECT_EQ(difference, "") << library.level << " " << entry.name << ": " << difference;
      ++checked;
    }
  }
  EXPECT_EQ(checked, std::size(kLibraries) * std::size(kCorpus));
}

// The same holds after a call: a pass that turns an addition into rax after a resolved call into a
// subtraction has to be reported. Without the callee resolver both snapshots fail at the call and
// compare equal, so this also checks that the resolver is in place. Every library and every
// call-heavy corpus function with such an addition is checked, and at least one must exist. Calls
// resolve under System V only, so on a Win64 host the test is skipped.
TEST(DecompilerCorpus, EveryPassCheckRejectsAChangedMeaningAfterACall) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "calls are resolved on x86-64 and AArch64 only";
#endif
  if (host_convention() != donkey::IrCallingConvention::SysV64 &&
      host_convention() != donkey::IrCallingConvention::Aapcs64) {
    GTEST_SKIP() << "calls are resolved under the System V and AAPCS64 conventions only (G21-T1): "
                    "the host's corpus is Win64, where every call with arguments stays unresolved";
  }
  std::size_t checked = 0;
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path;
    auto analysis =
        donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
    ASSERT_TRUE(analysis.has_value());
    donkey::IrEvalOptions eval_options;
    eval_options.architecture = loaded.value().image.architecture;
    eval_options.convention = host_convention();
    eval_options.thread_canary = host_thread_canary();
    CalleeResolver callees(loaded.value().image, analysis.value());
    eval_options.callees = callees.get();
    for (const CorpusFunction& entry : kCorpus) {
      if (std::string_view(entry.name).rfind("c_call_", 0) != 0) {
        continue;
      }
      const donkey::Function* function = find_corpus_function(analysis.value(), entry.name);
      ASSERT_NE(function, nullptr) << library.level << " " << entry.name;
      donkey::LiftOptions raw_options;
      raw_options.run_passes = false;
      auto raw =
          donkey::lift_function(loaded.value().image, analysis.value(), *function, raw_options);
      ASSERT_TRUE(raw.has_value());
      donkey::IrFunction broken = raw.value();
      // The result register of the architecture: an addition into it after a resolved call.
      const std::string result_family =
          loaded.value().image.architecture == donkey::Architecture::AArch64 ? "x0" : "rax";
      bool after_call = false;
      bool changed = false;
      for (donkey::IrBlock& block : broken.blocks) {
        for (donkey::IrStatement& statement : block.statements) {
          if (statement.op == donkey::IrOp::Call && statement.signature_inferred) {
            after_call = true;
          } else if (after_call && !changed && statement.op == donkey::IrOp::Add &&
                     statement.dest.kind == donkey::IrOperandKind::Register &&
                     donkey::internal::register_family(statement.dest.reg) == result_family) {
            statement.op = donkey::IrOp::Sub;
            changed = true;
          }
        }
      }
      if (!changed) {
        continue;
      }
      const std::vector<PassSnapshot> versions{{"lift", raw.value()}, {"broken", broken}};
      EXPECT_NE(first_difference(versions, entry, loaded.value().image, loaded.value().data,
                                 eval_options),
                "")
          << library.level << " " << entry.name;
      ++checked;
    }
  }
  EXPECT_GT(checked, 0U) << "no resolved call followed by an addition into the result register in "
                            "the corpus";
}

// The checker must not be vacuous: a pass that turns the first addition of
// c_add3 into a subtraction has to be reported.
TEST(DecompilerCorpus, EveryPassCheckRejectsAChangedMeaning) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  const CorpusFunction& add3 = kCorpus[0];
  ASSERT_STREQ(add3.name, "c_add3");
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O0_PATH);
  ASSERT_TRUE(loaded.has_value());
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = find_corpus_function(analysis.value(), add3.name);
  ASSERT_NE(function, nullptr);
  donkey::LiftOptions raw_options;
  raw_options.run_passes = false;
  auto raw = donkey::lift_function(loaded.value().image, analysis.value(), *function, raw_options);
  ASSERT_TRUE(raw.has_value());

  donkey::IrFunction broken = raw.value();
  std::size_t changed = 0;
  for (donkey::IrBlock& block : broken.blocks) {
    for (donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Add && changed == 0) {
        statement.op = donkey::IrOp::Sub;
        ++changed;
      }
    }
  }
  ASSERT_EQ(changed, 1U) << "c_add3 has no addition to change";

  donkey::IrEvalOptions eval_options;
  eval_options.architecture = loaded.value().image.architecture;
  eval_options.convention = host_convention();
  eval_options.thread_canary = host_thread_canary();
  const std::vector<PassSnapshot> versions{{"lift", raw.value()}, {"broken", broken}};
  const std::string difference =
      first_difference(versions, add3, loaded.value().image, loaded.value().data, eval_options);
  EXPECT_NE(difference, "") << "the checker accepted an addition turned into a subtraction";
}

// A pass that changes only the Partial flag changes how the result is reported,
// even when every execution is identical. Setting the flag and clearing it must
// each be reported.
TEST(DecompilerCorpus, EveryPassCheckRejectsAChangedPartialFlag) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  const CorpusFunction& add3 = kCorpus[0];
  ASSERT_STREQ(add3.name, "c_add3");
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O0_PATH);
  ASSERT_TRUE(loaded.has_value());
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = find_corpus_function(analysis.value(), add3.name);
  ASSERT_NE(function, nullptr);
  donkey::LiftOptions raw_options;
  raw_options.run_passes = false;
  auto raw = donkey::lift_function(loaded.value().image, analysis.value(), *function, raw_options);
  ASSERT_TRUE(raw.has_value());
  ASSERT_FALSE(raw.value().partial) << "c_add3 at O0 must be Complete for this check";

  donkey::IrFunction flagged = raw.value();
  flagged.partial = true;
  donkey::IrEvalOptions eval_options;
  eval_options.architecture = loaded.value().image.architecture;
  eval_options.convention = host_convention();
  eval_options.thread_canary = host_thread_canary();

  const std::vector<PassSnapshot> setting{{"lift", raw.value()}, {"set partial", flagged}};
  const std::vector<PassSnapshot> clearing{{"lift", flagged}, {"clear partial", raw.value()}};
  EXPECT_NE(first_difference(setting, add3, loaded.value().image, loaded.value().data, eval_options)
                .find("reported Partial"),
            std::string::npos)
      << "the checker accepted a pass that set the Partial flag";
  EXPECT_NE(
      first_difference(clearing, add3, loaded.value().image, loaded.value().data, eval_options)
          .find("reported Partial"),
      std::string::npos)
      << "the checker accepted a pass that cleared the Partial flag";
}

#if defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64)
// G01-T2: scalar floating-point functions from corpus_fp.c. They all have the
// prototype double f(double, double, double, double), so the arguments arrive in
// xmm0 to xmm3 and the result is in xmm0. The IR receives each argument in the XMM
// register its parameter names; the native call uses the double prototype.
constexpr const char* kFloatFunctions[] = {
    "fp_add",
    "fp_sub",
    "fp_mul",
    "fp_div",
    "fp_poly",
    "fp_hypot_sqrt",
    "fp_lt",
    "fp_eq_select",
    "fp_ne_select",
    "fp_max",
    "fp_min",
    "fp_truncate_int",
    "fp_scale_by_int",
    "fp_through_single",
    "fp_single_add",
    "fp_sum_array",
    "fp_dot3",
    "fp_branchy",
    "fp_loop_reduce",
    "fp_mean4",
    "fp_lerp",
    "fp_clamp01",
    "fp_capped_root",
    "fp_int_quotient",
    "fp_compare_chain",
    "fp_single_mix",
};

using NativeDouble = double (*)(double, double, double, double);

std::uint64_t double_bits_of(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof bits);
  return bits;
}

double double_of_bits(std::uint64_t bits) {
  double value = 0.0;
  std::memcpy(&value, &bits, sizeof value);
  return value;
}

// Both NaN is equal whatever the payload; otherwise the bits must match, so the sign of
// a zero or the exact value of a rounded result is checked.
bool same_double_result(std::uint64_t ir_bits, std::uint64_t native_bits) {
  const double ir = double_of_bits(ir_bits);
  const double native = double_of_bits(native_bits);
  if (std::isnan(ir) || std::isnan(native)) {
    return std::isnan(ir) && std::isnan(native);
  }
  return ir_bits == native_bits;
}

double next_double_input(Rng& rng) {
  static const double kSpecial[] = {0.0,
                                    -0.0,
                                    1.0,
                                    2.5,
                                    0.5,
                                    3.0,
                                    1e300,
                                    -1e-300,
                                    4.9e-324,
                                    std::numeric_limits<double>::infinity(),
                                    -std::numeric_limits<double>::infinity(),
                                    std::numeric_limits<double>::quiet_NaN()};
  const std::uint64_t draw = rng.next();
  if (draw % 3 == 0) {
    return kSpecial[(draw >> 8U) % (sizeof kSpecial / sizeof kSpecial[0])];
  }
  // A value in [-64, 64) with a fraction, so comparisons and small integers both occur.
  const double unit = static_cast<double>(rng.next() >> 11U) / 9007199254740992.0;
  return unit * 128.0 - 64.0;
}

TEST(DecompilerCorpus, FloatResultsAgreeWithTheCompiledCode) {
#if !defined(DONKEY_CORPUS_FP_O0_PATH)
  GTEST_SKIP() << "the floating-point corpus was not built";
#else
  auto loaded = donkey::load_binary(DONKEY_CORPUS_FP_O0_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  void* handle = open_library(DONKEY_CORPUS_FP_O0_PATH);
  ASSERT_NE(handle, nullptr) << "cannot load " << DONKEY_CORPUS_FP_O0_PATH;

  donkey::IrEvalOptions eval_options;
  eval_options.architecture = loaded.value().image.architecture;
  eval_options.convention = host_convention();
  eval_options.thread_canary = host_thread_canary();

  int complete = 0;
  int total = 0;
  std::uint64_t seed = 0x5EEDF10ULL;
  for (const char* name : kFloatFunctions) {
    ++total;
    ++seed;
    const donkey::Function* function = nullptr;
    for (const auto& f : analysis.value().functions) {
      if (f.name == name || f.name == std::string("_") + name) {
        function = &f;
      }
    }
    void* symbol = find_symbol(handle, name);
    ASSERT_NE(function, nullptr) << name << " not found by analysis";
    ASSERT_NE(symbol, nullptr) << name << " not exported";
    auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
    ASSERT_TRUE(lifted.has_value()) << name << ": " << lifted.diagnostic().code;
    auto verified = donkey::verify_ir(lifted.value());
    ASSERT_TRUE(verified.has_value()) << name << ": " << verified.diagnostic().message;
    if (lifted.value().partial) {
      std::printf("float corpus: %s is Partial\n", name);
      for (const std::string& note : lifted.value().notes) {
        std::printf("  note: %s\n", note.c_str());
      }
      continue;  // Partial is reported, not compared: only Complete results are claims.
    }
    ++complete;

    const auto native = reinterpret_cast<NativeDouble>(symbol);
    Rng rng(seed);
    for (int vector = 0; vector < kVectorCount; ++vector) {
      double args[4] = {};
      for (double& arg : args) {
        arg = next_double_input(rng);
      }
      // Each IR parameter reads one floating-point register (xmm0 to xmm3 on x86-64, or
      // v0 to v3 on AArch64, named as d, s or v), so it takes that argument.
      std::vector<std::uint64_t> ir_args;
      for (const donkey::IrParameter& parameter : lifted.value().parameters) {
        const std::string& reg = parameter.abi_register;
        const bool xmm = reg.rfind("xmm", 0) == 0;
        const bool scalar = reg.size() == 2 && (reg[0] == 'd' || reg[0] == 's' || reg[0] == 'v');
        ASSERT_TRUE(xmm || scalar) << name << " reads " << reg;
        const auto index = static_cast<std::size_t>(xmm ? reg[3] - '0' : reg[1] - '0');
        ASSERT_LT(index, 4U);
        ir_args.push_back(double_bits_of(args[index]));
      }
      // The image is mapped so that constants in .rodata (loaded with rip-relative
      // moves) read as they do in the process.
      donkey::IrEvalMemory memory(loaded.value().image, loaded.value().data);
      auto ir = donkey::evaluate_ir(lifted.value(), ir_args, memory, eval_options);
      ASSERT_TRUE(ir.has_value()) << name << ": " << ir.diagnostic().code;
      const double got_native = native(args[0], args[1], args[2], args[3]);
      EXPECT_TRUE(same_double_result(ir.value().return_value, double_bits_of(got_native)))
          << name << " vector " << vector << ": IR " << double_of_bits(ir.value().return_value)
          << ", native " << got_native;
    }
  }
  std::printf("float corpus: %d of %d Complete\n", complete, total);
  EXPECT_GE(total, 20);
  // A scalar SSE result depends on the MXCSR rounding mode, which the caller may set, so the
  // functions that round are Partial (see the lifter's rounding note). Only the ones whose
  // results do not round can be Complete, and every value above is still checked against the
  // compiled code either way. The measured counts at -O0 are 6 of 26 with GCC 13.3 and 5 of 26
  EXPECT_GE(complete, 6) << complete << " of " << total << " float functions are Complete";
#endif
}
#else
TEST(DecompilerCorpus, FloatResultsAgreeWithTheCompiledCode) {
  GTEST_SKIP() << "the floating-point corpus runs on x86-64 and AArch64 hosts";
}
#endif

// G08-T1/T2: packed single/double and integer SSE functions from
// corpus_simd.c. Each takes
// pointers to 16 bytes of lanes and writes 16 bytes, so the arguments are
// general registers on System V and Win64 alike and every lane is observed in
// memory. Arithmetic functions are Partial for the MXCSR rounding reason (as
// scalar FP is), so they are not claimed Complete; they are still evaluated
// here, under the host's default round-to-nearest, because a Partial result
// that disagrees with the compiled code would become a wrong Complete one if
// the note were ever dropped. Lanes compare bit for bit, NaN payloads
// included: no result is excused for being NaN. Compared with the scalar
// float test, same_double_result there excuses a NaN payload because a
// scalar result travels back in one register there; here the native ground
// truth is in memory and the payload is part of the claim.
#if defined(__x86_64__) || defined(_M_X64)
struct PackedFunction {
  const char* name;
  bool single;
  bool arithmetic;
  // G08-T2 integer lanes: exact wrap-around integer ops, so Complete (unlike
  // the FP arithmetic entries, which are Partial for MXCSR rounding).
  bool integer = false;
};

constexpr PackedFunction kPackedFunctions[] = {
    {"simd_copy_ps", true, false},         {"simd_add_ps", true, true},
    {"simd_sub_ps", true, true},           {"simd_mul_ps", true, true},
    {"simd_div_ps", true, true},           {"simd_copy_pd", false, false},
    {"simd_add_pd", false, true},          {"simd_sub_pd", false, true},
    {"simd_mul_pd", false, true},          {"simd_div_pd", false, true},
    {"simd_copy_i", false, false, true},   {"simd_add_i8", false, true, true},
    {"simd_sub_i8", false, true, true},    {"simd_add_i16", false, true, true},
    {"simd_sub_i16", false, true, true},   {"simd_add_i32", false, true, true},
    {"simd_sub_i32", false, true, true},   {"simd_add_i64", false, true, true},
    {"simd_sub_i64", false, true, true},   {"simd_adds_i8", false, true, true},
    {"simd_adds_u8", false, true, true},   {"simd_adds_i16", false, true, true},
    {"simd_adds_u16", false, true, true},  {"simd_subs_i8", false, true, true},
    {"simd_subs_u8", false, true, true},   {"simd_subs_i16", false, true, true},
    {"simd_subs_u16", false, true, true},  {"simd_mullo_i16", false, true, true},
    {"simd_mul_epu32", false, true, true}, {"simd_cmpeq_i8", false, true, true},
    {"simd_cmpeq_i16", false, true, true}, {"simd_cmpeq_i32", false, true, true},
    {"simd_and_i", false, false, true},    {"simd_or_i", false, false, true},
    {"simd_xor_i", false, false, true},    {"simd_srl_i16", false, true, true},
    {"simd_sra_i16", false, true, true},   {"simd_sll_i16", false, true, true},
    {"simd_srl_i32", false, true, true},   {"simd_sra_i32", false, true, true},
    {"simd_sll_i32", false, true, true},   {"simd_srl_i64", false, true, true},
    {"simd_sll_i64", false, true, true},   {"simd_srli_i32", false, true, true},
    {"simd_srai_i32", false, true, true},  {"simd_srli_i64", false, true, true},
    {"simd_srldq_i", false, true, true},   {"simd_slldq_i", false, true, true},
    {"simd_mulhi_i16", false, true, true}, {"simd_mulhi_u16", false, true, true},
    {"simd_madd_i16", false, true, true},  {"simd_andn_i", false, false, true},
};

using NativePackedPs = void (*)(const float*, const float*, float*);
using NativePackedPd = void (*)(const double*, const double*, double*);
using NativePackedInt = void (*)(const std::int32_t*, const std::int32_t*, std::int32_t*);

void put_u32_le(std::vector<std::uint8_t>& bytes, std::size_t lane, std::uint32_t value) {
  for (unsigned part = 0; part < 4; ++part) {
    bytes[lane * 4 + part] = static_cast<std::uint8_t>((value >> (8 * part)) & 0xffU);
  }
}

void put_u64_le(std::vector<std::uint8_t>& bytes, std::size_t lane, std::uint64_t value) {
  for (unsigned part = 0; part < 8; ++part) {
    bytes[lane * 8 + part] = static_cast<std::uint8_t>((value >> (8 * part)) & 0xffU);
  }
}

std::uint32_t packed_ps_bits(Rng& rng, int vector, std::size_t lane) {
  static const std::uint32_t kSpecial[] = {
      0x00000000U, 0x80000000U, 0x3f800000U, 0xbf800000U, 0x3fc00000U, 0x40100000U,
      0x7f800000U, 0xff800000U, 0x7fc00000U, 0xffc00000U, 0x7fc00001U, 0x7f800001U,
      0x00000001U, 0x80000001U, 0x7f7fffffU, 0x4b000001U,
  };
  if (vector < static_cast<int>(std::size(kSpecial))) {
    return kSpecial[(static_cast<std::size_t>(vector) + lane) % std::size(kSpecial)];
  }
  return static_cast<std::uint32_t>(rng.next());
}

std::uint64_t packed_pd_bits(Rng& rng, int vector, std::size_t lane) {
  static const std::uint64_t kSpecial[] = {
      0x0000000000000000ULL, 0x8000000000000000ULL, 0x3ff0000000000000ULL, 0xbff0000000000000ULL,
      0x3ff8000000000000ULL, 0xc004000000000000ULL, 0x7ff0000000000000ULL, 0xfff0000000000000ULL,
      0x7ff8000000000000ULL, 0xfff8000000000000ULL, 0x7ff8000000000123ULL, 0x7ff0000000000001ULL,
      0x0000000000000001ULL, 0x8000000000000001ULL, 0x7fefffffffffffffULL, 0x43e0000000000000ULL,
  };
  if (vector < static_cast<int>(std::size(kSpecial))) {
    return kSpecial[(static_cast<std::size_t>(vector) + lane) % std::size(kSpecial)];
  }
  return rng.next();
}

// Integer lane bits for G08-T2: wrap edges at every lane width (a lane at its
// maximum plus one, a lane at its minimum minus one, a carry out of a low lane
// that must not enter the next), then random bits. Viewed as four 32-bit lanes
// the special patterns put those edges at 8-, 16-, 32- and 64-bit boundaries
// across the rotation.
std::uint32_t packed_int_bits(Rng& rng, int vector, std::size_t lane) {
  static const std::uint32_t kSpecial[] = {
      0x00000000U, 0xffffffffU, 0x00000001U, 0x7fffffffU, 0x80000000U, 0x0000ffffU,
      0x00010000U, 0xffff0000U, 0x000000ffU, 0x00000100U, 0x7f7f7f7fU, 0x80808080U,
      0x00ff00ffU, 0xff000000U, 0x00000080U, 0x01010101U,
  };
  if (vector < static_cast<int>(std::size(kSpecial))) {
    return kSpecial[(static_cast<std::size_t>(vector) + 3 * lane) % std::size(kSpecial)];
  }
  return static_cast<std::uint32_t>(rng.next());
}

TEST(DecompilerCorpus, PackedResultsAgreeWithTheCompiledCode) {
#if !defined(DONKEY_CORPUS_SIMD_O2_PATH)
  GTEST_SKIP() << "the packed corpus was not built";
#else
  auto loaded = donkey::load_binary(DONKEY_CORPUS_SIMD_O2_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  void* handle = open_library(DONKEY_CORPUS_SIMD_O2_PATH);
  ASSERT_NE(handle, nullptr) << "cannot load " << DONKEY_CORPUS_SIMD_O2_PATH;

  donkey::IrEvalOptions eval_options;
  eval_options.architecture = loaded.value().image.architecture;
  eval_options.convention = host_convention();
  eval_options.thread_canary = host_thread_canary();

  constexpr std::uint64_t kInA = 0x10000000ULL;
  constexpr std::uint64_t kInB = 0x10010000ULL;
  constexpr std::uint64_t kOut = 0x10020000ULL;

  int total = 0;
  std::uint64_t seed = 0x9ACCULL;
  for (const PackedFunction& entry : kPackedFunctions) {
    ++total;
    ++seed;
    const donkey::Function* function = nullptr;
    for (const auto& f : analysis.value().functions) {
      if (f.name == entry.name || f.name == std::string("_") + entry.name) {
        function = &f;
      }
    }
    void* symbol = find_symbol(handle, entry.name);
    ASSERT_NE(function, nullptr) << entry.name << " not found by analysis";
    ASSERT_NE(symbol, nullptr) << entry.name << " not exported";
    auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
    ASSERT_TRUE(lifted.has_value()) << entry.name << ": " << lifted.diagnostic().code;
    const auto& ir_function = lifted.value();
    auto verified = donkey::verify_ir(ir_function);
    ASSERT_TRUE(verified.has_value()) << entry.name << ": " << verified.diagnostic().message;
    for (const auto& block : ir_function.blocks) {
      for (const auto& statement : block.statements) {
        ASSERT_NE(statement.op, donkey::IrOp::Unsupported)
            << entry.name << " leaves a packed instruction unsupported: " << statement.text;
      }
    }
    if (entry.integer) {
      // Integer packed add/subtract wrap exactly in the IR's integer ops and
      // the packed moves are copies: nothing here is rounding-dependent or
      // unmodelled, so the function is Complete (and still compared below).
      EXPECT_FALSE(ir_function.partial)
          << entry.name << ": integer packed forms are exact; notes: "
          << (ir_function.notes.empty() ? std::string() : ir_function.notes.front());
    }
    if (entry.arithmetic && !entry.integer) {
      // Packed arithmetic rounds under MXCSR, which is not modelled: the
      // function is Partial with that reason, exactly as scalar FP is. The
      // evaluation below still compares it, under round-to-nearest.
      EXPECT_TRUE(ir_function.partial) << entry.name;
      bool saw_mxcsr_note = false;
      for (const std::string& note : ir_function.notes) {
        saw_mxcsr_note = saw_mxcsr_note || note.find("MXCSR") != std::string::npos;
      }
      EXPECT_TRUE(saw_mxcsr_note) << entry.name << " must record the MXCSR assumption";
    }
    // G08-T3 stage 3: the packed arithmetic instructions lift to whole
    // 16-byte values and print in intrinsic form (the shuffle/unpack and
    // copy entries keep their existing forms; a copy compiled to lane moves
    // is not asserted here). The FP entries print no per-lane float lines.
    {
      static const std::pair<const char*, const char*> kIntrinsics[] = {
          {"simd_add_ps", "v_add_ps("},         {"simd_sub_ps", "v_sub_ps("},
          {"simd_mul_ps", "v_mul_ps("},         {"simd_div_ps", "v_div_ps("},
          {"simd_add_pd", "v_add_pd("},         {"simd_sub_pd", "v_sub_pd("},
          {"simd_mul_pd", "v_mul_pd("},         {"simd_div_pd", "v_div_pd("},
          {"simd_add_i8", "v_add_epi8("},       {"simd_sub_i8", "v_sub_epi8("},
          {"simd_add_i16", "v_add_epi16("},     {"simd_sub_i16", "v_sub_epi16("},
          {"simd_add_i32", "v_add_epi32("},     {"simd_sub_i32", "v_sub_epi32("},
          {"simd_add_i64", "v_add_epi64("},     {"simd_sub_i64", "v_sub_epi64("},
          {"simd_adds_i8", "v_adds_epi8("},     {"simd_adds_u8", "v_adds_epu8("},
          {"simd_adds_i16", "v_adds_epi16("},   {"simd_adds_u16", "v_adds_epu16("},
          {"simd_subs_i8", "v_subs_epi8("},     {"simd_subs_u8", "v_subs_epu8("},
          {"simd_subs_i16", "v_subs_epi16("},   {"simd_subs_u16", "v_subs_epu16("},
          {"simd_mullo_i16", "v_mullo_epi16("}, {"simd_mul_epu32", "v_mul_epu32("},
          {"simd_cmpeq_i8", "v_cmpeq_epi8("},   {"simd_cmpeq_i16", "v_cmpeq_epi16("},
          {"simd_cmpeq_i32", "v_cmpeq_epi32("}, {"simd_srl_i16", "v_srl_epi16("},
          {"simd_sra_i16", "v_sra_epi16("},     {"simd_sll_i16", "v_sll_epi16("},
          {"simd_srl_i32", "v_srl_epi32("},     {"simd_sra_i32", "v_sra_epi32("},
          {"simd_sll_i32", "v_sll_epi32("},     {"simd_srl_i64", "v_srl_epi64("},
          {"simd_sll_i64", "v_sll_epi64("},     {"simd_srli_i32", "v_srl_epi32("},
          {"simd_srai_i32", "v_sra_epi32("},    {"simd_srli_i64", "v_srl_epi64("},
          {"simd_srldq_i", "v_srl_si128("},     {"simd_slldq_i", "v_sll_si128("},
      };
      const auto pseudocode = donkey::format_pseudocode(ir_function);
      ASSERT_TRUE(pseudocode.has_value()) << entry.name << ": " << pseudocode.diagnostic().message;
      for (const auto& [function_name, intrinsic] : kIntrinsics) {
        if (entry.name == std::string(function_name)) {
          EXPECT_NE(pseudocode.value().find(intrinsic), std::string::npos)
              << entry.name << " must print its packed arithmetic as " << intrinsic << ":\n"
              << pseudocode.value();
        }
      }
      if (entry.arithmetic && !entry.integer) {
        EXPECT_EQ(pseudocode.value().find("/* float */"), std::string::npos)
            << entry.name << " must not print per-lane float lines:\n"
            << pseudocode.value();
        EXPECT_EQ(pseudocode.value().find("/* double */"), std::string::npos)
            << entry.name << " must not print per-lane double lines:\n"
            << pseudocode.value();
      }
    }
    std::printf("packed corpus: %s is %s\n", entry.name,
                ir_function.partial ? "Partial" : "Complete");

    Rng rng(seed);
    for (int vector = 0; vector < kVectorCount; ++vector) {
      std::vector<std::uint8_t> a_bytes(16, 0);
      std::vector<std::uint8_t> b_bytes(16, 0);
      float native_a_ps[4] = {};
      float native_b_ps[4] = {};
      float native_out_ps[4] = {};
      double native_a_pd[2] = {};
      double native_b_pd[2] = {};
      double native_out_pd[2] = {};
      std::int32_t native_a_int[4] = {};
      std::int32_t native_b_int[4] = {};
      std::int32_t native_out_int[4] = {};
      if (entry.integer) {
        for (std::size_t lane = 0; lane < 4; ++lane) {
          const std::uint32_t bits_a = packed_int_bits(rng, vector, lane);
          const std::uint32_t bits_b = packed_int_bits(rng, vector, 2 * lane + 1);
          put_u32_le(a_bytes, lane, bits_a);
          put_u32_le(b_bytes, lane, bits_b);
          std::memcpy(&native_a_int[lane], &bits_a, sizeof bits_a);
          std::memcpy(&native_b_int[lane], &bits_b, sizeof bits_b);
        }
      } else if (entry.single) {
        for (std::size_t lane = 0; lane < 4; ++lane) {
          const std::uint32_t bits_a = packed_ps_bits(rng, vector, lane);
          const std::uint32_t bits_b = packed_ps_bits(rng, vector, 2 * lane + 1);
          put_u32_le(a_bytes, lane, bits_a);
          put_u32_le(b_bytes, lane, bits_b);
          std::memcpy(&native_a_ps[lane], &bits_a, sizeof bits_a);
          std::memcpy(&native_b_ps[lane], &bits_b, sizeof bits_b);
        }
      } else {
        for (std::size_t lane = 0; lane < 2; ++lane) {
          const std::uint64_t bits_a = packed_pd_bits(rng, vector, lane);
          const std::uint64_t bits_b = packed_pd_bits(rng, vector, 2 * lane + 1);
          put_u64_le(a_bytes, lane, bits_a);
          put_u64_le(b_bytes, lane, bits_b);
          std::memcpy(&native_a_pd[lane], &bits_a, sizeof bits_a);
          std::memcpy(&native_b_pd[lane], &bits_b, sizeof bits_b);
        }
      }

      donkey::IrEvalMemory memory;
      ASSERT_TRUE(memory.add_region(kInA, a_bytes));
      ASSERT_TRUE(memory.add_region(kInB, b_bytes));
      ASSERT_TRUE(memory.add_region(kOut, std::vector<std::uint8_t>(16, 0)));
      auto ir = donkey::evaluate_ir(ir_function, std::vector<std::uint64_t>{kInA, kInB, kOut},
                                    memory, eval_options);
      ASSERT_TRUE(ir.has_value()) << entry.name << " vector " << vector << ": "
                                  << ir.diagnostic().code << " " << ir.diagnostic().message;
      if (entry.integer) {
        reinterpret_cast<NativePackedInt>(symbol)(native_a_int, native_b_int, native_out_int);
        const std::vector<std::uint8_t>* out = memory.region(kOut);
        ASSERT_NE(out, nullptr);
        ASSERT_EQ(out->size(), 16U);
        std::vector<std::uint8_t> want(16, 0);
        for (std::size_t lane = 0; lane < 4; ++lane) {
          std::uint32_t bits = 0;
          std::memcpy(&bits, &native_out_int[lane], sizeof bits);
          put_u32_le(want, lane, bits);
        }
        EXPECT_EQ(*out, want) << entry.name << " vector " << vector;
      } else if (entry.single) {
        reinterpret_cast<NativePackedPs>(symbol)(native_a_ps, native_b_ps, native_out_ps);
        const std::vector<std::uint8_t>* out = memory.region(kOut);
        ASSERT_NE(out, nullptr);
        ASSERT_EQ(out->size(), 16U);
        std::vector<std::uint8_t> want(16, 0);
        for (std::size_t lane = 0; lane < 4; ++lane) {
          std::uint32_t bits = 0;
          std::memcpy(&bits, &native_out_ps[lane], sizeof bits);
          put_u32_le(want, lane, bits);
        }
        EXPECT_EQ(*out, want) << entry.name << " vector " << vector;
      } else {
        reinterpret_cast<NativePackedPd>(symbol)(native_a_pd, native_b_pd, native_out_pd);
        const std::vector<std::uint8_t>* out = memory.region(kOut);
        ASSERT_NE(out, nullptr);
        ASSERT_EQ(out->size(), 16U);
        std::vector<std::uint8_t> want(16, 0);
        for (std::size_t lane = 0; lane < 2; ++lane) {
          std::uint64_t bits = 0;
          std::memcpy(&bits, &native_out_pd[lane], sizeof bits);
          put_u64_le(want, lane, bits);
        }
        EXPECT_EQ(*out, want) << entry.name << " vector " << vector;
      }
    }
  }
  std::printf("packed corpus: %d functions evaluated bit for bit\n", total);
  EXPECT_EQ(total, 52);
#endif
}
#else
TEST(DecompilerCorpus, PackedResultsAgreeWithTheCompiledCode) {
  GTEST_SKIP() << "the packed corpus runs on x86-64 hosts";
}
#endif

// G04-T4: the parameters of a function in a -g binary take their names from the debug
// information. The module fixture's donkey_module_answer(int value) is built at -O0 -g.
TEST(DecompilerCorpus, ParameterNamesComeFromTheDebugInformation) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  auto loaded = donkey::load_binary(DONKEY_TEST_MODULE_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  // The module's debug information. On macOS it is in the .dSYM bundle that the build makes with
  // dsymutil; the image itself has no .debug_info section.
  std::string debug_path = DONKEY_TEST_MODULE_PATH;
#if defined(__APPLE__)
  const std::string module_name = debug_path.substr(debug_path.find_last_of('/') + 1);
  debug_path += ".dSYM/Contents/Resources/DWARF/" + module_name;
#endif
  auto debug_file = donkey::load_binary(debug_path);
  ASSERT_TRUE(debug_file.has_value()) << debug_file.diagnostic().message;
  auto info = donkey::read_debug_info(debug_file.value().image, debug_file.value().data);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().message;
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = nullptr;
  for (const auto& candidate : analysis.value().functions) {
    // Mach-O prefixes every C symbol with an underscore.
    if (candidate.name == "donkey_module_answer" || candidate.name == "_donkey_module_answer") {
      function = &candidate;
    }
  }
  ASSERT_NE(function, nullptr);
  const donkey::DebugFunction* debug = info.value().function_at(function->address);
  ASSERT_NE(debug, nullptr);
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
  ASSERT_TRUE(lifted.has_value());

  donkey::IrFunction named = lifted.value();
  auto before = donkey::format_pseudocode(named);
  ASSERT_TRUE(before.has_value());
  EXPECT_NE(before.value().find("(u32 a0)"), std::string::npos) << before.value();

  auto applied = donkey::apply_debug_parameter_names(named, *debug, info.value());
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  auto text = donkey::format_pseudocode(named);
  ASSERT_TRUE(text.has_value());
  // The width spelling (u32) is the decompiler's; the name is the debug information's.
  EXPECT_NE(text.value().find("donkey_module_answer(u32 value)"), std::string::npos)
      << text.value();
  // "a0" as an identifier, not the tail of a hex address such as 0x34e5a80a0.
  const std::regex bare_a0(R"((^|[^0-9a-fA-F])a0([^0-9a-fA-F]|$))");
  EXPECT_FALSE(std::regex_search(text.value(), bare_a0)) << text.value();

  // A debug function that does not match the code (one parameter too many) is refused,
  // and the function keeps its inferred names.
  donkey::DebugFunction extra = *debug;
  extra.parameters.push_back(donkey::DebugParameter{"extra", debug->parameters.front().type});
  donkey::IrFunction unchanged = lifted.value();
  auto refused = donkey::apply_debug_parameter_names(unchanged, extra, info.value());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "ir.debug_names_arity");
  auto kept = donkey::format_pseudocode(unchanged);
  ASSERT_TRUE(kept.has_value());
  EXPECT_EQ(kept.value(), before.value());

  // A debug name that a call prints bare (G24-T4) would read as the callee: it is refused, and
  // the function keeps its inferred names.
  donkey::IrFunction calls = lifted.value();
  calls.call_names.emplace(0x1234, debug->parameters.front().name);
  auto shadowing = donkey::apply_debug_parameter_names(calls, *debug, info.value());
  ASSERT_FALSE(shadowing.has_value());
  EXPECT_EQ(shadowing.diagnostic().code, "ir.debug_names_name");
  EXPECT_EQ(calls.parameters.front().name, lifted.value().parameters.front().name);
}

#if defined(DONKEY_TEST_LOCALS_PATH)
// At -O0 the parameters and locals of donkey_locals_sum are stored at rsp offsets the
// frame adjustment moves: the debug information's CFA offsets name them (G04-T4). A function
// whose debug information lists no slots is unchanged.
TEST(DecompilerCorpus, FrameSlotsTakeTheNamesOfTheDebugInformation) {
#if defined(_WIN32) || !defined(__x86_64__)
  // The -O0 frame of donkey_locals_sum is a System V x86-64 frame here (Linux and FreeBSD). The
  // Windows x64 frame, with its arguments in rcx and rdx, and the AArch64 frame have no test yet.
  GTEST_SKIP() << "the -O0 frame layout checked here is a System V x86-64 frame";
#endif
  auto loaded = donkey::load_binary(DONKEY_TEST_LOCALS_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto info = donkey::read_debug_info(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().message;
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = nullptr;
  for (const auto& candidate : analysis.value().functions) {
    if (candidate.name == "donkey_locals_sum") {
      function = &candidate;
    }
  }
  ASSERT_NE(function, nullptr);
  const donkey::DebugFunction* debug = info.value().function_at(function->address);
  ASSERT_NE(debug, nullptr);
  ASSERT_EQ(debug->stack_slots.size(), 4U);
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
  ASSERT_TRUE(lifted.has_value());

  donkey::IrFunction named = lifted.value();
  auto before = donkey::format_pseudocode(named);
  ASSERT_TRUE(before.has_value());
  // GCC stores the locals at rsp - 0x8 .. 0x18; Clang at rsp - 0x4 .. 0x10. Both are frame slots.
  EXPECT_NE(before.value().find("*(u32 *)(rsp - "), std::string::npos) << before.value();

  auto applied = donkey::apply_debug_stack_names(named, *debug, info.value(),
                                                 loaded.value().image.architecture);
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().code;
  EXPECT_TRUE(applied.value());
  auto text = donkey::format_pseudocode(named);
  ASSERT_TRUE(text.has_value());
  // The parameter stores and the loads and stores of the locals use the slot names.
  EXPECT_NE(text.value().find("first = (u32)rdi;"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("second = (u32)rsi;"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("total = (u32)rdi;"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("scaled = (u32)rax;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("*(u32 *)(rsp - "), std::string::npos) << text.value();

  // With no slots in the debug information nothing is named, and the text is unchanged.
  donkey::DebugFunction bare = *debug;
  bare.stack_slots.clear();
  donkey::IrFunction unchanged = lifted.value();
  auto none = donkey::apply_debug_stack_names(unchanged, bare, info.value(),
                                              loaded.value().image.architecture);
  ASSERT_TRUE(none.has_value());
  EXPECT_FALSE(none.value());
  auto kept = donkey::format_pseudocode(unchanged);
  ASSERT_TRUE(kept.has_value());
  EXPECT_EQ(kept.value(), before.value());

  // A slot named like a called function (G24-T4) keeps its frame form; the other slots are named.
  donkey::IrFunction calls = lifted.value();
  calls.call_names.emplace(0x1234, "total");
  auto partly = donkey::apply_debug_stack_names(calls, *debug, info.value(),
                                                loaded.value().image.architecture);
  ASSERT_TRUE(partly.has_value());
  auto partly_text = donkey::format_pseudocode(calls);
  ASSERT_TRUE(partly_text.has_value());
  EXPECT_EQ(partly_text.value().find("total = "), std::string::npos) << partly_text.value();
  EXPECT_NE(partly_text.value().find("first = (u32)rdi;"), std::string::npos)
      << partly_text.value();
}
#endif
// G05-T3: a prototype applied to a recovered function names the structure and its
// members, and types the parameter. Printing shows p->z, and the function still
// computes the same value, because a prototype changes names and types only.

donkey::TypeDefinition scalar_type(std::uint64_t id, const char* name, std::uint64_t size,
                                   bool is_signed) {
  donkey::TypeDefinition definition;
  definition.id = donkey::TypeId(id);
  definition.kind = donkey::TypeKind::Integer;
  definition.name = name;
  definition.size = size;
  definition.is_signed = is_signed;
  return definition;
}

// struct corpus_point (tests/corpus/corpus.c) as the type store describes it, and the
// IR prototype made from it. The CLI and UI that would make this for a user are G05-T4.
donkey::IrPrototype corpus_point_prototype() {
  donkey::TypeTable types;
  types.put(scalar_type(1, "int", 4, true));
  types.put(scalar_type(2, "long long", 8, true));
  types.put(scalar_type(3, "unsigned char", 1, false));
  donkey::TypeDefinition point;
  point.id = donkey::TypeId(4);
  point.kind = donkey::TypeKind::Struct;
  point.name = "corpus_point";
  point.size = 24;
  point.fields = {
      donkey::TypeField{"x", 0, donkey::TypeId(1)},
      donkey::TypeField{"y", 4, donkey::TypeId(1)},
      donkey::TypeField{"z", 8, donkey::TypeId(2)},
      donkey::TypeField{"tag", 16, donkey::TypeId(3)},
  };
  types.put(point);
  EXPECT_TRUE(types.validate().has_value());

  donkey::IrTypeLayout layout;
  layout.name = "corpus_point";
  for (const donkey::TypeField& field : point.fields) {
    layout.fields.push_back(donkey::IrTypeField{
        field.name, field.offset, static_cast<std::uint8_t>(types.size_of(field.type).value())});
  }
  donkey::IrPrototype prototype;
  prototype.name = "c_point_sum";
  prototype.return_width = 8;
  prototype.parameters.push_back(donkey::IrPrototypeParameter{"p", 8, false, layout});
  return prototype;
}

void store_little_endian(std::vector<std::uint8_t>& bytes, std::size_t offset, std::size_t size,
                         std::uint64_t value) {
  for (std::size_t i = 0; i < size; ++i) {
    bytes[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
  }
}

TEST(DecompilerCorpus, AppliedPrototypeNamesStructFields) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O2_PATH);
  ASSERT_TRUE(loaded.has_value());
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = find_corpus_function(analysis.value(), "c_point_sum");
  ASSERT_NE(function, nullptr);
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
  ASSERT_TRUE(lifted.has_value());
  const donkey::IrFunction& ir = lifted.value();

  // struct corpus_point { int x; int y; long long z; unsigned char tag; } at 0, 4, 8, 16:
  // x = 3, y = 5, z = 100, tag = 7.
  std::vector<std::uint8_t> point(24, 0);
  store_little_endian(point, 0, 4, 3);
  store_little_endian(point, 4, 4, 5);
  store_little_endian(point, 8, 8, 100);
  store_little_endian(point, 16, 1, 7);
  constexpr std::uint64_t kPoint = 0x10000;
  const std::array<std::uint64_t, 1> arguments{kPoint};
  donkey::IrEvalOptions eval_options;
  eval_options.architecture = loaded.value().image.architecture;
  eval_options.convention = host_convention();
  eval_options.thread_canary = host_thread_canary();
  const auto evaluate = [&](const donkey::IrFunction& candidate) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(kPoint, point, false));
    return donkey::evaluate_ir(candidate, arguments, memory, eval_options);
  };
  auto before = evaluate(ir);
  ASSERT_TRUE(before.has_value()) << before.diagnostic().code;
  EXPECT_EQ(before.value().return_value, 120U);  // 3 + 2 * 5 + 100 + 7

  donkey::IrFunction applied_function = ir;
  auto applied = donkey::apply_prototype(applied_function, corpus_point_prototype());
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  ASSERT_TRUE(donkey::verify_ir(applied_function).has_value());
  auto text = donkey::format_pseudocode(applied_function);
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("(struct corpus_point *p)"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("p->z"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("p->tag"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("f_8"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("a0_fields"), std::string::npos) << text.value();

  // A prototype changes no statement, so the function computes the same value.
  auto after = evaluate(applied_function);
  ASSERT_TRUE(after.has_value()) << after.diagnostic().code;
  EXPECT_EQ(after.value().return_value, before.value().return_value);
}

TEST(DecompilerCorpus, AppliedPrototypeReachesAnO0SpilledParameter) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O0_PATH);
  ASSERT_TRUE(loaded.has_value());
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = find_corpus_function(analysis.value(), "c_point_sum");
  ASSERT_NE(function, nullptr);
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
  ASSERT_TRUE(lifted.has_value());
  const donkey::IrFunction& ir = lifted.value();

  // struct corpus_point { int x; int y; long long z; unsigned char tag; } at 0, 4, 8, 16:
  // x = 3, y = 5, z = 100, tag = 7.
  std::vector<std::uint8_t> point(24, 0);
  store_little_endian(point, 0, 4, 3);
  store_little_endian(point, 4, 4, 5);
  store_little_endian(point, 8, 8, 100);
  store_little_endian(point, 16, 1, 7);
  constexpr std::uint64_t kPoint = 0x10000;
  const std::array<std::uint64_t, 1> arguments{kPoint};
  donkey::IrEvalOptions eval_options;
  eval_options.architecture = loaded.value().image.architecture;
  eval_options.convention = host_convention();
  eval_options.thread_canary = host_thread_canary();
  const auto evaluate = [&](const donkey::IrFunction& candidate) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(kPoint, point, false));
    return donkey::evaluate_ir(candidate, arguments, memory, eval_options);
  };
  auto before = evaluate(ir);
  ASSERT_TRUE(before.has_value()) << before.diagnostic().code;
  EXPECT_EQ(before.value().return_value, 120U);  // 3 + 2 * 5 + 100 + 7

  donkey::IrFunction applied_function = ir;
  auto applied = donkey::apply_prototype(applied_function, corpus_point_prototype());
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  ASSERT_TRUE(donkey::verify_ir(applied_function).has_value());
  auto text = donkey::format_pseudocode(applied_function);
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("(struct corpus_point *p)"), std::string::npos) << text.value();
  // At -O0 the parameter is spilled to a frame slot. On x86-64 the reloads go to another
  // register while rdi still holds the parameter; on AArch64 they go back into x0 and each
  // member access then overwrites x0, so the slot is the only home of the pointer. The type
  // flow follows the slot in both cases (G05-T3).
  EXPECT_NE(text.value().find("p->z"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("p->tag"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("f_8"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("a0_fields"), std::string::npos) << text.value();

  // A prototype changes no statement, so the function computes the same value.
  auto after = evaluate(applied_function);
  ASSERT_TRUE(after.has_value()) << after.diagnostic().code;
  EXPECT_EQ(after.value().return_value, before.value().return_value);
}

TEST(DecompilerCorpus, AppliedPrototypeThatContradictsTheFunctionIsRefused) {
#if !(defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64))
  GTEST_SKIP() << "the corpus oracle runs on x86-64 and AArch64 hosts";
#endif
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O2_PATH);
  ASSERT_TRUE(loaded.has_value());
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value());
  const donkey::Function* function = find_corpus_function(analysis.value(), "c_point_sum");
  ASSERT_NE(function, nullptr);
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
  ASSERT_TRUE(lifted.has_value());
  const donkey::IrFunction& ir = lifted.value();
  auto before = donkey::format_pseudocode(ir);
  ASSERT_TRUE(before.has_value());

  // Each refusal names its code, and the function is left exactly as it was.
  const auto refused = [&](donkey::IrPrototype prototype, const char* code) {
    donkey::IrFunction copy = ir;
    auto result = donkey::apply_prototype(copy, prototype);
    ASSERT_FALSE(result.has_value()) << code;
    EXPECT_EQ(result.diagnostic().code, code);
    auto after = donkey::format_pseudocode(copy);
    ASSERT_TRUE(after.has_value());
    EXPECT_EQ(after.value(), before.value());
  };
  const donkey::IrPrototype good = corpus_point_prototype();

  // z is read as 8 bytes at offset 8; a 4-byte member there is refused.
  donkey::IrPrototype narrow = good;
  narrow.parameters[0].pointee->fields[2].width = 4;
  refused(narrow, "ir.prototype_field");

  // Offset 8 has no member at all.
  donkey::IrPrototype missing = good;
  missing.parameters[0].pointee->fields.erase(missing.parameters[0].pointee->fields.begin() + 2);
  refused(missing, "ir.prototype_field");

  // The argument is 8 bytes; a 4-byte parameter does not match it.
  donkey::IrPrototype four = good;
  four.parameters[0].width = 4;
  refused(four, "ir.prototype_parameter");

  // The function takes one argument.
  donkey::IrPrototype none = good;
  none.parameters.clear();
  refused(none, "ir.prototype_arity");

  // The function returns 8 bytes.
  donkey::IrPrototype narrow_return = good;
  narrow_return.return_width = 4;
  refused(narrow_return, "ir.prototype_return");

  // A parameter name must be a C identifier.
  donkey::IrPrototype bad_name = good;
  bad_name.parameters[0].name = "p q";
  refused(bad_name, "ir.prototype_name");
}

TEST(DecompilerCorpus, EveryPrintedFunctionPassesTheControlFlowCheck) {
  // G04-T5: every function with verified IR is printed, and the printed control flow is the IR's.
  // The gate in structure_function refuses a candidate that fails the check, so a labelled result
  // here means that no candidate passed. Gotos are counted, not refused.
  std::size_t functions = 0;
  std::size_t labelled = 0;
  std::size_t with_gotos = 0;
  std::size_t total_gotos = 0;
  std::size_t rejections = 0;
  std::vector<std::string> problems;
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    donkey::AnalysisOptions analysis_options = corpus_analysis_options();
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data, analysis_options);
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    for (const donkey::Function& function : analysis.value().functions) {
      auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), function);
      if (!lifted) {
        continue;
      }
      ++functions;
      const donkey::detail::StructureResult structure =
          donkey::detail::structure_function(lifted.value(), nullptr);
      rejections += structure.oracle_rejections;
      if (structure.outcome == donkey::detail::StructureOutcome::Labelled) {
        ++labelled;
        problems.push_back(std::string(library.level) + " " + function.name + ": labelled");
        continue;
      }
      if (structure.gotos > 0) {
        ++with_gotos;
        total_gotos += structure.gotos;
      }
      // A structure built on the reverse-postorder copy or the split function names that
      // function's blocks, so its lines are checked against it.
      const donkey::IrFunction& described =
          structure.described ? *structure.described : lifted.value();
      const auto mismatch =
          donkey::detail::check_structured_control_flow(described, structure.lines);
      if (mismatch.has_value()) {
        problems.push_back(std::string(library.level) + " " + function.name + ": " + *mismatch);
      }
    }
  }
  EXPECT_GT(functions, 0u);
  std::string report;
  for (std::size_t i = 0; i < problems.size() && i < 20; ++i) {
    report += problems[i] + "\n";
  }
  EXPECT_EQ(labelled, 0u) << report;
  EXPECT_TRUE(problems.empty()) << problems.size() << " problems:\n" << report;
  RecordProperty("functions", static_cast<int>(functions));
  RecordProperty("with_gotos", static_cast<int>(with_gotos));
  RecordProperty("total_gotos", static_cast<int>(total_gotos));
  RecordProperty("oracle_rejections", static_cast<int>(rejections));
}

// Every statement the lifter keeps must be printed, unless it is a flag setter that the printer
// folds into the branch it feeds. The oracle interprets IR, not the printed text, so a statement
// dropped by the printer would pass every other test; this check looks at the text.
/// The kept statements of `function` that `printed` leaves out: their source address is on no
/// line, neither as the line's own statement nor as one it folds in (the step of a counted loop is
/// printed in the `for (...)` header, whose line names the step's statements). Flag setters,
/// control flow and statements without an address are not counted; `checked` counts the rest.
std::vector<const donkey::IrStatement*> unprinted_statements(const donkey::IrFunction& function,
                                                             const donkey::Pseudocode& printed,
                                                             std::size_t& checked) {
  std::set<std::uint64_t> printed_addresses;
  for (const donkey::PseudocodeLine& line : printed.lines) {
    // A line that ends with a colon (a block's label, `case`, `default`) prints no statement, even
    // when it carries the address of the block's first one.
    const auto last = line.text.find_last_not_of(" \t");
    if (last != std::string::npos && line.text[last] == ':') {
      continue;
    }
    printed_addresses.insert(line.source_address);
    printed_addresses.insert(line.folded_addresses.begin(), line.folded_addresses.end());
  }
  std::vector<const donkey::IrStatement*> missing;
  for (const donkey::IrBlock& block : function.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.source_address == 0 || statement.op == donkey::IrOp::Compare ||
          statement.op == donkey::IrOp::Test || statement.op == donkey::IrOp::FCompare ||
          statement.op == donkey::IrOp::CondCompare ||
          statement.op == donkey::IrOp::CondCompareAdd || statement.op == donkey::IrOp::Branch ||
          statement.op == donkey::IrOp::CondBranch || statement.op == donkey::IrOp::Switch ||
          statement.op == donkey::IrOp::Return) {
        continue;
      }
      ++checked;
      if (printed_addresses.count(statement.source_address) == 0) {
        missing.push_back(&statement);
      }
    }
  }
  return missing;
}

TEST(DecompilerCorpus, EveryKeptStatementIsPrinted) {
  std::size_t checked = 0;
  std::vector<std::string> missing;
  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    donkey::AnalysisOptions analysis_options = corpus_analysis_options();
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data, analysis_options);
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    for (const donkey::Function& function : analysis.value().functions) {
      auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), function);
      if (!lifted) {
        continue;
      }
      auto printed = donkey::format_pseudocode_lines(lifted.value());
      if (!printed) {
        continue;
      }
      for (const donkey::IrStatement* statement :
           unprinted_statements(lifted.value(), printed.value(), checked)) {
        char buffer[128];
        std::snprintf(buffer, sizeof buffer, "%s %s@0x%llx op=%d", library.level,
                      function.name.c_str(),
                      static_cast<unsigned long long>(statement->source_address),
                      static_cast<int>(statement->op));
        missing.emplace_back(buffer);
      }
    }
  }
  EXPECT_GT(checked, 0u);
  std::string report;
  for (std::size_t i = 0; i < missing.size() && i < 20; ++i) {
    report += missing[i] + "\n";
  }
  EXPECT_TRUE(missing.empty()) << missing.size() << " kept statements are not printed:\n" << report;
}

// The guard is not vacuous. A counted loop whose latch holds a body statement and the step: the
// printed function passes it. With the body statement's line removed, it reports that statement;
// with the header's folded step removed, it reports the step. A latch is never exempt as a whole.
/// rax = 0; while (rax < 10) { rbx = rbx + 2; rax = rax + 1; } return rax; laid out as four blocks
/// (0x1000, 0x1008, 0x100c, 0x1014). The latch holds a body statement (0x100c) and the step
/// (0x1010), so it prints as a counted `for` loop.
donkey::IrFunction counted_loop_with_a_body_statement() {
  using donkey::IrOp;
  using donkey::IrOperand;
  donkey::IrFunction function;
  function.address = 0x1000;
  function.name = "counted";
  function.return_width = 8;
  for (const std::uint64_t address : {0x1000ULL, 0x1008ULL, 0x100cULL, 0x1014ULL}) {
    donkey::IrBlock block;
    block.address = address;
    function.blocks.push_back(block);
  }
  const auto reg = [](const char* name) { return IrOperand::register_ref(name, 8); };
  donkey::IrStatement init;  // rax = 0
  init.op = IrOp::Assign;
  init.dest = reg("rax");
  init.a = IrOperand::constant_value(0, 8);
  init.width = 8;
  init.source_address = 0x1000;
  donkey::IrStatement to_header;
  to_header.op = IrOp::Branch;
  to_header.a = IrOperand::block_ref(1);
  to_header.width = 8;
  donkey::IrStatement compare;  // rax >= 10 leaves the loop
  compare.op = IrOp::Compare;
  compare.a = reg("rax");
  compare.b = IrOperand::constant_value(10, 8);
  compare.condition = donkey::IrCondition::SignedGreaterEqual;
  compare.width = 8;
  compare.source_address = 0x1008;
  donkey::IrStatement leave;
  leave.op = IrOp::CondBranch;
  leave.condition = donkey::IrCondition::SignedGreaterEqual;
  leave.a = reg("rax");
  leave.b = IrOperand::block_ref(3);
  leave.width = 8;
  leave.source_address = 0x100a;
  donkey::IrStatement body;  // rbx = rbx + 2, in the latch
  body.op = IrOp::Add;
  body.dest = reg("rbx");
  body.a = reg("rbx");
  body.b = IrOperand::constant_value(2, 8);
  body.width = 8;
  body.source_address = 0x100c;
  donkey::IrStatement step = body;  // rax = rax + 1, the step
  step.dest = reg("rax");
  step.a = reg("rax");
  step.b = IrOperand::constant_value(1, 8);
  step.source_address = 0x1010;
  donkey::IrStatement back = to_header;
  donkey::IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = reg("rax");
  ret.width = 8;
  function.blocks[0].statements = {init, to_header};
  function.blocks[1].statements = {compare, leave};
  function.blocks[2].statements = {body, step, back};
  function.blocks[3].statements = {ret};
  return function;
}

TEST(DecompilerCorpus, ThePrintedStatementGuardReportsAMissingLatchStatement) {
  const donkey::IrFunction function = counted_loop_with_a_body_statement();
  ASSERT_TRUE(donkey::verify_ir(function).has_value());

  auto printed = donkey::format_pseudocode_lines(function);
  ASSERT_TRUE(printed.has_value()) << printed.diagnostic().message;
  ASSERT_NE(printed.value().full_text.find("for ("), std::string::npos)
      << printed.value().full_text;
  std::size_t checked = 0;
  EXPECT_TRUE(unprinted_statements(function, printed.value(), checked).empty());

  donkey::Pseudocode without_body = printed.value();
  std::erase_if(without_body.lines,
                [](const donkey::PseudocodeLine& line) { return line.source_address == 0x100c; });
  const auto body_missing = unprinted_statements(function, without_body, checked);
  ASSERT_EQ(body_missing.size(), 1U);
  EXPECT_EQ(body_missing.front()->source_address, 0x100cU);

  donkey::Pseudocode without_step = printed.value();
  for (donkey::PseudocodeLine& line : without_step.lines) {
    line.folded_addresses.clear();
  }
  const auto step_missing = unprinted_statements(function, without_step, checked);
  ASSERT_EQ(step_missing.size(), 1U);
  EXPECT_EQ(step_missing.front()->source_address, 0x1010U);
}

TEST(DecompilerCorpus, ThePrintedStatementGuardDoesNotCountALabelAsAStatement) {
  // The labelled form starts each block with `loc_X:` at the block's address, which is the address
  // of the block's first statement. A printer that dropped that statement and kept the label must
  // still be reported.
  const donkey::IrFunction function = counted_loop_with_a_body_statement();
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  donkey::Pseudocode labelled;
  for (const donkey::IrBlock& block : function.blocks) {
    std::ostringstream label;
    label << "loc_" << std::hex << block.address << ":";
    labelled.lines.push_back(donkey::PseudocodeLine{label.str(), block.address, {}});
    for (const donkey::IrStatement& statement : block.statements) {
      labelled.lines.push_back(
          donkey::PseudocodeLine{"  statement;", statement.source_address, {}});
    }
  }
  std::size_t checked = 0;
  EXPECT_TRUE(unprinted_statements(function, labelled, checked).empty());

  // Drop the first statement of the entry block (rax = 0 at 0x1000); its label stays.
  donkey::Pseudocode without_first = labelled;
  const auto first =
      std::find_if(without_first.lines.begin(), without_first.lines.end(),
                   [](const donkey::PseudocodeLine& line) {
                     return line.source_address == 0x1000 && line.text == "  statement;";
                   });
  ASSERT_NE(first, without_first.lines.end());
  without_first.lines.erase(first);
  const auto missing = unprinted_statements(function, without_first, checked);
  ASSERT_EQ(missing.size(), 1U);
  EXPECT_EQ(missing.front()->source_address, 0x1000U);
}
// ---- G21-T1: the native callee oracle ----
// The summary of a resolved call (the registers the callee writes and its result) must describe the
// real compiled callee, not only its lifted IR. The probe in tests/corpus/call_probe.S calls the
// compiled function with the ABI's integer arguments and records every integer register before and
// after it; these tests compare that record with the summary the lifter inferred.

#if defined(DONKEY_NATIVE_CALL_PROBE)

struct CallProbeInput {
  void* function;
  std::uint64_t argument_count;
  std::uint64_t arguments[10];
};

struct CallProbeOutput {
  std::uint64_t before[32];
  std::uint64_t after[32];
  std::uint64_t return_value;
};

static_assert(offsetof(CallProbeInput, function) == 0);
static_assert(offsetof(CallProbeInput, argument_count) == 8);
static_assert(offsetof(CallProbeInput, arguments) == 16);
static_assert(offsetof(CallProbeOutput, before) == 0);
static_assert(offsetof(CallProbeOutput, after) == 256);
static_assert(offsetof(CallProbeOutput, return_value) == 512);

extern "C" void donkey_call_probe(const CallProbeInput*, CallProbeOutput*);

/// One captured register: the family the summary names it by, whether the ABI keeps it across a
/// call, and whether the probe compares it at all (x30 is written by every `bl`, and x18 is the
/// platform register on some OSes).
struct ProbeRegister {
  std::string family;
  bool callee_saved = false;
  bool checked = true;
};

const std::vector<ProbeRegister>& probe_registers(donkey::IrCallingConvention convention) {
  // The x86-64 slots, in the probe's order: rax rbx rcx rdx rsi rdi rbp r8-r15 rsp.
  static const std::vector<ProbeRegister> sysv = {
      {"rax", false}, {"rbx", true}, {"rcx", false}, {"rdx", false}, {"rsi", false}, {"rdi", false},
      {"rbp", true},  {"r8", false}, {"r9", false},  {"r10", false}, {"r11", false}, {"r12", true},
      {"r13", true},  {"r14", true}, {"r15", true},  {"rsp", true}};
  // Windows x64 keeps rsi and rdi as well.
  static const std::vector<ProbeRegister> win64 = {
      {"rax", false}, {"rbx", true}, {"rcx", false}, {"rdx", false}, {"rsi", true},  {"rdi", true},
      {"rbp", true},  {"r8", false}, {"r9", false},  {"r10", false}, {"r11", false}, {"r12", true},
      {"r13", true},  {"r14", true}, {"r15", true},  {"rsp", true}};
  static const std::vector<ProbeRegister> aapcs64 = [] {
    std::vector<ProbeRegister> registers;
    for (int n = 0; n <= 30; ++n) {
      registers.push_back({"x" + std::to_string(n), n >= 19 && n <= 29, n != 18 && n != 30});
    }
    registers.push_back({"sp", true});
    return registers;
  }();
  switch (convention) {
    case donkey::IrCallingConvention::Win64:
      return win64;
    case donkey::IrCallingConvention::Aapcs64:
      return aapcs64;
    default:
      return sysv;
  }
}

/// The register families the convention passes integer arguments in, in order.
std::vector<std::string> probe_argument_registers(donkey::IrCallingConvention convention) {
  switch (convention) {
    case donkey::IrCallingConvention::Win64:
      return {"rcx", "rdx", "r8", "r9"};
    case donkey::IrCallingConvention::Aapcs64:
      return {"x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7"};
    default:
      return {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
  }
}

/// The register family the convention returns an integer in.
const char* probe_return_register(donkey::IrCallingConvention convention) {
  return convention == donkey::IrCallingConvention::Aapcs64 ? "x0" : "rax";
}

CallProbeOutput run_native_callee(void* function, std::span<const std::uint64_t> arguments) {
  CallProbeInput in{};
  in.function = function;
  in.argument_count = std::min<std::size_t>(arguments.size(), std::size(in.arguments));
  // The registers past the arguments are loaded too: give them distinct values, so a
  // callee that writes one is seen to change it.
  for (std::size_t i = 0; i < std::size(in.arguments); ++i) {
    in.arguments[i] = 0xCA11AB1E00001000ULL + i;
  }
  std::copy_n(arguments.begin(), in.argument_count, in.arguments);
  CallProbeOutput out{};
  donkey_call_probe(&in, &out);
  return out;
}

std::optional<std::size_t> probe_register_index(const std::vector<ProbeRegister>& registers,
                                                const std::string& family) {
  for (std::size_t i = 0; i < registers.size(); ++i) {
    if (registers[i].family == family) {
      return i;
    }
  }
  return std::nullopt;
}

/// Checks one call's summary against runs of the real callee: a caller-saved register the summary
/// names must change on some run, a register it does not name must never change, and a
/// callee-saved register must never change whatever the summary says. "" when they agree,
/// otherwise the first disagreement.
std::string check_summary_against_native(const std::vector<std::string>& summary_writes,
                                         const std::vector<CallProbeOutput>& runs,
                                         donkey::IrCallingConvention convention) {
  const std::vector<ProbeRegister>& registers = probe_registers(convention);
  for (std::size_t r = 0; r < registers.size(); ++r) {
    const ProbeRegister& reg = registers[r];
    if (!reg.checked) {
      continue;
    }
    bool preserved = true;
    for (const CallProbeOutput& run : runs) {
      preserved = preserved && run.before[r] == run.after[r];
    }
    const bool named =
        std::find(summary_writes.begin(), summary_writes.end(), reg.family) != summary_writes.end();
    if (reg.callee_saved) {
      if (!preserved) {
        return "the real callee changed " + reg.family + ", which the ABI keeps";
      }
    } else if (named && preserved) {
      return "the summary names " + reg.family + " but the real callee never changed it";
    } else if (!named && !preserved) {
      return "the real callee changed " + reg.family + " but the summary does not name it";
    }
  }
  return "";
}

/// Finds the analysed function at `address`.
const donkey::Function* find_function_at(const donkey::AnalysisResult& analysis,
                                         std::uint64_t address) {
  for (const donkey::Function& function : analysis.functions) {
    if (function.address == address) {
      return &function;
    }
  }
  return nullptr;
}

/// The number of argument vectors for a callee's summary check. The "must change" rule needs
/// several: one input can leave a written register with the value it had.
constexpr int kCalleeVectorCount = 16;

#endif  // DONKEY_NATIVE_CALL_PROBE

TEST(DecompilerCorpus, TheNativeCallProbeSeesTheRealCallee) {
#if !defined(DONKEY_NATIVE_CALL_PROBE)
  GTEST_SKIP() << "the native callee probe is built only for x86-64 and AArch64 with GCC or Clang";
#else
  auto loaded = donkey::load_binary(DONKEY_CORPUS_O0_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analysis =
      donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  void* handle = open_library(DONKEY_CORPUS_O0_PATH);
  ASSERT_NE(handle, nullptr);
  void* add3 = find_symbol(handle, "c_add3");
  ASSERT_NE(add3, nullptr);

  const donkey::IrCallingConvention convention = host_convention();
  const std::vector<ProbeRegister>& registers = probe_registers(convention);
  const std::vector<std::string> argument_registers = probe_argument_registers(convention);
  const std::uint64_t arguments[] = {0x1234, 0x5678, 0x9abc};
  const CallProbeOutput run = run_native_callee(add3, arguments);
  EXPECT_EQ(run.return_value & 0xffffffffULL,
            (arguments[0] + arguments[1] + arguments[2]) & 0xffffffffULL);
  // The arguments reached the registers the ABI passes them in.
  for (std::size_t i = 0; i < std::size(argument_registers) && i < std::size(arguments); ++i) {
    const auto index = probe_register_index(registers, argument_registers[i]);
    ASSERT_TRUE(index.has_value());
    EXPECT_EQ(run.before[*index], arguments[i]) << argument_registers[i];
  }
  // The probe sees a real call: the ABI's registers hold, and rax changed from its canary.
  for (std::size_t r = 0; r < registers.size(); ++r) {
    if (registers[r].callee_saved) {
      EXPECT_EQ(run.before[r], run.after[r]) << registers[r].family;
    }
  }
  const auto returned = probe_register_index(registers, probe_return_register(convention));
  ASSERT_TRUE(returned.has_value());
  EXPECT_NE(run.before[*returned], run.after[*returned]);

  // Stack arguments: the probe passes the arguments past the register count where the ABI puts
  // them, so a nine-argument function returns what a direct call through the same uniform integer
  // signature returns.
  void* many = find_symbol(handle, "c_many_args");
  ASSERT_NE(many, nullptr);
  constexpr std::uint64_t kManyArguments[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  const std::uint64_t direct = reinterpret_cast<Native>(many)(
      kManyArguments[0], kManyArguments[1], kManyArguments[2], kManyArguments[3], kManyArguments[4],
      kManyArguments[5], kManyArguments[6], kManyArguments[7], kManyArguments[8]);
  const CallProbeOutput many_run = run_native_callee(many, kManyArguments);
  EXPECT_EQ(many_run.return_value, direct);
  // The stack pointer is back where it was after the call, whatever was pushed.
  const auto stack = probe_register_index(
      registers, convention == donkey::IrCallingConvention::Aapcs64 ? "sp" : "rsp");
  ASSERT_TRUE(stack.has_value());
  EXPECT_EQ(many_run.before[*stack], many_run.after[*stack]);
#endif
}

TEST(DecompilerCorpus, CalleeClobbersMatchTheLiftedSummary) {
#if !defined(DONKEY_NATIVE_CALL_PROBE)
  GTEST_SKIP() << "the native callee probe is built only for x86-64 and AArch64 with GCC or Clang";
#else
  // Win64 call summaries are lifted (G21-T2), so the clobber comparison runs on every x86-64 host,
  // Windows included.
  const donkey::IrCallingConvention convention = host_convention();
  const std::vector<ProbeRegister>& registers = probe_registers(convention);
  std::size_t checked_calls = 0;
  bool summary_mutation_checked = false;
  bool missing_mutation_checked = false;

  for (const Library& library : kLibraries) {
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    auto analysis =
        donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    void* handle = open_library(library.path);
    ASSERT_NE(handle, nullptr) << "cannot load " << library.path;

    // The analysed address and the loaded address of one exported function give the
    // relocation delta for every other function of this image.
    const donkey::Function* anchor = find_corpus_function(analysis.value(), "c_add3");
    ASSERT_NE(anchor, nullptr);
    void* anchor_symbol = find_symbol(handle, "c_add3");
    ASSERT_NE(anchor_symbol, nullptr);
    const std::uint64_t native_delta =
        reinterpret_cast<std::uintptr_t>(anchor_symbol) - anchor->address;

    donkey::LiftOptions lift_options;
    lift_options.call_summaries = std::make_shared<donkey::CallSummaryCache>();
    CalleeResolver callees(loaded.value().image, analysis.value());
    donkey::IrEvalOptions eval_options;
    eval_options.architecture = loaded.value().image.architecture;
    eval_options.convention = convention;
    eval_options.thread_canary = host_thread_canary();
    eval_options.callees = callees.get();

    for (const CorpusFunction& entry : kCorpus) {
      if (std::string_view(entry.name).rfind("c_call_", 0) != 0) {
        continue;
      }
      const donkey::Function* caller = find_corpus_function(analysis.value(), entry.name);
      if (caller == nullptr) {
        continue;
      }
      auto lifted =
          donkey::lift_function(loaded.value().image, analysis.value(), *caller, lift_options);
      ASSERT_TRUE(lifted.has_value()) << entry.name;
      for (const donkey::IrBlock& block : lifted.value().blocks) {
        for (const donkey::IrStatement& call : block.statements) {
          if (call.op != donkey::IrOp::Call || !call.signature_inferred ||
              !call.call_model.empty() || call.a.kind != donkey::IrOperandKind::Constant ||
              call.call_arguments.size() > 10) {
            continue;
          }
          const donkey::Function* callee = find_function_at(analysis.value(), call.a.constant);
          if (callee == nullptr) {
            continue;
          }
          auto lifted_callee =
              donkey::lift_function(loaded.value().image, analysis.value(), *callee, lift_options);
          ASSERT_TRUE(lifted_callee.has_value()) << callee->name;
          void* native =
              reinterpret_cast<void*>(static_cast<std::uintptr_t>(call.a.constant + native_delta));
          Rng rng(0x5EEDULL ^ std::hash<std::string>{}(entry.name) ^ call.a.constant);
          std::vector<std::vector<std::uint64_t>> argument_sets;
          std::vector<CallProbeOutput> runs;
          for (int vector = 0; vector < kCalleeVectorCount; ++vector) {
            std::vector<std::uint64_t> arguments;
            for (std::size_t i = 0; i < call.call_arguments.size(); ++i) {
              // Full 64-bit values even for a narrower parameter: the ABI leaves the bits
              // above it unspecified, and a callee that writes the argument back through a
              // narrower register then changes them (which a value already zero-extended
              // would hide).
              arguments.push_back(rng.next());
            }
            argument_sets.push_back(arguments);
            runs.push_back(run_native_callee(native, arguments));
          }
          const std::string mismatch =
              check_summary_against_native(call.call_writes, runs, convention);
          EXPECT_EQ(mismatch, "") << entry.name << " at " << library.level << ", call to "
                                  << callee->name << ": " << mismatch;
          ++checked_calls;

          // The return value: the lifted callee, run on the same arguments, must give the real
          // callee's result, masked to the width the summary infers.
          const std::uint8_t return_width = lifted_callee.value().return_width;
          // Every k_ fixture returns a value (none is declared void), so a missing width would
          // silently skip the comparison below.
          EXPECT_NE(return_width, 0) << entry.name << " at " << library.level << ", call to "
                                     << callee->name << ": no return width was inferred";
          if (return_width != 0) {
            const std::uint64_t mask =
                return_width >= 8 ? ~0ULL : ((1ULL << (return_width * 8U)) - 1U);
            for (std::size_t vector = 0; vector < runs.size(); ++vector) {
              donkey::IrEvalMemory memory;
              auto interpreted = donkey::evaluate_ir(lifted_callee.value(), argument_sets[vector],
                                                     memory, eval_options);
              ASSERT_TRUE(interpreted.has_value())
                  << callee->name << ": " << interpreted.diagnostic().code << ": "
                  << interpreted.diagnostic().message;
              EXPECT_EQ(interpreted.value().return_value & mask, runs[vector].return_value & mask)
                  << entry.name << " at " << library.level << ", call to " << callee->name
                  << ", vector " << vector;
            }
          }

          // The oracle must be able to fail: a summary that names a register the callee never
          // changed, or drops one it did change, is reported as a mismatch.
          if (!summary_mutation_checked) {
            std::vector<std::string> extra = call.call_writes;
            for (std::size_t r = 0; r < registers.size(); ++r) {
              const ProbeRegister& reg = registers[r];
              if (!reg.checked || reg.callee_saved ||
                  std::find(extra.begin(), extra.end(), reg.family) != extra.end()) {
                continue;
              }
              bool preserved = true;
              for (const CallProbeOutput& run : runs) {
                preserved = preserved && run.before[r] == run.after[r];
              }
              if (preserved) {
                extra.push_back(reg.family);
                EXPECT_FALSE(check_summary_against_native(extra, runs, convention).empty())
                    << "a summary with " << reg.family << " added was accepted";
                summary_mutation_checked = true;
                break;
              }
            }
          }
          if (!missing_mutation_checked) {
            std::vector<std::string> missing = call.call_writes;
            for (std::size_t r = 0; r < registers.size(); ++r) {
              const ProbeRegister& reg = registers[r];
              if (!reg.checked || reg.callee_saved) {
                continue;
              }
              const auto named = std::find(missing.begin(), missing.end(), reg.family);
              if (named == missing.end()) {
                continue;
              }
              bool changed = false;
              for (const CallProbeOutput& run : runs) {
                changed = changed || run.before[r] != run.after[r];
              }
              if (changed) {
                missing.erase(named);
                EXPECT_FALSE(check_summary_against_native(missing, runs, convention).empty())
                    << "a summary without " << reg.family << " was accepted";
                missing_mutation_checked = true;
                break;
              }
            }
          }
        }
      }
    }
  }
  std::printf("[callee summary] %zu resolved calls checked against the real callee\n",
              checked_calls);
  EXPECT_GT(checked_calls, 0U) << "no resolved call was checked";
  EXPECT_TRUE(summary_mutation_checked);
  EXPECT_TRUE(missing_mutation_checked);
#endif
}
}  // namespace

namespace {

donkey::IrBlock make_sb_block(std::uint64_t address) {
  donkey::IrBlock block;
  block.address = address;
  return block;
}

donkey::IrStatement sb_assign(const char* reg, std::uint64_t value, std::uint64_t address) {
  donkey::IrStatement stmt;
  stmt.op = donkey::IrOp::Assign;
  stmt.source_address = address;
  stmt.dest = donkey::IrOperand::register_ref(reg, 8);
  stmt.a = donkey::IrOperand::constant_value(value, 8);
  stmt.width = 8;
  return stmt;
}

donkey::IrStatement sb_cmp_zero(const char* reg, std::uint64_t address) {
  donkey::IrStatement stmt;
  stmt.op = donkey::IrOp::Compare;
  stmt.source_address = address;
  stmt.a = donkey::IrOperand::register_ref(reg, 8);
  stmt.b = donkey::IrOperand::constant_value(0, 8);
  stmt.condition = donkey::IrCondition::Equal;
  stmt.width = 8;
  return stmt;
}

donkey::IrStatement sb_cbranch(donkey::detail::BlockId target, std::uint64_t address) {
  donkey::IrStatement stmt;
  stmt.op = donkey::IrOp::CondBranch;
  stmt.source_address = address;
  stmt.condition = donkey::IrCondition::Equal;
  stmt.b = donkey::IrOperand::block_ref(static_cast<std::uint32_t>(target));
  return stmt;
}

donkey::IrStatement sb_branch(donkey::detail::BlockId target, std::uint64_t address) {
  donkey::IrStatement stmt;
  stmt.op = donkey::IrOp::Branch;
  stmt.source_address = address;
  stmt.a = donkey::IrOperand::block_ref(static_cast<std::uint32_t>(target));
  return stmt;
}

donkey::IrStatement sb_ret(const char* reg, std::uint64_t address) {
  donkey::IrStatement stmt;
  stmt.op = donkey::IrOp::Return;
  stmt.source_address = address;
  stmt.a = donkey::IrOperand::register_ref(reg, 8);
  stmt.width = 8;
  return stmt;
}

std::string sb_text(const std::vector<donkey::detail::StructuredLine>& lines) {
  std::string out;
  for (const auto& line : lines) {
    out += line.text;
    out += '\n';
  }
  return out;
}

std::size_t sb_count(const std::string& text, const std::string& needle) {
  std::size_t count = 0;
  std::size_t pos = 0;
  while ((pos = text.find(needle, pos)) != std::string::npos) {
    ++count;
    pos += needle.size();
  }
  return count;
}

}  // namespace

TEST(GotoSwitchBreak, InteriorIfExitToSwitchJoinUsesBreakInsteadOfGoto) {
  // Single-exit loop (header 1, follow 6) containing switch 2 whose ipdom is 6 (non-copyable:
  // 5 statements > kMaxCopiedStatements, branching to return block 7). Matches the exact shape of
  // Ir.SwitchInALoopWhoseArmLeavesTheLoopIsAGotoNotABreak: kGotoRuleAll keeps `goto loc_1060;`
  // (G04-T5), while kGotoRuleDefault (with kGotoRuleSwitchBreak) emits `break;` inside case 0x1
  // and after the switch closing brace instead of jumping to loc_1060. (Block 5 is still emitted
  // once more after return by a pre-existing kGotoRuleCopy quirk.)
  donkey::IrFunction f;
  f.address = 0x1000;
  f.name = "sw_interior";
  f.blocks.push_back(make_sb_block(0x1000));  // 0: -> 1
  f.blocks.push_back(make_sb_block(0x1010));  // 1: rcx=5; cmp rdx,0; je 6 (loop header)
  f.blocks.push_back(make_sb_block(0x1020));  // 2: switch (rdi) { case 1: -> 4; default: -> 3; }
  f.blocks.push_back(make_sb_block(0x1030));  // 3: rdx=1; -> 5
  f.blocks.push_back(make_sb_block(0x1040));  // 4: cmp rsi,0; je 6 (fall 5)
  f.blocks.push_back(make_sb_block(0x1050));  // 5: rdx=3; -> 1
  f.blocks.push_back(make_sb_block(0x1060));  // 6: non-copyable join & loop follow -> 7
  f.blocks.push_back(make_sb_block(0x1080));  // 7: return rcx

  f.blocks[0].statements.push_back(sb_branch(1, 0x1000));

  f.blocks[1].statements.push_back(sb_assign("rcx", 5, 0x1010));
  f.blocks[1].statements.push_back(sb_cmp_zero("rdx", 0x1014));
  f.blocks[1].statements.push_back(sb_cbranch(6, 0x1018));

  donkey::IrStatement sw;
  sw.op = donkey::IrOp::Switch;
  sw.source_address = 0x1020;
  sw.dest = donkey::IrOperand::register_ref("rdi", 8);
  sw.a = donkey::IrOperand::block_ref(3);
  sw.switch_cases.push_back({1, 4});
  f.blocks[2].statements.push_back(sw);

  f.blocks[3].statements.push_back(sb_assign("rdx", 1, 0x1030));
  f.blocks[3].statements.push_back(sb_branch(5, 0x1034));

  f.blocks[4].statements.push_back(sb_cmp_zero("rsi", 0x1040));
  f.blocks[4].statements.push_back(sb_cbranch(6, 0x1044));

  f.blocks[5].statements.push_back(sb_assign("rdx", 3, 0x1050));
  f.blocks[5].statements.push_back(sb_branch(1, 0x1054));

  f.blocks[6].statements.push_back(sb_assign("r8", 1, 0x1060));
  f.blocks[6].statements.push_back(sb_assign("r9", 2, 0x1064));
  f.blocks[6].statements.push_back(sb_assign("r10", 3, 0x1068));
  f.blocks[6].statements.push_back(sb_assign("r11", 4, 0x106c));
  f.blocks[6].statements.push_back(sb_assign("r12", 5, 0x1070));
  f.blocks[6].statements.push_back(sb_branch(7, 0x1074));

  f.blocks[7].statements.push_back(sb_ret("rcx", 0x1080));

  const auto rule_all =
      donkey::detail::structure_with_gotos(f, nullptr, donkey::detail::kGotoRuleAll);
  ASSERT_TRUE(rule_all.has_value());
  EXPECT_GE(rule_all->gotos, 1U) << sb_text(rule_all->lines);
  EXPECT_NE(sb_text(rule_all->lines).find("goto loc_1060;"), std::string::npos)
      << sb_text(rule_all->lines);
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(f, rule_all->lines).has_value())
      << sb_text(rule_all->lines);

  const auto with_break =
      donkey::detail::structure_with_gotos(f, nullptr, donkey::detail::kGotoRuleDefault);
  ASSERT_TRUE(with_break.has_value());
  EXPECT_LT(with_break->gotos, rule_all->gotos) << sb_text(with_break->lines);
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(f, with_break->lines).has_value())
      << sb_text(with_break->lines);
  EXPECT_EQ(sb_text(with_break->lines).find("goto loc_1060;"), std::string::npos)
      << sb_text(with_break->lines);
  EXPECT_GE(sb_count(sb_text(with_break->lines), "break;"), 2U) << sb_text(with_break->lines);
}

TEST(GotoSwitchBreak, SwitchInsideLoopExitingToLoopFollowBreaksOutCleanly) {
  // Block 2 (case 0) falls into block 3 -> 4 -> 0 on rsi != 0, so it remains inside loop.body and
  // block 5 (non-copyable: 5 statements -> return block 6) is the SOLE exit (loop.follow == 5).
  donkey::IrFunction f;
  f.address = 0x2000;
  f.name = "sw_in_loop";
  f.blocks.push_back(make_sb_block(0x2000));  // 0: loop header
  f.blocks.push_back(make_sb_block(0x2010));  // 1: switch
  f.blocks.push_back(make_sb_block(0x2020));  // 2: case 0 -> if (rsi == 0) 5 else fall 3
  f.blocks.push_back(make_sb_block(0x2030));  // 3: case 1 -> rcx=2; -> 4
  f.blocks.push_back(make_sb_block(0x2040));  // 4: rcx=3; -> 0
  f.blocks.push_back(make_sb_block(0x2050));  // 5: non-copyable join & loop follow -> 6
  f.blocks.push_back(make_sb_block(0x2070));  // 6: return rcx

  f.blocks[0].statements.push_back(sb_cmp_zero("rdx", 0x2000));
  f.blocks[0].statements.push_back(sb_cbranch(5, 0x2004));

  donkey::IrStatement sw;
  sw.op = donkey::IrOp::Switch;
  sw.source_address = 0x2010;
  sw.dest = donkey::IrOperand::register_ref("rdi", 8);
  sw.a = donkey::IrOperand::block_ref(5);  // default -> loop follow
  sw.switch_cases.push_back({0, 2});
  sw.switch_cases.push_back({1, 3});
  f.blocks[1].statements.push_back(sw);

  f.blocks[2].statements.push_back(sb_assign("rcx", 1, 0x2020));
  f.blocks[2].statements.push_back(sb_cmp_zero("rsi", 0x2024));
  f.blocks[2].statements.push_back(sb_cbranch(5, 0x2028));

  f.blocks[3].statements.push_back(sb_assign("rcx", 2, 0x2030));
  f.blocks[3].statements.push_back(sb_branch(4, 0x2034));

  f.blocks[4].statements.push_back(sb_assign("rcx", 3, 0x2040));
  f.blocks[4].statements.push_back(sb_branch(0, 0x2044));

  f.blocks[5].statements.push_back(sb_assign("r8", 1, 0x2050));
  f.blocks[5].statements.push_back(sb_assign("r9", 2, 0x2054));
  f.blocks[5].statements.push_back(sb_assign("r10", 3, 0x2058));
  f.blocks[5].statements.push_back(sb_assign("r11", 4, 0x205c));
  f.blocks[5].statements.push_back(sb_assign("r12", 5, 0x2060));
  f.blocks[5].statements.push_back(sb_branch(6, 0x2064));

  f.blocks[6].statements.push_back(sb_ret("rcx", 0x2070));

  const auto without_break = donkey::detail::structure_with_gotos(
      f, nullptr, donkey::detail::kGotoRuleDefault & ~donkey::detail::kGotoRuleSwitchBreak);
  ASSERT_TRUE(without_break.has_value());
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(f, without_break->lines).has_value());
  EXPECT_GT(without_break->gotos, 0U) << sb_text(without_break->lines);
  EXPECT_NE(sb_text(without_break->lines).find("goto loc_2050;"), std::string::npos)
      << sb_text(without_break->lines);

  const auto res =
      donkey::detail::structure_with_gotos(f, nullptr, donkey::detail::kGotoRuleDefault);
  ASSERT_TRUE(res.has_value());
  EXPECT_LT(res->gotos, without_break->gotos) << sb_text(res->lines);
  EXPECT_EQ(sb_text(res->lines).find("goto loc_2050;"), std::string::npos) << sb_text(res->lines);
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(f, res->lines).has_value())
      << sb_text(res->lines);
  EXPECT_GE(sb_count(sb_text(res->lines), "break;"), 3U) << sb_text(res->lines);
}

TEST(GotoSwitchBreak, SwitchWhereEveryArmReturnsEmitsNothingAfterClose) {
  donkey::IrFunction f;
  f.address = 0x3000;
  f.name = "sw_all_ret";
  f.blocks.push_back(make_sb_block(0x3000));  // 0: switch
  f.blocks.push_back(make_sb_block(0x3010));  // 1: case 0: return rax
  f.blocks.push_back(make_sb_block(0x3020));  // 2: default: return rcx

  donkey::IrStatement sw;
  sw.op = donkey::IrOp::Switch;
  sw.source_address = 0x3000;
  sw.dest = donkey::IrOperand::register_ref("rdi", 8);
  sw.a = donkey::IrOperand::block_ref(2);
  sw.switch_cases.push_back({0, 1});
  f.blocks[0].statements.push_back(sw);

  f.blocks[1].statements.push_back(sb_ret("rax", 0x3010));
  f.blocks[2].statements.push_back(sb_ret("rcx", 0x3020));

  const auto res =
      donkey::detail::structure_with_gotos(f, nullptr, donkey::detail::kGotoRuleDefault);
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res->gotos, 0U) << sb_text(res->lines);
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(f, res->lines).has_value())
      << sb_text(res->lines);
  ASSERT_FALSE(res->lines.empty());
  EXPECT_EQ(res->lines.back().tag.kind, donkey::detail::LineKind::Close) << sb_text(res->lines);
}

TEST(DecompilerCorpus, DebugStackNamesCoverCallArgumentsAndSkipOverflow) {
  donkey::IrFunction function;
  function.address = 0x4000;
  function.name = "debug_call_arg";
  function.return_width = 8;
  donkey::IrBlock block;
  block.address = 0x4000;

  donkey::IrStatement store;
  store.op = donkey::IrOp::Assign;
  store.source_address = 0x4000;
  store.width = 4;
  store.dest = donkey::IrOperand::memory_reference("rsp", "", 1, -16, 4);
  store.a = donkey::IrOperand::register_ref("edi", 4);
  block.statements.push_back(store);

  donkey::IrStatement call;
  call.op = donkey::IrOp::Call;
  call.source_address = 0x4004;
  call.a = donkey::IrOperand::constant_value(0x5000, 8);
  call.call_arguments.push_back(donkey::IrOperand::memory_reference("rsp", "", 1, -16, 4));
  call.call_arguments.push_back(donkey::IrOperand::memory_reference(
      "rsp", "", 1, std::numeric_limits<std::int64_t>::min(), 4));
  block.statements.push_back(call);

  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.source_address = 0x4009;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  block.statements.push_back(ret);
  function.blocks.push_back(block);

  donkey::DebugInfo info;
  donkey::DebugType int_type;
  int_type.kind = donkey::DebugTypeKind::Base;
  int_type.name = "int";
  int_type.byte_size = 4;
  info.types.emplace(1, int_type);

  donkey::DebugFunction debug;
  debug.address = 0x4000;
  debug.stack_slots.push_back(donkey::DebugStackSlot{"local_arg", 1, -24, false, 1});

  auto applied =
      donkey::apply_debug_stack_names(function, debug, info, donkey::Architecture::X86_64);
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().code;
  EXPECT_TRUE(applied.value());
  EXPECT_EQ(function.blocks[0].statements[0].dest.name, "local_arg");
  EXPECT_EQ(function.blocks[0].statements[1].call_arguments[0].name, "local_arg");
  EXPECT_TRUE(function.blocks[0].statements[1].call_arguments[1].name.empty());

  donkey::IrFunction overflow_only;
  overflow_only.address = 0x4100;
  overflow_only.name = "debug_overflow";
  donkey::IrBlock oblock;
  oblock.address = 0x4100;
  donkey::IrStatement ocall;
  ocall.op = donkey::IrOp::Call;
  ocall.source_address = 0x4100;
  ocall.a = donkey::IrOperand::constant_value(0x5000, 8);
  ocall.call_arguments.push_back(donkey::IrOperand::memory_reference(
      "rsp", "", 1, std::numeric_limits<std::int64_t>::min(), 4));
  oblock.statements.push_back(ocall);
  oblock.statements.push_back(ret);
  overflow_only.blocks.push_back(oblock);

  auto skipped =
      donkey::apply_debug_stack_names(overflow_only, debug, info, donkey::Architecture::X86_64);
  ASSERT_TRUE(skipped.has_value()) << skipped.diagnostic().code;
  EXPECT_FALSE(skipped.value());
  EXPECT_TRUE(overflow_only.blocks[0].statements[0].call_arguments[0].name.empty());
}

TEST(DecompilerCorpus, PrototypeMayOverlapHandlesExtremeOffsetsWithoutOverflow) {
  const auto run_case = [](std::int64_t store_offset, const char* expected_name) {
    donkey::IrFunction function;
    function.address = 0x6000;
    function.name = "c_point_sum";
    function.return_width = 8;
    donkey::IrParameter parameter;
    parameter.name = "a0";
    parameter.width = 8;
    parameter.abi_register = "rdi";
    function.parameters.push_back(std::move(parameter));
    donkey::IrBlock block;
    block.address = 0x6000;

    // Spill typed parameter rdi into [rsp - 16].
    donkey::IrStatement spill;
    spill.op = donkey::IrOp::Assign;
    spill.source_address = 0x6000;
    spill.width = 8;
    spill.dest = donkey::IrOperand::memory_reference("rsp", "", 1, -16, 8);
    spill.a = donkey::IrOperand::register_ref("rdi", 8);
    block.statements.push_back(spill);

    // Store at an extreme offset (non-overlapping when ending at INT64_MAX; conservative overlap
    // when wrapping past INT64_MAX).
    donkey::IrStatement extreme_store;
    extreme_store.op = donkey::IrOp::Store;
    extreme_store.source_address = 0x6004;
    extreme_store.width = 8;
    extreme_store.a = donkey::IrOperand::memory_reference("rsp", "", 1, store_offset, 8);
    extreme_store.b = donkey::IrOperand::register_ref("rax", 8);
    block.statements.push_back(extreme_store);

    // Reload the spilled slot into r8 and read member z at offset 8.
    donkey::IrStatement reload;
    reload.op = donkey::IrOp::Load;
    reload.source_address = 0x6008;
    reload.width = 8;
    reload.dest = donkey::IrOperand::register_ref("r8", 8);
    reload.a = donkey::IrOperand::memory_reference("rsp", "", 1, -16, 8);
    block.statements.push_back(reload);

    donkey::IrStatement member_load;
    member_load.op = donkey::IrOp::Load;
    member_load.source_address = 0x600c;
    member_load.width = 8;
    member_load.dest = donkey::IrOperand::register_ref("r9", 8);
    member_load.a = donkey::IrOperand::memory_reference("r8", "", 1, 8, 8);
    block.statements.push_back(member_load);

    donkey::IrStatement ret;
    ret.op = donkey::IrOp::Return;
    ret.source_address = 0x6010;
    ret.a = donkey::IrOperand::register_ref("r9", 8);
    block.statements.push_back(ret);
    function.blocks.push_back(block);

    auto applied = donkey::apply_prototype(function, corpus_point_prototype());
    ASSERT_TRUE(applied.has_value())
        << applied.diagnostic().code << ": " << applied.diagnostic().message;
    EXPECT_EQ(function.blocks[0].statements[3].a.name, expected_name);
  };

  // Ends exactly at INT64_MAX: does not overlap [rsp - 16, rsp - 8).
  run_case(std::numeric_limits<std::int64_t>::max() - 8, "p->z");
  // Ends past INT64_MAX: conservatively treated as overlapping, so the slot fact is dropped.
  run_case(std::numeric_limits<std::int64_t>::max() - 4, "");
  // Starts at INT64_MIN (with width 8): does not overlap [rsp - 16, rsp - 8).
  run_case(std::numeric_limits<std::int64_t>::min(), "p->z");
}

namespace {

std::optional<std::size_t> abi_slot_for_register(IrCallingConvention conv, std::string_view reg) {
  if (conv == IrCallingConvention::Win64) {
    if (reg == "rcx") return 0;
    if (reg == "rdx") return 1;
    if (reg == "r8") return 2;
    if (reg == "r9") return 3;
    return std::nullopt;
  }
  if (conv == IrCallingConvention::Aapcs64) {
    if (reg.size() == 2 && reg[0] == 'x' && reg[1] >= '0' && reg[1] <= '7') {
      return static_cast<std::size_t>(reg[1] - '0');
    }
    return std::nullopt;
  }
  if (reg == "rdi") return 0;
  if (reg == "rsi") return 1;
  if (reg == "rdx") return 2;
  if (reg == "rcx") return 3;
  if (reg == "r8") return 4;
  if (reg == "r9") return 5;
  return std::nullopt;
}

bool has_static_image_address_instruction(const donkey::AnalysisResult& analysis,
                                          const donkey::Function& function) {
  const auto& insns = analysis.instructions;
  for (const donkey::BasicBlock& block : analysis.cfg.blocks) {
    if (block.function != function.id) {
      continue;
    }
    const std::size_t first = block.first_instruction;
    const std::size_t count = block.instruction_count;
    for (std::size_t i = 0; i < count && first + i < insns.size(); ++i) {
      if (insns[first + i].mnemonic == "adr" || insns[first + i].mnemonic == "adrp") {
        return true;
      }
    }
  }
  return false;
}

bool is_static_memory_operand(const donkey::IrOperand& op) {
  return op.kind == donkey::IrOperandKind::Memory &&
         (op.reg.empty() || op.reg == "rip" || op.reg == "pc") && op.index.empty();
}

bool has_non_c_construct(const donkey::AnalysisResult& analysis, const donkey::Function& function,
                         const donkey::IrFunction& fn, const std::string& code,
                         std::string& reason) {
  if (has_static_image_address_instruction(analysis, function)) {
    reason = "references static image address";
    return true;
  }
  for (const donkey::IrBlock& block : fn.blocks) {
    for (const donkey::IrStatement& st : block.statements) {
      if (st.op == donkey::IrOp::Call) {
        reason = "calls another function";
        return true;
      }
      if (st.op == donkey::IrOp::DivUnsigned || st.op == donkey::IrOp::DivSigned ||
          st.op == donkey::IrOp::RemUnsigned || st.op == donkey::IrOp::RemSigned) {
        reason = "uses double-width dividend syntax";
        return true;
      }
      if (st.op == donkey::IrOp::AddCarry || st.op == donkey::IrOp::AddCarryFlags ||
          st.op == donkey::IrOp::SubBorrow) {
        reason = "uses CF pseudo-register";
        return true;
      }
      if ((st.op == donkey::IrOp::Lea || st.op == donkey::IrOp::Load ||
           st.op == donkey::IrOp::Store) &&
          (is_static_memory_operand(st.a) || is_static_memory_operand(st.dest))) {
        reason = "references static image address";
        return true;
      }
    }
  }
  // Check non-comment lines for `flags ` (operand-less flag condition).
  std::istringstream iss(code);
  std::string line;
  while (std::getline(iss, line)) {
    std::string_view view = line;
    if (const std::size_t slash = view.find("//"); slash != std::string_view::npos) {
      view = view.substr(0, slash);
    }
    if (const std::size_t blk = view.find("/*"); blk != std::string_view::npos) {
      view = view.substr(0, blk);
    }
    if (view.find("flags ") != std::string_view::npos) {
      reason = "prints operand-less flags condition";
      return true;
    }
  }
  return false;
}

std::size_t max_temp_index(const donkey::IrFunction& fn) {
  std::size_t best = 0;
  auto check = [&](const donkey::IrOperand& op) {
    if (op.kind == donkey::IrOperandKind::Register && op.reg.rfind("var_", 0) == 0) {
      const char* p = op.reg.c_str() + 4;
      char* end = nullptr;
      const unsigned long long idx = std::strtoull(p, &end, 10);
      if (end != p && *end == '\0' && idx < 4096) {
        best = std::max<std::size_t>(best, static_cast<std::size_t>(idx) + 1);
      }
    }
  };
  for (const donkey::IrBlock& block : fn.blocks) {
    for (const donkey::IrStatement& st : block.statements) {
      check(st.dest);
      check(st.a);
      check(st.b);
      check(st.c);
    }
  }
  return best;
}

std::string read_file_text(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream ss;
  if (in) {
    ss << in.rdbuf();
  }
  return ss.str();
}

bool compile_shared_c(const std::string& compiler, const std::filesystem::path& src_path,
                      const std::filesystem::path& out_path, const std::filesystem::path& err_path,
                      std::string& compiler_output) {
#if defined(_WIN32)
  SECURITY_ATTRIBUTES sa{};
  sa.nLength = sizeof(sa);
  sa.bInheritHandle = TRUE;
  HANDLE err_file = CreateFileA(err_path.string().c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa,
                                CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (err_file == INVALID_HANDLE_VALUE) {
    compiler_output = "failed to open compiler log file";
    return false;
  }
  STARTUPINFOA si{};
  si.cb = sizeof(si);
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdError = err_file;
  si.hStdOutput = err_file;
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  PROCESS_INFORMATION pi{};
  std::string cmd = "\"" + compiler + "\" -std=c11 -O1 -w -shared -o \"" + out_path.string() +
                    "\" \"" + src_path.string() + "\"";
  std::vector<char> mutable_cmd(cmd.begin(), cmd.end());
  mutable_cmd.push_back('\0');
  const BOOL ok = CreateProcessA(nullptr, mutable_cmd.data(), nullptr, nullptr, TRUE, 0, nullptr,
                                 nullptr, &si, &pi);
  CloseHandle(err_file);
  if (!ok) {
    compiler_output = "CreateProcessA failed for: " + cmd;
    return false;
  }
  const DWORD wait_rc = WaitForSingleObject(pi.hProcess, 60000);
  DWORD exit_code = 1;
  if (wait_rc == WAIT_OBJECT_0) {
    GetExitCodeProcess(pi.hProcess, &exit_code);
  } else {
    TerminateProcess(pi.hProcess, 1);
    WaitForSingleObject(pi.hProcess, 5000);
    compiler_output = "compiler timed out";
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return false;
  }
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  compiler_output = read_file_text(err_path);
  return exit_code == 0;
#else
  const pid_t pid = fork();
  if (pid < 0) {
    compiler_output = "fork failed";
    return false;
  }
  if (pid == 0) {
    const int fd = open(err_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
      dup2(fd, STDOUT_FILENO);
      dup2(fd, STDERR_FILENO);
      close(fd);
    }
    std::string c0 = compiler;
    std::string c1 = "-std=c11";
    std::string c2 = "-O1";
    std::string c3 = "-w";
#if defined(__APPLE__)
    std::string c4 = "-dynamiclib";
#else
    std::string c4 = "-shared";
#endif
    std::string c5 = "-fPIC";
    std::string c6 = "-o";
    std::string c7 = out_path.string();
    std::string c8 = src_path.string();
    char* const argv[] = {c0.data(), c1.data(), c2.data(), c3.data(), c4.data(),
                          c5.data(), c6.data(), c7.data(), c8.data(), nullptr};
    execv(c0.c_str(), argv);
    _exit(127);
  }
  int status = 0;
  while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
  }
  compiler_output = read_file_text(err_path);
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

}  // namespace

// #396: compile the verbatim printed C of every standalone Complete corpus function with the host
// C compiler, run it on the same input vectors as the real compiled binary, and verify that return
// values and written memory match bit for bit.
TEST(DecompilerCorpus, PrintedCCompilesAndMatchesCompiledCode) {
#ifndef DONKEY_HOST_C_COMPILER
  GTEST_SKIP() << "no native GCC/Clang host C compiler configured";
#else
  const std::string compiler = DONKEY_HOST_C_COMPILER;
  if (compiler.empty() || !std::filesystem::exists(compiler)) {
    GTEST_SKIP() << "host C compiler not found: " << compiler;
  }

  struct Candidate {
    std::string level;
    const CorpusFunction* entry = nullptr;
    Native native = nullptr;
    std::string printed_name;
    std::string trampoline_name;
    std::string code;
    std::vector<std::string> param_types;
    std::vector<std::size_t> param_slots;
    bool returns_void = false;
  };

  std::vector<void*> loaded_handles;
  std::vector<Candidate> candidates;
  std::map<std::string, int> skipped;
  std::size_t max_temps = 16;

  // Test the primary optimization levels (O0, O2, O3, O3-x86-64-v2). Stack-canary builds read
  // thread-local segments (fs:[0x28]/gs:[0x28]) that have no portable C representation.
  for (const Library& library : kLibraries) {
    if (std::strstr(library.level, "canary") != nullptr) {
      continue;
    }
    auto loaded = donkey::load_binary(library.path);
    ASSERT_TRUE(loaded.has_value()) << library.path << ": " << loaded.diagnostic().message;
    auto analysis =
        donkey::analyze(loaded.value().image, loaded.value().data, corpus_analysis_options());
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    void* handle = open_library(library.path);
    ASSERT_NE(handle, nullptr) << "failed to load " << library.path;
    loaded_handles.push_back(handle);

    for (const CorpusFunction& entry : kCorpus) {
      const donkey::Function* function = find_corpus_function(analysis.value(), entry.name);
      void* symbol = find_symbol(handle, entry.name);
      if (function == nullptr || symbol == nullptr) {
        continue;
      }
      auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *function);
      if (!lifted || !donkey::verify_ir(lifted.value()).has_value() || lifted.value().partial) {
        continue;
      }

      donkey::IrFunction copy = lifted.value();
      const std::size_t idx = candidates.size();
      const std::string printed_name = "printed_fn_" + std::to_string(idx);
      copy.name = printed_name;
      // Disambiguate recovered pointer-struct tag names across functions compiled into one TU.
      for (donkey::IrPointerStruct& ps : copy.pointer_structs) {
        const std::string old_tag = ps.type_name;
        const std::string new_tag = "s_" + std::to_string(idx) + "_" + old_tag;
        ps.type_name = new_tag;
        for (donkey::IrParameter& param : copy.parameters) {
          if (param.pointee_struct == old_tag) {
            param.pointee_struct = new_tag;
          }
        }
      }
      auto rendered = donkey::format_pseudocode(copy);
      ASSERT_TRUE(rendered.has_value())
          << library.level << " " << entry.name << ": " << rendered.diagnostic().message;

      std::string skip_reason;
      if (has_non_c_construct(analysis.value(), *function, copy, rendered.value(), skip_reason)) {
        ++skipped[skip_reason];
        continue;
      }

      max_temps = std::max(max_temps, max_temp_index(copy));
      Candidate cand;
      cand.level = library.level;
      cand.entry = &entry;
      cand.native = reinterpret_cast<Native>(symbol);
      cand.printed_name = printed_name;
      cand.trampoline_name = "call_printed_" + std::to_string(idx);
      cand.code = std::move(rendered.value());
      cand.returns_void = (copy.return_width == 0);
      const IrCallingConvention conv = host_convention();
      for (std::size_t p = 0; p < copy.parameters.size(); ++p) {
        const donkey::IrParameter& param = copy.parameters[p];
        std::string ptype;
        for (const donkey::IrPointerStruct& ps : copy.pointer_structs) {
          if (ps.parameter == param.name) {
            ptype = "struct " + ps.type_name + " *";
            break;
          }
        }
        if (ptype.empty() && !param.pointee_struct.empty()) {
          ptype = "struct " + param.pointee_struct + " *";
        }
        if (ptype.empty()) {
          switch (param.width) {
            case 1:
              ptype = "u8";
              break;
            case 2:
              ptype = "u16";
              break;
            case 4:
              ptype = "u32";
              break;
            default:
              ptype = "u64";
              break;
          }
        }
        cand.param_types.push_back(std::move(ptype));
        const auto slot = abi_slot_for_register(conv, param.abi_register);
        cand.param_slots.push_back(slot.value_or(p));
      }
      candidates.push_back(std::move(cand));
    }
  }

  ASSERT_GE(candidates.size(), 30u)
      << "expected at least 30 standalone Complete corpus functions to compile";

  const std::filesystem::path dir = DONKEY_CORPUS_BUILD_DIR;
#if defined(_WIN32)
  const unsigned long proc_id = static_cast<unsigned long>(GetCurrentProcessId());
  const std::string ext = ".dll";
#elif defined(__APPLE__)
  const unsigned long proc_id = static_cast<unsigned long>(getpid());
  const std::string ext = ".dylib";
#else
  const unsigned long proc_id = static_cast<unsigned long>(getpid());
  const std::string ext = ".so";
#endif
  const std::string stem = "donkey_printed_c_oracle_" + std::to_string(proc_id);
  const std::filesystem::path src_path = dir / (stem + ".c");
  const std::filesystem::path out_path = dir / (stem + ext);
  const std::filesystem::path err_path = dir / (stem + ".err");

  void* printed_lib = nullptr;
  struct Cleanup {
    void** printed = nullptr;
    std::vector<void*>* handles = nullptr;
    std::filesystem::path src;
    std::filesystem::path out;
    std::filesystem::path err;
    ~Cleanup() {
      if (printed != nullptr && *printed != nullptr) {
        close_library(*printed);
        *printed = nullptr;
      }
      if (handles != nullptr) {
        for (void* h : *handles) {
          close_library(h);
        }
      }
      std::error_code ec;
      std::filesystem::remove(src, ec);
      std::filesystem::remove(out, ec);
      std::filesystem::remove(err, ec);
    }
  } cleanup{&printed_lib, &loaded_handles, src_path, out_path, err_path};

  {
    std::ofstream out(src_path, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(out.good()) << "failed to write " << src_path;
    out << "#include <stdint.h>\n"
        << "#include <stddef.h>\n"
        << "#include <string.h>\n"
        << "typedef uint8_t u8;\n"
        << "typedef uint16_t u16;\n"
        << "typedef uint32_t u32;\n"
        << "typedef uint64_t u64;\n"
        << "typedef int8_t i8;\n"
        << "typedef int16_t i16;\n"
        << "typedef int32_t i32;\n"
        << "typedef int64_t i64;\n"
        << "typedef int8_t s8;\n"
        << "typedef int16_t s16;\n"
        << "typedef int32_t s32;\n"
        << "typedef int64_t s64;\n"
        << "#if defined(_WIN32)\n"
        << "#define DONKEY_EXPORT __declspec(dllexport)\n"
        << "#else\n"
        << "#define DONKEY_EXPORT __attribute__((visibility(\"default\")))\n"
        << "#endif\n"
        << "static u64 rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp, r8, r9, r10, r11, r12, r13, r14, "
           "r15;\n"
        << "static u64 x0, x1, x2, x3, x4, x5, x6, x7, x8, x9, x10, x11, x12, x13, x14, x15;\n"
        << "static u64 x16, x17, x18, x19, x20, x21, x22, x23, x24, x25, x26, x27, x28, x29, "
           "x30, sp, xzr;\n"
        << "_Alignas(16) static unsigned char donkey_stack[65536];\n";
    for (std::size_t t = 0; t < max_temps; ++t) {
      out << "static u64 var_" << t << ";\n";
    }
    out << "static u32 donkey_ctz32(u32 v) { return v == 0u ? 32u : (u32)__builtin_ctz(v); }\n"
        << "static u64 donkey_ctz64(u64 v) { return v == 0ull ? 64ull : (u64)__builtin_ctzll(v); "
           "}\n"
        << "#define ctz(v) _Generic((v), u32: donkey_ctz32, default: donkey_ctz64)(v)\n"
        << "static u32 donkey_clz32(u32 v) { return v == 0u ? 32u : (u32)__builtin_clz(v); }\n"
        << "static u64 donkey_clz64(u64 v) { return v == 0ull ? 64ull : (u64)__builtin_clzll(v); "
           "}\n"
        << "#define clz(v) _Generic((v), u32: donkey_clz32, default: donkey_clz64)(v)\n"
        << "static u32 donkey_pop32(u32 v) { return (u32)__builtin_popcount(v); }\n"
        << "static u64 donkey_pop64(u64 v) { return (u64)__builtin_popcountll(v); }\n"
        << "#define popcount(v) _Generic((v), u32: donkey_pop32, default: donkey_pop64)(v)\n"
        << "static u16 donkey_bswap16(u16 v) { return __builtin_bswap16(v); }\n"
        << "static u32 donkey_bswap32(u32 v) { return __builtin_bswap32(v); }\n"
        << "static u64 donkey_bswap64(u64 v) { return __builtin_bswap64(v); }\n"
        << "#define bswap(v) _Generic((v), u16: donkey_bswap16, u32: donkey_bswap32, default: "
           "donkey_bswap64)(v)\n"
        << "static u32 donkey_mulhu32(u32 a, u32 b) { return (u32)(((u64)a * (u64)b) >> 32); }\n"
        << "static u64 donkey_mulhu64(u64 a, u64 b) { return (u64)(((__uint128_t)a * "
           "(__uint128_t)b) >> 64); }\n"
        << "#define mulhu(a, b) _Generic((a), u32: donkey_mulhu32, default: donkey_mulhu64)((a), "
           "(b))\n"
        << "static u32 donkey_mulhs32(u32 a, u32 b) { return (u32)(((i64)(i32)a * (i64)(i32)b) >> "
           "32); }\n"
        << "static u64 donkey_mulhs64(u64 a, u64 b) { return (u64)(((__int128)(i64)a * "
           "(__int128)(i64)b) >> 64); }\n"
        << "#define mulhs(a, b) _Generic((a), u32: donkey_mulhs32, default: donkey_mulhs64)((a), "
           "(b))\n\n";

    const IrCallingConvention conv = host_convention();
    for (const Candidate& cand : candidates) {
      out << "/* === " << cand.level << " " << cand.entry->name << " === */\n";
      out << cand.code << "\n";
      out << "DONKEY_EXPORT u64 " << cand.trampoline_name
          << "(u64 a0, u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {\n"
          << "  rax = rbx = rcx = rdx = rsi = rdi = r8 = r9 = r10 = r11 = r12 = r13 = r14 = r15 = "
             "0;\n"
          << "  x0 = x1 = x2 = x3 = x4 = x5 = x6 = x7 = x8 = x9 = x10 = x11 = x12 = x13 = x14 = "
             "x15 = 0;\n"
          << "  x16 = x17 = x18 = x19 = x20 = x21 = x22 = x23 = x24 = x25 = x26 = x27 = x28 = "
             "x30 = xzr = 0;\n"
          << "  memset(donkey_stack, 0, sizeof(donkey_stack));\n"
          << "  rsp = rbp = sp = x29 = (u64)(uintptr_t)(donkey_stack + sizeof(donkey_stack) - "
             "256);\n";
      if (conv == IrCallingConvention::Win64) {
        out << "  rcx = a0; rdx = a1; r8 = a2; r9 = a3;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x28) = a4;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x30) = a5;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x38) = a6;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x40) = a7;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x48) = a8;\n";
      } else if (conv == IrCallingConvention::Aapcs64) {
        out << "  x0 = a0; x1 = a1; x2 = a2; x3 = a3; x4 = a4; x5 = a5; x6 = a6; x7 = a7;\n"
            << "  *(u64 *)(uintptr_t)(sp + 0x00) = a8;\n";
      } else {
        out << "  rdi = a0; rsi = a1; rdx = a2; rcx = a3; r8 = a4; r9 = a5;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x08) = a6;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x10) = a7;\n"
            << "  *(u64 *)(uintptr_t)(rsp + 0x18) = a8;\n";
      }
      out << "  ";
      if (!cand.returns_void) {
        out << "return (u64)";
      }
      out << cand.printed_name << "(";
      for (std::size_t p = 0; p < cand.param_types.size() && p < 9; ++p) {
        if (p != 0) {
          out << ", ";
        }
        const std::size_t slot = cand.param_slots[p] < 9 ? cand.param_slots[p] : p;
        if (cand.param_types[p].find('*') != std::string::npos) {
          out << "(" << cand.param_types[p] << ")(uintptr_t)a" << slot;
        } else {
          out << "(" << cand.param_types[p] << ")a" << slot;
        }
      }
      out << ");\n";
      if (cand.returns_void) {
        out << "  return 0;\n";
      }
      out << "}\n\n";
    }
  }

  std::string compiler_output;
  const bool compiled = compile_shared_c(compiler, src_path, out_path, err_path, compiler_output);
  ASSERT_TRUE(compiled) << "printed C of Complete functions failed to compile ("
                        << candidates.size() << " functions):\n"
                        << compiler_output;

  printed_lib = open_library(out_path.string().c_str());
  ASSERT_NE(printed_lib, nullptr) << "failed to load compiled printed-C library " << out_path;

  std::vector<std::string> mismatches;
  std::size_t verified_functions = 0;
  for (const Candidate& cand : candidates) {
    void* sym = find_symbol(printed_lib, cand.trampoline_name.c_str());
    ASSERT_NE(sym, nullptr) << "missing trampoline " << cand.trampoline_name;
    const auto printed_fn = reinterpret_cast<Native>(sym);

    Rng rng(0x5EEDULL ^ std::hash<std::string>{}(cand.entry->name));
    bool fn_ok = true;
    for (int vector = 0; vector < kVectorCount && fn_ok; ++vector) {
      VectorInputs native_in;
      std::memset(&native_in.point, 0, sizeof(native_in.point));
      fill_vector_inputs(native_in, *cand.entry, rng, vector);
      // Copy inputs so native and printed C mutate independent buffers; preserve zeroed
      // tail-padding bytes on CorpusPoint via memcpy.
      VectorInputs printed_in = native_in;
      std::memcpy(&printed_in.point, &native_in.point, sizeof(native_in.point));
      for (std::size_t i = 0; i < printed_in.count; ++i) {
        switch (cand.entry->arguments[i]) {
          case 'P':
            printed_in.native_args[i] = reinterpret_cast<std::uintptr_t>(printed_in.p.data());
            break;
          case 'Q':
            printed_in.native_args[i] = reinterpret_cast<std::uintptr_t>(printed_in.q.data());
            break;
          case 'B':
            printed_in.native_args[i] = reinterpret_cast<std::uintptr_t>(printed_in.bytes.data());
            break;
          case 'O':
            printed_in.native_args[i] = reinterpret_cast<std::uintptr_t>(printed_in.out.data());
            break;
          case 'S':
            printed_in.native_args[i] = reinterpret_cast<std::uintptr_t>(&printed_in.point);
            break;
          case 'Z':
            printed_in.native_args[i] = reinterpret_cast<std::uintptr_t>(printed_in.text.data());
            break;
          case 'Y':
            printed_in.native_args[i] = reinterpret_cast<std::uintptr_t>(printed_in.set.data());
            break;
          default:
            break;
        }
      }

      const std::uint64_t got_native =
          cand.native(native_in.native_args[0], native_in.native_args[1], native_in.native_args[2],
                      native_in.native_args[3], native_in.native_args[4], native_in.native_args[5],
                      native_in.native_args[6], native_in.native_args[7], native_in.native_args[8]);
      const std::uint64_t got_printed = printed_fn(
          printed_in.native_args[0], printed_in.native_args[1], printed_in.native_args[2],
          printed_in.native_args[3], printed_in.native_args[4], printed_in.native_args[5],
          printed_in.native_args[6], printed_in.native_args[7], printed_in.native_args[8]);

      const std::uint64_t m = width_mask(cand.entry->returns);
      if ((got_printed & m) != (got_native & m)) {
        char buf[256];
        std::snprintf(buf, sizeof(buf),
                      "%s %s vector %d: printed C returned 0x%llx, compiled code 0x%llx\n",
                      cand.level.c_str(), cand.entry->name, vector,
                      static_cast<unsigned long long>(got_printed & m),
                      static_cast<unsigned long long>(got_native & m));
        mismatches.push_back(std::string(buf) + cand.code);
        fn_ok = false;
      } else if (std::strchr(cand.entry->arguments, 'O') != nullptr &&
                 printed_in.out != native_in.out) {
        mismatches.push_back(cand.level + " " + cand.entry->name + " vector " +
                             std::to_string(vector) + ": output buffer differs\n" + cand.code);
        fn_ok = false;
      } else if (std::strchr(cand.entry->arguments, 'S') != nullptr &&
                 (printed_in.point.x != native_in.point.x ||
                  printed_in.point.y != native_in.point.y ||
                  printed_in.point.z != native_in.point.z ||
                  printed_in.point.tag != native_in.point.tag)) {
        mismatches.push_back(cand.level + " " + cand.entry->name + " vector " +
                             std::to_string(vector) + ": struct contents differ\n" + cand.code);
        fn_ok = false;
      } else if (std::strchr(cand.entry->arguments, 'Z') != nullptr &&
                 printed_in.text != native_in.text) {
        mismatches.push_back(cand.level + " " + cand.entry->name + " vector " +
                             std::to_string(vector) + ": text buffer differs\n" + cand.code);
        fn_ok = false;
      }
    }
    if (fn_ok) {
      ++verified_functions;
    }
  }

  std::printf("[printed-c oracle] %zu/%zu Complete functions compiled and matched compiled code",
              verified_functions, candidates.size());
  for (const auto& [reason, count] : skipped) {
    std::printf(" (skipped %d: %s)", count, reason.c_str());
  }
  std::printf("\n");

  std::string report;
  for (std::size_t i = 0; i < mismatches.size() && i < 10; ++i) {
    report += mismatches[i] + "\n";
  }
  EXPECT_TRUE(mismatches.empty()) << mismatches.size()
                                  << " Complete functions printed C that disagreed with compiled "
                                     "code:\n"
                                  << report;
  EXPECT_EQ(verified_functions, candidates.size());
#endif
}
