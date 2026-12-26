#include <gtest/gtest.h>

#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "donkey/binary/demangle.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/msvc/" + name;
}

std::vector<std::string> lines_of(const std::string& path) {
  std::ifstream file(path);
  std::vector<std::string> lines;
  std::string line;
  while (std::getline(file, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (!line.empty() && line[0] != '#') {
      lines.push_back(line);
    }
  }
  return lines;
}

}  // namespace

// Every name in the recorded corpus is either demangled to exactly llvm-undname's text, or is
// listed as unsupported and is rejected as such. Nothing is compared loosely, and an
// unsupported name is never printed as if it were understood.
TEST(DemangleMsvc, CorpusMatchesLlvmUndname) {
  const std::set<std::string> unsupported_names = [] {
    std::set<std::string> names;
    for (const std::string& line : lines_of(fixture("msvc-unsupported.txt"))) {
      names.insert(line);
    }
    return names;
  }();
  std::size_t matched = 0;
  std::size_t rejected = 0;
  std::vector<std::string> failures;
  for (const std::string& line : lines_of(fixture("msvc-pairs.txt"))) {
    const std::size_t tab = line.find('\t');
    ASSERT_NE(tab, std::string::npos) << "a corpus line has no tab: " << line;
    const std::string mangled = line.substr(0, tab);
    const std::string expected = line.substr(tab + 1);
    const auto actual = donkey::demangle_msvc(mangled);
    if (unsupported_names.count(mangled) != 0) {
      if (actual || actual.diagnostic().code != "demangle.unsupported") {
        failures.push_back(mangled + " must be rejected as demangle.unsupported");
      } else {
        ++rejected;
      }
      continue;
    }
    if (!actual) {
      failures.push_back(mangled + " -> " + actual.diagnostic().code + ": " +
                         actual.diagnostic().message);
    } else if (actual.value() != expected) {
      failures.push_back(mangled + " -> [" + actual.value() + "] expected [" + expected + "]");
    } else {
      ++matched;
    }
  }
  for (const std::string& failure : failures) {
    ADD_FAILURE() << failure;
  }
  EXPECT_EQ(matched, 95U);
  EXPECT_EQ(rejected, 0U);
  EXPECT_EQ(rejected, unsupported_names.size());
}

TEST(DemangleMsvc, RecognisesOnlyTheQuestionMarkPrefix) {
  EXPECT_TRUE(donkey::is_msvc_name("?f@@YAXXZ"));
  EXPECT_FALSE(donkey::is_msvc_name("_ZN3foo3barEi"));
  EXPECT_FALSE(donkey::is_msvc_name(""));
  const auto not_mangled = donkey::demangle_msvc("plain");
  ASSERT_FALSE(not_mangled);
  EXPECT_EQ(not_mangled.diagnostic().code, "demangle.not_mangled");
}

TEST(DemangleMsvc, MalformedNamesAreSyntaxErrorsNotGuesses) {
  for (const char* name : {"?", "?get", "?get@Box", "?get@Box@ns@@QEBAHH", "?f@@YAXXZ junk",
                           "?f@@YAXHH", "?g@@3", "?h@@YAXH"}) {
    const auto result = donkey::demangle_msvc(name);
    ASSERT_FALSE(result) << name;
    EXPECT_EQ(result.diagnostic().code, "demangle.syntax") << name;
  }
}

TEST(DemangleMsvc, DemanglesVtablesDynamicInitAndDeletingDestructors) {
  struct Case {
    const char* mangled;
    const char* expected;
  };
  constexpr Case kCases[] = {
      {"??_7Box@ns@@6B@", "const ns::Box::`vftable'"},
      {"??_8Box@ns@@7B@", "const ns::Box::`vbtable'"},
      {"??_7Derived@ns@@6BBase@1@@", "const ns::Derived::`vftable'{for `ns::Base'}"},
      {"??__Eg_box@@YAXXZ", "void __cdecl `dynamic initializer for 'g_box''(void)"},
      {"??__Fg_box@@YAXXZ", "void __cdecl `dynamic atexit destructor for 'g_box''(void)"},
      {"??_GBox@ns@@UEAAPEAXI@Z",
       "public: virtual void * __cdecl ns::Box::`scalar deleting dtor'(unsigned int)"},
      {"??_EBox@ns@@UEAAPEAXI@Z",
       "public: virtual void * __cdecl ns::Box::`vector deleting dtor'(unsigned int)"},
      {"??_DBox@ns@@QEAAXXZ", "public: void __cdecl ns::Box::`vbase dtor'(void)"},
  };
  for (const Case& entry : kCases) {
    const auto actual = donkey::demangle_msvc(entry.mangled);
    ASSERT_TRUE(actual.has_value()) << entry.mangled << ": " << actual.diagnostic().message;
    EXPECT_EQ(actual.value(), entry.expected) << entry.mangled;
  }
}

TEST(DemangleMsvc, UnsupportedFormsAreNamedAsSuchNotSyntaxErrors) {
  for (const char* name : {"??$f@H@@YAXXZ", "?f@@YAXP6AHH@Z@Z", "?f@@YAXPE8Box@ns@@EAAXXZ@Z"}) {
    const auto result = donkey::demangle_msvc(name);
    ASSERT_FALSE(result) << name;
    EXPECT_EQ(result.diagnostic().code, "demangle.unsupported") << name;
  }
}

TEST(DemangleMsvc, DemanglesStringLiteralsMemberPointersAndArrays) {
  struct Case {
    const char* mangled;
    const char* expected;
  };
  constexpr Case kCases[] = {
      {"??_C@_01FJMABOPO@x?$AA@", "\"x\""},
      {"??_C@_04CIMGMMMG@text?$AA@", "\"text\""},
      {"??_C@_0N@ABCDEFGH@hello?5world?6?$AA@", "\"hello world\\n\""},
      {"??_C@_01EEMJAFIK@?6?$AA@", "\"\\n\""},
      {"??_C@_01KICIPPFI@?2?$AA@", "\"\\\\\""},
      {"??_C@_01BJJEKLCA@?$CC?$AA@", "\"\\\"\""},
      {"??_C@_01ABCDEFGH@?8?$AA@", "\"\\'\""},
      {"??_C@_03BBAHNLBA@?7?$AN?$AA@", "\"\\t\\r\\0\"..."},
      {"??_C@_00CNPNBAHC@?$AA@", "\"\""},
      {"??_C@_01KMDKFRO@?$AA@", "\"\\0\"..."},
      {"??_C@_02ABCDEFGH@?$AAx?$AA@", "\"\\0x\""},
      {"??_C@_01ABCDEFGH@?a?$AA@", "\"\\xE1\""},
      {"??_C@_01ABCDEFGH@?$AB?$AA@", "\"\\x01\""},
      {"??_C@_0CF@ABCDEFGH@0123456789abcdef0123456789abcdef@",
       "\"0123456789abcdef0123456789abcdef\"..."},
      {"??_C@_15GANGMFKL@?$AA?$CF?$AAs?$AA?$AA@", "L\"%s\""},
      {"??_C@_19CIJIHAKK@?$AAN?$AAU?$AAL?$AAL?$AA?$AA@", "L\"NULL\""},
      {"??JOps@ops@@QEBAPEQ01@HPEQ01@H@Z",
       "public: int ops::Ops::* __cdecl ops::Ops::operator->*(int ops::Ops::*) const"},
      {"?mptr_cv@@YAXQERBox@ns@@H@Z", "void __cdecl mptr_cv(int const ns::Box::*const)"},
      {"?mptr_arr@@YAXPEQBox@ns@@Y02H@Z", "void __cdecl mptr_arr(int (ns::Box::*)[3])"},
      {"?array_param@@YAXQEAHQEAY02$$CBH@Z",
       "void __cdecl array_param(int *const, int const (*const)[3])"},
      {"?arr2d@@YAXPEAY112H@Z", "void __cdecl arr2d(int (*)[2][3])"},
      {"?arr_ref@@YAXAEAY02H@Z", "void __cdecl arr_ref(int (&)[3])"},
      {"?arr_const_ref@@YAXAEBY02H@Z", "void __cdecl arr_const_ref(int const (&)[3])"},
      {"?arr_ptr_ptr@@YAXPEAPEAY02H@Z", "void __cdecl arr_ptr_ptr(int (**)[3])"},
      {"?arr_of_ptr@@YAXPEAY02PEAH@Z", "void __cdecl arr_of_ptr(int *(*)[3])"},
      {"?i@@3PAY0BE@HA", "int (*i)[20]"},
      {"?f@@YAPEAY02HXZ", "int (*__cdecl f(void))[3]"},
  };
  for (const Case& entry : kCases) {
    const auto actual = donkey::demangle_msvc(entry.mangled);
    ASSERT_TRUE(actual.has_value()) << entry.mangled << ": " << actual.diagnostic().message;
    EXPECT_EQ(actual.value(), entry.expected) << entry.mangled;
  }

  for (const char* bad :
       {"??_C@_01", "??_C@_01ABCDEFGH@x", "??_C@_01ABCDEFGH@?$AZ@", "??_C@_11ABCDEFGH@x@",
        "??_C@_0@x@", "??_C@_01ABCDEFGH@?@$", "?bad@@YAXPEAY@H@Z", "?bad@@YAXPEAY@@H@Z",
        "?bad@@YAXPEAY02H", "??_C@_00CNPNBAHC@x?$AA@"}) {
    const auto result = donkey::demangle_msvc(bad);
    ASSERT_FALSE(result) << bad;
    EXPECT_EQ(result.diagnostic().code, "demangle.syntax") << bad;
  }

  const auto too_many_dims = donkey::demangle_msvc("?bad@@YAXPEAYCB@H@Z");
  ASSERT_FALSE(too_many_dims);
  EXPECT_EQ(too_many_dims.diagnostic().code, "demangle.too_deep");
}

TEST(DemangleMsvc, EnforcesTheInputAndOutputLimits) {
  donkey::DemangleOptions tight;
  tight.max_input_bytes = 8;
  const auto too_long = donkey::demangle_msvc("?get@Box@ns@@QEBAHH@Z", tight);
  ASSERT_FALSE(too_long);
  EXPECT_EQ(too_long.diagnostic().code, "demangle.too_long");

  donkey::DemangleOptions small_output;
  small_output.max_output_bytes = 4;
  const auto too_large = donkey::demangle_msvc("?plain@@YAXXZ", small_output);
  ASSERT_FALSE(too_large);
  EXPECT_EQ(too_large.diagnostic().code, "demangle.too_large");
}

// 16 copies of u"\u4141" keep 32 bytes of 'A', the same as a narrow literal of that length.
TEST(DemangleMsvc, DeclinesATruncatedLiteralOfAmbiguousWidth) {
  const auto ambiguous =
      donkey::demangle_msvc("??_C@_0CC@ABCDEFGH@AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA@");
  EXPECT_FALSE(ambiguous.has_value());
}
