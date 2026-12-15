#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/binary/xdata.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

const donkey::XdataFunction* find_start(const donkey::XdataReadResult& read, std::uint64_t start) {
  for (const donkey::XdataFunction& function : read.functions) {
    if (function.start == start) {
      return &function;
    }
  }
  return nullptr;
}

bool has_edge(const donkey::ControlFlowGraph& cfg, std::uint64_t from, std::uint64_t to) {
  for (const donkey::CfgEdge& edge : cfg.edges) {
    if (edge.from == from && edge.to == to && edge.kind == donkey::CfgEdgeKind::ExceptionHandler) {
      return true;
    }
  }
  return false;
}

bool has_diagnostic(const donkey::AnalysisResult& analysis, const std::string& code) {
  for (const donkey::Diagnostic& diagnostic : analysis.diagnostics) {
    if (diagnostic.code == code) {
      return true;
    }
  }
  return false;
}

}  // namespace

// G23-T5: the .xdata UNWIND_INFO of the C SEH fixture. seh_protected is the small function
// at 0x140001018 (its prologue is `sub rsp,28h`), and its scope table protects the call to
// may_fail. The addresses and fields are the ones `dumpbin /unwindinfo` prints.
TEST(Xdata, ReadsTheUnwindInfoOfTheSehFixture) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-seh-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_xdata_of_image(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_EQ(read.value().entries, 27U);
  EXPECT_EQ(read.value().malformed, 0U);
  EXPECT_FALSE(read.value().truncated);
  const donkey::XdataFunction* protected_fn = find_start(read.value(), 0x140001018ULL);
  ASSERT_NE(protected_fn, nullptr);
  EXPECT_EQ(protected_fn->size, 0x1dU);
  EXPECT_EQ(protected_fn->version, 1U);
  EXPECT_EQ(protected_fn->flags, 1U);  // UNW_FLAG_EHANDLER
  EXPECT_EQ(protected_fn->prolog_size, 4U);
  ASSERT_EQ(protected_fn->codes.size(), 1U);
  EXPECT_EQ(protected_fn->codes[0].operation, 2U);  // UWOP_ALLOC_SMALL
  EXPECT_EQ(protected_fn->codes[0].operand, 0x28U);
  EXPECT_EQ(protected_fn->handler_rva, 0x1b60U);
  EXPECT_EQ(protected_fn->exception.kind, donkey::ExceptionData::Kind::SehScopeTable);
  EXPECT_EQ(protected_fn->exception.handler_name, "__C_specific_handler");
  ASSERT_EQ(protected_fn->exception.seh_scopes.size(), 1U);
  EXPECT_EQ(protected_fn->exception.seh_scopes[0].begin, 0x14000101cULL);
  EXPECT_EQ(protected_fn->exception.seh_scopes[0].end, 0x140001027ULL);
  EXPECT_EQ(protected_fn->exception.seh_scopes[0].handler, 0x140001c46ULL);
  EXPECT_EQ(protected_fn->exception.seh_scopes[0].jump_target, 0x140001027ULL);
  EXPECT_TRUE(donkey::handler_targets(*protected_fn).size() == 2U);
}

// The CRT's __scrt_common_main_seh carries a scope table with two records: the whole main call
// is protected, and so is a second range.
TEST(Xdata, ReadsAScopeTableWithSeveralRecords) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-seh-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_xdata_of_image(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  const donkey::XdataFunction* function = find_start(read.value(), 0x14000111cULL);
  ASSERT_NE(function, nullptr);
  ASSERT_EQ(function->exception.seh_scopes.size(), 2U);
  EXPECT_EQ(function->exception.seh_scopes[0].handler, 0x140001c66ULL);
  EXPECT_EQ(function->exception.seh_scopes[0].jump_target, 0x14000124aULL);
}

// G23-T5: the C++ fixture's FuncInfo. catcher is at 0x140001000; one try block holds the call
// to thrower (IP 0x14000100d, state 0), with a catch of MyError and a catch-all. The type names
// come from the RTTI TypeDescriptor that G10 reads; the catch handlers are .pdata functions.
TEST(Xdata, ReadsTheFuncInfoOfTheCppFixture) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-cpp-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_xdata_of_image(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_EQ(read.value().entries, 30U);
  EXPECT_EQ(read.value().malformed, 0U);
  const donkey::XdataFunction* function = find_start(read.value(), 0x140001000ULL);
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->flags, 3U);  // UNW_FLAG_EHANDLER | UNW_FLAG_UHANDLER
  EXPECT_EQ(function->exception.kind, donkey::ExceptionData::Kind::CxxFrameInfo3);
  EXPECT_EQ(function->exception.handler_name, "__CxxFrameHandler3");
  EXPECT_EQ(function->exception.func_info_magic, 0x19930522U);
  ASSERT_EQ(function->exception.try_blocks.size(), 1U);
  const donkey::CxxTryBlock& block = function->exception.try_blocks[0];
  EXPECT_EQ(block.try_low, 0U);
  EXPECT_EQ(block.try_high, 0U);
  EXPECT_EQ(block.catch_high, 1U);
  ASSERT_EQ(block.catches.size(), 2U);
  EXPECT_EQ(block.catches[0].type_descriptor, 0x140003098ULL);
  EXPECT_EQ(block.catches[0].type_name, ".?AUMyError@@");
  EXPECT_EQ(block.catches[0].handler, 0x140001ca6ULL);
  EXPECT_EQ(block.catches[1].type_descriptor, 0ULL);  // catch(...)
  EXPECT_TRUE(block.catches[1].type_name.empty());
  EXPECT_EQ(block.catches[1].handler, 0x140001ccaULL);
  ASSERT_EQ(function->exception.ip_states.size(), 1U);
  EXPECT_EQ(function->exception.ip_states[0].ip, 0x14000100dULL);
  EXPECT_EQ(function->exception.ip_states[0].state, 0);
}

// __CxxFrameHandler4 is recognised by its handler and named, but its XFG-encoded tables are not
// decoded: it is counted as an undecoded handler, never shown as try blocks.
TEST(Xdata, CxxFrameHandler4IsRecognisedButNotDecoded) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-cpp-fh4-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_xdata_of_image(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  const donkey::XdataFunction* function = find_start(read.value(), 0x140001000ULL);
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->exception.kind, donkey::ExceptionData::Kind::CxxFrameInfo4);
  EXPECT_EQ(function->exception.handler_name, "__CxxFrameHandler4");
  EXPECT_TRUE(function->exception.try_blocks.empty());
  EXPECT_GE(read.value().undecoded_handlers, 1U);
}

TEST(Xdata, NonPeImageYieldsNothing) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  auto read = donkey::read_xdata_of_image(image, {});
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_TRUE(read.value().functions.empty());
}

namespace {

void put_u32(std::vector<std::byte>& file, std::size_t at, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    file[at + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
  }
}

constexpr std::uint64_t kImageBase = 0x140000000ULL;
constexpr std::size_t kPdata = 0x400;  // .pdata's file offset
constexpr std::size_t kXdata = 0x500;  // .xdata's file offset

/// A minimal PE32+ image: .text at RVA 0x2000 (file 0x200, 0x200 bytes), .pdata at RVA 0x5000
/// (file 0x400, one RUNTIME_FUNCTION for 0x2000-0x2100 whose unwind info is at 0x6000) and
/// .xdata at RVA 0x6000 (file 0x500, 0x100 bytes).
std::vector<std::byte> synthetic_pe() {
  std::vector<std::byte> file(0x800, std::byte{0});
  put_u32(file, 0x3c, 0x40);     // e_lfanew
  file[0x58] = std::byte{0x0b};  // PE32+ magic 0x20b
  file[0x59] = std::byte{0x02};
  put_u32(file, 0x58 + 108, 16);              // NumberOfRvaAndSizes
  put_u32(file, 0x58 + 112 + 3 * 8, 0x5000);  // exception directory RVA
  put_u32(file, 0x58 + 112 + 3 * 8 + 4, 12);  // one entry
  put_u32(file, kPdata, 0x2000);              // RUNTIME_FUNCTION: begin
  put_u32(file, kPdata + 4, 0x2100);          // end
  put_u32(file, kPdata + 8, 0x6000);          // unwind info
  return file;
}

void add_section(donkey::BinaryImage& image, const char* name, std::uint64_t rva,
                 std::uint64_t offset, std::uint64_t size, bool executable = false) {
  donkey::Section section;
  section.name = name;
  section.address = kImageBase + rva;
  section.file_offset = offset;
  section.file_size = size;
  section.virtual_size = size;
  section.executable = executable;
  section.readable = true;
  image.sections.push_back(section);
}

donkey::BinaryImage synthetic_image() {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Pe;
  image.architecture = donkey::Architecture::X86_64;
  image.image_base = kImageBase;
  image.file_size = 0x800;
  add_section(image, ".text", 0x2000, 0x200, 0x200, true);
  add_section(image, ".pdata", 0x5000, kPdata, 12);
  add_section(image, ".xdata", 0x6000, kXdata, 0x100);
  return image;
}

}  // namespace

// A .pdata entry whose UNWIND_INFO is chained: its own record names the continuation record,
// which carries the handler. Both records' codes are reported, in chain order, and the scope
// table is read from the record that has the handler.
TEST(Xdata, FollowsAChainedUnwindRecord) {
  std::vector<std::byte> file = synthetic_pe();
  // 0x6000: version 1, CHAININFO, prolog 0x20, one code slot (PUSH_NONVOL rbx) and padding.
  file[kXdata] = std::byte{0x21};
  file[kXdata + 1] = std::byte{0x20};
  file[kXdata + 2] = std::byte{0x01};
  file[kXdata + 4] = std::byte{0x20};  // prolog offset
  file[kXdata + 5] = std::byte{0x30};  // UWOP_PUSH_NONVOL, info 3 (rbx)
  put_u32(file, kXdata + 8, 0x2000);   // chained RUNTIME_FUNCTION: begin
  put_u32(file, kXdata + 12, 0x2100);  // end
  put_u32(file, kXdata + 16, 0x6020);  // unwind info of the continuation
  // 0x6020: version 1, EHANDLER, prolog 0x10, four code slots (ALLOC_SMALL 0x18, PUSH_NONVOL
  // rsi, ALLOC_SMALL 8).
  file[kXdata + 0x20] = std::byte{0x09};
  file[kXdata + 0x21] = std::byte{0x10};
  file[kXdata + 0x22] = std::byte{0x03};
  file[kXdata + 0x24] = std::byte{0x10};
  file[kXdata + 0x25] = std::byte{0x22};  // UWOP_ALLOC_SMALL, info 2: 0x18 bytes
  file[kXdata + 0x26] = std::byte{0x08};
  file[kXdata + 0x27] = std::byte{0x50};  // UWOP_PUSH_NONVOL, info 5 (rsi)
  file[kXdata + 0x28] = std::byte{0x04};
  file[kXdata + 0x29] = std::byte{0x02};  // UWOP_ALLOC_SMALL, info 0: 8 bytes
  put_u32(file, kXdata + 0x2c, 0x2000);   // handler RVA (in .text)
  // The handler data is inline: one scope of 0x2000-0x2050 whose funclets are 0x2100, 0x2080.
  put_u32(file, kXdata + 0x30, 1);
  put_u32(file, kXdata + 0x34, 0x2000);
  put_u32(file, kXdata + 0x38, 0x2050);
  put_u32(file, kXdata + 0x3c, 0x2100);
  put_u32(file, kXdata + 0x40, 0x2080);

  auto read = donkey::read_xdata_of_image(synthetic_image(), file, 1000);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().functions.size(), 1U);
  EXPECT_EQ(read.value().chained, 1U);
  const donkey::XdataFunction& function = read.value().functions[0];
  EXPECT_EQ(function.start, kImageBase + 0x2000);
  EXPECT_EQ(function.flags, 4U);  // the entry's own record is CHAININFO
  ASSERT_EQ(function.chained_rvas.size(), 1U);
  EXPECT_EQ(function.chained_rvas[0], 0x6020U);
  ASSERT_EQ(function.codes.size(), 4U);
  EXPECT_EQ(function.codes[0].operation, 0U);
  EXPECT_EQ(function.codes[0].operand, 3U);
  EXPECT_EQ(function.codes[1].operation, 2U);
  EXPECT_EQ(function.codes[1].operand, 0x18U);
  EXPECT_EQ(function.codes[2].operation, 0U);
  EXPECT_EQ(function.codes[2].operand, 5U);
  EXPECT_EQ(function.codes[3].operation, 2U);
  EXPECT_EQ(function.codes[3].operand, 8U);  // ALLOC_SMALL info 0 is 8 bytes, not 128
  EXPECT_EQ(function.handler_rva, 0x2000U);
  ASSERT_EQ(function.exception.seh_scopes.size(), 1U);
  EXPECT_EQ(function.exception.seh_scopes[0].begin, kImageBase + 0x2000);
  EXPECT_EQ(function.exception.seh_scopes[0].handler, kImageBase + 0x2100);
  EXPECT_EQ(function.exception.seh_scopes[0].jump_target, kImageBase + 0x2080);
}

// A chain that points back at itself is a loop: the entry is malformed, not followed forever.
TEST(Xdata, RefusesAChainedUnwindLoop) {
  std::vector<std::byte> file = synthetic_pe();
  file[kXdata] = std::byte{0x21};  // version 1, CHAININFO
  put_u32(file, kXdata + 8, 0x2000);
  put_u32(file, kXdata + 12, 0x2100);
  put_u32(file, kXdata + 16, 0x6000);  // itself
  auto read = donkey::read_xdata_of_image(synthetic_image(), file, 1000);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_TRUE(read.value().functions.empty());
  EXPECT_EQ(read.value().malformed, 1U);
}

// A code array whose count runs past .xdata is not read from the bytes after the section.
TEST(Xdata, RefusesACodeArrayPastTheSection) {
  std::vector<std::byte> file = synthetic_pe();
  file[kXdata] = std::byte{0x01};  // version 1, no flags
  file[kXdata + 2] = std::byte{0xff};
  auto read = donkey::read_xdata_of_image(synthetic_image(), file, 1000);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_TRUE(read.value().functions.empty());
  EXPECT_EQ(read.value().malformed, 1U);
}

// G23-T5: the analysis links a handler funclet as an edge from the call it protects. In the SEH
// fixture the call at 0x14000101c is inside the scope 0x14000101c-0x140001027, whose filter is
// 0x140001c46 and whose body starts at 0x140001027. The analysis is Partial: the handler's
// semantics are not modelled.
TEST(Xdata, AnalysisLinksHandlerFuncletsAsEdges) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-seh-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  EXPECT_TRUE(analyzed.value().partial);
  EXPECT_TRUE(has_diagnostic(analyzed.value(), "analysis.exception_handling_not_modelled"));
  EXPECT_TRUE(has_edge(analyzed.value().cfg, 0x14000101cULL, 0x140001c46ULL));
  EXPECT_TRUE(has_edge(analyzed.value().cfg, 0x14000101cULL, 0x140001027ULL));
}

// The C++ fixture's protected call (0x14000100d) gets edges to both catch handlers. The FH3
// scan is bounded to the function's own calls, so no other call in the image (whose IP-state
// lookup would also land in state 0) gets an edge to catcher's catches: exactly those two
// edges, both from inside catcher.
TEST(Xdata, AnalysisLinksCatchHandlersAsEdges) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-cpp-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  EXPECT_TRUE(has_edge(analyzed.value().cfg, 0x14000100dULL, 0x140001ca6ULL));
  EXPECT_TRUE(has_edge(analyzed.value().cfg, 0x14000100dULL, 0x140001ccaULL));
  auto read = donkey::read_xdata_of_image(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  const donkey::XdataFunction* catcher = find_start(read.value(), 0x140001000ULL);
  ASSERT_NE(catcher, nullptr);
  std::size_t catch_edges = 0;
  for (const donkey::CfgEdge& edge : analyzed.value().cfg.edges) {
    if (edge.kind != donkey::CfgEdgeKind::ExceptionHandler ||
        (edge.to != 0x140001ca6ULL && edge.to != 0x140001ccaULL)) {
      continue;
    }
    ++catch_edges;
    EXPECT_GE(edge.from, catcher->start);
    EXPECT_LT(edge.from, catcher->start + catcher->size);
  }
  EXPECT_EQ(catch_edges, 2U);
}

// An unnamed handler known only by the FuncInfo magic 0x19930522 is not decoded: FH3 and FH4
// share that magic, so magic alone cannot tell a decodable FH3 FuncInfo from an FH4 whose
// tables are encoded differently. Both the inline and the pointed-to forms are recognised
// (the magic is recorded) and counted once as undecoded, with no try blocks to make edges from.
TEST(Xdata, UnnamedSharedMagic22FuncInfoIsNotDecoded) {
  const auto make_file = [](bool pointed) {
    std::vector<std::byte> file = synthetic_pe();
    // 0x6000: version 1, EHANDLER, no unwind codes; handler 0x2000 (no symbol names it).
    file[kXdata] = std::byte{0x09};
    put_u32(file, kXdata + 4, 0x2000);
    // The handler data field at 0x6008: either the FuncInfo itself, or a pointer to one at
    // 0x6020. Either way the FuncInfo claims one try block and one IP state.
    const std::size_t func_info = pointed ? kXdata + 0x20 : kXdata + 8;
    if (pointed) {
      put_u32(file, kXdata + 8, 0x6020);
    }
    put_u32(file, func_info, 0x19930522U);
    put_u32(file, func_info + 12, 1);       // nTryBlocks
    put_u32(file, func_info + 16, 0x6040);  // dispTryBlockMap
    put_u32(file, func_info + 20, 1);       // nIPMapEntries
    put_u32(file, func_info + 24, 0x6060);  // dispIPToStateMap
    return file;
  };
  for (const bool pointed : {false, true}) {
    auto read = donkey::read_xdata_of_image(synthetic_image(), make_file(pointed), 1000);
    ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
    ASSERT_EQ(read.value().functions.size(), 1U);
    const donkey::XdataFunction& function = read.value().functions[0];
    EXPECT_TRUE(function.exception.handler_name.empty());
    EXPECT_EQ(function.exception.kind, donkey::ExceptionData::Kind::Unknown);
    EXPECT_EQ(function.exception.func_info_magic, 0x19930522U);
    EXPECT_EQ(function.exception.rva, pointed ? 0x6020U : 0x6008U);
    EXPECT_TRUE(function.exception.try_blocks.empty());
    EXPECT_TRUE(function.exception.ip_states.empty());
    EXPECT_EQ(read.value().handlers, 1U);
    EXPECT_EQ(read.value().exception_data, 0U);
    EXPECT_EQ(read.value().undecoded_handlers, 1U);
  }
}

// Magics 0x19930520/21 predate __CxxFrameHandler4, so an unnamed handler known only by one of
// them is still decoded as FH3 (here in the usual pointed-to form, with no try blocks).
TEST(Xdata, UnnamedMagic20FuncInfoStillDecodes) {
  std::vector<std::byte> file = synthetic_pe();
  file[kXdata] = std::byte{0x09};  // version 1, EHANDLER, no codes
  put_u32(file, kXdata + 4, 0x2000);
  put_u32(file, kXdata + 8, 0x6020);          // handler data: pointer to the FuncInfo
  put_u32(file, kXdata + 0x20, 0x19930520U);  // magic, at 0x6020
  put_u32(file, kXdata + 0x20 + 12, 0);       // nTryBlocks
  put_u32(file, kXdata + 0x20 + 20, 0);       // nIPMapEntries
  auto read = donkey::read_xdata_of_image(synthetic_image(), file, 1000);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().functions.size(), 1U);
  const donkey::XdataFunction& function = read.value().functions[0];
  EXPECT_EQ(function.exception.kind, donkey::ExceptionData::Kind::CxxFrameInfo3);
  EXPECT_EQ(function.exception.func_info_magic, 0x19930520U);
  EXPECT_FALSE(function.exception.incomplete);
  EXPECT_EQ(read.value().exception_data, 1U);
  EXPECT_EQ(read.value().undecoded_handlers, 0U);
}
