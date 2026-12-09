#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "donkey/analysis/signature_gen.h"
#include "donkey/analysis/signatures.h"
#include "donkey/binary/image.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/" + name;
}

// Reads a fixture in chunks. An istreambuf_iterator read trips a GCC -O3 null-dereference
// diagnostic inside libstdc++, which the Release build treats as an error.
std::vector<std::byte> read_fixture(const std::string& name) {
  std::ifstream file(fixture(name), std::ios::binary);
  std::vector<std::byte> bytes;
  char buffer[4096];
  while (file) {
    file.read(buffer, sizeof(buffer));
    const auto count = static_cast<std::size_t>(file.gcount());
    for (std::size_t i = 0; i < count; ++i) {
      bytes.push_back(static_cast<std::byte>(buffer[i]));
    }
  }
  return bytes;
}

const donkey::Signature* signature_named(const donkey::SignatureGenResult& result,
                                         const std::string& name) {
  for (const donkey::Signature& signature : result.set.signatures) {
    if (signature.name == name) {
      return &signature;
    }
  }
  return nullptr;
}

std::uint16_t read_u16(const std::vector<std::byte>& bytes, std::size_t offset) {
  return static_cast<std::uint16_t>(
      std::to_integer<std::uint8_t>(bytes[offset]) |
      (static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[offset + 1])) << 8U));
}

std::uint32_t read_u32(const std::vector<std::byte>& bytes, std::size_t offset) {
  return static_cast<std::uint32_t>(read_u16(bytes, offset)) |
         (static_cast<std::uint32_t>(read_u16(bytes, offset + 2)) << 16U);
}

std::uint64_t read_u64(const std::vector<std::byte>& bytes, std::size_t offset) {
  return static_cast<std::uint64_t>(read_u32(bytes, offset)) |
         (static_cast<std::uint64_t>(read_u32(bytes, offset + 4)) << 32U);
}

void write_u16(std::vector<std::byte>& bytes, std::size_t offset, std::uint16_t value) {
  bytes[offset] = static_cast<std::byte>(value & 0xffU);
  bytes[offset + 1] = static_cast<std::byte>((value >> 8U) & 0xffU);
}

void write_u32(std::vector<std::byte>& bytes, std::size_t offset, std::uint32_t value) {
  write_u16(bytes, offset, static_cast<std::uint16_t>(value & 0xffffU));
  write_u16(bytes, offset + 2, static_cast<std::uint16_t>(value >> 16U));
}

void write_u64(std::vector<std::byte>& bytes, std::size_t offset, std::uint64_t value) {
  write_u32(bytes, offset, static_cast<std::uint32_t>(value & 0xffffffffU));
  write_u32(bytes, offset + 4, static_cast<std::uint32_t>(value >> 32U));
}

donkey::SignatureGenOptions library_options() {
  donkey::SignatureGenOptions options;
  options.library = "sigfuncs";
  options.version = "1.0";
  options.license = "MIT";
  return options;
}

}  // namespace

// The fixture library is sig/gen/sigfuncs.c built with -ffunction-sections into an object and an
// archive (sig/gen/PROVENANCE.md). Its functions are sig_add, sig_mul, sig_lookup and
// sig_call_external (global) and sig_local (static, named too: a static body that is byte-identical
// to a global one is then ambiguous, not named after the global). sig_table is data: not named.
TEST(SignatureGen, NamesTheFunctionsOfAnArchiveIncludingTheStaticOnes) {
  const std::vector<std::byte> archive = read_fixture("sig/gen/libsigfuncs.a");
  auto generated = donkey::generate_signatures(archive, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::SignatureGenResult& result = generated.value();
  std::set<std::string> names;
  for (const donkey::Signature& signature : result.set.signatures) {
    names.insert(signature.name);
  }
  EXPECT_EQ(names, (std::set<std::string>{"sig_add", "sig_mul", "sig_lookup", "sig_call_external",
                                          "sig_local"}));
  EXPECT_EQ(result.functions, 5U);
  EXPECT_EQ(result.skipped, 0U);
  EXPECT_FALSE(result.partial);
  EXPECT_TRUE(result.notes.empty());
  EXPECT_EQ(result.set.library, "sigfuncs");
  EXPECT_EQ(result.set.version, "1.0");
  EXPECT_EQ(result.set.license, "MIT");
  EXPECT_EQ(result.set.architecture, "x86_64");
}

// The length of each signature is the symbol's size as the object file itself records it. The
// oracle is the loader's reading of the same object, which keeps every symbol's size.
TEST(SignatureGen, EachLengthIsTheSizeOfItsSymbolInTheObject) {
  const std::vector<std::byte> object = read_fixture("sig/gen/sigfuncs.o");
  auto generated = donkey::generate_signatures(object, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  auto loaded = donkey::load_binary(fixture("sig/gen/sigfuncs.o"));
  ASSERT_TRUE(loaded.has_value());
  std::size_t checked = 0;
  for (const donkey::Symbol& symbol : loaded.value().image.symbols) {
    if (symbol.kind != donkey::SymbolKind::Function || !symbol.exported || symbol.size == 0) {
      continue;
    }
    const donkey::Signature* signature = signature_named(generated.value(), symbol.name);
    ASSERT_NE(signature, nullptr) << symbol.name;
    EXPECT_EQ(signature->length, symbol.size) << symbol.name;
    ++checked;
  }
  EXPECT_EQ(checked, 4U);
}

// The bytes a relocation patches are wildcards, at the offsets the object's relocations name
// (readelf -r sigfuncs.o): sig_call_external has its call displacement at 2, and sig_lookup has its
// call to the local helper at 7 and its table address at 14. A function with no relocations has
// none.
TEST(SignatureGen, RelocatedBytesBecomeWildcards) {
  const std::vector<std::byte> archive = read_fixture("sig/gen/libsigfuncs.a");
  auto generated = donkey::generate_signatures(archive, library_options());
  ASSERT_TRUE(generated.has_value());
  const donkey::Signature* call = signature_named(generated.value(), "sig_call_external");
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->wildcards.size(), 1U);
  EXPECT_EQ(call->wildcards[0].offset, 2U);
  EXPECT_EQ(call->wildcards[0].length, 4U);

  const donkey::Signature* lookup = signature_named(generated.value(), "sig_lookup");
  ASSERT_NE(lookup, nullptr);
  ASSERT_EQ(lookup->wildcards.size(), 2U);
  EXPECT_EQ(lookup->wildcards[0].offset, 7U);
  EXPECT_EQ(lookup->wildcards[0].length, 4U);
  EXPECT_EQ(lookup->wildcards[1].offset, 14U);
  EXPECT_EQ(lookup->wildcards[1].length, 4U);

  const donkey::Signature* add = signature_named(generated.value(), "sig_add");
  ASSERT_NE(add, nullptr);
  EXPECT_TRUE(add->wildcards.empty());
}

TEST(SignatureGen, TheSetReadsBackInItsCanonicalForm) {
  const std::vector<std::byte> archive = read_fixture("sig/gen/libsigfuncs.a");
  auto generated = donkey::generate_signatures(archive, library_options());
  ASSERT_TRUE(generated.has_value());
  const std::string text = donkey::write_signature_set(generated.value().set);
  auto parsed = donkey::parse_signature_set(text);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().code << ": "
                                  << parsed.diagnostic().message;
  EXPECT_EQ(donkey::write_signature_set(parsed.value()), text);
}

// The generated signatures name the functions of the program that links the library, and nothing
// else. The program's own functions (sig_external, _start) and its data are not named. The program
// is sig/gen/sig_static, linked with -nostdlib -ffunction-sections, so the linker has changed the
// call and address fields that the object's relocations describe.
TEST(SignatureGen, AMatchInTheLinkedProgramNamesTheLibraryFunctionsAndNoOther) {
  const std::vector<std::byte> archive = read_fixture("sig/gen/libsigfuncs.a");
  auto generated = donkey::generate_signatures(archive, library_options());
  ASSERT_TRUE(generated.has_value());
  auto program = donkey::load_binary(fixture("sig/gen/sig_static"));
  ASSERT_TRUE(program.has_value()) << program.diagnostic().code;

  std::vector<donkey::SignatureFunction> functions;
  for (const donkey::Symbol& symbol : program.value().image.symbols) {
    if (symbol.kind == donkey::SymbolKind::Function && symbol.size != 0) {
      functions.push_back(donkey::SignatureFunction{symbol.address, symbol.address + symbol.size});
    }
  }
  ASSERT_FALSE(functions.empty());
  auto matches = donkey::identify_functions(generated.value().set, program.value().image,
                                            program.value().data, functions, {});
  ASSERT_TRUE(matches.has_value()) << matches.diagnostic().code;

  std::map<std::uint64_t, std::string> named;
  for (const donkey::SignatureMatch& match : matches.value()) {
    EXPECT_FALSE(match.ambiguous) << match.address;
    if (!match.name.empty()) {
      named[match.address] = match.name;
    }
  }
  std::set<std::string> names;
  for (const auto& [address, name] : named) {
    names.insert(name);
  }
  // sig_local is linked in and called, so the static copy is named too.
  EXPECT_EQ(names, (std::set<std::string>{"sig_add", "sig_mul", "sig_lookup", "sig_call_external",
                                          "sig_local"}));
  for (const donkey::Symbol& symbol : program.value().image.symbols) {
    if (symbol.name == "sig_external" || symbol.name == "_start") {
      EXPECT_EQ(named.count(symbol.address), 0U) << symbol.name;
    }
  }
}

TEST(SignatureGen, AFileThatIsNeitherAnObjectNorAnArchiveIsRefused) {
  const std::vector<std::byte> text = {std::byte{'h'}, std::byte{'e'}, std::byte{'l'},
                                       std::byte{'l'}, std::byte{'o'}, std::byte{'\n'},
                                       std::byte{'x'}, std::byte{'y'}, std::byte{'z'},
                                       std::byte{'!'}, std::byte{'!'}, std::byte{'!'}};
  auto refused = donkey::generate_signatures(text, library_options());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.input");
}

TEST(SignatureGen, AnExecutableIsNotARelocatableObject) {
  const std::vector<std::byte> program = read_fixture("sig/gen/sig_static");
  auto refused = donkey::generate_signatures(program, library_options());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.not_relocatable");
}

TEST(SignatureGen, AnObjectCutShortIsRefusedWithoutAPartialSet) {
  std::vector<std::byte> object = read_fixture("sig/gen/sigfuncs.o");
  object.resize(100);  // the section table lies beyond this
  auto refused = donkey::generate_signatures(object, library_options());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.truncated");
}

TEST(SignatureGen, TheLibraryVersionAndLicenceAreRequired) {
  const std::vector<std::byte> archive = read_fixture("sig/gen/libsigfuncs.a");
  donkey::SignatureGenOptions options = library_options();
  options.license.clear();
  auto refused = donkey::generate_signatures(archive, options);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.options");
}

// A relocation of a type the generator does not know has no width, so its function is not named
// and a note says why. The other functions are still named. The relocation is changed in a copy of
// the object: entry 0 of .rela.text.sig_call_external (at file offset 0x2f8) gets type 127.
TEST(SignatureGen, AFunctionWithAnUnknownRelocationIsSkippedWithANote) {
  std::vector<std::byte> object = read_fixture("sig/gen/sigfuncs.o");
  const std::size_t r_info = 0x2f8 + 8;
  ASSERT_LT(r_info + 4, object.size());
  object[r_info] = std::byte{127};
  object[r_info + 1] = std::byte{0};
  object[r_info + 2] = std::byte{0};
  object[r_info + 3] = std::byte{0};
  // The object is still an object: only one relocation type changed.
  auto generated = donkey::generate_signatures(object, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  EXPECT_EQ(signature_named(generated.value(), "sig_call_external"), nullptr);
  EXPECT_NE(signature_named(generated.value(), "sig_add"), nullptr);
  EXPECT_NE(signature_named(generated.value(), "sig_lookup"), nullptr);
  EXPECT_EQ(generated.value().skipped, 1U);
  bool noted = false;
  for (const std::string& note : generated.value().notes) {
    noted = noted || (note.find("sig_call_external") != std::string::npos &&
                      note.find("does not know") != std::string::npos);
  }
  EXPECT_TRUE(noted);
}

// PE COFF (G09-T2): the library is ../gen/sigfuncs.c built by MinGW gcc 16.2.0 with
// -O0 -ffunction-sections into a COFF object and an archive (gen_coff/PROVENANCE.md).
TEST(SignatureGen, NamesTheFunctionsOfACoffArchiveIncludingTheStaticOnes) {
  const std::vector<std::byte> archive = read_fixture("sig/gen_coff/libsigfuncs_coff.a");
  auto generated = donkey::generate_signatures(archive, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::SignatureGenResult& result = generated.value();
  std::set<std::string> names;
  for (const donkey::Signature& signature : result.set.signatures) {
    names.insert(signature.name);
  }
  EXPECT_EQ(names, (std::set<std::string>{"sig_add", "sig_mul", "sig_lookup", "sig_call_external",
                                          "sig_local"}));
  EXPECT_EQ(result.functions, 5U);
  EXPECT_EQ(result.skipped, 0U);
  EXPECT_FALSE(result.partial);
  EXPECT_TRUE(result.notes.empty());
  EXPECT_EQ(result.set.architecture, "x86_64");
}

// COFF records no size for a symbol. A section's aux record holds its used length
// (objdump -t: 0x12, 0x14, 0x13, 0x3b, 0x1e), and each function here is alone in its
// section, so that is its length. The section headers are padded (0x20 and 0x40), so a
// length taken from them would fail this test.
TEST(SignatureGen, CoffLengthsAreTheUsedLengthsTheObjectRecords) {
  const std::vector<std::byte> object = read_fixture("sig/gen_coff/sigfuncs_coff.o");
  auto generated = donkey::generate_signatures(object, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const std::map<std::string, std::uint32_t> expected = {{"sig_local", 0x12},
                                                         {"sig_add", 0x14},
                                                         {"sig_mul", 0x13},
                                                         {"sig_lookup", 0x3b},
                                                         {"sig_call_external", 0x1e}};
  for (const auto& [name, length] : expected) {
    const donkey::Signature* signature = signature_named(generated.value(), name);
    ASSERT_NE(signature, nullptr) << name;
    EXPECT_EQ(signature->length, length) << name;
  }
}

// Without -ffunction-sections the functions share .text, and each ends where the next
// symbol starts (objdump -t: 0x12, 0x26, 0x39, 0x74). The last ends at the section's used
// length, 0x92, so it is 0x1e, not the padded 0xa0 - 0x74 = 0x2c.
TEST(SignatureGen, CoffPlainObjectLengthsRunToTheNextSymbol) {
  const std::vector<std::byte> object = read_fixture("sig/gen_coff/sigfuncs_plain.o");
  auto generated = donkey::generate_signatures(object, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const std::map<std::string, std::uint32_t> expected = {{"sig_local", 0x12},
                                                         {"sig_add", 0x14},
                                                         {"sig_mul", 0x13},
                                                         {"sig_lookup", 0x3b},
                                                         {"sig_call_external", 0x1e}};
  for (const auto& [name, length] : expected) {
    const donkey::Signature* signature = signature_named(generated.value(), name);
    ASSERT_NE(signature, nullptr) << name;
    EXPECT_EQ(signature->length, length) << name;
  }
}

// objdump -r sigfuncs_coff.o: .text$sig_lookup has IMAGE_REL_AMD64_REL32 at 0x21 (the
// .rdata address) and at 0x2e (the call to sig_local); .text$sig_call_external has one at
// 0x11. Each patches four bytes.
TEST(SignatureGen, CoffRelocatedBytesBecomeWildcards) {
  const std::vector<std::byte> archive = read_fixture("sig/gen_coff/libsigfuncs_coff.a");
  auto generated = donkey::generate_signatures(archive, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::Signature* lookup = signature_named(generated.value(), "sig_lookup");
  ASSERT_NE(lookup, nullptr);
  ASSERT_EQ(lookup->wildcards.size(), 2U);
  EXPECT_EQ(lookup->wildcards[0].offset, 0x21U);
  EXPECT_EQ(lookup->wildcards[0].length, 4U);
  EXPECT_EQ(lookup->wildcards[1].offset, 0x2eU);
  EXPECT_EQ(lookup->wildcards[1].length, 4U);
  const donkey::Signature* call = signature_named(generated.value(), "sig_call_external");
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->wildcards.size(), 1U);
  EXPECT_EQ(call->wildcards[0].offset, 0x11U);
  EXPECT_EQ(call->wildcards[0].length, 4U);
  const donkey::Signature* add = signature_named(generated.value(), "sig_add");
  ASSERT_NE(add, nullptr);
  EXPECT_TRUE(add->wildcards.empty());
}

// The generated signatures name the library's functions in the program that links the
// archive, and nothing else. The program is sig_static.exe, built with the MinGW runtime,
// so its starts are every function symbol the PE loader reads, and the extents are not
// needed (start mode): COFF symbols carry no size.
TEST(SignatureGen, AMatchInTheLinkedCoffProgramNamesTheLibraryFunctionsAndNoOther) {
  const std::vector<std::byte> archive = read_fixture("sig/gen_coff/libsigfuncs_coff.a");
  auto generated = donkey::generate_signatures(archive, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  auto program = donkey::load_binary(fixture("sig/gen_coff/sig_static.exe"));
  ASSERT_TRUE(program.has_value()) << program.diagnostic().code;

  std::vector<std::uint64_t> starts;
  for (const donkey::Symbol& symbol : program.value().image.symbols) {
    if (symbol.kind == donkey::SymbolKind::Function) {
      starts.push_back(symbol.address);
    }
  }
  ASSERT_FALSE(starts.empty());
  auto matches = donkey::identify_at_starts(generated.value().set, program.value().image,
                                            program.value().data, starts, {});
  ASSERT_TRUE(matches.has_value()) << matches.diagnostic().code;
  std::set<std::string> names;
  for (const donkey::SignatureMatch& match : matches.value()) {
    EXPECT_FALSE(match.ambiguous) << match.address;
    if (!match.name.empty()) {
      names.insert(match.name);
    }
  }
  EXPECT_EQ(names, (std::set<std::string>{"sig_add", "sig_mul", "sig_lookup", "sig_call_external",
                                          "sig_local"}));
}

// A PE import library (dlltool from mydll.def, sig/import/PROVENANCE.md) is an archive of
// short import objects. Their only executable symbols are the stubs, `jmp [rip + disp]`
// through the IAT slot: the bytes carry neither the library nor the function, so they are
// reported and not signed.
TEST(SignatureGen, AnImportLibraryIsReadAndItsStubsAreReported) {
  const std::vector<std::byte> library = read_fixture("sig/import/libmydll.a");
  auto generated = donkey::generate_signatures(library, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::SignatureGenResult& result = generated.value();
  EXPECT_TRUE(result.set.signatures.empty());
  EXPECT_EQ(result.set.architecture, "x86_64");
  EXPECT_EQ(result.functions, 2U);
  EXPECT_EQ(result.skipped, 2U);
  EXPECT_FALSE(result.partial);
  std::size_t stubs = 0;
  for (const std::string& note : result.notes) {
    if (note.find("import stub") != std::string::npos) {
      ++stubs;
    }
  }
  EXPECT_EQ(stubs, 2U);
}

// Shared objects (G09-T2): an ET_DYN library whose entry point is 0 (a PIE is refused).
// Its functions are laid out and relocated, and its symbol table has their sizes.
TEST(SignatureGen, NamesTheFunctionsOfASharedObject) {
  const std::vector<std::byte> library = read_fixture("link/libtailcall.so");
  auto generated = donkey::generate_signatures(library, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::SignatureGenResult& result = generated.value();
  EXPECT_EQ(result.set.architecture, "x86_64");
  EXPECT_FALSE(result.partial);
  auto loaded = donkey::load_binary(fixture("link/libtailcall.so"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  std::set<std::string> checked;
  for (const donkey::Symbol& symbol : loaded.value().image.symbols) {
    if (symbol.kind != donkey::SymbolKind::Function || symbol.size == 0) {
      continue;
    }
    const donkey::Signature* signature = signature_named(result, symbol.name);
    ASSERT_NE(signature, nullptr) << symbol.name;
    EXPECT_EQ(signature->length, symbol.size) << symbol.name;
    checked.insert(symbol.name);
  }
  EXPECT_EQ(checked, (std::set<std::string>{"use_callee", "tail_fn", "callee_fn"}));
}

// A stripped shared object has only .dynsym. .symtab's section header is turned into
// SHT_NULL here, so the dynamic symbols are the only source of names.
TEST(SignatureGen, ASharedObjectWithoutItsSymbolTableIsReadFromTheDynamicSymbols) {
  std::vector<std::byte> library = read_fixture("link/libprovider.so.1");
  const std::uint64_t shoff = read_u64(library, 40);
  const std::uint16_t shentsize = read_u16(library, 58);
  const std::uint16_t shnum = read_u16(library, 60);
  ASSERT_EQ(shentsize, 64);
  std::size_t removed = 0;
  for (std::uint16_t i = 0; i < shnum; ++i) {
    const std::size_t base = static_cast<std::size_t>(shoff) + i * shentsize;
    if (read_u32(library, base + 4) == 2) {  // SHT_SYMTAB
      write_u32(library, base + 4, 0);
      ++removed;
    }
  }
  ASSERT_EQ(removed, 1U);
  auto generated = donkey::generate_signatures(library, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  EXPECT_NE(signature_named(generated.value(), "provided_fn"), nullptr);
}

// A dynamic relocation's offset is a virtual address, not a section offset, and the
// generator maps it through the sections. Entry 0 of libtailcall.so's .rela.dyn is moved
// onto use_callee (0x1160) + 2 and given R_X86_64_PC32, which patches four bytes: those
// become a wildcard of the signature.
TEST(SignatureGen, ADynamicRelocationInsideAFunctionBecomesAWildcard) {
  std::vector<std::byte> library = read_fixture("link/libtailcall.so");
  const std::uint64_t shoff = read_u64(library, 40);
  const std::uint16_t shentsize = read_u16(library, 58);
  const std::uint16_t shnum = read_u16(library, 60);
  std::size_t rela_dyn = 0;
  bool found = false;
  for (std::uint16_t i = 0; i < shnum && !found; ++i) {
    const std::size_t base = static_cast<std::size_t>(shoff) + i * shentsize;
    if (read_u32(library, base + 4) == 4 /*SHT_RELA*/ && read_u32(library, base + 44) == 0) {
      rela_dyn = static_cast<std::size_t>(read_u64(library, base + 24));  // sh_offset
      found = true;
    }
  }
  ASSERT_TRUE(found);
  write_u64(library, rela_dyn, 0x1160 + 2);  // r_offset: inside use_callee
  write_u64(library, rela_dyn + 8, 2);       // r_info: symbol 0, R_X86_64_PC32
  auto generated = donkey::generate_signatures(library, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::Signature* signature = signature_named(generated.value(), "use_callee");
  ASSERT_NE(signature, nullptr);
  ASSERT_EQ(signature->wildcards.size(), 1U);
  EXPECT_EQ(signature->wildcards[0].offset, 2U);
  EXPECT_EQ(signature->wildcards[0].length, 4U);
}

// A position-independent executable is ET_DYN too, but its entry point is set: it is
// refused instead of being signed as a library.
TEST(SignatureGen, APositionIndependentExecutableIsNotASharedObject) {
  std::vector<std::byte> library = read_fixture("link/libprovider.so.1");
  write_u64(library, 24, 0x1000);  // e_entry
  auto refused = donkey::generate_signatures(library, library_options());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.not_relocatable");
}

// AArch64 (G09-T2): the committed AArch64 shared objects have sized functions, so the
// AArch64 path is testable. readelf names machine 183 (AArch64) and the sizes below.
TEST(SignatureGen, ReadsAnAArch64SharedObject) {
  const std::vector<std::byte> library = read_fixture("link/aarch64/libconsumer.so");
  auto generated = donkey::generate_signatures(library, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  EXPECT_EQ(generated.value().set.architecture, "aarch64");
  const donkey::Signature* signature = signature_named(generated.value(), "consumer_fn");
  ASSERT_NE(signature, nullptr);
  EXPECT_EQ(signature->length, 52U);
}

// AArch64 relocatable objects (G09-T2): objects/reloc-aarch64.o's functions are
// global_helper (24 bytes), call_global (40) and call_external (36), with CALL26
// relocations at 0x2c and 0x54 (readelf -r), four bytes each.
TEST(SignatureGen, ReadsAnAArch64RelocatableObject) {
  const std::vector<std::byte> object = read_fixture("objects/reloc-aarch64.o");
  auto generated = donkey::generate_signatures(object, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::SignatureGenResult& result = generated.value();
  EXPECT_EQ(result.set.architecture, "aarch64");
  const std::map<std::string, std::uint32_t> expected = {
      {"global_helper", 24}, {"call_global", 40}, {"call_external", 36}};
  for (const auto& [name, length] : expected) {
    const donkey::Signature* signature = signature_named(result, name);
    ASSERT_NE(signature, nullptr) << name;
    EXPECT_EQ(signature->length, length) << name;
  }
  const donkey::Signature* call_global = signature_named(result, "call_global");
  ASSERT_NE(call_global, nullptr);
  ASSERT_EQ(call_global->wildcards.size(), 1U);
  EXPECT_EQ(call_global->wildcards[0].offset, 0x2cU - 0x18U);
  EXPECT_EQ(call_global->wildcards[0].length, 4U);
  const donkey::Signature* call_external = signature_named(result, "call_external");
  ASSERT_NE(call_external, nullptr);
  ASSERT_EQ(call_external->wildcards.size(), 1U);
  EXPECT_EQ(call_external->wildcards[0].offset, 0x54U - 0x40U);
  EXPECT_EQ(call_external->wildcards[0].length, 4U);
}

// objects/reloc-got-aarch64.o: get_value_address (12 bytes) has ADR_GOT_PAGE at 0 and
// LD64_GOT_LO12_NC at 4 (readelf -r), two adjacent four-byte fields: two wildcards, not
// one. read_value (16 bytes) has the same at 0xc and 0x10.
TEST(SignatureGen, AArch64GotRelocationsBecomeWildcards) {
  const std::vector<std::byte> object = read_fixture("objects/reloc-got-aarch64.o");
  auto generated = donkey::generate_signatures(object, library_options());
  ASSERT_TRUE(generated.has_value()) << generated.diagnostic().code;
  const donkey::Signature* first = signature_named(generated.value(), "get_value_address");
  ASSERT_NE(first, nullptr);
  ASSERT_EQ(first->wildcards.size(), 2U);
  EXPECT_EQ(first->wildcards[0].offset, 0U);
  EXPECT_EQ(first->wildcards[0].length, 4U);
  EXPECT_EQ(first->wildcards[1].offset, 4U);
  EXPECT_EQ(first->wildcards[1].length, 4U);
  const donkey::Signature* second = signature_named(generated.value(), "read_value");
  ASSERT_NE(second, nullptr);
  ASSERT_EQ(second->wildcards.size(), 2U);
  EXPECT_EQ(second->wildcards[0].offset, 0U);
  EXPECT_EQ(second->wildcards[0].length, 4U);
  EXPECT_EQ(second->wildcards[1].offset, 4U);
  EXPECT_EQ(second->wildcards[1].length, 4U);
}

TEST(SignatureGen, APeImageIsNotARelocatableObject) {
  const std::vector<std::byte> program = read_fixture("sig/gen_coff/sig_static.exe");
  auto refused = donkey::generate_signatures(program, library_options());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.not_relocatable");
}

TEST(SignatureGen, ACoffObjectForAnotherMachineIsRefused) {
  std::vector<std::byte> object = read_fixture("sig/gen_coff/sigfuncs_coff.o");
  write_u16(object, 0, 0x014c);  // IMAGE_FILE_MACHINE_I386
  auto refused = donkey::generate_signatures(object, library_options());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.machine");
}

TEST(SignatureGen, ACoffObjectCutShortIsRefusedWithoutAPartialSet) {
  std::vector<std::byte> object = read_fixture("sig/gen_coff/sigfuncs_coff.o");
  object.resize(16);  // the COFF header is 20 bytes
  auto refused = donkey::generate_signatures(object, library_options());
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "sig.truncated");
}
