#include "donkey/ir/emu_stubs.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace donkey {
namespace {

IrImportHookContext make_ctx(IrEvalMemory& mem, std::string name, std::vector<IrRegisterValue> regs,
                             std::vector<std::uint64_t> args = {}) {
  IrImportHookContext ctx(mem);
  ctx.name = std::move(name);
  ctx.imported = true;
  ctx.max_steps = 1'000'000;
  ctx.registers = std::move(regs);
  ctx.arguments = std::move(args);
  ctx.allocate = [&mem](std::size_t sz, std::size_t align) { return mem.allocate_heap(sz, align); };
  return ctx;
}

TEST(EmuStubs, AllocCopyDupAndCompareRoundTrip) {
  IrEvalMemory mem;
  constexpr std::uint64_t kDataBase = 0x10000;
  std::vector<std::uint8_t> data = {'h', 'e', 'l', 'l', 'o', 0};
  ASSERT_TRUE(mem.add_region(kDataBase, data, false));
  std::uint64_t heap_base = 0;
  ASSERT_TRUE(mem.add_heap_region(4096, heap_base));

  const auto hook = make_standard_import_stubs(IrCallingConvention::SysV64);

  auto m = hook(make_ctx(mem, "malloc@plt", {{"rdi", 16, 8}}));
  ASSERT_TRUE(m.has_value());
  ASSERT_NE(m->return_value, 0u);
  const std::uint64_t buf = m->return_value;

  auto cp = hook(make_ctx(mem, "strcpy", {{"rdi", buf, 8}, {"rsi", kDataBase, 8}}));
  ASSERT_TRUE(cp.has_value());
  EXPECT_EQ(cp->return_value, buf);

  auto dup = hook(make_ctx(mem, "strdup", {{"rdi", buf, 8}}));
  ASSERT_TRUE(dup.has_value());
  ASSERT_NE(dup->return_value, 0u);
  EXPECT_NE(dup->return_value, buf);

  auto eq = hook(make_ctx(mem, "strcmp", {{"rdi", buf, 8}, {"rsi", dup->return_value, 8}}));
  ASSERT_TRUE(eq.has_value());
  EXPECT_EQ(eq->return_value, 0u);

  auto fr = hook(make_ctx(mem, "free", {{"rdi", buf, 8}}));
  ASSERT_TRUE(fr.has_value());
  EXPECT_EQ(fr->return_value, 0u);

  // Oversized calloc overflow returns 0 without exhausting heap.
  auto ov = hook(make_ctx(mem, "calloc", {{"rdi", UINT64_MAX, 8}, {"rsi", 4, 8}}));
  ASSERT_TRUE(ov.has_value());
  EXPECT_EQ(ov->return_value, 0u);
  EXPECT_FALSE(mem.heap_exhausted());
}

TEST(EmuStubs, Win64ArgsSyntheticOsAndHonestRefusals) {
  IrEvalMemory mem;
  // Map a placeholder region so the stub heap starts above address 0.
  ASSERT_TRUE(mem.add_region(0x10000, {0}, false));
  std::uint64_t heap_base = 0;
  ASSERT_TRUE(mem.add_heap_region(1024, heap_base));
  ASSERT_NE(heap_base, 0u);

  EmuStubOptions opts;
  opts.synthetic_pid = 4242;
  const auto hook = make_standard_import_stubs(IrCallingConvention::Win64, opts);

  auto m = hook(make_ctx(mem, "__imp_malloc", {{"rcx", 32, 8}}));
  ASSERT_TRUE(m.has_value());
  EXPECT_NE(m->return_value, 0u);

  auto pid = hook(make_ctx(mem, "GetCurrentProcessId", {}));
  ASSERT_TRUE(pid.has_value());
  EXPECT_EQ(pid->return_value, 4242u);

  auto env = hook(make_ctx(mem, "getenv", {{"rcx", 0xdeadbeef, 8}}));
  ASSERT_TRUE(env.has_value());
  EXPECT_EQ(env->return_value, 0u);

  // Unmapped memory and unknown imports honestly decline.
  EXPECT_FALSE(hook(make_ctx(mem, "strcmp", {{"rcx", 0x5000, 8}, {"rdx", 0x6000, 8}})).has_value());
  EXPECT_FALSE(hook(make_ctx(mem, "unknown_api", {})).has_value());
}

TEST(EmuStubs, DeclinesLocalFunctionsAndChangesNothingWhenItCannotFinish) {
  IrEvalMemory mem;
  constexpr std::uint64_t kSource = 0x10000;
  constexpr std::uint64_t kSmall = 0x20000;
  ASSERT_TRUE(mem.add_region(kSource, {'a', 'b', 'c', 0}, false));
  ASSERT_TRUE(mem.add_region(kSmall, {9, 9}, true));
  std::uint64_t heap_base = 0;
  ASSERT_TRUE(mem.add_heap_region(64, heap_base));
  const auto hook = make_standard_import_stubs(IrCallingConvention::SysV64);

  // A function of the image that only shares an import's name is not the import.
  auto local = make_ctx(mem, "malloc", {{"rdi", 8, 8}});
  local.imported = false;
  EXPECT_FALSE(hook(local).has_value());

  // Four bytes do not fit two: neither byte changes.
  EXPECT_FALSE(
      hook(make_ctx(mem, "strcpy", {{"rdi", kSmall, 8}, {"rsi", kSource, 8}})).has_value());
  EXPECT_FALSE(
      hook(make_ctx(mem, "strncpy", {{"rdi", kSmall, 8}, {"rsi", kSource, 8}, {"rdx", 4, 8}}))
          .has_value());
  std::uint64_t value = 0;
  ASSERT_TRUE(mem.read(kSmall, 2, value));
  EXPECT_EQ(value, 0x0909u);

  // Past the step budget: charged, and nothing allocated.
  auto tight = make_ctx(mem, "calloc", {{"rdi", 16, 8}, {"rsi", 1, 8}});
  tight.max_steps = 16;
  const auto refused = hook(tight);
  ASSERT_TRUE(refused.has_value());
  EXPECT_GT(refused->steps_used, tight.max_steps);
  EXPECT_EQ(mem.heap_used(), 0u);
}

}  // namespace
}  // namespace donkey
