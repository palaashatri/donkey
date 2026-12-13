// The printf format reader (G21-T4): what each conversion reads, in order, and where reading
// stops with a reason instead of guessing.

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "format_string.h"

namespace {

using donkey::internal::analyze_printf_format;
using donkey::internal::analyze_scanf_format;
using donkey::internal::FormatAnalysis;
using donkey::internal::FormatArgumentClass;

std::vector<std::uint8_t> widths(const FormatAnalysis& parsed) {
  std::vector<std::uint8_t> out;
  for (const auto& argument : parsed.arguments) {
    out.push_back(argument.width);
  }
  return out;
}

}  // namespace

TEST(FormatString, LiteralPercentAndMReadNoArgument) {
  const FormatAnalysis parsed = analyze_printf_format("100%% %m done");
  EXPECT_TRUE(parsed.known) << parsed.reason;
  EXPECT_TRUE(parsed.arguments.empty());
}

TEST(FormatString, IntegerConversionsReadFourBytesUnlessWidened) {
  const FormatAnalysis parsed = analyze_printf_format("%d %u %hd %ld %llx %zu %td %jd %qd %c");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{4, 4, 4, 8, 8, 8, 8, 8, 8, 4}));
  for (const auto& argument : parsed.arguments) {
    EXPECT_EQ(argument.cls, FormatArgumentClass::Integer);
  }
}

TEST(FormatString, PointerConversionsReadEightBytes) {
  const FormatAnalysis parsed = analyze_printf_format("%s %ls %p %n");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8, 8, 8, 8}));
}

TEST(FormatString, StarWidthAndPrecisionReadAnIntEach) {
  const FormatAnalysis parsed = analyze_printf_format("%*.*d");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  ASSERT_EQ(parsed.arguments.size(), 3U);
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{4, 4, 4}));
}

TEST(FormatString, AFloatingPointConversionIsClassified) {
  const FormatAnalysis parsed = analyze_printf_format("%f %.2e %a");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  ASSERT_EQ(parsed.arguments.size(), 3U);
  for (const auto& argument : parsed.arguments) {
    EXPECT_EQ(argument.cls, FormatArgumentClass::FloatingPoint);
  }
}

TEST(FormatString, ALongDoubleStopsTheRead) {
  const FormatAnalysis parsed = analyze_printf_format("%d %Lf %d");
  EXPECT_FALSE(parsed.known);
  EXPECT_NE(parsed.reason.find("long double"), std::string::npos) << parsed.reason;
  ASSERT_EQ(parsed.arguments.size(), 1U);  // the %d before it
}

TEST(FormatString, APositionalArgumentStopsTheRead) {
  for (const char* format : {"%1$d", "%*2$d", "%.3$d"}) {
    const FormatAnalysis parsed = analyze_printf_format(format);
    EXPECT_FALSE(parsed.known) << format;
    EXPECT_NE(parsed.reason.find("positional"), std::string::npos)
        << format << ": " << parsed.reason;
  }
}

TEST(FormatString, AnUnknownConversionStopsTheRead) {
  const FormatAnalysis parsed = analyze_printf_format("%d %y");
  EXPECT_FALSE(parsed.known);
  EXPECT_NE(parsed.reason.find("%y"), std::string::npos) << parsed.reason;
  ASSERT_EQ(parsed.arguments.size(), 1U);
}

TEST(FormatString, ATruncatedFormatStopsTheRead) {
  for (const char* format : {"%", "%l", "abc %h"}) {
    const FormatAnalysis parsed = analyze_printf_format(format);
    EXPECT_FALSE(parsed.known) << format;
    EXPECT_FALSE(parsed.reason.empty()) << format;
  }
}

TEST(FormatString, ANonPrintableConversionIsNamedByItsCode) {
  std::string format = "%";
  format.push_back(static_cast<char>(0x01));
  const FormatAnalysis parsed = analyze_printf_format(format);
  EXPECT_FALSE(parsed.known);
  EXPECT_NE(parsed.reason.find("\\x01"), std::string::npos) << parsed.reason;
}

// scanf stores every conversion through a pointer, so every argument is 8 bytes wide, even when
// the length modifier names a narrower object: `%d` is an int *, `%hhd` a signed char *.
TEST(FormatString, ScanfEveryConversionReadsAPointer) {
  const FormatAnalysis parsed = analyze_scanf_format("%d %s %c %p %n %f");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8, 8, 8, 8, 8, 8}));
  for (const auto& argument : parsed.arguments) {
    EXPECT_EQ(argument.cls, FormatArgumentClass::Integer);
  }
}

TEST(FormatString, ScanfLengthModifiersDoNotChangeThePointerWidth) {
  const FormatAnalysis parsed = analyze_scanf_format("%hhd %ld %llu %zu %td %jd %Lf %lf");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8, 8, 8, 8, 8, 8, 8, 8}));
}

// In scanf a `*` suppresses the store (it is not a width argument as in printf), so it reads no
// argument.
TEST(FormatString, ScanfSuppressedConversionReadsNoArgument) {
  const FormatAnalysis parsed = analyze_scanf_format("%*d %*s %d");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8}));
}

// A field width is the maximum number of characters read, never an argument.
TEST(FormatString, ScanfWidthReadsNoArgument) {
  const FormatAnalysis parsed = analyze_scanf_format("%5d %*3s");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8}));
}

// glibc takes the allocation flag before or after the width: both read one pointer.
TEST(FormatString, ScanfAllocationFlagAfterTheWidth) {
  const FormatAnalysis parsed = analyze_scanf_format("%ms %5ms %d");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8, 8, 8}));
}

// A scanset reads one pointer; a ] right after [ or [^ is part of the set, not its end.
TEST(FormatString, ScanfScansetReadsOnePointer) {
  const FormatAnalysis parsed = analyze_scanf_format("%[a-z] %[^]] %[]]");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8, 8, 8}));
}

// The GNU allocation modifier m stores a pointer to the allocated string: still one pointer.
TEST(FormatString, ScanfAllocationModifierReadsAPointer) {
  const FormatAnalysis parsed = analyze_scanf_format("%ms %mc");
  ASSERT_TRUE(parsed.known) << parsed.reason;
  EXPECT_EQ(widths(parsed), (std::vector<std::uint8_t>{8, 8}));
}

TEST(FormatString, ScanfLiteralPercentReadsNoArgument) {
  const FormatAnalysis parsed = analyze_scanf_format("100%%");
  EXPECT_TRUE(parsed.known) << parsed.reason;
  EXPECT_TRUE(parsed.arguments.empty());
}

TEST(FormatString, ScanfAPositionalArgumentStopsTheRead) {
  const FormatAnalysis parsed = analyze_scanf_format("%d %1$d");
  EXPECT_FALSE(parsed.known);
  EXPECT_NE(parsed.reason.find("positional"), std::string::npos) << parsed.reason;
  ASSERT_EQ(parsed.arguments.size(), 1U);
}

TEST(FormatString, ScanfAnUnknownConversionStopsTheRead) {
  const FormatAnalysis parsed = analyze_scanf_format("%d %y");
  EXPECT_FALSE(parsed.known);
  EXPECT_NE(parsed.reason.find("%y"), std::string::npos) << parsed.reason;
  ASSERT_EQ(parsed.arguments.size(), 1U);
}

TEST(FormatString, ScanfATruncatedFormatStopsTheRead) {
  for (const char* format : {"%", "%l", "%[", "%[^"}) {
    const FormatAnalysis parsed = analyze_scanf_format(format);
    EXPECT_FALSE(parsed.known) << format;
    EXPECT_FALSE(parsed.reason.empty()) << format;
  }
}
