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

// G23-T5: the FH4 C++ fixture's compressed FuncInfo4. catcher is at 0x140001000; one try block
// holds the call to thrower (IP 0x140001004, state 0), with a catch of MyError and a catch-all.
// Both catch handlers are .pdata function starts.
TEST(Xdata, ReadsTheFuncInfo4OfTheCppFh4Fixture) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-cpp-fh4-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_xdata_of_image(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_EQ(read.value().malformed, 0U);
  EXPECT_FALSE(read.value().truncated);
  const donkey::XdataFunction* function = find_start(read.value(), 0x140001000ULL);
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->flags, 3U);  // UNW_FLAG_EHANDLER | UNW_FLAG_UHANDLER
  EXPECT_EQ(function->exception.kind, donkey::ExceptionData::Kind::CxxFrameInfo4);
  EXPECT_EQ(function->exception.handler_name, "__CxxFrameHandler4");
  EXPECT_FALSE(function->exception.incomplete);
  EXPECT_EQ(function->exception.invalid_records, 0U);
  ASSERT_EQ(function->exception.try_blocks.size(), 1U);
  const donkey::CxxTryBlock& block = function->exception.try_blocks[0];
  EXPECT_EQ(block.try_low, 0U);
  EXPECT_EQ(block.try_high, 0U);
  EXPECT_EQ(block.catch_high, 1U);
  ASSERT_EQ(block.catches.size(), 2U);
  EXPECT_EQ(block.catches[0].adjectives, 9U);  // HT_IsConst | HT_IsReference
  EXPECT_EQ(block.catches[0].type_descriptor, 0x140003098ULL);
  EXPECT_EQ(block.catches[0].type_name, ".?AUMyError@@");
  EXPECT_EQ(block.catches[0].catch_object_offset, 0x20U);
  EXPECT_EQ(block.catches[0].handler, 0x140001ca6ULL);
  EXPECT_EQ(block.catches[0].frame_offset, 0U);
  EXPECT_EQ(block.catches[1].adjectives, 0x40U);
  EXPECT_EQ(block.catches[1].type_descriptor, 0ULL);  // catch(...)
  EXPECT_TRUE(block.catches[1].type_name.empty());
  EXPECT_EQ(block.catches[1].handler, 0x140001ccdULL);
  EXPECT_EQ(block.catches[1].frame_offset, 0U);
  ASSERT_EQ(function->exception.ip_states.size(), 1U);
  EXPECT_EQ(function->exception.ip_states[0].ip, 0x140001004ULL);
  EXPECT_EQ(function->exception.ip_states[0].state, 0);
  // Every handler target is a .pdata function start in this image.
  for (const std::uint64_t target : donkey::handler_targets(*function)) {
    EXPECT_NE(find_start(read.value(), target), nullptr) << std::hex << target;
  }
  EXPECT_GE(read.value().exception_data, 1U);
}

// The FH4 fixture's protected call (0x140001004) gets ExceptionHandler edges to both catch
// handlers, and no other call in the image receives edges to catcher's catches.
TEST(Xdata, AnalysisLinksFh4CatchHandlersAsEdges) {
  auto loaded = donkey::load_binary(fixture("windows-exceptions-cpp-fh4-x64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  EXPECT_TRUE(analyzed.value().partial);
  EXPECT_TRUE(has_diagnostic(analyzed.value(), "analysis.exception_handling_not_modelled"));
  EXPECT_TRUE(has_edge(analyzed.value().cfg, 0x140001004ULL, 0x140001ca6ULL));
  EXPECT_TRUE(has_edge(analyzed.value().cfg, 0x140001004ULL, 0x140001ccdULL));
  auto read = donkey::read_xdata_of_image(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  const donkey::XdataFunction* catcher = find_start(read.value(), 0x140001000ULL);
  ASSERT_NE(catcher, nullptr);
  std::size_t catch_edges = 0;
  for (const donkey::CfgEdge& edge : analyzed.value().cfg.edges) {
    if (edge.kind != donkey::CfgEdgeKind::ExceptionHandler ||
        (edge.to != 0x140001ca6ULL && edge.to != 0x140001ccdULL)) {
      continue;
    }
    ++catch_edges;
    EXPECT_GE(edge.from, catcher->start);
    EXPECT_LT(edge.from, catcher->start + catcher->size);
  }
  EXPECT_EQ(catch_edges, 2U);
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

namespace {

donkey::BinaryImage synthetic_fh4_image() {
  donkey::BinaryImage image = synthetic_image();
  donkey::Symbol handler;
  handler.name = "__CxxFrameHandler4";
  handler.address = kImageBase + 0x2000;
  handler.kind = donkey::SymbolKind::Function;
  image.symbols.push_back(handler);
  return image;
}

std::vector<std::byte> synthetic_fh4_base(std::uint32_t func_info_rva = 0x6020) {
  std::vector<std::byte> file = synthetic_pe();
  file[kXdata] = std::byte{0x09};  // version 1, EHANDLER, no unwind codes
  put_u32(file, kXdata + 4, 0x2000);
  put_u32(file, kXdata + 8, func_info_rva);
  return file;
}

}  // namespace

// Exercises FH4 optional fields not present in the small fixture: BBT flags, separated IP-to-state
// map (`isSeparated`), `contIsRVA` with two continuation RVAs (`contAddr == 2`), and multi-byte
// compressed unsigned integers (2-byte, 3-byte, 4-byte, and 5-byte encodings).
TEST(Xdata, Fh4HandlesSeparatedIpMapAndContinuationModes) {
  std::vector<std::byte> file = synthetic_fh4_base(0x6020);
  // FuncInfo4 at 0x6020: isSeparated(0x02) | BBT(0x04) | UnwindMap(0x08) | TryBlockMap(0x10)
  std::size_t p = kXdata + 0x20;
  file[p++] = std::byte{0x1E};
  // bbtFlags (2-byte encoded: value 0x100 -> (0x100 << 2) | 1 = 0x401)
  file[p++] = std::byte{0x01};
  file[p++] = std::byte{0x04};
  put_u32(file, p, 0x6040);  // dispUnwindMap (mapped)
  p += 4;
  put_u32(file, p, 0x6050);  // dispTryBlockMap
  p += 4;
  put_u32(file, p, 0x6090);  // dispIPtoStateMap (SepIPtoStateMap4)
  p += 4;

  // TryBlockMap4 at 0x6050: 1 try block, tryLow=0, tryHigh=0, catchHigh=1, handlerArray=0x6060
  p = kXdata + 0x50;
  file[p++] = std::byte{0x02};  // count = 1
  file[p++] = std::byte{0x00};  // tryLow = 0
  file[p++] = std::byte{0x00};  // tryHigh = 0
  file[p++] = std::byte{0x02};  // catchHigh = 1
  put_u32(file, p, 0x6060);

  // HandlerMap4 at 0x6060: 1 handler with adjectives(0x01) | catchObj(0x04) | contIsRVA(0x08) |
  // contAddr=2 (0x20) = 0x2D.
  p = kXdata + 0x60;
  file[p++] = std::byte{0x02};  // count = 1
  file[p++] = std::byte{0x2D};  // header
  // adjectives (3-byte encoded: value 0x40 -> (0x40 << 3) | 3 = 0x203)
  file[p++] = std::byte{0x03};
  file[p++] = std::byte{0x02};
  file[p++] = std::byte{0x00};
  // catchObj (4-byte encoded: value 0x20 -> (0x20 << 4) | 7 = 0x207)
  file[p++] = std::byte{0x07};
  file[p++] = std::byte{0x02};
  file[p++] = std::byte{0x00};
  file[p++] = std::byte{0x00};
  put_u32(file, p, 0x2080);  // handler RVA (in .text)
  p += 4;
  put_u32(file, p, 0x2020);  // continuation RVA 0
  p += 4;
  put_u32(file, p, 0x2030);  // continuation RVA 1

  // SepIPtoStateMap4 at 0x6090: 1 segment starting at 0x2000 (matching function_start) with map at
  // 0x60a0
  p = kXdata + 0x90;
  file[p++] = std::byte{0x02};  // seg count = 1
  put_u32(file, p, 0x2000);
  p += 4;
  put_u32(file, p, 0x60a0);

  // IPtoStateMap4 at 0x60a0: 2 entries: (+4, state -1 -> enc 0), (+0x10, state 0 -> enc 1)
  p = kXdata + 0xa0;
  file[p++] = std::byte{0x04};  // count = 2
  file[p++] = std::byte{0x08};  // delta = 4
  file[p++] = std::byte{0x00};  // state + 1 = 0 -> state -1
  // delta = 0x10 (5-byte encoded: 0x0f, u32(0x10))
  file[p++] = std::byte{0x0f};
  put_u32(file, p, 0x10);
  p += 4;
  file[p++] = std::byte{0x02};  // state + 1 = 1 -> state 0

  auto read = donkey::read_xdata_of_image(synthetic_fh4_image(), file, 1000);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().functions.size(), 1U);
  const donkey::XdataFunction& function = read.value().functions[0];
  EXPECT_EQ(function.exception.kind, donkey::ExceptionData::Kind::CxxFrameInfo4);
  EXPECT_FALSE(function.exception.incomplete);
  EXPECT_EQ(function.exception.invalid_records, 0U);
  EXPECT_EQ(read.value().exception_data, 1U);
  EXPECT_EQ(read.value().undecoded_handlers, 0U);
  ASSERT_EQ(function.exception.try_blocks.size(), 1U);
  ASSERT_EQ(function.exception.try_blocks[0].catches.size(), 1U);
  const donkey::CxxCatch& c = function.exception.try_blocks[0].catches[0];
  EXPECT_EQ(c.adjectives, 0x40U);
  EXPECT_EQ(c.catch_object_offset, 0x20U);
  EXPECT_EQ(c.handler, kImageBase + 0x2080);
  ASSERT_EQ(function.exception.ip_states.size(), 2U);
  EXPECT_EQ(function.exception.ip_states[0].ip, kImageBase + 0x2004);
  EXPECT_EQ(function.exception.ip_states[0].state, -1);
  EXPECT_EQ(function.exception.ip_states[1].ip, kImageBase + 0x2014);
  EXPECT_EQ(function.exception.ip_states[1].state, 0);
}

// Malformed, reserved, truncated, overflowing, and capped FH4 tables fail deterministically and
// never report complete exception_data.
TEST(Xdata, Fh4RefusesMalformedTruncatedAndReservedInputs) {
  const auto read_case = [](const std::vector<std::byte>& file) {
    auto read = donkey::read_xdata_of_image(synthetic_fh4_image(), file, 1000);
    EXPECT_TRUE(read.has_value());
    return read.value();
  };

  // Null FuncInfo4 pointer.
  {
    auto r = read_case(synthetic_fh4_base(0));
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.incomplete);
    EXPECT_EQ(r.undecoded_handlers, 1U);
    EXPECT_EQ(r.exception_data, 0U);
  }
  // Reserved FuncInfoHeader bit 7.
  {
    auto file = synthetic_fh4_base();
    file[kXdata + 0x20] = std::byte{0x80};
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.incomplete);
    EXPECT_EQ(r.undecoded_handlers, 1U);
  }
  // Null dispIPtoStateMap.
  {
    auto file = synthetic_fh4_base();
    file[kXdata + 0x20] = std::byte{0x00};
    put_u32(file, kXdata + 0x21, 0);
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.incomplete);
    EXPECT_EQ(r.undecoded_handlers, 1U);
  }
  // Truncated 5-byte compressed unsigned int at end of .xdata.
  {
    auto file = synthetic_fh4_base(0x60fd);
    file[kXdata + 0xfd] = std::byte{0x04};  // BBT
    file[kXdata + 0xfe] = std::byte{0x0f};  // needs 5 bytes, only 2 remain
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.incomplete);
    EXPECT_EQ(r.undecoded_handlers, 1U);
  }
  // TryBlockMap4 count past kMaxTryBlocks (65536 via 5-byte encoding).
  {
    auto file = synthetic_fh4_base();
    file[kXdata + 0x20] = std::byte{0x10};  // TryBlockMap only
    put_u32(file, kXdata + 0x21, 0x6050);
    put_u32(file, kXdata + 0x25, 0x6090);
    file[kXdata + 0x50] = std::byte{0x0f};
    put_u32(file, kXdata + 0x51, 0x10000);
    file[kXdata + 0x90] = std::byte{0x00};  // 0 IP entries
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.incomplete);
    EXPECT_TRUE(r.functions[0].exception.try_blocks.empty());
    EXPECT_EQ(r.undecoded_handlers, 1U);
  }
  // Reserved contAddr == 3 in HandlerTypeHeader.
  {
    auto file = synthetic_fh4_base();
    file[kXdata + 0x20] = std::byte{0x10};
    put_u32(file, kXdata + 0x21, 0x6050);
    put_u32(file, kXdata + 0x25, 0x6090);
    file[kXdata + 0x50] = std::byte{0x02};  // 1 try block
    file[kXdata + 0x51] = std::byte{0x00};
    file[kXdata + 0x52] = std::byte{0x00};
    file[kXdata + 0x53] = std::byte{0x02};
    put_u32(file, kXdata + 0x54, 0x6060);
    file[kXdata + 0x60] = std::byte{0x02};  // 1 handler
    file[kXdata + 0x61] = std::byte{0x30};  // contAddr = 3 (reserved)
    put_u32(file, kXdata + 0x62, 0x2080);
    file[kXdata + 0x90] = std::byte{0x00};
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.incomplete);
    EXPECT_EQ(r.undecoded_handlers, 1U);
    ASSERT_EQ(r.functions[0].exception.try_blocks.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.try_blocks[0].catches.empty());
  }
  // Invalid records: try_low > try_high, non-code catch handler, and out-of-function IP entry.
  {
    auto file = synthetic_fh4_base();
    file[kXdata + 0x20] = std::byte{0x10};
    put_u32(file, kXdata + 0x21, 0x6050);
    put_u32(file, kXdata + 0x25, 0x6090);
    file[kXdata + 0x50] = std::byte{0x04};  // 2 try blocks
    // Try block 0: try_low=2 > try_high=1 (invalid)
    file[kXdata + 0x51] = std::byte{0x04};
    file[kXdata + 0x52] = std::byte{0x02};
    file[kXdata + 0x53] = std::byte{0x06};
    put_u32(file, kXdata + 0x54, 0x6060);
    // Try block 1: valid range, catch handler points into .rdata (non-code)
    file[kXdata + 0x58] = std::byte{0x00};
    file[kXdata + 0x59] = std::byte{0x00};
    file[kXdata + 0x5a] = std::byte{0x02};
    put_u32(file, kXdata + 0x5b, 0x6060);
    file[kXdata + 0x60] = std::byte{0x02};  // 1 catch
    file[kXdata + 0x61] = std::byte{0x00};
    put_u32(file, kXdata + 0x62, 0x6000);  // .xdata, not executable
    // IP map: 1 entry with delta 0x200 (past function end 0x2100)
    file[kXdata + 0x90] = std::byte{0x02};
    file[kXdata + 0x91] = std::byte{0x01};  // 2-byte encoded 0x200: (0x200 << 2) | 1 = 0x801
    file[kXdata + 0x92] = std::byte{0x08};
    file[kXdata + 0x93] = std::byte{0x02};  // state 0
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_FALSE(r.functions[0].exception.incomplete);
    EXPECT_EQ(r.functions[0].exception.invalid_records, 3U);
    EXPECT_TRUE(r.functions[0].exception.ip_states.empty());
    ASSERT_EQ(r.functions[0].exception.try_blocks.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.try_blocks[0].catches.empty());
  }
  // isCatch header missing required trailing dispFrame.
  {
    auto file = synthetic_fh4_base(0x60fb);
    file[kXdata + 0xfb] = std::byte{0x01};  // isCatch only
    put_u32(file, kXdata + 0xfc, 0x6090);   // final 4 bytes: no room for dispFrame
    file[kXdata + 0x90] = std::byte{0x00};
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_TRUE(r.functions[0].exception.incomplete);
    EXPECT_EQ(r.exception_data, 0U);
    EXPECT_EQ(r.undecoded_handlers, 1U);
  }
  // Separated map whose only contribution belongs to a different functionStart yields no states.
  {
    auto file = synthetic_fh4_base();
    file[kXdata + 0x20] = std::byte{0x02};  // isSeparated
    put_u32(file, kXdata + 0x21, 0x6090);
    file[kXdata + 0x90] = std::byte{0x02};  // 1 segment
    put_u32(file, kXdata + 0x91, 0x2010);   // != function_start (0x2000)
    put_u32(file, kXdata + 0x95, 0x60a0);
    file[kXdata + 0xa0] = std::byte{0x02};  // 1 IP entry
    file[kXdata + 0xa1] = std::byte{0x08};  // delta = 4
    file[kXdata + 0xa2] = std::byte{0x02};  // state = 0
    auto r = read_case(file);
    ASSERT_EQ(r.functions.size(), 1U);
    EXPECT_FALSE(r.functions[0].exception.incomplete);
    EXPECT_TRUE(r.functions[0].exception.ip_states.empty());
  }
}

namespace {

std::vector<std::byte> build_minimal_pe64(std::uint32_t dir_index, std::uint32_t dir_rva,
                                          std::uint32_t dir_size) {
  std::vector<std::byte> pe(0x1000, std::byte{0});
  auto put16 = [&pe](std::size_t at, std::uint16_t v) {
    pe.at(at) = static_cast<std::byte>(v & 0xFFU);
    pe.at(at + 1) = static_cast<std::byte>((v >> 8U) & 0xFFU);
  };
  auto put32 = [&pe](std::size_t at, std::uint32_t v) {
    for (std::size_t i = 0; i < 4; ++i) {
      pe.at(at + i) = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };
  auto put64 = [&pe](std::size_t at, std::uint64_t v) {
    for (std::size_t i = 0; i < 8; ++i) {
      pe.at(at + i) = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };
  auto put_name = [&pe](std::size_t at, const char* s) {
    for (std::size_t i = 0; s[i] != '\0'; ++i) {
      pe.at(at + i) = static_cast<std::byte>(s[i]);
    }
  };

  pe.at(0) = std::byte{'M'};
  pe.at(1) = std::byte{'Z'};
  put32(0x3C, 0x80);
  pe.at(0x80) = std::byte{'P'};
  pe.at(0x81) = std::byte{'E'};
  put16(0x84, 0x8664);  // IMAGE_FILE_MACHINE_AMD64
  put16(0x86, 2);       // 2 sections
  put16(0x94, 240);     // SizeOfOptionalHeader
  put16(0x96, 0x0022);  // Characteristics

  constexpr std::size_t kOpt = 0x98;
  put16(kOpt + 0, 0x020B);           // PE32+
  put32(kOpt + 16, 0x1000);          // AddressOfEntryPoint
  put64(kOpt + 24, 0x140000000ULL);  // ImageBase
  put32(kOpt + 32, 0x1000);          // SectionAlignment
  put32(kOpt + 36, 0x200);           // FileAlignment
  put32(kOpt + 56, 0x3000);          // SizeOfImage
  put32(kOpt + 60, 0x200);           // SizeOfHeaders
  put32(kOpt + 108, 16);             // NumberOfRvaAndSizes
  put32(kOpt + 112 + dir_index * 8U, dir_rva);
  put32(kOpt + 112 + dir_index * 8U + 4U, dir_size);

  // .text: RVA 0x1000, file 0x200, RX
  constexpr std::size_t kSec0 = kOpt + 240;
  put_name(kSec0, ".text");
  put32(kSec0 + 8, 0x200);
  put32(kSec0 + 12, 0x1000);
  put32(kSec0 + 16, 0x200);
  put32(kSec0 + 20, 0x200);
  put32(kSec0 + 36, 0x60000020U);

  // .rdata: RVA 0x2000, file 0x400, R
  constexpr std::size_t kSec1 = kSec0 + 40;
  put_name(kSec1, ".rdata");
  put32(kSec1 + 8, 0x400);
  put32(kSec1 + 12, 0x2000);
  put32(kSec1 + 16, 0x400);
  put32(kSec1 + 20, 0x400);
  put32(kSec1 + 36, 0x40000040U);

  pe.at(0x200) = std::byte{0xC3};
  pe.at(0x210) = std::byte{0xC3};
  pe.at(0x220) = std::byte{0xC3};
  return pe;
}

bool image_has_diagnostic(const donkey::BinaryImage& img, const std::string& code) {
  for (const auto& d : img.diagnostics) {
    if (d.code == code) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(Analysis, PeTlsCallbacksAreSeededAsFunctions) {
  auto pe = build_minimal_pe64(9, 0x2000, 40);
  auto put64 = [&pe](std::size_t at, std::uint64_t v) {
    for (std::size_t i = 0; i < 8; ++i) {
      pe.at(at + i) = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };
  // IMAGE_TLS_DIRECTORY64.AddressOfCallBacks at +24 -> 0x140002040.
  put64(0x400 + 24, 0x140002040ULL);
  put64(0x440, 0x140001010ULL);
  put64(0x448, 0x140001020ULL);
  put64(0x450, 0ULL);

  auto parsed = donkey::parse_binary(pe, "tls-test.exe");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_FALSE(parsed.value().partial);
  bool found_cb0 = false;
  bool found_cb1 = false;
  for (const auto& sym : parsed.value().symbols) {
    if (sym.name == "tls_callback_0" && sym.address == 0x140001010ULL &&
        sym.kind == donkey::SymbolKind::Function) {
      found_cb0 = true;
    }
    if (sym.name == "tls_callback_1" && sym.address == 0x140001020ULL &&
        sym.kind == donkey::SymbolKind::Function) {
      found_cb1 = true;
    }
  }
  EXPECT_TRUE(found_cb0);
  EXPECT_TRUE(found_cb1);

  auto analysis = donkey::analyze(parsed.value(), pe);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  bool fn0 = false;
  bool fn1 = false;
  for (const auto& fn : analysis.value().functions) {
    if (fn.address == 0x140001010ULL) {
      fn0 = true;
    }
    if (fn.address == 0x140001020ULL) {
      fn1 = true;
    }
  }
  EXPECT_TRUE(fn0);
  EXPECT_TRUE(fn1);

  // A directory declared shorter than its layout is still read, as the loader does, and said so.
  auto short_pe = build_minimal_pe64(9, 0x2000, 24);
  auto short_parsed = donkey::parse_binary(short_pe, "tls-short.exe");
  ASSERT_TRUE(short_parsed.has_value()) << short_parsed.diagnostic().message;
  EXPECT_TRUE(short_parsed.value().partial);
  EXPECT_TRUE(image_has_diagnostic(short_parsed.value(), "pe.tls_short_directory"));

  // Corrupt TLS directory RVA degrades gracefully to partial with pe.tls_out_of_bounds.
  auto bad_pe = build_minimal_pe64(9, 0x9000, 40);
  auto bad_parsed = donkey::parse_binary(bad_pe, "tls-bad.exe");
  ASSERT_TRUE(bad_parsed.has_value()) << bad_parsed.diagnostic().message;
  EXPECT_TRUE(bad_parsed.value().partial);
  EXPECT_TRUE(image_has_diagnostic(bad_parsed.value(), "pe.tls_out_of_bounds"));
}

TEST(Analysis, PeDelayLoadImportsAreParsedByNameAndOrdinal) {
  auto pe = build_minimal_pe64(13, 0x2000, 64);
  auto put32 = [&pe](std::size_t at, std::uint32_t v) {
    for (std::size_t i = 0; i < 4; ++i) {
      pe.at(at + i) = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };
  auto put64 = [&pe](std::size_t at, std::uint64_t v) {
    for (std::size_t i = 0; i < 8; ++i) {
      pe.at(at + i) = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };
  auto put_str = [&pe](std::size_t at, const char* s) {
    for (std::size_t i = 0; s[i] != '\0'; ++i) {
      pe.at(at + i) = static_cast<std::byte>(s[i]);
    }
  };

  // ImgDelayDescr at .rdata+0 (RVA 0x2000), dlattrRva = 1.
  put32(0x400 + 0, 1U);        // grAttrs
  put32(0x400 + 4, 0x2060U);   // rvaDLLName
  put32(0x400 + 8, 0x2080U);   // rvaHmod
  put32(0x400 + 12, 0x2090U);  // rvaIAT
  put32(0x400 + 16, 0x20B0U);  // rvaINT
  put_str(0x460, "DELAY.DLL");
  put64(0x4B0, 0x20D0ULL);             // named import Hint/Name RVA
  put64(0x4B8, (1ULL << 63U) | 7ULL);  // ordinal 7
  put64(0x4C0, 0ULL);
  put_str(0x4D2, "DelayFunc");

  auto parsed = donkey::parse_binary(pe, "delay-test.exe");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_FALSE(parsed.value().partial);
  bool found_named = false;
  bool found_ord = false;
  for (const auto& sym : parsed.value().symbols) {
    if (sym.name == "DelayFunc" && sym.module == "DELAY.DLL" && sym.address == 0x140002090ULL &&
        sym.imported && !sym.by_ordinal && sym.kind == donkey::SymbolKind::Import) {
      found_named = true;
    }
    if (sym.name == "ordinal_7" && sym.module == "DELAY.DLL" && sym.address == 0x140002098ULL &&
        sym.imported && sym.by_ordinal && sym.kind == donkey::SymbolKind::Import) {
      found_ord = true;
    }
  }
  EXPECT_TRUE(found_named);
  EXPECT_TRUE(found_ord);

  // A descriptor that runs past the data of its section is not read from the next bytes.
  const auto straddling = build_minimal_pe64(13, 0x23F0, 32);
  auto straddled = donkey::parse_binary(straddling, "delay-straddle.exe");
  ASSERT_TRUE(straddled.has_value()) << straddled.diagnostic().message;
  EXPECT_TRUE(image_has_diagnostic(straddled.value(), "pe.delay_import_out_of_bounds"));

  const auto tls_straddling = build_minimal_pe64(9, 0x23F0, 40);
  auto tls_straddled = donkey::parse_binary(tls_straddling, "tls-straddle.exe");
  ASSERT_TRUE(tls_straddled.has_value()) << tls_straddled.diagnostic().message;
  EXPECT_TRUE(image_has_diagnostic(tls_straddled.value(), "pe.tls_out_of_bounds"));

  // An IAT that no section maps names no import.
  auto unmapped_iat = pe;
  unmapped_iat.at(0x400 + 13) = std::byte{0x90};  // rvaIAT 0x2090 -> 0x9090
  auto unmapped = donkey::parse_binary(unmapped_iat, "delay-unmapped.exe");
  ASSERT_TRUE(unmapped.has_value()) << unmapped.diagnostic().message;
  EXPECT_TRUE(unmapped.value().partial);
  EXPECT_TRUE(image_has_diagnostic(unmapped.value(), "pe.delay_import_out_of_bounds"));
  for (const auto& symbol : unmapped.value().symbols) {
    EXPECT_NE(symbol.module, "DELAY.DLL");
  }

  // The declared size bounds the descriptors: one slot leaves no room for the terminator.
  auto one_slot = build_minimal_pe64(13, 0x2000, 32);
  std::copy(pe.begin() + 0x400, pe.end(), one_slot.begin() + 0x400);
  auto unterminated = donkey::parse_binary(one_slot, "delay-short.exe");
  ASSERT_TRUE(unterminated.has_value()) << unterminated.diagnostic().message;
  EXPECT_TRUE(unterminated.value().partial);
  EXPECT_TRUE(image_has_diagnostic(unterminated.value(), "pe.delay_import_unterminated"));

  // Corrupt delay-import directory RVA degrades gracefully to partial.
  auto bad_pe = build_minimal_pe64(13, 0x9000, 32);
  auto bad_parsed = donkey::parse_binary(bad_pe, "delay-bad.exe");
  ASSERT_TRUE(bad_parsed.has_value()) << bad_parsed.diagnostic().message;
  EXPECT_TRUE(bad_parsed.value().partial);
  EXPECT_TRUE(image_has_diagnostic(bad_parsed.value(), "pe.delay_import_out_of_bounds"));
}
