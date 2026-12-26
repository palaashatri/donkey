#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "donkey/binary/demangle.h"

namespace {

// Names the demangler is not expected to read yet: the recorded unsupported residual,
// mirroring tests/fixtures/swift/PROVENANCE.md. It is empty today (every corpus pair
// matches its recorded example); a name added here must be recorded there with the reason.
const std::set<std::string> kUnsupportedResidual;

void expect_demangled(const char* mangled, const char* expected) {
  const auto actual = donkey::demangle_swift(mangled);
  ASSERT_TRUE(actual.has_value()) << mangled << " -> " << actual.diagnostic().code << ": "
                                  << actual.diagnostic().message;
  EXPECT_EQ(actual.value(), expected) << mangled;
}

void expect_refused(const char* mangled, const char* code) {
  const auto actual = donkey::demangle_swift(mangled);
  ASSERT_FALSE(actual.has_value()) << mangled;
  EXPECT_EQ(actual.diagnostic().code, code) << mangled;
}

}  // namespace

// The recorded corpus: 18 pairs transcribed from swiftlang/swift's manglings.txt and 32
// constructed from the Mangling document grammar (tests/fixtures/swift/PROVENANCE.md).
// No pair was verified against a local `swift demangle` run: the generating host has no
// Swift toolchain, and the corpus header and PROVENANCE.md say so.
TEST(SwiftDemangle, PairsMatchDocumentedExamples) {
  const std::string path = std::string(DONKEY_FIXTURE_DIR) + "/swift/swift-pairs.txt";
  std::ifstream file(path);
  EXPECT_TRUE(file.good()) << path;
  std::size_t checked = 0;
  std::size_t matched = 0;
  std::set<std::string> unsupported;
  std::vector<std::string> failures;
  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    const std::size_t tab = line.find('\t');
    EXPECT_NE(tab, std::string::npos) << "a corpus line has no tab: " << line;
    if (tab == std::string::npos) {
      continue;
    }
    const std::string mangled = line.substr(0, tab);
    const std::string expected = line.substr(tab + 1);
    ++checked;
    const auto actual = donkey::demangle_swift(mangled);
    if (!actual) {
      if (actual.diagnostic().code == "demangle.unsupported") {
        unsupported.insert(mangled);
        std::printf("unsupported: %s (%s)\n", mangled.c_str(), actual.diagnostic().message.c_str());
      } else {
        failures.push_back(mangled + " -> error " + actual.diagnostic().code + ": " +
                           actual.diagnostic().message + " (want " + expected + ")");
      }
    } else if (actual.value() != expected) {
      failures.push_back(mangled + " -> " + actual.value() + " (want " + expected + ")");
    } else {
      ++matched;
    }
  }
  std::printf("swift corpus: %zu names, %zu match, %zu unsupported\n", checked, matched,
              unsupported.size());
  EXPECT_GE(checked, 40U);
  EXPECT_EQ(matched, checked);
  EXPECT_EQ(unsupported, kUnsupportedResidual)
      << "the unsupported set changed; update PROVENANCE.md and kUnsupportedResidual together";
  for (std::size_t i = 0; i < failures.size() && i < 25; ++i) {
    ADD_FAILURE() << failures[i];
  }
  EXPECT_EQ(failures.size(), 0U) << "of " << checked << " names";
}

TEST(SwiftDemangle, MachOPrefixUnderscoreIsStripped) {
  expect_demangled("_$sSi", "Swift.Int");
  expect_demangled("_$s4main3fooyySiF", "main.foo(Swift.Int) -> ()");
  EXPECT_TRUE(donkey::is_swift_name("_$sSi"));
  EXPECT_TRUE(donkey::is_swift_name("$sSi"));
  EXPECT_TRUE(donkey::is_swift_name("$SSi"));
  EXPECT_TRUE(donkey::is_swift_name("_$SSi"));
}

TEST(SwiftDemangle, OldManglingIsUnsupported) {
  // The pre-4.2 `_T` mangling is rejected by decision and stays raw at every surface.
  expect_refused("_TtSi", "demangle.unsupported");
  expect_refused("_T08mangling14varargsVsArrayySaySiG3arr_SS1ntF", "demangle.unsupported");
  EXPECT_FALSE(donkey::is_swift_name("_TtSi"));
  EXPECT_FALSE(donkey::is_swift_name("_T0s4main3fooyySiF"));
}

TEST(SwiftDemangle, SwiftNamesAreNotOtherSchemes) {
  // Dispatch order is Rust, then Itanium, then MSVC, then Swift; the prefixes are disjoint,
  // so no Swift name may be claimed by (or fall through to) another demangler.
  EXPECT_TRUE(donkey::is_swift_name("$s4main3fooyySiF"));
  EXPECT_FALSE(donkey::is_itanium_name("$s4main3fooyySiF"));
  EXPECT_FALSE(donkey::is_rust_name("$s4main3fooyySiF"));
  EXPECT_FALSE(donkey::is_msvc_name("$s4main3fooyySiF"));
  EXPECT_FALSE(donkey::is_swift_name("_ZN6sample5plain17hf028b35a1e68d3f7E"));
  EXPECT_FALSE(donkey::is_swift_name("_RNvC3foo3bar"));
  EXPECT_FALSE(donkey::is_swift_name("?foo@@YAXH@Z"));
  EXPECT_FALSE(donkey::is_swift_name("main"));
  EXPECT_FALSE(donkey::is_swift_name("$xSi"));
  EXPECT_FALSE(donkey::is_swift_name(""));
  const auto plain = donkey::demangle_swift("main");
  ASSERT_FALSE(plain);
  EXPECT_EQ(plain.diagnostic().code, "demangle.not_mangled");
  const auto itanium = donkey::demangle_swift("_ZN3foo3barEv");
  ASSERT_FALSE(itanium);
  EXPECT_EQ(itanium.diagnostic().code, "demangle.not_mangled");
}

TEST(SwiftDemangle, DocumentedFourTwoFormsDemangle) {
  // Verbatim $S (Swift 4.2) examples from swiftlang/swift's manglings.txt, with the Mach-O
  // underscore: labelled parameters, an Array parameter and a variadic parameter.
  expect_demangled("_$S8mangling14varargsVsArray3arr1nySaySiG_SStF",
                   "mangling.varargsVsArray(arr: [Swift.Int], n: Swift.String) -> ()");
  expect_demangled("_$S8mangling14varargsVsArray3arr1nySaySiGd_SStF",
                   "mangling.varargsVsArray(arr: [Swift.Int]..., n: Swift.String) -> ()");
}

TEST(SwiftDemangle, MalformedNamesAreRefused) {
  for (const char* name : {"$s", "$s4main3fo", "$s4main41fooSivp", "$sAB", "$sSayG", "$st",
                           "$s4main3foo", "$sS1", "$s4main99fooSivp"}) {
    expect_refused(name, "demangle.syntax");
  }
  // Word substitutions (`0` identifiers) and closure entities (`fU`) are outside the
  // implemented grammar, so they are unsupported rather than syntax errors.
  expect_refused("$s03fooSivp", "demangle.unsupported");
  expect_refused("$s4main3fooyySiFyyXEfU_", "demangle.unsupported");
}

TEST(SwiftDemangle, LimitsAreEnforced) {
  donkey::DemangleOptions tight;
  tight.max_input_bytes = 4;
  const auto too_long = donkey::demangle_swift("$s4main3fooyySiF", tight);
  ASSERT_FALSE(too_long);
  EXPECT_EQ(too_long.diagnostic().code, "demangle.too_long");

  donkey::DemangleOptions small_output;
  small_output.max_output_bytes = 4;
  const auto too_large = donkey::demangle_swift("$sSi", small_output);
  ASSERT_FALSE(too_large);
  EXPECT_EQ(too_large.diagnostic().code, "demangle.too_large");

  donkey::DemangleOptions shallow;
  shallow.max_depth = 2;
  const auto too_deep = donkey::demangle_swift("$sSiSgSgSg", shallow);
  ASSERT_FALSE(too_deep);
  EXPECT_EQ(too_deep.diagnostic().code, "demangle.too_deep");
}

TEST(SwiftDemangle, DemanglesDestructorsAndPropertyAccessors) {
  expect_demangled("$s4Test3FooCfd", "Test.Foo.deinit");
  expect_demangled("$s4Test3FooCfD", "Test.Foo.__deallocating_deinit");
  expect_demangled("_$s4Test3FooCfd", "Test.Foo.deinit");
  expect_demangled("$s4main3fooSivM", "main.foo.modify : Swift.Int");
  expect_demangled("$s4main3fooSivr", "main.foo.read : Swift.Int");
  expect_demangled("$s4main3fooSivW", "main.foo.willset : Swift.Int");
  expect_demangled("$s4main3fooSivD", "main.foo.didset : Swift.Int");
  expect_demangled("$s4Test3FooVyySiciM", "Test.Foo.subscript.modify : (Swift.Int) -> ()");
  expect_demangled("$s4Test3FooVyySicir", "Test.Foo.subscript.read : (Swift.Int) -> ()");
  expect_refused("$s4Test3FooVyySiciW", "demangle.unsupported");
  expect_refused("$s4Test3FooVyySiciD", "demangle.unsupported");
  expect_refused("$sfd", "demangle.syntax");
}
