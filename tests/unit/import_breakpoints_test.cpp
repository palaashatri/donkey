#include "donkey/debug/import_breakpoints.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"

namespace {

struct Analyzed {
  donkey::LoadedBinary binary;
  donkey::AnalysisResult analysis;
};

Analyzed analyze_fixture(const std::string& name) {
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/stubs/" + name);
  EXPECT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  Analyzed out{std::move(loaded.value()), {}};
  auto analyzed = donkey::analyze(out.binary.image, out.binary.data);
  EXPECT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  out.analysis = std::move(analyzed.value());
  return out;
}

}  // namespace

TEST(ImportBreakpoints, ResolvesElfPltStubsAndListsBreakableImports) {
  const Analyzed fx = analyze_fixture("stubs_x86_64");

  const auto puts_res =
      donkey::debug::resolve_executable_import_addresses(fx.binary.image, fx.analysis, "puts");
  ASSERT_TRUE(puts_res.has_value()) << puts_res.diagnostic().message;
  ASSERT_EQ(puts_res.value().size(), 1u);
  EXPECT_EQ(puts_res.value()[0], 0x1070u);

  const auto puts_plt =
      donkey::debug::resolve_executable_import_addresses(fx.binary.image, fx.analysis, "puts@plt");
  ASSERT_TRUE(puts_plt.has_value());
  EXPECT_EQ(puts_plt.value(), puts_res.value());

  const auto abort_res =
      donkey::debug::resolve_executable_import_addresses(fx.binary.image, fx.analysis, "abort");
  ASSERT_TRUE(abort_res.has_value());
  ASSERT_EQ(abort_res.value().size(), 1u);
  EXPECT_EQ(abort_res.value()[0], 0x1060u);

  const auto listed = donkey::debug::list_breakable_imports(fx.binary.image, fx.analysis);
  EXPECT_GE(listed.size(), 2u);
  EXPECT_TRUE(std::any_of(listed.begin(), listed.end(), [](const auto& m) {
    return m.import_name == "puts" && m.address == 0x1070u && m.executable;
  }));
}

TEST(ImportBreakpoints, RefusesNonExecutableGotOnlySlotInNoPltBinary) {
  const Analyzed fx = analyze_fixture("stubs_noplt_x86_64");

  const auto all = donkey::debug::resolve_import_breakpoints(fx.binary.image, fx.analysis, "puts");
  ASSERT_TRUE(all.has_value()) << all.diagnostic().message;
  ASSERT_FALSE(all.value().empty());
  EXPECT_TRUE(std::none_of(all.value().begin(), all.value().end(),
                           [](const auto& m) { return m.executable; }));

  const auto exec =
      donkey::debug::resolve_executable_import_addresses(fx.binary.image, fx.analysis, "puts");
  ASSERT_FALSE(exec.has_value());
  EXPECT_EQ(exec.diagnostic().code, "debug.import_not_executable");
}

TEST(ImportBreakpoints, ResolvesPeThunksAndFiltersLibraryCaseInsensitively) {
  const Analyzed fx = analyze_fixture("stubs_x86_64.exe");

  const auto puts_res =
      donkey::debug::resolve_executable_import_addresses(fx.binary.image, fx.analysis, "puts");
  ASSERT_TRUE(puts_res.has_value()) << puts_res.diagnostic().message;
  EXPECT_FALSE(puts_res.value().empty());

  const auto bad_lib =
      donkey::debug::resolve_import_breakpoints(fx.binary.image, fx.analysis, "advapi32!puts");
  ASSERT_FALSE(bad_lib.has_value());
  EXPECT_EQ(bad_lib.diagnostic().code, "debug.import_not_found");

  // Look up an actual imported KERNEL32 symbol in this fixture so we test library matching without
  // guessing which symbol the linker imported.
  std::string k32_sym;
  for (const donkey::Symbol& sym : fx.binary.image.symbols) {
    if (sym.imported && !sym.name.empty() &&
        (sym.module == "KERNEL32.dll" || sym.module == "kernel32.dll")) {
      k32_sym = sym.name;
      break;
    }
  }
  if (!k32_sym.empty()) {
    const auto matched_short = donkey::debug::resolve_import_breakpoints(
        fx.binary.image, fx.analysis, "kernel32!" + k32_sym);
    ASSERT_TRUE(matched_short.has_value()) << matched_short.diagnostic().message;
    const auto matched_dll = donkey::debug::resolve_import_breakpoints(fx.binary.image, fx.analysis,
                                                                       "KERNEL32.dll!" + k32_sym);
    ASSERT_TRUE(matched_dll.has_value()) << matched_dll.diagnostic().message;
    EXPECT_EQ(matched_short.value().size(), matched_dll.value().size());
  }
}

TEST(ImportBreakpoints, APeImportSlotInAnExecutableSectionTakesNoBreakpoint) {
  Analyzed fx = analyze_fixture("stubs_x86_64.exe");
  for (auto& section : fx.binary.image.sections) {
    section.executable = true;
  }
  // Remove recognized thunk functions so the fallback symbol/slot paths are exercised directly.
  fx.analysis.functions.clear();
  const auto matches =
      donkey::debug::resolve_import_breakpoints(fx.binary.image, fx.analysis, "puts");
  ASSERT_TRUE(matches.has_value()) << matches.diagnostic().message;
  ASSERT_FALSE(matches.value().empty());
  for (const auto& match : matches.value()) {
    EXPECT_FALSE(match.executable);
  }
  const auto exec_addrs =
      donkey::debug::resolve_executable_import_addresses(fx.binary.image, fx.analysis, "puts");
  ASSERT_FALSE(exec_addrs.has_value());
  EXPECT_EQ(exec_addrs.diagnostic().code, "debug.import_not_executable");
}

TEST(ImportBreakpoints, RejectsInvalidQueries) {
  const Analyzed fx = analyze_fixture("stubs_x86_64");
  for (const char* q : {"", "   ", "libc.so.6!", "@plt", "libc.so.6!@got"}) {
    const auto res =
        donkey::debug::resolve_executable_import_addresses(fx.binary.image, fx.analysis, q);
    ASSERT_FALSE(res.has_value()) << q;
    EXPECT_EQ(res.diagnostic().code, "debug.invalid_import") << q;
  }
}
