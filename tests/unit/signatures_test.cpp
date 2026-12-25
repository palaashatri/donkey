#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/signatures.h"
#include "donkey/binary/image.h"
#include "donkey/binary/separate_debug.h"

namespace {

using donkey::Architecture;
using donkey::BinaryImage;
using donkey::Section;
using donkey::Signature;
using donkey::SignatureFunction;
using donkey::SignatureMatch;
using donkey::SignatureSet;
using donkey::SignatureWildcard;

constexpr std::uint64_t kBase = 0x1000;

/// A raw x86-64 image whose only section holds `bytes` at kBase.
BinaryImage image_of(std::size_t size) {
  BinaryImage image;
  image.path = "<signature test>";
  image.architecture = Architecture::X86_64;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = size;
  image.entry_point = kBase;
  Section section;
  section.id = donkey::SectionId{1};
  section.name = ".text";
  section.type = "synthetic";
  section.file_offset = 0;
  section.file_size = size;
  section.address = kBase;
  section.virtual_size = size;
  section.readable = true;
  section.executable = true;
  section.has_file_data = true;
  image.sections.push_back(section);
  return image;
}

/// A function body: a frame prologue, then a counting pattern, so every byte is distinct enough.
std::vector<std::byte> function_bytes(std::size_t size, std::uint8_t seed) {
  std::vector<std::byte> bytes(size);
  for (std::size_t i = 0; i < size; ++i) {
    bytes[i] = static_cast<std::byte>((i * 37U + seed * 11U + 0x55U) & 0xFFU);
  }
  return bytes;
}

SignatureSet set_for(std::vector<Signature> signatures) {
  SignatureSet set;
  set.library = "testlib";
  set.version = "1.0";
  set.license = "MIT";
  set.architecture = "x86_64";
  set.signatures = std::move(signatures);
  return set;
}

std::vector<SignatureMatch> identify(const SignatureSet& set, const std::vector<std::byte>& file,
                                     std::uint64_t address, std::uint64_t end,
                                     std::vector<std::uint64_t> user_named = {}) {
  const BinaryImage image = image_of(file.size());
  const std::vector<SignatureFunction> functions{{address, end}};
  auto result = donkey::identify_functions(set, image, file, functions, user_named);
  EXPECT_TRUE(result.has_value()) << result.diagnostic().message;
  return result.has_value() ? result.value() : std::vector<SignatureMatch>{};
}

}  // namespace

TEST(Signatures, Crc32IsTheZlibCheckValue) {
  const std::string check = "123456789";
  std::vector<std::byte> bytes;
  for (const char c : check) {
    bytes.push_back(static_cast<std::byte>(c));
  }
  EXPECT_EQ(donkey::gnu_crc32(bytes), 0xCBF43926U);
}

TEST(Signatures, AFunctionMatchesItsOwnSignatureWithItsProvenance) {
  const auto body = function_bytes(40, 1);
  auto signature = donkey::make_signature(body, "lib_func");
  ASSERT_TRUE(signature.has_value()) << signature.diagnostic().message;
  std::vector<std::byte> file(body.begin(), body.end());
  const auto matches = identify(set_for({signature.value()}), file, kBase, kBase + body.size());
  ASSERT_EQ(matches.size(), 1U);
  EXPECT_EQ(matches[0].address, kBase);
  EXPECT_EQ(matches[0].name, "lib_func");
  EXPECT_EQ(matches[0].provenance, "signature testlib 1.0");
  EXPECT_FALSE(matches[0].ambiguous);
  EXPECT_EQ(matches[0].candidates, 1U);
}

// The bytes at offsets 20 to 23 stand for an address the loader fills in. They may differ between
// builds, and the function still matches. A change anywhere else does not.
TEST(Signatures, WildcardsLeaveRelocatedBytesOutOfTheComparison) {
  const auto body = function_bytes(48, 2);
  // One wildcard in the prefix (bytes 20 to 23) and one in the tail after it (bytes 36 to 39).
  auto signature = donkey::make_signature(body, "relocated",
                                          {SignatureWildcard{20, 4}, SignatureWildcard{36, 4}});
  ASSERT_TRUE(signature.has_value()) << signature.diagnostic().message;
  const SignatureSet set = set_for({signature.value()});

  auto relocated = body;
  relocated[20] = std::byte{0x11};
  relocated[21] = std::byte{0x22};
  relocated[22] = std::byte{0x33};
  relocated[23] = std::byte{0x44};
  relocated[36] = std::byte{0x55};
  relocated[39] = std::byte{0x66};
  std::vector<std::byte> file(relocated.begin(), relocated.end());
  EXPECT_EQ(identify(set, file, kBase, kBase + body.size()).size(), 1U);

  auto changed = body;
  changed[30] = std::byte{0x99};  // outside the wildcards, in the tail
  file.assign(changed.begin(), changed.end());
  EXPECT_TRUE(identify(set, file, kBase, kBase + body.size()).empty());

  auto prefix_changed = body;
  prefix_changed[3] = std::byte{0x99};  // outside the wildcard, in the prefix
  file.assign(prefix_changed.begin(), prefix_changed.end());
  EXPECT_TRUE(identify(set, file, kBase, kBase + body.size()).empty());
}

TEST(Signatures, APatternThatNamesDifferentFunctionsNamesNothing) {
  const auto body = function_bytes(40, 3);
  auto first = donkey::make_signature(body, "first_name");
  auto second = donkey::make_signature(body, "second_name");
  ASSERT_TRUE(first.has_value() && second.has_value());
  std::vector<std::byte> file(body.begin(), body.end());
  const auto matches =
      identify(set_for({first.value(), second.value()}), file, kBase, kBase + body.size());
  ASSERT_EQ(matches.size(), 1U);
  EXPECT_TRUE(matches[0].ambiguous);
  EXPECT_TRUE(matches[0].name.empty());
  EXPECT_TRUE(matches[0].provenance.empty());
  EXPECT_EQ(matches[0].candidates, 2U);
}

TEST(Signatures, AUserNamedFunctionIsNeverRenamed) {
  const auto body = function_bytes(40, 4);
  auto signature = donkey::make_signature(body, "lib_func");
  ASSERT_TRUE(signature.has_value());
  const SignatureSet set = set_for({signature.value()});
  std::vector<std::byte> file(body.begin(), body.end());
  // The same function matches when nobody has named it...
  EXPECT_EQ(identify(set, file, kBase, kBase + body.size()).size(), 1U);
  // ...and is skipped entirely once the user has named it.
  EXPECT_TRUE(identify(set, file, kBase, kBase + body.size(), {kBase}).empty());
}

TEST(Signatures, ASetForAnotherArchitectureIsRefused) {
  SignatureSet set = set_for({});
  set.architecture = "AArch64";
  const std::vector<std::byte> file(64, std::byte{0});
  const BinaryImage image = image_of(file.size());
  const std::vector<SignatureFunction> functions{{kBase, kBase + 16}};
  auto result = donkey::identify_functions(set, image, file, functions, {});
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "sig.architecture");
}

TEST(Signatures, ASetRoundTripsThroughItsCanonicalText) {
  const auto body = function_bytes(40, 5);
  auto plain = donkey::make_signature(body, "plain");
  auto relocated = donkey::make_signature(body, "with \"quotes\" and \\ slashes",
                                          {SignatureWildcard{8, 4}, SignatureWildcard{30, 2}});
  ASSERT_TRUE(plain.has_value() && relocated.has_value());
  const SignatureSet original = set_for({plain.value(), relocated.value()});
  const std::string text = donkey::write_signature_set(original);
  auto parsed = donkey::parse_signature_set(text);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const SignatureSet& back = parsed.value();
  EXPECT_EQ(back.library, "testlib");
  EXPECT_EQ(back.version, "1.0");
  EXPECT_EQ(back.license, "MIT");
  EXPECT_EQ(back.architecture, "x86_64");
  ASSERT_EQ(back.signatures.size(), 2U);
  EXPECT_EQ(back.signatures[1].name, "with \"quotes\" and \\ slashes");
  EXPECT_EQ(back.signatures[1].wildcards.size(), 2U);
  EXPECT_EQ(back.signatures[1].crc32, relocated.value().crc32);
  EXPECT_EQ(back.signatures[0].prefix, plain.value().prefix);
  // Writing again gives the same text: the form is canonical.
  EXPECT_EQ(donkey::write_signature_set(back), text);
}

TEST(Signatures, TheParserRefusesMalformedSetsAndSaysWhy) {
  const std::string head =
      "{\"format\": \"donkey.signatures.v1\", \"library\": \"l\", \"version\": \"1\", "
      "\"license\": \"MIT\", \"architecture\": \"x86_64\", \"signatures\": [";
  const std::string good_sig =
      "{\"name\": \"f\", \"length\": 2, \"prefix\": \"abcd\", \"wildcards\": [], \"crc32\": 1}";
  const struct Case {
    std::string text;
    std::string code;
  } cases[] = {
      {"{", ""},  // not JSON
      {"[]", "sig.format"},
      {"{\"format\": \"donkey.signatures.v0\"}", "sig.format"},
      {"{\"format\": \"donkey.signatures.v1\", \"version\": \"1\", \"license\": \"MIT\", "
       "\"architecture\": \"x86_64\", \"signatures\": []}",
       "sig.field"},  // no library
      {head + "{\"name\": \"f\", \"length\": 2, \"prefix\": \"abc\", \"wildcards\": [], "
              "\"crc32\": 1}]}",
       "sig.value"},  // an odd-length prefix
      {head + "{\"name\": \"f\", \"length\": 3, \"prefix\": \"abcd\", \"wildcards\": [], "
              "\"crc32\": 1}]}",
       "sig.value"},  // a prefix of the wrong size
      {head + "{\"name\": \"f\", \"length\": 4, \"prefix\": \"abcdef01\", \"wildcards\": "
              "[[0, 2], [1, 2]], \"crc32\": 1}]}",
       "sig.value"},  // overlapping wildcards
      {head + "{\"name\": \"f\", \"length\": 4, \"prefix\": \"abcdef01\", \"wildcards\": "
              "[[3, 2]], \"crc32\": 1}]}",
       "sig.value"},  // a wildcard past the end
      {head + "{\"name\": \"f\", \"length\": 2, \"prefix\": \"abcd\", \"wildcards\": [], "
              "\"crc32\": 4294967296}]}",
       "sig.value"},  // a CRC wider than 32 bits
      {head + "{\"name\": \"f\", \"length\": 1.5, \"prefix\": \"ab\", \"wildcards\": [], "
              "\"crc32\": 1}]}",
       "sig.value"},  // a fractional length
      {head + "{\"name\": \"\", \"length\": 2, \"prefix\": \"abcd\", \"wildcards\": [], "
              "\"crc32\": 1}]}",
       "sig.value"},  // an empty name
      {head + "{\"name\": \"f\", \"length\": 2, \"prefix\": \"abcd\", \"wildcards\": [], "
              "\"crc32\": 1}]",
       ""},  // not closed
      {head + "{\"name\": \"f\", \"length\": 2, \"prefix\": \"abcd\", \"crc32\": 1}]}",
       "sig.field"},  // no wildcards member
  };
  for (const Case& c : cases) {
    auto parsed = donkey::parse_signature_set(c.text);
    EXPECT_FALSE(parsed.has_value()) << c.text;
    if (!parsed.has_value() && !c.code.empty()) {
      EXPECT_EQ(parsed.diagnostic().code, c.code) << c.text;
    }
  }
  // The well-formed one is accepted, so the cases above fail for their own reasons.
  EXPECT_TRUE(donkey::parse_signature_set(head + good_sig + "]}").has_value());
}

TEST(Signatures, MakingASignatureRefusesBadInput) {
  EXPECT_FALSE(donkey::make_signature({}, "empty").has_value());
  const auto body = function_bytes(8, 6);
  EXPECT_FALSE(donkey::make_signature(body, "").has_value());
  EXPECT_FALSE(donkey::make_signature(body, "past", {SignatureWildcard{6, 4}}).has_value());
  EXPECT_FALSE(
      donkey::make_signature(body, "overlap", {SignatureWildcard{0, 4}, SignatureWildcard{2, 2}})
          .has_value());
  EXPECT_FALSE(donkey::make_signature(body, "empty_span", {SignatureWildcard{2, 0}}).has_value());
}

// The start mode (G09-T3): a candidate start is matched with each signature's own length, so an
// analysis that stopped too early or ran past the function does not matter.
TEST(Signatures, StartModeMatchesASignatureWithItsOwnLengthAtTheStart) {
  const auto body = function_bytes(40, 1);
  auto signature = donkey::make_signature(body, "lib_func");
  ASSERT_TRUE(signature.has_value()) << signature.diagnostic().message;
  std::vector<std::byte> file(body.begin(), body.end());
  file.resize(64, std::byte{0xCC});  // the bytes after the function do not belong to it
  const BinaryImage image = image_of(file.size());
  const std::vector<std::uint64_t> starts{kBase, kBase + 1};
  auto result = donkey::identify_at_starts(set_for({signature.value()}), image, file, starts, {});
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().size(), 1U);  // kBase + 1 is not the start of a signature's bytes
  EXPECT_EQ(result.value()[0].address, kBase);
  EXPECT_EQ(result.value()[0].name, "lib_func");
  EXPECT_EQ(result.value()[0].length, 40U);
  EXPECT_FALSE(result.value()[0].ambiguous);
}

TEST(Signatures, StartModeNeverNamesAStartTheUserNamed) {
  const auto body = function_bytes(40, 1);
  auto signature = donkey::make_signature(body, "lib_func");
  ASSERT_TRUE(signature.has_value());
  std::vector<std::byte> file(body.begin(), body.end());
  const BinaryImage image = image_of(file.size());
  const std::vector<std::uint64_t> starts{kBase};
  const std::vector<std::uint64_t> named{kBase};
  auto result =
      donkey::identify_at_starts(set_for({signature.value()}), image, file, starts, named);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().empty());
}

// Two signatures match at the same start, one for the whole body and one for its first 20 bytes.
// The longer one is the function's extent, so its name is reported with its length.
TEST(Signatures, StartModeReportsTheLongestOfSeveralMatchingLengths) {
  const auto body = function_bytes(40, 1);
  auto whole = donkey::make_signature(body, "whole");
  auto head = donkey::make_signature(std::span<const std::byte>(body.data(), 20), "head");
  ASSERT_TRUE(whole.has_value());
  ASSERT_TRUE(head.has_value());
  std::vector<std::byte> file(body.begin(), body.end());
  const BinaryImage image = image_of(file.size());
  const std::vector<std::uint64_t> starts{kBase};
  auto result =
      donkey::identify_at_starts(set_for({head.value(), whole.value()}), image, file, starts, {});
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().size(), 1U);
  EXPECT_EQ(result.value()[0].name, "whole");
  EXPECT_EQ(result.value()[0].length, 40U);
}

TEST(Signatures, CalleesRoundTripAndRejectInvalidJsonEntries) {
  const auto body = function_bytes(24, 9);
  auto sig_plain = donkey::make_signature(body, "plain");
  auto sig_refs = donkey::make_signature(body, "with_refs");
  ASSERT_TRUE(sig_plain.has_value());
  ASSERT_TRUE(sig_refs.has_value());
  sig_refs.value().callees = {"helper_a", "helper_b"};

  const std::string written =
      donkey::write_signature_set(set_for({sig_plain.value(), sig_refs.value()}));
  // Omitted when empty; preserved when present.
  const std::size_t plain_line = written.find("\"name\": \"plain\"");
  const std::size_t refs_line = written.find("\"name\": \"with_refs\"");
  ASSERT_NE(plain_line, std::string::npos);
  ASSERT_NE(refs_line, std::string::npos);
  const std::size_t plain_end = written.find('\n', plain_line);
  EXPECT_EQ(written.substr(plain_line, plain_end - plain_line).find("callees"), std::string::npos);

  auto parsed = donkey::parse_signature_set(written);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().signatures.size(), 2U);
  EXPECT_TRUE(parsed.value().signatures[0].callees.empty());
  EXPECT_EQ(parsed.value().signatures[1].callees,
            (std::vector<std::string>{"helper_a", "helper_b"}));

  const std::string head =
      "{\"format\": \"donkey.signatures.v1\", \"library\": \"l\", \"version\": \"1\", "
      "\"license\": \"MIT\", \"architecture\": \"x86_64\", \"signatures\": [";
  const std::string base =
      "{\"name\": \"f\", \"length\": 2, \"prefix\": \"abcd\", \"wildcards\": [], \"crc32\": 1, ";
  std::string too_many = "\"callees\": [";
  for (int i = 0; i < 257; ++i) {
    if (i != 0) too_many += ", ";
    too_many += "\"c" + std::to_string(i) + "\"";
  }
  too_many += "]}]}";
  EXPECT_EQ(donkey::parse_signature_set(head + base + "\"callees\": \"bad\"}]}").diagnostic().code,
            "sig.field");
  EXPECT_EQ(donkey::parse_signature_set(head + base + "\"callees\": [123]}]}").diagnostic().code,
            "sig.field");
  EXPECT_EQ(donkey::parse_signature_set(head + base + "\"callees\": [\"\"]}]}").diagnostic().code,
            "sig.value");
  EXPECT_EQ(donkey::parse_signature_set(head + base + "\"callees\": [\"dup\", \"dup\"]}]}")
                .diagnostic()
                .code,
            "sig.value");
  EXPECT_EQ(donkey::parse_signature_set(head + base + too_many).diagnostic().code, "sig.value");
}

TEST(Signatures, ReferenceDisambiguationResolvesSingleAndMultiHopAndRefusesToGuess) {
  const auto wrapper_body = function_bytes(24, 3);
  const auto leaf_body = function_bytes(16, 7);

  auto wrap_a = donkey::make_signature(wrapper_body, "wrap_a");
  auto wrap_b = donkey::make_signature(wrapper_body, "wrap_b");
  auto outer_a = donkey::make_signature(wrapper_body, "outer_a");
  auto outer_b = donkey::make_signature(wrapper_body, "outer_b");
  auto leaf_x = donkey::make_signature(leaf_body, "leaf_x");
  ASSERT_TRUE(wrap_a.has_value() && wrap_b.has_value() && outer_a.has_value() &&
              outer_b.has_value() && leaf_x.has_value());
  wrap_a.value().callees = {"leaf_x"};
  wrap_b.value().callees = {"leaf_y"};
  outer_a.value().callees = {"wrap_a"};
  outer_b.value().callees = {"wrap_b"};

  std::vector<std::byte> file;
  const std::uint64_t addr_wrap = kBase;
  const std::uint64_t addr_outer = kBase + 32;
  const std::uint64_t addr_leaf = kBase + 64;
  const std::uint64_t addr_tail = kBase + 96;
  const std::uint64_t addr_ext = kBase + 128;
  file.resize(160, std::byte{0x90});
  std::copy(wrapper_body.begin(), wrapper_body.end(), file.begin());
  std::copy(wrapper_body.begin(), wrapper_body.end(), file.begin() + 32);
  std::copy(leaf_body.begin(), leaf_body.end(), file.begin() + 64);
  std::copy(wrapper_body.begin(), wrapper_body.end(), file.begin() + 96);

  BinaryImage image = image_of(file.size());
  donkey::Symbol sym_y;
  sym_y.name = "leaf_y";
  sym_y.address = addr_ext;
  image.symbols.push_back(sym_y);

  // With `addr_wrap` before `addr_outer`, the in-place name update resolves both wrappers during
  // iteration 1 after `leaf_x` is matched by bytes in pass 0; iteration 2 confirms convergence.
  // `addr_tail` resolves via its tail-jump xref to the `leaf_y` symbol.
  donkey::AnalysisResult analysis;
  analysis.call_graph.edges.push_back({addr_wrap, addr_leaf, addr_wrap + 4});
  analysis.call_graph.edges.push_back({addr_outer, addr_wrap, addr_outer + 4});
  analysis.xrefs.push_back({addr_tail + 4, addr_ext, donkey::XrefKind::Jump});
  // Intra-function jump inside addr_tail must not count as an external unnamed callee.
  analysis.xrefs.push_back({addr_tail + 8, addr_tail + 16, donkey::XrefKind::Jump});

  const SignatureSet set =
      set_for({wrap_a.value(), wrap_b.value(), outer_a.value(), outer_b.value(), leaf_x.value()});
  const std::vector<std::uint64_t> starts{addr_wrap, addr_outer, addr_leaf, addr_tail};
  auto res = donkey::identify_with_references(set, image, file, analysis, starts, {});
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  EXPECT_EQ(res.value().resolved_by_references, 3U);
  EXPECT_GE(res.value().iterations, 2U);

  auto find_match = [&](std::uint64_t addr) -> const SignatureMatch* {
    for (const auto& m : res.value().matches) {
      if (m.address == addr) return &m;
    }
    return nullptr;
  };
  const SignatureMatch* m_leaf = find_match(addr_leaf);
  ASSERT_NE(m_leaf, nullptr);
  EXPECT_EQ(m_leaf->name, "leaf_x");
  EXPECT_EQ(m_leaf->provenance, "signature testlib 1.0");
  const SignatureMatch* m_wrap = find_match(addr_wrap);
  ASSERT_NE(m_wrap, nullptr);
  EXPECT_EQ(m_wrap->name, "wrap_a");
  EXPECT_FALSE(m_wrap->ambiguous);
  EXPECT_EQ(m_wrap->provenance, "signature testlib 1.0 (callee-disambiguated)");
  const SignatureMatch* m_outer = find_match(addr_outer);
  ASSERT_NE(m_outer, nullptr);
  EXPECT_EQ(m_outer->name, "outer_a");
  EXPECT_FALSE(m_outer->ambiguous);
  const SignatureMatch* m_tail = find_match(addr_tail);
  ASSERT_NE(m_tail, nullptr);
  EXPECT_EQ(m_tail->name, "wrap_b");
  EXPECT_FALSE(m_tail->ambiguous);

  // Ordering `addr_outer` before `addr_wrap` requires cross-pass propagation: iteration 1 resolves
  // `wrap_a` and `wrap_b`, iteration 2 resolves `outer_a`, and iteration 3 confirms convergence.
  {
    const std::vector<std::uint64_t> reversed_starts{addr_outer, addr_wrap, addr_leaf, addr_tail};
    auto r_full = donkey::identify_with_references(set, image, file, analysis, reversed_starts, {});
    ASSERT_TRUE(r_full.has_value()) << r_full.diagnostic().message;
    EXPECT_EQ(r_full.value().resolved_by_references, 3U);
    EXPECT_EQ(r_full.value().iterations, 3U);
    auto find_in = [](const donkey::SignatureDisambiguationResult& out,
                      std::uint64_t addr) -> const SignatureMatch* {
      for (const auto& m : out.matches) {
        if (m.address == addr) return &m;
      }
      return nullptr;
    };
    const SignatureMatch* outer_full = find_in(r_full.value(), addr_outer);
    const SignatureMatch* wrap_full = find_in(r_full.value(), addr_wrap);
    const SignatureMatch* tail_full = find_in(r_full.value(), addr_tail);
    ASSERT_NE(outer_full, nullptr);
    ASSERT_NE(wrap_full, nullptr);
    ASSERT_NE(tail_full, nullptr);
    EXPECT_EQ(outer_full->name, "outer_a");
    EXPECT_FALSE(outer_full->ambiguous);
    EXPECT_EQ(wrap_full->name, "wrap_a");
    EXPECT_FALSE(wrap_full->ambiguous);
    EXPECT_EQ(tail_full->name, "wrap_b");
    EXPECT_FALSE(tail_full->ambiguous);

    donkey::SignatureDisambiguationOptions one_pass;
    one_pass.max_iterations = 1;
    auto r_one = donkey::identify_with_references(set, image, file, analysis, reversed_starts, {},
                                                  {}, one_pass);
    ASSERT_TRUE(r_one.has_value()) << r_one.diagnostic().message;
    EXPECT_EQ(r_one.value().resolved_by_references, 2U);
    EXPECT_EQ(r_one.value().iterations, 1U);
    const SignatureMatch* wrap_one = find_in(r_one.value(), addr_wrap);
    const SignatureMatch* outer_one = find_in(r_one.value(), addr_outer);
    ASSERT_NE(wrap_one, nullptr);
    ASSERT_NE(outer_one, nullptr);
    EXPECT_EQ(wrap_one->name, "wrap_a");
    EXPECT_FALSE(wrap_one->ambiguous);
    EXPECT_TRUE(outer_one->ambiguous);
  }

  // Refuses to guess when an outgoing target is unnamed.
  {
    donkey::AnalysisResult unnamed_analysis;
    unnamed_analysis.call_graph.edges.push_back({addr_wrap, addr_ext + 0x100, addr_wrap + 4});
    auto r = donkey::identify_with_references(set_for({wrap_a.value(), wrap_b.value()}), image,
                                              file, unnamed_analysis,
                                              std::vector<std::uint64_t>{addr_wrap}, {});
    ASSERT_TRUE(r.has_value());
    ASSERT_EQ(r.value().matches.size(), 1U);
    EXPECT_TRUE(r.value().matches[0].ambiguous);
    EXPECT_EQ(r.value().resolved_by_references, 0U);
  }

  // Refuses to guess when the caller has an unresolved indirect call.
  {
    donkey::AnalysisResult indirect_analysis;
    indirect_analysis.call_graph.edges.push_back({addr_wrap, addr_ext, addr_wrap + 4});
    indirect_analysis.call_graph.unresolved.push_back({addr_wrap, addr_wrap + 8});
    auto r = donkey::identify_with_references(set_for({wrap_a.value(), wrap_b.value()}), image,
                                              file, indirect_analysis,
                                              std::vector<std::uint64_t>{addr_wrap}, {});
    ASSERT_TRUE(r.has_value());
    ASSERT_EQ(r.value().matches.size(), 1U);
    EXPECT_TRUE(r.value().matches[0].ambiguous);
  }

  // Refuses to guess when a distinct-name rival candidate has empty callees:
  // (a) annotated rival's callee matches (both survive), and
  // (b) annotated rival is eliminated leaving only an unannotated candidate (no positive match).
  {
    auto rival_empty = donkey::make_signature(wrapper_body, "wrap_unannotated");
    ASSERT_TRUE(rival_empty.has_value());
    donkey::AnalysisResult known_analysis;
    known_analysis.call_graph.edges.push_back({addr_wrap, addr_leaf, addr_wrap + 4});
    const std::map<std::uint64_t, std::string> leaf_names{{addr_leaf, "leaf_x"}};
    auto r = donkey::identify_with_references(
        set_for({wrap_a.value(), rival_empty.value()}), image, file, known_analysis,
        std::vector<std::uint64_t>{addr_wrap}, {}, leaf_names);
    ASSERT_TRUE(r.has_value());
    ASSERT_EQ(r.value().matches.size(), 1U);
    EXPECT_TRUE(r.value().matches[0].ambiguous);

    donkey::AnalysisResult elim_analysis;
    elim_analysis.call_graph.edges.push_back({addr_wrap, addr_ext, addr_wrap + 4});
    auto r2 = donkey::identify_with_references(set_for({wrap_a.value(), rival_empty.value()}),
                                               image, file, elim_analysis,
                                               std::vector<std::uint64_t>{addr_wrap}, {});
    ASSERT_TRUE(r2.has_value());
    ASSERT_EQ(r2.value().matches.size(), 1U);
    EXPECT_TRUE(r2.value().matches[0].ambiguous);
    EXPECT_EQ(r2.value().resolved_by_references, 0U);
  }

  // Skips user-named addresses and rejects architecture mismatch.
  {
    auto skipped = donkey::identify_with_references(set, image, file, analysis,
                                                    std::vector<std::uint64_t>{addr_wrap},
                                                    std::vector<std::uint64_t>{addr_wrap});
    ASSERT_TRUE(skipped.has_value());
    EXPECT_TRUE(skipped.value().matches.empty());

    SignatureSet wrong_arch = set;
    wrong_arch.architecture = "aarch64";
    auto bad = donkey::identify_with_references(wrong_arch, image, file, analysis, starts, {});
    EXPECT_FALSE(bad.has_value());
    EXPECT_EQ(bad.diagnostic().code, "sig.architecture");
  }
}

TEST(Signatures, IndirectInstructionAndGrowingTargetNamesPreventOrderDependentPruning) {
  const auto body_c = function_bytes(24, 11);
  const auto body_t = function_bytes(20, 13);
  const auto body_l = function_bytes(16, 17);

  std::vector<std::byte> file(96, std::byte{0x90});
  const std::uint64_t addr_c = kBase;
  const std::uint64_t addr_t = kBase + 32;
  const std::uint64_t addr_l = kBase + 64;
  std::copy(body_c.begin(), body_c.end(), file.begin());
  std::copy(body_t.begin(), body_t.end(), file.begin() + 32);
  std::copy(body_l.begin(), body_l.end(), file.begin() + 64);

  // 1) Indirect call in analysis.instructions (without call_graph.unresolved, e.g.
  //    build_control_flow=false or orphaned call site) must keep the group ambiguous.
  {
    auto sig_x = donkey::make_signature(body_c, "fn_x");
    auto sig_y = donkey::make_signature(body_c, "fn_y");
    ASSERT_TRUE(sig_x.has_value() && sig_y.has_value());
    sig_x.value().callees = {"leaf_l"};
    sig_y.value().callees = {"other"};

    BinaryImage image = image_of(file.size());
    donkey::Symbol sym_l;
    sym_l.name = "leaf_l";
    sym_l.address = addr_l;
    image.symbols.push_back(sym_l);

    donkey::AnalysisResult no_cfg;
    no_cfg.xrefs.push_back({addr_c + 4, addr_l, donkey::XrefKind::Call});
    donkey::Instruction ind;
    ind.address = addr_c + 10;
    ind.classification = donkey::InstructionClass::Call;
    // No direct_target => indirect call inside matched body.
    no_cfg.instructions.push_back(ind);

    auto r = donkey::identify_with_references(set_for({sig_x.value(), sig_y.value()}), image, file,
                                              no_cfg, std::vector<std::uint64_t>{addr_c}, {});
    ASSERT_TRUE(r.has_value());
    ASSERT_EQ(r.value().matches.size(), 1U);
    EXPECT_TRUE(r.value().matches[0].ambiguous);
    EXPECT_EQ(r.value().resolved_by_references, 0U);
  }

  // 2) Caller C calls target T which initially has symbol `target_old`, while T's ambiguous
  //    signatures resolve via leaf L to `target_new`. Result must stay ambiguous regardless of
  //    whether `starts` orders `{C, T}` or `{T, C}`.
  {
    auto caller_a = donkey::make_signature(body_c, "caller_a");
    auto caller_b = donkey::make_signature(body_c, "caller_b");
    auto target_new = donkey::make_signature(body_t, "target_new");
    auto target_other = donkey::make_signature(body_t, "target_other");
    auto leaf_l = donkey::make_signature(body_l, "leaf_l");
    ASSERT_TRUE(caller_a.has_value() && caller_b.has_value() && target_new.has_value() &&
                target_other.has_value() && leaf_l.has_value());
    caller_a.value().callees = {"target_old"};
    caller_b.value().callees = {"target_new"};
    target_new.value().callees = {"leaf_l"};
    target_other.value().callees = {"nonexistent"};

    BinaryImage image = image_of(file.size());
    donkey::Symbol sym_old;
    sym_old.name = "target_old";
    sym_old.address = addr_t;
    image.symbols.push_back(sym_old);

    donkey::AnalysisResult analysis;
    analysis.call_graph.edges.push_back({addr_c, addr_t, addr_c + 4});
    analysis.call_graph.edges.push_back({addr_t, addr_l, addr_t + 4});

    const SignatureSet set = set_for({caller_a.value(), caller_b.value(), target_new.value(),
                                      target_other.value(), leaf_l.value()});
    for (const std::vector<std::uint64_t>& order :
         {std::vector<std::uint64_t>{addr_c, addr_t, addr_l},
          std::vector<std::uint64_t>{addr_l, addr_t, addr_c}}) {
      auto r = donkey::identify_with_references(set, image, file, analysis, order, {});
      ASSERT_TRUE(r.has_value());
      const SignatureMatch* mc = nullptr;
      const SignatureMatch* mt = nullptr;
      for (const auto& m : r.value().matches) {
        if (m.address == addr_c) mc = &m;
        if (m.address == addr_t) mt = &m;
      }
      ASSERT_NE(mc, nullptr);
      ASSERT_NE(mt, nullptr);
      EXPECT_FALSE(mt->ambiguous);
      EXPECT_EQ(mt->name, "target_new");
      EXPECT_TRUE(mc->ambiguous);
      EXPECT_EQ(mc->candidates, 2U);
    }
  }

  // 3) Self-recursive ambiguous target whose initial name is `old`, with candidate `new` requiring
  //    `old` and rival `rival` requiring `new`: promoting `new` would expand its own name set, so
  //    it must stay ambiguous conservatively.
  {
    auto self_new = donkey::make_signature(body_t, "new");
    auto self_rival = donkey::make_signature(body_t, "rival");
    ASSERT_TRUE(self_new.has_value() && self_rival.has_value());
    self_new.value().callees = {"old"};
    self_rival.value().callees = {"new"};

    BinaryImage image = image_of(file.size());
    donkey::Symbol sym_old;
    sym_old.name = "old";
    sym_old.address = addr_t;
    image.symbols.push_back(sym_old);

    donkey::AnalysisResult analysis;
    analysis.call_graph.edges.push_back({addr_t, addr_t, addr_t + 4});
    auto r =
        donkey::identify_with_references(set_for({self_new.value(), self_rival.value()}), image,
                                         file, analysis, std::vector<std::uint64_t>{addr_t}, {});
    ASSERT_TRUE(r.has_value());
    ASSERT_EQ(r.value().matches.size(), 1U);
    EXPECT_TRUE(r.value().matches[0].ambiguous);
    EXPECT_EQ(r.value().matches[0].candidates, 2U);
    EXPECT_EQ(r.value().resolved_by_references, 0U);
  }

  // 4) Truncated/partial analysis (e.g. build_control_flow=false and max_instructions=1) must
  //    conservatively skip reference pruning rather than treating unanalysed calls as absent.
  {
    auto sig_a = donkey::make_signature(body_c, "trunc_a");
    auto sig_b = donkey::make_signature(body_c, "trunc_b");
    ASSERT_TRUE(sig_a.has_value() && sig_b.has_value());
    sig_a.value().callees = {"leaf_l"};
    sig_b.value().callees = {"leaf_l", "leaf_missing"};

    BinaryImage image = image_of(file.size());
    donkey::Symbol sym_l;
    sym_l.name = "leaf_l";
    sym_l.address = addr_l;
    image.symbols.push_back(sym_l);

    donkey::AnalysisResult partial_analysis;
    partial_analysis.partial = true;
    partial_analysis.xrefs.push_back({addr_c + 4, addr_l, donkey::XrefKind::Call});
    auto r =
        donkey::identify_with_references(set_for({sig_a.value(), sig_b.value()}), image, file,
                                         partial_analysis, std::vector<std::uint64_t>{addr_c}, {});
    ASSERT_TRUE(r.has_value());
    ASSERT_EQ(r.value().matches.size(), 1U);
    EXPECT_TRUE(r.value().matches[0].ambiguous);
    EXPECT_EQ(r.value().matches[0].candidates, 2U);
    EXPECT_EQ(r.value().resolved_by_references, 0U);
    EXPECT_EQ(r.value().iterations, 0U);
  }

  // 5) Xref-only self-call (build_control_flow=false, no call_graph.edges) must keep the
  //    self-recursive ambiguous caller ambiguous instead of discarding the Call xref as internal.
  {
    auto self_new = donkey::make_signature(body_t, "new");
    auto self_rival = donkey::make_signature(body_t, "rival");
    ASSERT_TRUE(self_new.has_value() && self_rival.has_value());
    self_new.value().callees = {"old", "leaf_l"};
    self_rival.value().callees = {"new", "leaf_l"};

    BinaryImage image = image_of(file.size());
    donkey::Symbol sym_old;
    sym_old.name = "old";
    sym_old.address = addr_t;
    donkey::Symbol sym_l;
    sym_l.name = "leaf_l";
    sym_l.address = addr_l;
    image.symbols.push_back(sym_old);
    image.symbols.push_back(sym_l);

    donkey::AnalysisResult xref_only;
    xref_only.xrefs.push_back({addr_t + 4, addr_t, donkey::XrefKind::Call});
    xref_only.xrefs.push_back({addr_t + 8, addr_l, donkey::XrefKind::Call});
    auto r =
        donkey::identify_with_references(set_for({self_new.value(), self_rival.value()}), image,
                                         file, xref_only, std::vector<std::uint64_t>{addr_t}, {});
    ASSERT_TRUE(r.has_value());
    ASSERT_EQ(r.value().matches.size(), 1U);
    EXPECT_TRUE(r.value().matches[0].ambiguous);
    EXPECT_EQ(r.value().matches[0].candidates, 2U);
    EXPECT_EQ(r.value().resolved_by_references, 0U);
  }
}
