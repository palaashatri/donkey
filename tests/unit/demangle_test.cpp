#include <gtest/gtest.h>

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/demangle.h"

namespace {

std::string corpus_path() {
  return std::string(DONKEY_FIXTURE_DIR) + "/cpp/itanium-pairs.txt";
}

}  // namespace

// The recorded corpus: mangled names from compiled fixtures, with c++filt's output.
TEST(Demangle, ItaniumCorpus) {
  std::ifstream file(corpus_path());
  ASSERT_TRUE(file.good()) << corpus_path();
  // A name the demangler reports as unsupported is counted, not compared: an expression
  // used as a template argument (`X...E`) is not in the grammar this demangler reads, and
  // the residual is recorded in the ledger. Any other error, or any different text, fails.
  std::size_t checked = 0;
  std::size_t matched = 0;
  std::size_t unsupported = 0;
  std::vector<std::string> failures;
  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    const std::size_t tab = line.find('\t');
    ASSERT_NE(tab, std::string::npos) << "a corpus line has no tab: " << line;
    const std::string mangled = line.substr(0, tab);
    const std::string expected = line.substr(tab + 1);
    ++checked;
    const auto actual = donkey::demangle_itanium(mangled);
    if (!actual) {
      if (actual.diagnostic().code == "demangle.unsupported") {
        ++unsupported;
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
  std::printf("itanium corpus: %zu names, %zu match, %zu unsupported\n", checked, matched,
              unsupported);
  EXPECT_GE(checked, 300U);
  EXPECT_GE(matched, 300U);
  EXPECT_EQ(unsupported, 0U);
  EXPECT_EQ(matched, checked);
  for (std::size_t i = 0; i < failures.size() && i < 25; ++i) {
    ADD_FAILURE() << failures[i];
  }
  EXPECT_EQ(failures.size(), 0U) << "of " << checked << " names";
}

TEST(Demangle, RefusesWhatIsNotAnItaniumName) {
  const auto plain = donkey::demangle_itanium("main");
  ASSERT_FALSE(plain.has_value());
  EXPECT_EQ(plain.diagnostic().code, "demangle.not_mangled");
  EXPECT_FALSE(donkey::is_itanium_name("main"));
  EXPECT_TRUE(donkey::is_itanium_name("_Z3foov"));
}

TEST(Demangle, AcceptsTheMachOExtraUnderscore) {
  // Mach-O writes C++ symbols with one more leading underscore than the ABI
  // (`__ZN5ShapeD2Ev` for the Itanium `_ZN5ShapeD2Ev`).
  const auto macho = donkey::demangle_itanium("__ZN5ShapeD2Ev");
  ASSERT_TRUE(macho.has_value()) << macho.diagnostic().message;
  EXPECT_EQ(macho.value(), "Shape::~Shape()");
  EXPECT_TRUE(donkey::is_itanium_name("__Z3foov"));

  // A C name with the Mach-O underscore is still not an Itanium name.
  EXPECT_FALSE(donkey::is_itanium_name("_main"));
  EXPECT_FALSE(donkey::is_itanium_name("__main"));
}

TEST(Demangle, LimitsAreEnforced) {
  const std::string long_name = "_Z" + std::string(5000, 'a');
  const auto too_long = donkey::demangle_itanium(long_name);
  ASSERT_FALSE(too_long.has_value());
  EXPECT_EQ(too_long.diagnostic().code, "demangle.too_long");

  // 300 nested pointers exceed the depth limit of 256.
  const std::string deep = "_Z1f" + std::string(300, 'P') + "i";
  const auto too_deep = donkey::demangle_itanium(deep);
  ASSERT_FALSE(too_deep.has_value());
  EXPECT_EQ(too_deep.diagnostic().code, "demangle.too_deep");
}

TEST(Demangle, TruncatedAndUnsupportedNamesAreErrors) {
  const auto truncated = donkey::demangle_itanium("_ZN3foo");
  ASSERT_FALSE(truncated.has_value());
  EXPECT_EQ(truncated.diagnostic().code, "demangle.syntax");

  const auto unsupported = donkey::demangle_itanium("_ZTZ3foo");
  ASSERT_FALSE(unsupported.has_value());
}

// Thunks name the function they adjust (G10-T3 found them in vtables). The expected text is
// c++filt's output for each name.
TEST(Demangle, ThunksNameTheirTarget) {
  const std::pair<const char*, const char*> cases[] = {
      {"_ZThn16_NK6Tagged4nameEv", "non-virtual thunk to Tagged::name() const"},
      {"_ZThn16_N3Foo3barEi", "non-virtual thunk to Foo::bar(int)"},
      {"_ZTv0_n24_NK6Tagged4nameEv", "virtual thunk to Tagged::name() const"},
      {"_ZTh0_N3Foo3barEv", "non-virtual thunk to Foo::bar()"},
  };
  for (const auto& [mangled, expected] : cases) {
    const auto result = donkey::demangle_itanium(mangled);
    ASSERT_TRUE(result.has_value()) << mangled;
    EXPECT_EQ(result.value(), expected) << mangled;
  }
}

TEST(Demangle, TemplateArgumentExpressionsAndGenericLambdas) {
  const auto ok = [](const char* mangled, const char* expected) {
    const auto res = donkey::demangle_itanium(mangled);
    ASSERT_TRUE(res.has_value()) << mangled << ": " << res.diagnostic().message;
    EXPECT_EQ(res.value(), expected) << mangled;
  };
  ok("_Z1fILi1EEv1AIXT_EE", "void f<1>(A<1>)");
  ok("_Z1fIiEv1AIXsrSt8is_arrayIT_E5valueEE", "void f<int>(A<std::is_array<int>::value>)");
  ok("_Z1fIiEv1AIXntsrSt8is_arrayIT_E5valueEE", "void f<int>(A<!std::is_array<int>::value>)");
  ok("_Z1fIiEv1AIX12my_trait_valIT_EEE", "void f<int>(A<my_trait_val<int> >)");
  ok("_ZZ7lambdasiENKUlT_E_clIiEEDaS_",
     "auto lambdas(int)::{lambda(auto:1)#1}::operator()<int>(int) const");
  // A generic lambda's parameter inside a substituted type, and as a pack (GCC 11.5 names).
  ok("_ZZ4refsvENKUlRT_E_clIiEEDaS0_",
     "auto refs()::{lambda(auto:1&)#1}::operator()<int>(int&) const");
  ok("_ZZ4ptrsvENKUlPT_E_clIiEEDaS0_",
     "auto ptrs()::{lambda(auto:1*)#1}::operator()<int>(int*) const");
  ok("_ZZ5packsvENKUlDpT_E_clIJicEEEDaS0_",
     "auto packs()::{lambda((auto:1)...)#1}::operator()<int, char>(int, char) const");
  ok("_ZZ5packsvENKUlDpRT_E_clIJicEEEDaS1_",
     "auto packs()::{lambda((auto:1&)...)#1}::operator()<int, char>(int&, char&) const");
  ok("_Z1fILi1EEv1AIXntplT_Li1EEE", "void f<1>(A<!((1)+(1))>)");
  EXPECT_FALSE(donkey::demangle_itanium("_Z1fIiXLi1E").has_value());

  const auto unclosed = donkey::demangle_itanium("_Z1fILi1EEv1AIXT_");
  ASSERT_FALSE(unclosed.has_value());
  EXPECT_EQ(unclosed.diagnostic().code, "demangle.syntax");

  const auto unsupported = donkey::demangle_itanium("_Z1fILi1EEv1AIXszT_EE");
  ASSERT_FALSE(unsupported.has_value());
  EXPECT_EQ(unsupported.diagnostic().code, "demangle.unsupported");
}

TEST(Demangle, ExpressionParametersAreNotSubstitutionsAndEmptyPacksAddNoComma) {
  const auto repeated = donkey::demangle_itanium("_Z1hILi1EEv1AIXT_EES1_");
  ASSERT_TRUE(repeated.has_value()) << repeated.diagnostic().message;
  EXPECT_EQ(repeated.value(), "void h<1>(A<1>, A<1>)");
  const auto empty_pack = donkey::demangle_itanium("_ZZ5emptyvENKUliDpT_E_clIJEEEDaiS0_");
  ASSERT_TRUE(empty_pack.has_value()) << empty_pack.diagnostic().message;
  EXPECT_EQ(empty_pack.value().find(", )"), std::string::npos) << empty_pack.value();
}

// A chain of member pointers that reuse one another is a graph with 2^n paths. A truncated lambda
// symbol reaches the search of its parameters before the missing end is found.
TEST(Demangle, SearchesOverSharedNodesAreBounded) {
  const auto substitution = [](int index) {
    const std::string digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    if (index == 0) {
      return std::string("S_");
    }
    const int value = index - 1;
    const std::string high =
        value >= 36 ? std::string(1, digits[static_cast<std::size_t>(value / 36)]) : std::string();
    return "S" + high + digits[static_cast<std::size_t>(value % 36)] + "_";
  };
  std::string name = "_ZZ1fvENKUlMii";
  for (int i = 0; i < 40; ++i) {
    name += "M" + substitution(i) + substitution(i);
  }
  name += "Dp" + substitution(40);
  EXPECT_FALSE(donkey::demangle_itanium(name).has_value());
}
