#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/archive.h"
#include "donkey/binary/image.h"

namespace {

std::string padded(const std::string& text, std::size_t width) {
  std::string field = text;
  field.resize(width, ' ');
  return field;
}

/// One 60-byte member header. The size field is the size of the data written after it.
std::string header(const std::string& name, std::uint64_t size, const std::string& date = "0",
                   const std::string& mode = "100644") {
  std::string text;
  text += padded(name, 16);
  text += padded(date, 12);
  text += padded("0", 6);
  text += padded("0", 6);
  text += padded(mode, 8);
  text += padded(std::to_string(size), 10);
  text += "`\n";
  return text;
}

/// A member: its header and data, with the padding that makes the data even-length.
std::string member(const std::string& name, const std::string& data) {
  std::string text = header(name, data.size()) + data;
  if (data.size() % 2 != 0) {
    text += '\n';
  }
  return text;
}

std::string archive_of(const std::vector<std::string>& members) {
  std::string text = "!<arch>\n";
  for (const std::string& piece : members) {
    text += piece;
  }
  return text;
}

std::span<const std::byte> bytes_of(const std::string& text) {
  return std::span<const std::byte>(reinterpret_cast<const std::byte*>(text.data()), text.size());
}

std::string data_at(const std::string& archive, const donkey::ArchiveMember& member) {
  return archive.substr(static_cast<std::size_t>(member.offset),
                        static_cast<std::size_t>(member.size));
}

}  // namespace

TEST(Archive, ListsSystemVAndGnuNamesAndResolvesLongNames) {
  // A symbol table, the long-name table, a member whose name is a table reference, and
  // a short name with a trailing slash.
  const std::string long_names = "averyveryverylongobjectname.o/\n";
  const std::string text = archive_of({
      member("/", std::string(4, '\0')),
      member("//", long_names),
      member("/0", "obj"),
      member("short.o/", "x"),
  });
  const auto index = donkey::read_archive(bytes_of(text));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_FALSE(index.value().partial) << index.value().note;
  ASSERT_EQ(index.value().members.size(), 4U);

  const auto& members = index.value().members;
  EXPECT_EQ(members[0].kind, donkey::ArchiveMemberKind::SymbolTable);
  EXPECT_EQ(members[1].kind, donkey::ArchiveMemberKind::LongNames);
  EXPECT_EQ(members[2].name, "averyveryverylongobjectname.o");
  EXPECT_EQ(members[2].kind, donkey::ArchiveMemberKind::Object);
  EXPECT_EQ(data_at(text, members[2]), "obj");
  EXPECT_EQ(members[3].name, "short.o");
  EXPECT_EQ(data_at(text, members[3]), "x");
}

TEST(Archive, ReadsBsdNamesFromTheStartOfTheMemberData) {
  // "#1/12": the first 12 bytes of the data are the name, which is included in the size.
  const std::string text = archive_of({
      header("#1/12", 12 + 5) + "bsd_object.o" + "hello" + "\n",
  });
  const auto index = donkey::read_archive(bytes_of(text));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  ASSERT_EQ(index.value().members.size(), 1U);
  const auto& member_entry = index.value().members.front();
  EXPECT_EQ(member_entry.name, "bsd_object.o");
  EXPECT_EQ(member_entry.size, 5U);
  EXPECT_EQ(data_at(text, member_entry), "hello");
}

TEST(Archive, PaddingKeepsTheNextHeaderAligned) {
  // An odd-length member is followed by a pad byte; the next header must still be found.
  const std::string text = archive_of({member("odd.o/", "abc"), member("next.o/", "de")});
  const auto index = donkey::read_archive(bytes_of(text));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  ASSERT_EQ(index.value().members.size(), 2U);
  EXPECT_EQ(index.value().members[0].name, "odd.o");
  EXPECT_EQ(index.value().members[1].name, "next.o");
  EXPECT_EQ(data_at(text, index.value().members[1]), "de");
}

TEST(Archive, ReadsDateAndModeAndTreatsBlankFieldsAsZero) {
  const std::string text = archive_of({
      header("a.o/", 1, "1700000000", "100755") + "x" + "\n",
      header("b.o/", 1, "", "") + "y" + "\n",
  });
  const auto index = donkey::read_archive(bytes_of(text));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  ASSERT_EQ(index.value().members.size(), 2U);
  EXPECT_EQ(index.value().members[0].modified, 1700000000U);
  EXPECT_EQ(index.value().members[0].mode, 0100755U);
  EXPECT_EQ(index.value().members[1].modified, 0U);
  EXPECT_EQ(index.value().members[1].mode, 0U);
}

TEST(Archive, EmptyArchiveHasNoMembers) {
  const auto index = donkey::read_archive(bytes_of("!<arch>\n"));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().members.empty());
  EXPECT_FALSE(index.value().partial);
}

TEST(Archive, RefusesAFileThatIsNotAnArchive) {
  const auto index = donkey::read_archive(bytes_of("not an archive at all"));
  ASSERT_FALSE(index.has_value());
  EXPECT_EQ(index.diagnostic().code, "archive.bad_magic");
}

TEST(Archive, KeepsTheMembersBeforeATruncatedHeader) {
  const std::string text = archive_of({member("first.o/", "1")}) + "garbage!!";
  const auto index = donkey::read_archive(bytes_of(text));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  EXPECT_NE(index.value().note.find("truncated"), std::string::npos) << index.value().note;
  ASSERT_EQ(index.value().members.size(), 1U);
  EXPECT_EQ(index.value().members.front().name, "first.o");
}

TEST(Archive, StopsAtAMemberThatRunsPastTheEnd) {
  // The header claims 100 bytes of data; only 3 follow.
  const std::string text = archive_of({member("ok.o/", "1"), header("big.o/", 100) + "abc"});
  const auto index = donkey::read_archive(bytes_of(text));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  EXPECT_NE(index.value().note.find("past the end"), std::string::npos) << index.value().note;
  EXPECT_EQ(index.value().members.size(), 1U);
}

TEST(Archive, RejectsAHeaderWithoutItsTerminator) {
  std::string bad = header("bad.o/", 1) + "x" + "\n";
  bad[58] = 'X';  // the terminator is "`\n"
  const auto index = donkey::read_archive(bytes_of(archive_of({bad})));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  EXPECT_TRUE(index.value().members.empty());
}

TEST(Archive, MemberLimitIsEnforced) {
  const std::string text = archive_of({member("a.o/", "1"), member("b.o/", "2")});
  donkey::ArchiveOptions options;
  options.max_members = 1;
  const auto index = donkey::read_archive(bytes_of(text), options);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  EXPECT_EQ(index.value().members.size(), 1U);
  EXPECT_NE(index.value().note.find("member limit"), std::string::npos) << index.value().note;
}

TEST(Archive, NamesAreSanitized) {
  // A control byte in a name must not reach the output as a control byte.
  std::string name = "bad";
  name += '\x01';
  name += "name.o/";
  const auto index = donkey::read_archive(bytes_of(archive_of({member(name, "z")})));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  ASSERT_EQ(index.value().members.size(), 1U);
  for (const char c : index.value().members.front().name) {
    EXPECT_GE(static_cast<unsigned char>(c), 0x20U);
  }
}

TEST(Archive, FindsAndExtractsSystemVGnuAndBsdMembers) {
  const std::string text = archive_of({
      member("/", std::string(4, '\0')),
      member("//", "verylongobjectname.o/\n"),
      member("/0", "gnu-payload"),
      member("short.o/", "sysv-payload"),
      header("#1/12", 12 + 11) + "bsd_object.o" + "bsd-payload" + "\n",
  });
  const auto bytes = bytes_of(text);
  const auto index = donkey::read_archive(bytes);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;

  auto to_string = [](std::span<const std::byte> s) {
    return std::string(reinterpret_cast<const char*>(s.data()), s.size());
  };

  auto gnu_m = donkey::find_archive_member(index.value(), "verylongobjectname.o");
  ASSERT_TRUE(gnu_m.has_value()) << gnu_m.diagnostic().code;
  auto gnu_bytes = donkey::extract_archive_member(bytes, *gnu_m.value());
  ASSERT_TRUE(gnu_bytes.has_value()) << gnu_bytes.diagnostic().code;
  EXPECT_EQ(to_string(gnu_bytes.value()), "gnu-payload");

  auto sysv_m = donkey::find_archive_member(index.value(), "short.o");
  ASSERT_TRUE(sysv_m.has_value());
  auto sysv_bytes = donkey::extract_archive_member(bytes, *sysv_m.value());
  ASSERT_TRUE(sysv_bytes.has_value());
  EXPECT_EQ(to_string(sysv_bytes.value()), "sysv-payload");

  auto bsd_m = donkey::find_archive_member(index.value(), "bsd_object.o");
  ASSERT_TRUE(bsd_m.has_value());
  auto bsd_bytes = donkey::extract_archive_member(bytes, *bsd_m.value());
  ASSERT_TRUE(bsd_bytes.has_value());
  EXPECT_EQ(to_string(bsd_bytes.value()), "bsd-payload");
}

TEST(Archive, ExtractsAndParsesRealFixtureObjectMember) {
  const std::string path = std::string(DONKEY_FIXTURE_DIR) + "/sig/gen/libsigfuncs.a";
  std::ifstream file(path, std::ios::binary);
  ASSERT_TRUE(file.is_open()) << path;
  const std::vector<char> raw((std::istreambuf_iterator<char>(file)),
                              std::istreambuf_iterator<char>());
  std::vector<std::byte> archive_bytes;
  archive_bytes.reserve(raw.size());
  for (const char c : raw) {
    archive_bytes.push_back(static_cast<std::byte>(c));
  }

  const auto index = donkey::read_archive(archive_bytes);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  const donkey::ArchiveMember* first_obj = nullptr;
  for (const donkey::ArchiveMember& m : index.value().members) {
    if (m.kind == donkey::ArchiveMemberKind::Object) {
      first_obj = &m;
      break;
    }
  }
  ASSERT_NE(first_obj, nullptr);

  auto found = donkey::find_archive_member(index.value(), first_obj->name);
  ASSERT_TRUE(found.has_value()) << found.diagnostic().code;
  auto payload = donkey::extract_archive_member(archive_bytes, *found.value());
  ASSERT_TRUE(payload.has_value()) << payload.diagnostic().code;

  auto parsed = donkey::parse_binary(payload.value(), first_obj->name);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().code << ": "
                                  << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().format, donkey::BinaryFormat::Elf);
  EXPECT_EQ(parsed.value().architecture, donkey::Architecture::X86_64);
  EXPECT_EQ(parsed.value().bits, 64U);
  EXPECT_FALSE(parsed.value().sections.empty());
}

TEST(Archive, RefusesInvalidAmbiguousNonObjectAndOutOfBoundsExtraction) {
  const std::string text = archive_of({
      member("/", std::string(4, '\0')),
      member("dup.o/", "one"),
      member("dup.o/", "two"),
  });
  const auto bytes = bytes_of(text);
  const auto index = donkey::read_archive(bytes);
  ASSERT_TRUE(index.has_value());

  EXPECT_EQ(donkey::find_archive_member(index.value(), "").diagnostic().code,
            "archive.invalid_selector");
  EXPECT_EQ(donkey::find_archive_member(index.value(), "#").diagnostic().code,
            "archive.invalid_selector");
  EXPECT_EQ(donkey::find_archive_member(index.value(), "#abc").diagnostic().code,
            "archive.invalid_selector");
  EXPECT_EQ(donkey::find_archive_member(index.value(), "#999").diagnostic().code,
            "archive.member_not_found");
  EXPECT_EQ(donkey::find_archive_member(index.value(), "missing.o").diagnostic().code,
            "archive.member_not_found");
  EXPECT_EQ(donkey::find_archive_member(index.value(), "#0").diagnostic().code,
            "archive.not_an_object");
  EXPECT_EQ(donkey::find_archive_member(index.value(), "dup.o").diagnostic().code,
            "archive.ambiguous_member");
  donkey::ArchiveIndex cut = index.value();
  cut.partial = true;
  EXPECT_EQ(donkey::find_archive_member(cut, "dup.o").diagnostic().code,
            "archive.ambiguous_member");
  cut.members.pop_back();
  EXPECT_EQ(donkey::find_archive_member(cut, "dup.o").diagnostic().code,
            "archive.incomplete_index");
  EXPECT_TRUE(donkey::find_archive_member(cut, "#1").has_value());

  auto m2 = donkey::find_archive_member(index.value(), "#2");
  ASSERT_TRUE(m2.has_value());
  auto p2 = donkey::extract_archive_member(bytes, *m2.value());
  ASSERT_TRUE(p2.has_value());
  EXPECT_EQ(std::string(reinterpret_cast<const char*>(p2.value().data()), p2.value().size()),
            "two");

  auto too_large = donkey::extract_archive_member(bytes, *m2.value(), 2);
  EXPECT_FALSE(too_large.has_value());
  EXPECT_EQ(too_large.diagnostic().code, "archive.member_too_large");

  donkey::ArchiveMember bad_oob;
  bad_oob.offset = std::numeric_limits<std::uint64_t>::max() - 1;
  bad_oob.size = 4;
  auto oob = donkey::extract_archive_member(bytes, bad_oob);
  EXPECT_FALSE(oob.has_value());
  EXPECT_EQ(oob.diagnostic().code, "archive.member_out_of_bounds");
}
