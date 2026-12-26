// G21-T7: every executable model of a C library function agrees with the host's own C library on
// random inputs: the same result and the same memory afterwards. Undefined inputs (an overlapping
// memcpy, a read outside the buffer) are refused by the model and never run on the host.

#include <gtest/gtest.h>

#include <string.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "donkey/ir/eval.h"
#include "donkey/ir/libc_models.h"

namespace {

constexpr std::uint64_t kBase = 0x10000;
constexpr std::size_t kSize = 256;

/// One run of a model and of the host function on the same bytes.
struct ModelInput {
  std::vector<std::uint8_t> bytes;  // the buffer before the call
  std::vector<std::uint64_t> offsets;
  std::uint64_t value = 0;  // the int or size argument, where the model takes one
};

std::vector<std::uint8_t> random_bytes(std::mt19937_64& rng, bool text) {
  std::vector<std::uint8_t> bytes(kSize);
  for (std::uint8_t& b : bytes) {
    // Text: a small alphabet with NULs, so strings end inside the buffer and sets match often.
    b = text ? static_cast<std::uint8_t>("abcab\0xyz\x80\xff"[rng() % 11])
             : static_cast<std::uint8_t>(rng());
  }
  bytes.back() = 0;  // every string ends inside the buffer
  return bytes;
}

/// Runs `name` on the model and on the host; returns false when the model refuses the input.
bool agree(const std::string& name, const ModelInput& run, std::string& why) {
  const donkey::LibcModel* model = donkey::find_libc_model(name);
  if (model == nullptr) {
    why = "no model";
    return false;
  }
  donkey::IrEvalMemory memory;
  EXPECT_TRUE(memory.add_region(kBase, run.bytes));
  std::vector<std::uint8_t> host = run.bytes;
  std::uint8_t* base = host.data();
  std::vector<std::uint64_t> arguments;
  std::size_t next_offset = 0;
  for (const donkey::LibcArgument kind : model->arguments) {
    if (kind == donkey::LibcArgument::Pointer) {
      arguments.push_back(kBase + run.offsets[next_offset++]);
    } else if (kind == donkey::LibcArgument::Int) {
      arguments.push_back(run.value & 0xffffffffU);
    } else {
      arguments.push_back(run.value);
    }
  }
  std::size_t steps = 0;
  const auto modelled = donkey::run_libc_model(*model, arguments, memory, steps, 1'000'000);
  if (!modelled) {
    why = modelled.diagnostic().code;
    return false;
  }
  const auto pointer = [&](std::size_t i) {
    return reinterpret_cast<char*>(base + run.offsets[i]);
  };
  const auto as_address = [&](const void* p) -> std::uint64_t {
    return p == nullptr
               ? 0
               : kBase + static_cast<std::uint64_t>(static_cast<const std::uint8_t*>(p) - base);
  };
  const int c = static_cast<int>(static_cast<std::uint32_t>(run.value));
  const std::size_t n = run.value;
  std::uint64_t expected = 0;
  if (name == "strlen") {
    expected = std::strlen(pointer(0));
  } else if (name == "strnlen") {
    expected = strnlen(pointer(0), n);
  } else if (name == "memchr") {
    expected = as_address(std::memchr(pointer(0), c, n));
  } else if (name == "strchr") {
    expected = as_address(std::strchr(pointer(0), c));
  } else if (name == "strrchr") {
    expected = as_address(std::strrchr(pointer(0), c));
  } else if (name == "strspn") {
    expected = std::strspn(pointer(0), pointer(1));
  } else if (name == "strcspn") {
    expected = std::strcspn(pointer(0), pointer(1));
  } else if (name == "strpbrk") {
    expected = as_address(std::strpbrk(pointer(0), pointer(1)));
  } else if (name == "strstr") {
    expected = as_address(std::strstr(pointer(0), pointer(1)));
  } else if (name == "strcpy") {
    char* (*volatile host_strcpy)(char*, const char*) = std::strcpy;
    expected = as_address(host_strcpy(pointer(0), pointer(1)));
  } else if (name == "strncpy") {
    char* (*volatile host_strncpy)(char*, const char*, std::size_t) = std::strncpy;
    expected = as_address(host_strncpy(pointer(0), pointer(1), n));
  } else if (name == "strcat") {
    char* (*volatile host_strcat)(char*, const char*) = std::strcat;
    expected = as_address(host_strcat(pointer(0), pointer(1)));
  } else if (name == "strncat") {
    char* (*volatile host_strncat)(char*, const char*, std::size_t) = std::strncat;
    expected = as_address(host_strncat(pointer(0), pointer(1), n));
  } else if (name == "stpcpy") {
#if !defined(_WIN32)
    char* (*volatile host_stpcpy)(char*, const char*) = ::stpcpy;
    expected = as_address(host_stpcpy(pointer(0), pointer(1)));
#else
    const char* src = pointer(1);
    const std::size_t len = std::strlen(src);
    std::memcpy(pointer(0), src, len + 1);
    expected = kBase + run.offsets[0] + len;
#endif
  } else if (name == "stpncpy") {
#if !defined(_WIN32)
    char* (*volatile host_stpncpy)(char*, const char*, std::size_t) = ::stpncpy;
    expected = as_address(host_stpncpy(pointer(0), pointer(1), n));
#else
    const char* src = pointer(1);
    const std::size_t copied = strnlen(src, n);
    std::memcpy(pointer(0), src, copied);
    std::memset(pointer(0) + copied, 0, n - copied);
    expected = kBase + run.offsets[0] + copied;
#endif
  } else if (name == "strlcpy") {
#if defined(__APPLE__) || \
    (defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 38)))
    std::size_t (*volatile host_strlcpy)(char*, const char*, std::size_t) = ::strlcpy;
    expected = host_strlcpy(pointer(0), pointer(1), n);
#else
    const char* src = pointer(1);
    const std::size_t src_len = std::strlen(src);
    if (n > 0) {
      const std::size_t copy_len = std::min<std::size_t>(src_len, n - 1);
      std::memcpy(pointer(0), src, copy_len);
      pointer(0)[copy_len] = '\0';
    }
    expected = src_len;
#endif
  } else if (name == "strlcat") {
#if defined(__APPLE__) || \
    (defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 38)))
    std::size_t (*volatile host_strlcat)(char*, const char*, std::size_t) = ::strlcat;
    expected = host_strlcat(pointer(0), pointer(1), n);
#else
    const char* src = pointer(1);
    const std::size_t dlen = strnlen(pointer(0), n);
    const std::size_t src_len = std::strlen(src);
    if (dlen < n) {
      const std::size_t copy_len = std::min<std::size_t>(src_len, n - dlen - 1);
      std::memcpy(pointer(0) + dlen, src, copy_len);
      pointer(0)[dlen + copy_len] = '\0';
    }
    expected = dlen + src_len;
#endif
  } else if (name == "mempcpy") {
#if defined(__GLIBC__)
    void* (*volatile host_mempcpy)(void*, const void*, std::size_t) = ::mempcpy;
    expected = as_address(host_mempcpy(pointer(0), pointer(1), n));
#else
    if (n > 0) {
      std::memcpy(pointer(0), pointer(1), n);
    }
    expected = kBase + run.offsets[0] + n;
#endif
  } else if (name == "memrchr") {
#if defined(__GLIBC__)
    const void* (*volatile host_memrchr)(const void*, int, std::size_t) = ::memrchr;
    expected = as_address(host_memrchr(pointer(0), c, n));
#else
    const auto wanted = static_cast<std::uint8_t>(c);
    expected = 0;
    for (std::size_t i = n; i > 0; --i) {
      if (base[run.offsets[0] + (i - 1)] == wanted) {
        expected = kBase + run.offsets[0] + (i - 1);
        break;
      }
    }
#endif
  } else if (name == "rawmemchr") {
#if defined(__GLIBC__)
    const void* (*volatile host_rawmemchr)(const void*, int) = ::rawmemchr;
    expected = as_address(host_rawmemchr(pointer(0), c));
#else
    const auto wanted = static_cast<std::uint8_t>(c);
    std::size_t i = 0;
    while (base[run.offsets[0] + i] != wanted) {
      ++i;
    }
    expected = kBase + run.offsets[0] + i;
#endif
  } else if (name == "strchrnul") {
#if defined(__GLIBC__)
    const char* (*volatile host_strchrnul)(const char*, int) = ::strchrnul;
    expected = as_address(host_strchrnul(pointer(0), c));
#else
    const auto wanted = static_cast<std::uint8_t>(c);
    std::size_t i = 0;
    while (base[run.offsets[0] + i] != wanted && base[run.offsets[0] + i] != 0) {
      ++i;
    }
    expected = kBase + run.offsets[0] + i;
#endif
  } else if (name == "memcpy") {
    expected = as_address(std::memcpy(pointer(0), pointer(1), n));
  } else if (name == "memmove") {
    expected = as_address(std::memmove(pointer(0), pointer(1), n));
  } else if (name == "memset") {
    expected = as_address(std::memset(pointer(0), c, n));
  } else if (name == "strcmp" || name == "strncmp" || name == "memcmp") {
    // A sign-only model: the host gives any int with the sign of the comparison, the model gives
    // exactly -1, 0 or 1 (as the int's 32 bits).
    const int result = name == "strcmp"    ? std::strcmp(pointer(0), pointer(1))
                       : name == "strncmp" ? std::strncmp(pointer(0), pointer(1), n)
                                           : std::memcmp(pointer(0), pointer(1), n);
    expected = result < 0 ? 0xffff'ffffU : result > 0 ? 1U : 0U;
    EXPECT_TRUE(model->sign_only) << name;
  } else {
    ADD_FAILURE() << "no host function for " << name;
  }
  EXPECT_EQ(modelled.value(), expected) << name;
  const std::vector<std::uint8_t>* after = memory.region(kBase);
  EXPECT_TRUE(after != nullptr && *after == host) << name << ": the memory differs afterwards";
  return true;
}

}  // namespace

TEST(LibcModels, AgreeWithTheHostCLibrary) {
  std::mt19937_64 rng(20261118);
  std::size_t compared = 0;
  for (const donkey::LibcModel& model : donkey::libc_models()) {
    const std::string name(model.name);
    std::size_t pointers = 0;
    for (const donkey::LibcArgument kind : model.arguments) {
      pointers += kind == donkey::LibcArgument::Pointer ? 1 : 0;
    }
    for (int round = 0; round < 400; ++round) {
      ModelInput run;
      run.bytes = random_bytes(rng, round % 4 != 3);
      for (std::size_t i = 0; i < pointers; ++i) {
        run.offsets.push_back(rng() % 128);
      }
      // Sizes stay inside the buffer. A searched-for character is ASCII on even rounds (often one
      // of the text's own); on odd rounds it may carry bits above the low byte or be past ASCII,
      // which C libraries treat differently, so the model must refuse it.
      run.value = round % 2 == 0   ? (run.bytes[rng() % 64] & 0x7fU)
                  : round % 5 == 1 ? (rng() & 0xffff'ffffU)
                                   : run.bytes[rng() % 64] | (rng() % 4) << 8;
      if (model.arguments.back() == donkey::LibcArgument::Size) {
        run.value = round % 7 == 0 ? 0 : rng() % 128;
      }
      if (name == "memset") {
        // memset(p, int, size): an int and a size; keep the size in the buffer.
        run.value = rng() % 128;
      }
      std::string why;
      const bool searches =
          name == "strchr" || name == "strrchr" || name == "strchrnul" || name == "rawmemchr" ||
          ((name == "memchr" || name == "memrchr") && (run.value & 0xffff'ffffU) > 0x7f);
      const bool outside_ascii = searches && (run.value & 0xffff'ffffU) > 0x7f;
      const auto ranges_overlap = [](std::size_t a, std::size_t na, std::size_t b, std::size_t nb) {
        if (na == 0 || nb == 0) {
          return false;
        }
        return a < b ? (b - a < na) : (a - b < nb);
      };
      bool overlapping = false;
      bool out_of_bounds = false;
      if (name == "memcpy" || name == "mempcpy") {
        overlapping = ranges_overlap(run.offsets[0], run.value, run.offsets[1], run.value);
      } else if (name == "rawmemchr" && !outside_ascii) {
        const std::uint8_t wanted = static_cast<std::uint8_t>(run.value & 0xffU);
        out_of_bounds = std::memchr(run.bytes.data() + run.offsets[0], wanted,
                                    kSize - run.offsets[0]) == nullptr;
      } else if (name == "strcpy" || name == "stpcpy") {
        const auto* src = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[1]);
        const std::size_t slen_nul = strnlen(src, kSize - run.offsets[1]) + 1;
        overlapping = ranges_overlap(run.offsets[0], slen_nul, run.offsets[1], slen_nul);
        out_of_bounds = run.offsets[0] + slen_nul > kSize;
      } else if (name == "strncpy" || name == "stpncpy") {
        const auto* src = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[1]);
        const std::size_t src_read =
            run.value == 0
                ? 0
                : std::min<std::size_t>(run.value, strnlen(src, kSize - run.offsets[1]) + 1);
        overlapping = ranges_overlap(run.offsets[0], run.value, run.offsets[1], src_read);
        out_of_bounds = run.offsets[0] + run.value > kSize;
      } else if (name == "strlcpy") {
        const auto* src = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[1]);
        const std::size_t src_len = strnlen(src, kSize - run.offsets[1]);
        if (run.value > 0) {
          const std::size_t copy_len = std::min<std::size_t>(src_len, run.value - 1);
          overlapping = ranges_overlap(run.offsets[0], copy_len + 1, run.offsets[1], src_len + 1);
          out_of_bounds = run.offsets[0] + copy_len + 1 > kSize;
        }
      } else if (name == "strlcat") {
        const auto* dst = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[0]);
        const auto* src = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[1]);
        const std::size_t dlen =
            strnlen(dst, std::min<std::size_t>(run.value, kSize - run.offsets[0]));
        const std::size_t src_len = strnlen(src, kSize - run.offsets[1]);
        if (dlen < run.value) {
          const std::size_t copy_len = std::min<std::size_t>(src_len, run.value - dlen - 1);
          overlapping =
              ranges_overlap(run.offsets[0], dlen + copy_len + 1, run.offsets[1], src_len + 1);
          out_of_bounds = run.offsets[0] + dlen + copy_len + 1 > kSize;
        }
      } else if (name == "strcat") {
        const auto* dst = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[0]);
        const auto* src = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[1]);
        const std::size_t dlen = strnlen(dst, kSize - run.offsets[0]);
        const std::size_t slen_nul = strnlen(src, kSize - run.offsets[1]) + 1;
        overlapping = ranges_overlap(run.offsets[0], dlen + slen_nul, run.offsets[1], slen_nul);
        out_of_bounds = run.offsets[0] + dlen + slen_nul > kSize;
      } else if (name == "strncat") {
        const auto* dst = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[0]);
        const auto* src = reinterpret_cast<const char*>(run.bytes.data() + run.offsets[1]);
        const std::size_t dlen = strnlen(dst, kSize - run.offsets[0]);
        const std::size_t src_len = strnlen(src, run.value);
        const std::size_t src_read =
            run.value == 0 ? 0 : (src_len < run.value ? src_len + 1 : run.value);
        overlapping = ranges_overlap(run.offsets[0], dlen + src_len + 1, run.offsets[1], src_read);
        out_of_bounds = run.offsets[0] + dlen + src_len + 1 > kSize;
      }
      const bool copy_overlap = name == "memcpy" || name == "mempcpy" || name == "strcpy" ||
                                name == "stpcpy" || name == "strncpy" || name == "stpncpy" ||
                                name == "strlcpy" || name == "strlcat" || name == "strcat" ||
                                name == "strncat";
      if (agree(name, run, why)) {
        ++compared;
        EXPECT_FALSE(copy_overlap && overlapping) << "an overlapping " << name << " was run";
        EXPECT_FALSE(out_of_bounds) << "an out-of-bounds " << name << " was run";
        EXPECT_FALSE(outside_ascii) << name << " searched for a character outside ASCII";
      } else {
        const bool expected_model_err =
            ((copy_overlap && overlapping) || outside_ascii) && why == "ir.eval_model";
        const bool expected_mem_err = out_of_bounds && why == "ir.eval_memory";
        EXPECT_TRUE(expected_model_err || expected_mem_err) << name << ": " << why;
      }
    }
  }
  EXPECT_GT(compared, 3000U);
}

// memchr, strchr, strrchr and memset take an int and use its low byte: a value with other bits
// set finds or writes the same byte the host does.
// memset stores the low byte of its int, as every C library does. memchr, strchr and strrchr search
// only for an ASCII character: past it, C libraries differ (Microsoft's strrchr does not find a
// character whose int has bits above the low byte; glibc's does), so the model refuses the call.
TEST(LibcModels, ASearchOutsideAsciiIsRefused) {
  ModelInput run;
  run.bytes.assign(kSize, 'a');
  run.bytes[10] = 'Q';
  run.bytes[200] = 0;
  run.offsets = {0};
  std::string why;
  run.value = 'Q';
  for (const char* name : {"strchr", "strrchr"}) {
    EXPECT_TRUE(agree(name, run, why)) << name << ": " << why;
  }
  for (const std::uint64_t value :
       {std::uint64_t{0x100} | 'Q', std::uint64_t{0x80}, std::uint64_t{0xffffffffU}}) {
    run.value = value;
    for (const char* name : {"strchr", "strrchr"}) {
      EXPECT_FALSE(agree(name, run, why)) << name << " of 0x" << std::hex << value;
      EXPECT_EQ(why, "ir.eval_model") << name;
    }
  }
  EXPECT_TRUE(agree("memset", ModelInput{run.bytes, {0}, 0x40}, why)) << why;
}

// strchr finds the terminator when asked for 0, and a string that runs past the mapped buffer is
// refused, not read on.
TEST(LibcModels, TheTerminatorIsPartOfTheStringAndUnmappedBytesAreRefused) {
  ModelInput run;
  run.bytes.assign(kSize, 'a');
  run.bytes[50] = 0;
  run.offsets = {0};
  run.value = 0;
  std::string why;
  EXPECT_TRUE(agree("strchr", run, why)) << why;
  EXPECT_TRUE(agree("strrchr", run, why)) << why;

  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(kBase, std::vector<std::uint8_t>(16, 'a')));
  std::size_t steps = 0;
  const std::uint64_t at = kBase;
  const auto result =
      donkey::run_libc_model(*donkey::find_libc_model("strlen"), {&at, 1}, memory, steps, 1000);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_memory");
  EXPECT_EQ(steps, 17U);  // 16 bytes read, the 17th refused
}

// A model that would run past the step budget stops with ir.eval_step_limit.
TEST(LibcModels, TheStepBudgetBoundsAModel) {
  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(kBase, std::vector<std::uint8_t>(4096, 'a')));
  std::size_t steps = 0;
  const std::uint64_t at = kBase;
  const auto result =
      donkey::run_libc_model(*donkey::find_libc_model("strlen"), {&at, 1}, memory, steps, 100);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_step_limit");
  EXPECT_EQ(steps, 100U);
}

// Functions whose result depends on the locale or the environment, or that allocate or print, have
// no model. memcmp, strcmp and strncmp have a sign-only model (their result is only a sign).
TEST(LibcModels, OnlyFullyDefinedFunctionsHaveModels) {
  for (const char* name : {"strcoll", "printf", "malloc"}) {
    EXPECT_EQ(donkey::find_libc_model(name), nullptr) << name;
  }
  std::size_t sign_only = 0;
  for (const donkey::LibcModel& model : donkey::libc_models()) {
    sign_only += model.sign_only ? 1 : 0;
    EXPECT_EQ(model.sign_only,
              model.name == "memcmp" || model.name == "strcmp" || model.name == "strncmp")
        << model.name;
  }
  EXPECT_EQ(sign_only, 3U);
  const auto all = donkey::libc_models();
  EXPECT_EQ(all.size(), 27U);
  for (std::size_t i = 1; i < all.size(); ++i) {
    EXPECT_LT(all[i - 1].name, all[i].name) << "models must be sorted by name";
  }
}

namespace {

/// `rax = <name>(<arguments>); return rax;` as one block.
donkey::IrFunction modelled_call(const std::string& name,
                                 std::vector<donkey::IrOperand> arguments) {
  donkey::IrFunction function;
  donkey::IrBlock block;
  block.address = 0x1000;
  donkey::IrStatement call;
  call.op = donkey::IrOp::Call;
  call.width = 8;
  call.source_address = 0x1000;
  call.a = donkey::IrOperand::constant_value(0x2000, 8);
  call.call_arguments = std::move(arguments);
  call.dest = donkey::IrOperand::register_ref("rax", 8);
  call.call_model = name;
  block.statements.push_back(call);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.width = 8;
  ret.source_address = 0x1005;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  block.statements.push_back(ret);
  function.blocks.push_back(block);
  return function;
}

}  // namespace

// The evaluator runs a modelled call on its own memory: rax = strlen(rdi) with rdi the first
// argument.
TEST(LibcModels, TheEvaluatorRunsAModelledCall) {
  const donkey::IrFunction function =
      modelled_call("strlen", {donkey::IrOperand::register_ref("rdi", 8)});
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  donkey::IrEvalMemory memory;
  std::vector<std::uint8_t> text(32, 'x');
  text[11] = 0;
  ASSERT_TRUE(memory.add_region(kBase, text));
  const std::uint64_t argument = kBase;
  const auto result = donkey::evaluate_ir(function, {&argument, 1}, memory);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 11U);
  EXPECT_GE(result.value().steps, 12U);  // the model's bytes count as steps
}

// A modelled call must name a function with a model and pass exactly its arguments.
TEST(LibcModels, TheVerifierRejectsAModelledCallWithoutItsModel) {
  const auto rdi = donkey::IrOperand::register_ref("rdi", 8);
  const auto rsi = donkey::IrOperand::register_ref("rsi", 8);
  EXPECT_TRUE(donkey::verify_ir(modelled_call("strspn", {rdi, rsi})).has_value());
  for (const donkey::IrFunction& bad :
       {modelled_call("strcoll", {rdi, rsi}), modelled_call("strlen", {rdi, rsi})}) {
    const auto verified = donkey::verify_ir(bad);
    ASSERT_FALSE(verified.has_value());
    EXPECT_EQ(verified.diagnostic().code, "ir.call_signature");
  }
}

// The three sign-only models give the sign of the first difference, comparing bytes as unsigned
// (0x80 and above are greater than ASCII), stop at a NUL for the string functions, and read
// nothing past the count.
TEST(LibcModels, TheComparisonModelsGiveTheSignOfTheFirstDifference) {
  const auto run = [](const char* name, const std::vector<std::uint8_t>& a,
                      const std::vector<std::uint8_t>& b, std::uint64_t n) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(kBase, a));
    EXPECT_TRUE(memory.add_region(kBase + 0x1000, b));
    const donkey::LibcModel* model = donkey::find_libc_model(name);
    if (model == nullptr) {
      ADD_FAILURE() << name << " has no model";
      return std::uint64_t{0};
    }
    std::vector<std::uint64_t> arguments{kBase, kBase + 0x1000};
    if (model->arguments.size() == 3) {
      arguments.push_back(n);
    }
    std::size_t steps = 0;
    const auto result = donkey::run_libc_model(*model, arguments, memory, steps, 1'000'000);
    EXPECT_TRUE(result.has_value());
    return result.value();
  };
  const std::vector<std::uint8_t> abc{'a', 'b', 'c', 0};
  const std::vector<std::uint8_t> abd{'a', 'b', 'd', 0};
  const std::vector<std::uint8_t> high{'a', 0x80, 'c', 0};
  EXPECT_EQ(run("strcmp", abc, abc, 0), 0U);
  EXPECT_EQ(run("strcmp", abc, abd, 0), 0xffff'ffffU);
  EXPECT_EQ(run("strcmp", abd, abc, 0), 1U);
  EXPECT_EQ(run("strcmp", abc, high, 0), 0xffff'ffffU) << "bytes compare as unsigned";
  EXPECT_EQ(run("strncmp", abc, abd, 2), 0U) << "nothing past the count is compared";
  EXPECT_EQ(run("strncmp", abc, abd, 3), 0xffff'ffffU);
  EXPECT_EQ(run("memcmp", abc, abd, 3), 0xffff'ffffU);
  // memcmp does not stop at a NUL; strcmp does.
  EXPECT_EQ(run("strcmp", {'a', 0, 'x', 0}, {'a', 0, 'y', 0}, 0), 0U);
  EXPECT_EQ(run("memcmp", {'a', 0, 'x', 0}, {'a', 0, 'y', 0}, 4), 0xffff'ffffU);
}

TEST(LibcModels, StrstrAndStrpbrkHandleEdgeCases) {
  const auto run_two = [](const char* name, const std::vector<std::uint8_t>& a,
                          const std::vector<std::uint8_t>& b, std::size_t max_steps = 1'000'000) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(kBase, a));
    EXPECT_TRUE(memory.add_region(kBase + 0x1000, b));
    const donkey::LibcModel* model = donkey::find_libc_model(name);
    EXPECT_NE(model, nullptr);
    const std::uint64_t args[2] = {kBase, kBase + 0x1000};
    std::size_t steps = 0;
    return donkey::run_libc_model(*model, args, memory, steps, max_steps);
  };

  const std::vector<std::uint8_t> hay{'a', 'b', 'a', 'b', 'a', 'b', 'a', 'b', 'c', 0};
  // Empty needle returns haystack start.
  auto res = run_two("strstr", hay, {0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), kBase);
  // Repeating prefix KMP case.
  res = run_two("strstr", hay, {'a', 'b', 'a', 'b', 'c', 0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), kBase + 4);
  // Start match and end match.
  res = run_two("strstr", hay, {'a', 'b', 'a', 0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), kBase);
  res = run_two("strstr", hay, {'c', 0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), kBase + 8);
  // No match.
  res = run_two("strstr", hay, {'a', 'b', 'd', 0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), 0U);
  // Unmapped memory (non-matching needle must scan past end of haystack) and step limit.
  res = run_two("strstr", {'a', 'b'}, {'z', 0});
  ASSERT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "ir.eval_memory");
  res = run_two("strstr", hay, {'c', 0}, 3);
  ASSERT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "ir.eval_step_limit");

  // strpbrk: empty accept, high-bit byte, match, no match.
  res = run_two("strpbrk", {'x', 'y', 0x80, 'z', 0}, {0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), 0U);
  res = run_two("strpbrk", {'x', 'y', 0x80, 'z', 0}, {0x80, 0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), kBase + 2);
  res = run_two("strpbrk", {'x', 'y', 'z', 0}, {'a', 'b', 0});
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value(), 0U);
}

TEST(LibcModels, StringCopyAndConcatModelsCheckOverlapPaddingAndReadOnlyMemory) {
  // strcpy basic copy and overlap refusal.
  {
    donkey::IrEvalMemory memory;
    std::vector<std::uint8_t> buf(32, 'Z');
    buf[0] = 'h';
    buf[1] = 'i';
    buf[2] = 0;
    ASSERT_TRUE(memory.add_region(kBase, buf));
    const donkey::LibcModel* model = donkey::find_libc_model("strcpy");
    ASSERT_NE(model, nullptr);
    std::size_t steps = 0;
    const std::uint64_t ok_args[2] = {kBase + 8, kBase};
    auto res = donkey::run_libc_model(*model, ok_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 8);
    const auto* after = memory.region(kBase);
    ASSERT_NE(after, nullptr);
    EXPECT_EQ((*after)[8], 'h');
    EXPECT_EQ((*after)[9], 'i');
    EXPECT_EQ((*after)[10], 0);
    EXPECT_EQ((*after)[11], 'Z');

    const std::uint64_t overlap_args[2] = {kBase + 1, kBase};
    res = donkey::run_libc_model(*model, overlap_args, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
  }

  // strncpy zero-padding, non-NUL-terminated truncation, n == 0, and overlap refusal.
  {
    donkey::IrEvalMemory memory;
    std::vector<std::uint8_t> buf(32, 'Z');
    buf[0] = 'a';
    buf[1] = 'b';
    buf[2] = 0;
    ASSERT_TRUE(memory.add_region(kBase, buf));
    const donkey::LibcModel* model = donkey::find_libc_model("strncpy");
    ASSERT_NE(model, nullptr);
    std::size_t steps = 0;

    const std::uint64_t pad_args[3] = {kBase + 8, kBase, 5};
    auto res = donkey::run_libc_model(*model, pad_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 8);
    const auto* after = memory.region(kBase);
    ASSERT_NE(after, nullptr);
    EXPECT_EQ((*after)[8], 'a');
    EXPECT_EQ((*after)[9], 'b');
    EXPECT_EQ((*after)[10], 0);
    EXPECT_EQ((*after)[11], 0);
    EXPECT_EQ((*after)[12], 0);
    EXPECT_EQ((*after)[13], 'Z');

    const std::uint64_t trunc_args[3] = {kBase + 16, kBase, 2};
    res = donkey::run_libc_model(*model, trunc_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    after = memory.region(kBase);
    EXPECT_EQ((*after)[16], 'a');
    EXPECT_EQ((*after)[17], 'b');
    EXPECT_EQ((*after)[18], 'Z');

    const std::uint64_t zero_args[3] = {kBase + 16, kBase, 0};
    res = donkey::run_libc_model(*model, zero_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());

    const std::uint64_t overlap_args[3] = {kBase + 1, kBase, 4};
    res = donkey::run_libc_model(*model, overlap_args, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
  }

  // strcat, strncat (no extra zero padding, n == 0), overlap refusal, and read-only dst.
  {
    donkey::IrEvalMemory memory;
    std::vector<std::uint8_t> dst(16, 'Q');
    dst[0] = 'h';
    dst[1] = 'i';
    dst[2] = 0;
    const std::vector<std::uint8_t> src{'!', '?', 'x', 0};
    ASSERT_TRUE(memory.add_region(kBase, dst));
    ASSERT_TRUE(memory.add_region(kBase + 0x1000, src));
    std::size_t steps = 0;

    const std::uint64_t cat_args[2] = {kBase, kBase + 0x1000};
    auto res =
        donkey::run_libc_model(*donkey::find_libc_model("strcat"), cat_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase);
    const auto* after = memory.region(kBase);
    EXPECT_EQ(std::string(reinterpret_cast<const char*>(after->data())), "hi!?x");
    EXPECT_EQ((*after)[6], 'Q');

    const std::uint64_t ncat_args[3] = {kBase, kBase + 0x1000, 2};
    res =
        donkey::run_libc_model(*donkey::find_libc_model("strncat"), ncat_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    after = memory.region(kBase);
    EXPECT_EQ(std::string(reinterpret_cast<const char*>(after->data())), "hi!?x!?");
    EXPECT_EQ((*after)[8], 'Q');

    const std::uint64_t ncat_zero[3] = {kBase, kBase + 0x1000, 0};
    res =
        donkey::run_libc_model(*donkey::find_libc_model("strncat"), ncat_zero, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    after = memory.region(kBase);
    EXPECT_EQ(std::string(reinterpret_cast<const char*>(after->data())), "hi!?x!?");

    // Overlapping strcat and strncat refused.
    const std::uint64_t self_cat[2] = {kBase, kBase};
    res = donkey::run_libc_model(*donkey::find_libc_model("strcat"), self_cat, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
    const std::uint64_t self_ncat[3] = {kBase, kBase, 3};
    res =
        donkey::run_libc_model(*donkey::find_libc_model("strncat"), self_ncat, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");

    // Read-only destination refused with ir.eval_memory.
    donkey::IrEvalMemory ro_mem;
    ASSERT_TRUE(ro_mem.add_region(kBase, dst, /*writable=*/false));
    ASSERT_TRUE(ro_mem.add_region(kBase + 0x1000, src));
    res = donkey::run_libc_model(*donkey::find_libc_model("strcpy"), cat_args, ro_mem, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_memory");
  }
}

TEST(LibcModels, TheEvaluatorRunsStrstrAndStrcpyModels) {
  {
    const donkey::IrFunction fn = modelled_call(
        "strstr",
        {donkey::IrOperand::register_ref("rdi", 8), donkey::IrOperand::register_ref("rsi", 8)});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value());
    donkey::IrEvalMemory memory;
    ASSERT_TRUE(memory.add_region(kBase, std::vector<std::uint8_t>{'h', 'e', 'l', 'l', 'o', 0}));
    ASSERT_TRUE(memory.add_region(kBase + 0x1000, std::vector<std::uint8_t>{'l', 'l', 'o', 0}));
    const std::uint64_t args[2] = {kBase, kBase + 0x1000};
    const auto res = donkey::evaluate_ir(fn, args, memory);
    ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
    EXPECT_EQ(res.value().return_value, kBase + 2);
  }
  {
    const donkey::IrFunction fn = modelled_call(
        "strcpy",
        {donkey::IrOperand::register_ref("rdi", 8), donkey::IrOperand::register_ref("rsi", 8)});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value());
    donkey::IrEvalMemory memory;
    ASSERT_TRUE(memory.add_region(kBase, std::vector<std::uint8_t>(16, 0)));
    ASSERT_TRUE(memory.add_region(kBase + 0x1000, std::vector<std::uint8_t>{'o', 'k', 0}));
    const std::uint64_t args[2] = {kBase, kBase + 0x1000};
    const auto res = donkey::evaluate_ir(fn, args, memory);
    ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
    EXPECT_EQ(res.value().return_value, kBase);
    const auto* dst = memory.region(kBase);
    ASSERT_NE(dst, nullptr);
    EXPECT_EQ((*dst)[0], 'o');
    EXPECT_EQ((*dst)[1], 'k');
    EXPECT_EQ((*dst)[2], 0);
  }
}

TEST(LibcModels, PosixGnuAndBsdModelsCoverEdgeCasesAndRefusals) {
  // mempcpy: normal copy returns dst+n, n==0 returns dst, overlap refused.
  {
    donkey::IrEvalMemory memory;
    ASSERT_TRUE(memory.add_region(
        kBase, std::vector<std::uint8_t>{'a', 'b', 'c', 'd', 0, 0, 0, 0, 'Z', 'Z', 'Z', 'Z', 'Z'}));
    std::size_t steps = 0;
    const auto* model = donkey::find_libc_model("mempcpy");
    ASSERT_NE(model, nullptr);
    const std::uint64_t args[3] = {kBase + 8, kBase, 4};
    auto res = donkey::run_libc_model(*model, args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 12);
    const auto* after = memory.region(kBase);
    EXPECT_EQ((*after)[8], 'a');
    EXPECT_EQ((*after)[11], 'd');
    EXPECT_EQ((*after)[12], 'Z');
    const std::uint64_t zero_args[3] = {kBase + 8, kBase, 0};
    res = donkey::run_libc_model(*model, zero_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 8);
    const std::uint64_t overlap_args[3] = {kBase + 1, kBase, 4};
    res = donkey::run_libc_model(*model, overlap_args, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
  }

  // memrchr: finds last occurrence, returns 0 for n==0 or absent, refuses non-ASCII.
  {
    donkey::IrEvalMemory memory;
    ASSERT_TRUE(memory.add_region(kBase, std::vector<std::uint8_t>{'a', 'b', 'a', 'c', 0}));
    std::size_t steps = 0;
    const auto* model = donkey::find_libc_model("memrchr");
    ASSERT_NE(model, nullptr);
    const std::uint64_t hit[3] = {kBase, 'a', 4};
    auto res = donkey::run_libc_model(*model, hit, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 2);
    const std::uint64_t empty[3] = {kBase, 'a', 0};
    res = donkey::run_libc_model(*model, empty, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), 0U);
    const std::uint64_t miss[3] = {kBase, 'z', 4};
    res = donkey::run_libc_model(*model, miss, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), 0U);
    const std::uint64_t non_ascii[3] = {kBase, 0x80, 4};
    res = donkey::run_libc_model(*model, non_ascii, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
  }

  // rawmemchr and strchrnul: match, terminator behavior, non-ASCII, unmapped, step limit.
  {
    donkey::IrEvalMemory memory;
    ASSERT_TRUE(memory.add_region(kBase, std::vector<std::uint8_t>{'a', 'b', 0, 'c'}));
    std::size_t steps = 0;
    const auto* raw_model = donkey::find_libc_model("rawmemchr");
    const auto* nul_model = donkey::find_libc_model("strchrnul");
    ASSERT_NE(raw_model, nullptr);
    ASSERT_NE(nul_model, nullptr);

    const std::uint64_t raw_past_nul[2] = {kBase, 'c'};
    auto res = donkey::run_libc_model(*raw_model, raw_past_nul, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 3);
    const std::uint64_t raw_miss[2] = {kBase, 'z'};
    res = donkey::run_libc_model(*raw_model, raw_miss, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_memory");
    const std::uint64_t raw_non_ascii[2] = {kBase, 0x100 | 'a'};
    res = donkey::run_libc_model(*raw_model, raw_non_ascii, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");

    const std::uint64_t nul_hit[2] = {kBase, 'b'};
    res = donkey::run_libc_model(*nul_model, nul_hit, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 1);
    const std::uint64_t nul_miss[2] = {kBase, 'c'};
    res = donkey::run_libc_model(*nul_model, nul_miss, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 2);
    const std::uint64_t nul_non_ascii[2] = {kBase, 0x80};
    res = donkey::run_libc_model(*nul_model, nul_non_ascii, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");

    std::size_t tight_steps = 0;
    res = donkey::run_libc_model(*raw_model, raw_past_nul, memory, tight_steps, 2);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_step_limit");
  }

  // stpcpy and stpncpy: return pointers, zero padding, n==0, truncation, overlap refusal.
  {
    donkey::IrEvalMemory memory;
    std::vector<std::uint8_t> buf(24, 'Q');
    buf[0] = 'h';
    buf[1] = 'i';
    buf[2] = 0;
    ASSERT_TRUE(memory.add_region(kBase, buf));
    std::size_t steps = 0;

    const std::uint64_t cpy_args[2] = {kBase + 8, kBase};
    auto res =
        donkey::run_libc_model(*donkey::find_libc_model("stpcpy"), cpy_args, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 10);
    const auto* after = memory.region(kBase);
    EXPECT_EQ((*after)[8], 'h');
    EXPECT_EQ((*after)[9], 'i');
    EXPECT_EQ((*after)[10], 0);
    EXPECT_EQ((*after)[11], 'Q');

    const std::uint64_t ncpy_pad[3] = {kBase + 12, kBase, 5};
    res =
        donkey::run_libc_model(*donkey::find_libc_model("stpncpy"), ncpy_pad, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 14);
    after = memory.region(kBase);
    EXPECT_EQ((*after)[12], 'h');
    EXPECT_EQ((*after)[13], 'i');
    EXPECT_EQ((*after)[14], 0);
    EXPECT_EQ((*after)[15], 0);
    EXPECT_EQ((*after)[16], 0);
    EXPECT_EQ((*after)[17], 'Q');

    const std::uint64_t ncpy_trunc[3] = {kBase + 18, kBase, 1};
    res = donkey::run_libc_model(*donkey::find_libc_model("stpncpy"), ncpy_trunc, memory, steps,
                                 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), kBase + 19);

    const std::uint64_t overlap_args[2] = {kBase + 1, kBase};
    res = donkey::run_libc_model(*donkey::find_libc_model("stpcpy"), overlap_args, memory, steps,
                                 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
  }

  // strlcpy and strlcat: truncation, size==0, dlen==size no-write, overlap refusal, read-only.
  {
    donkey::IrEvalMemory memory;
    std::vector<std::uint8_t> dst(16, 'Q');
    dst[0] = 'h';
    dst[1] = 'i';
    dst[2] = 0;
    const std::vector<std::uint8_t> src{'a', 'b', 'c', 'd', 0};
    ASSERT_TRUE(memory.add_region(kBase, dst));
    ASSERT_TRUE(memory.add_region(kBase + 0x1000, src));
    std::size_t steps = 0;

    // strlcpy size==0 writes nothing and returns strlen(src).
    const std::uint64_t lcpy_zero[3] = {kBase, kBase + 0x1000, 0};
    auto res =
        donkey::run_libc_model(*donkey::find_libc_model("strlcpy"), lcpy_zero, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), 4U);
    EXPECT_EQ((*memory.region(kBase))[0], 'h');

    // strlcpy truncates to size-1 and NUL-terminates.
    const std::uint64_t lcpy_trunc[3] = {kBase + 8, kBase + 0x1000, 3};
    res = donkey::run_libc_model(*donkey::find_libc_model("strlcpy"), lcpy_trunc, memory, steps,
                                 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), 4U);
    EXPECT_EQ((*memory.region(kBase))[8], 'a');
    EXPECT_EQ((*memory.region(kBase))[9], 'b');
    EXPECT_EQ((*memory.region(kBase))[10], 0);
    EXPECT_EQ((*memory.region(kBase))[11], 'Q');

    // strlcat when dlen == size writes nothing and returns size + strlen(src).
    const std::uint64_t lcat_full[3] = {kBase, kBase + 0x1000, 2};
    res =
        donkey::run_libc_model(*donkey::find_libc_model("strlcat"), lcat_full, memory, steps, 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), 6U);
    EXPECT_EQ((*memory.region(kBase))[0], 'h');
    EXPECT_EQ((*memory.region(kBase))[2], 0);

    // strlcat appends truncated bytes with NUL terminator.
    const std::uint64_t lcat_trunc[3] = {kBase, kBase + 0x1000, 5};
    res = donkey::run_libc_model(*donkey::find_libc_model("strlcat"), lcat_trunc, memory, steps,
                                 1000);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res.value(), 6U);
    EXPECT_EQ(std::string(reinterpret_cast<const char*>(memory.region(kBase)->data())), "hiab");
    EXPECT_EQ((*memory.region(kBase))[5], 'Q');

    // Overlapping strlcpy and strlcat refused.
    const std::uint64_t lcpy_ov[3] = {kBase, kBase, 4};
    res = donkey::run_libc_model(*donkey::find_libc_model("strlcpy"), lcpy_ov, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
    const std::uint64_t lcat_ov[3] = {kBase, kBase, 8};
    res = donkey::run_libc_model(*donkey::find_libc_model("strlcat"), lcat_ov, memory, steps, 1000);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "ir.eval_model");
  }
}
