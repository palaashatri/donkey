#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "donkey/binary/demangle.h"

namespace {

// Names the demangler is not expected to read yet: the recorded unsupported residual, mirroring
// tests/fixtures/rust/PROVENANCE.md. It is empty today (every corpus pair matches rustfilt);
// a name added here must be recorded there with the reason.
const std::set<std::string> kUnsupportedResidual;

std::size_t run_pairs(bool legacy, const char* label) {
  const std::string path = std::string(DONKEY_FIXTURE_DIR) + "/rust/rust-pairs.txt";
  std::ifstream file(path);
  EXPECT_TRUE(file.good()) << path;
  std::size_t checked = 0;
  std::size_t matched = 0;
  std::set<std::string> unsupported;
  std::vector<std::string> failures;
  std::string line;
  const std::string prefix = legacy ? "_ZN" : "_R";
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
    if (mangled.rfind(prefix, 0) != 0) {
      continue;
    }
    const std::string expected = line.substr(tab + 1);
    ++checked;
    const auto actual = donkey::demangle_rust(mangled);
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
  std::printf("%s corpus: %zu names, %zu match, %zu unsupported\n", label, checked, matched,
              unsupported.size());
  EXPECT_GE(checked, 100U);
  EXPECT_GE(matched, 100U);
  EXPECT_EQ(unsupported, kUnsupportedResidual)
      << "the unsupported set changed; update PROVENANCE.md and kUnsupportedResidual together";
  for (std::size_t i = 0; i < failures.size() && i < 25; ++i) {
    ADD_FAILURE() << failures[i];
  }
  EXPECT_EQ(failures.size(), 0U) << "of " << checked << " names";
  return matched;
}

void expect_demangled(const char* mangled, const char* expected) {
  const auto actual = donkey::demangle_rust(mangled);
  ASSERT_TRUE(actual.has_value()) << mangled << " -> " << actual.diagnostic().code << ": "
                                  << actual.diagnostic().message;
  EXPECT_EQ(actual.value(), expected) << mangled;
}

void expect_refused(const char* mangled, const char* code) {
  const auto actual = donkey::demangle_rust(mangled);
  ASSERT_FALSE(actual.has_value()) << mangled;
  EXPECT_EQ(actual.diagnostic().code, code) << mangled;
}

}  // namespace

// The recorded corpora: symbols from tests/fixtures/rust/sample.rs with rustfilt's output.
TEST(RustDemangle, LegacyPairsMatchRustfilt) {
  run_pairs(/*legacy=*/true, "rust legacy");
}

TEST(RustDemangle, V0PairsMatchRustfilt) {
  run_pairs(/*legacy=*/false, "rust v0");
}

TEST(RustDemangle, TheHashAndLlvmSuffixAreDropped) {
  expect_demangled("_ZN6sample5plain17hf028b35a1e68d3f7E", "sample::plain");
  expect_demangled("_ZN6sample5plain17hf028b35a1e68d3f7E.llvm.1234ABCD", "sample::plain");
  // A `.llvm.` tail that is not all uppercase hex digits is kept, as rustfilt keeps it.
  expect_demangled("_ZN6sample5plain17hf028b35a1e68d3f7E.llvm.abc", "sample::plain.llvm.abc");
  // The v0 instantiating crate and `.llvm.` suffix are not printed either.
  expect_demangled("_RINvCs6OfmMC9Gti3_6sample13const_genericKj7_EB2_",
                   "sample::const_generic::<7>");
  expect_demangled("_RNvC3foo3bar.llvm.9A3F", "foo::bar");
}

TEST(RustDemangle, LegacyEscapesAreDecoded) {
  expect_demangled("_ZN37_$LT$i32$u20$as$u20$sample..Adder$GT$3add17h8c566a6012905c83E",
                   "<i32 as sample::Adder>::add");
  expect_demangled("_ZN6sample12with_closure28_$u7b$$u7b$closure$u7d$$u7d$17hdbfea6d26dda694fE",
                   "sample::with_closure::{{closure}}");
  expect_demangled("_ZN6sample8caf$ue9$17h0e0830e3941440f9E", "sample::caf\xc3\xa9");
}

TEST(RustDemangle, UnicodeIdentifiersAreDecoded) {
  expect_demangled("_RNvCs6OfmMC9Gti3_6sampleu7caf_dma", "sample::caf\xc3\xa9");
  expect_demangled("_RNvNtCs6OfmMC9Gti3_6sampleu8gdel_5qa13nested_escher",
                   "sample::g\xc3\xb6"
                   "del::nested_escher");
  expect_demangled("_RNvNtCs6OfmMC9Gti3_6sampleu8gdel_5qau6f_5gaa",
                   "sample::g\xc3\xb6"
                   "del::f\xc3\xb8\xc3\xb8");
}

TEST(RustDemangle, LegacyNamesAreNotItanium) {
  const char* legacy = "_ZN6sample5plain17hf028b35a1e68d3f7E";
  // Both schemes claim the spelling; a caller must ask about Rust first.
  EXPECT_TRUE(donkey::is_rust_name(legacy));
  EXPECT_TRUE(donkey::is_itanium_name(legacy));
  const auto rust = donkey::demangle_rust(legacy);
  ASSERT_TRUE(rust.has_value());
  EXPECT_EQ(rust.value(), "sample::plain");
  const auto itanium = donkey::demangle_itanium(legacy);
  ASSERT_TRUE(itanium.has_value());
  EXPECT_NE(itanium.value(), rust.value());

  // Ordinary Itanium names are not Rust names, and a C name starting `_R` is not either.
  EXPECT_FALSE(donkey::is_rust_name("_ZN6shapes4areaERKNS_3BoxEi"));
  EXPECT_FALSE(donkey::is_rust_name("_ZN3foo3barEv"));
  EXPECT_FALSE(donkey::is_rust_name("_Reset"));
  EXPECT_FALSE(donkey::is_rust_name("main"));
  EXPECT_TRUE(donkey::is_rust_name("_RNvC3foo3bar"));
  EXPECT_FALSE(donkey::is_itanium_name("_RNvC3foo3bar"));
}

TEST(RustDemangle, MalformedNamesAreRefused) {
  // v0: truncated, over-long, bad back reference, bad Punycode, bad const arguments.
  for (const char* name :
       {"_R", "_RNvC3foo", "_RNvC99foo3bar", "_RINvC3foo3barBb_E", "_RNvC3foou3ab-",
        "_RINvC3foo3barKc110000_E", "_RINvC3foo3barKjna_E", "_RINvC3foo3barKhFF_E"}) {
    expect_refused(name, "demangle.syntax");
  }
  // Legacy: bad length, truncated element, and a hash element that is not 16 hex digits.
  expect_refused("_ZN99sample5plainE", "demangle.syntax");
  expect_refused("_ZN6sample5plai", "demangle.syntax");
  // A hash-shaped last element (17 bytes, `h`) that is not 16 hex digits is malformed.
  expect_refused("_ZN6sample5plain17h0123456789abcdegE", "demangle.syntax");
  expect_refused("_ZN17h0123456789abcdefE", "demangle.syntax");
  // A legacy-shaped name with no hash element is an Itanium name, not a Rust one.
  expect_refused("_ZN3foo3barE", "demangle.unsupported");
  const auto plain = donkey::demangle_rust("main");
  ASSERT_FALSE(plain);
  EXPECT_EQ(plain.diagnostic().code, "demangle.not_mangled");
}

TEST(RustDemangle, NamedAbiSpellsItsHyphen) {
  // v0 spells the ABI `C-unwind` as the identifier `C_unwind`; the demangled form keeps `-`.
  expect_demangled("_RINvCs6OfmMC9Gti3_6sample7genericFK8C_unwindlElEB2_",
                   "sample::generic::<extern \"C-unwind\" fn(i32) -> i32>");
}

TEST(RustDemangle, AcceptsTheMachOExtraUnderscore) {
  expect_demangled("__RNvCs6OfmMC9Gti3_6sample5plain", "sample::plain");
  expect_demangled("__ZN6sample5plain17hf028b35a1e68d3f7E", "sample::plain");
  EXPECT_TRUE(donkey::is_rust_name("__RNvC3foo3bar"));
  EXPECT_TRUE(donkey::is_rust_name("__ZN6sample5plain17hf028b35a1e68d3f7E"));
}

TEST(RustDemangle, LimitsAreEnforced) {
  donkey::DemangleOptions tight;
  tight.max_input_bytes = 8;
  const auto too_long = donkey::demangle_rust("_RNvCs6OfmMC9Gti3_6sample5plain", tight);
  ASSERT_FALSE(too_long);
  EXPECT_EQ(too_long.diagnostic().code, "demangle.too_long");

  donkey::DemangleOptions small_output;
  small_output.max_output_bytes = 4;
  const auto too_large = donkey::demangle_rust("_RNvC3foo3bar", small_output);
  ASSERT_FALSE(too_large);
  EXPECT_EQ(too_large.diagnostic().code, "demangle.too_large");

  // 300 nested references exceed the depth limit of 256.
  std::string deep = "_RINvC3foo3bar";
  deep += std::string(300, 'R');
  deep += "lE";
  const auto too_deep = donkey::demangle_rust(deep);
  ASSERT_FALSE(too_deep);
  EXPECT_EQ(too_deep.diagnostic().code, "demangle.too_deep");

  // A back reference to the whole path expands until the depth limit stops it.
  const auto recursive = donkey::demangle_rust("_RINvC3foo3barB_E");
  ASSERT_FALSE(recursive);
  EXPECT_EQ(recursive.diagnostic().code, "demangle.too_deep");
}
