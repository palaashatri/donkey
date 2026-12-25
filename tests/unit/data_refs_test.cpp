#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/data_refs.h"
#include "donkey/binary/image.h"

namespace {

void put16(std::vector<std::byte>& data, std::size_t at, std::uint16_t value) {
  for (std::size_t i = 0; i < 2; ++i) {
    data[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xffU);
  }
}

void put32(std::vector<std::byte>& data, std::size_t at, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    data[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xffU);
  }
}

void put64(std::vector<std::byte>& data, std::size_t at, std::uint64_t value) {
  for (std::size_t i = 0; i < 8; ++i) {
    data[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xffU);
  }
}

donkey::Section make_section(const char* name, std::uint64_t address, std::uint64_t offset,
                             std::uint64_t size, bool executable) {
  donkey::Section out;
  out.name = name;
  out.address = address;
  out.file_offset = offset;
  out.file_size = size;
  out.virtual_size = size;
  out.executable = executable;
  out.readable = true;
  out.has_file_data = true;
  return out;
}

bool has_edge(const std::vector<donkey::DataRefEdge>& edges, std::uint64_t from, std::uint64_t to,
              donkey::DataRefEdgeKind kind) {
  return std::any_of(edges.begin(), edges.end(), [&](const donkey::DataRefEdge& edge) {
    return edge.from == from && edge.to == to && edge.kind == kind;
  });
}

struct SyntheticElf {
  donkey::BinaryImage image;
  std::vector<std::byte> data;
  donkey::AnalysisResult analysis;
};

SyntheticElf make_elf_chain() {
  SyntheticElf fixture;
  fixture.data.assign(0x4000, std::byte{0});
  fixture.image.format = donkey::BinaryFormat::Elf;
  fixture.image.architecture = donkey::Architecture::X86_64;
  fixture.image.bits = 64;
  fixture.image.entry_point = 0x1000;
  fixture.image.file_size = fixture.data.size();
  fixture.image.sections.push_back(make_section(".text", 0x1000, 0x0000, 0x100, true));
  fixture.image.sections.push_back(make_section(".rodata", 0x2000, 0x1000, 0x100, false));
  fixture.image.sections.push_back(make_section(".data", 0x3000, 0x2000, 0x100, false));
  fixture.image.sections.push_back(make_section(".rela.dyn", 0x4000, 0x3000, 48, false));

  // .data: slot 0x3000 points to string at 0x2000; slot 0x3008 points to code at 0x1020.
  put64(fixture.data, 0x2000, 0x2000);
  put64(fixture.data, 0x2008, 0x1020);
  // .rela.dyn entry 0: R_X86_64_RELATIVE (8), place=0x3000, addend=0x2000.
  put64(fixture.data, 0x3000, 0x3000);
  put64(fixture.data, 0x3008, 8);
  put64(fixture.data, 0x3010, 0x2000);
  // .rela.dyn entry 1: R_X86_64_RELATIVE (8), place=0x3008, addend=0x1020.
  put64(fixture.data, 0x3018, 0x3008);
  put64(fixture.data, 0x3020, 8);
  put64(fixture.data, 0x3028, 0x1020);

  donkey::Function fn;
  fn.id = donkey::FunctionId{1};
  fn.name = "entry_fn";
  fn.address = 0x1000;
  fixture.analysis.functions.push_back(fn);
  fixture.analysis.cfg.functions.push_back(fn);

  donkey::BasicBlock block;
  block.id = donkey::BasicBlockId{1};
  block.function = fn.id;
  block.address = 0x1000;
  block.end_address = 0x1010;
  fixture.analysis.cfg.blocks.push_back(block);

  donkey::StringLiteral str;
  str.address = 0x2000;
  str.mapped = true;
  str.text = "hello_data";
  str.encoding = "ascii";
  fixture.analysis.strings.push_back(str);

  fixture.analysis.xrefs.push_back(donkey::Xref{0x1004, 0x3000, donkey::XrefKind::Data});
  return fixture;
}

TEST(DataRefs, CodeToDataAndElfRelocationChain) {
  const SyntheticElf fixture = make_elf_chain();
  const auto built = donkey::build_data_reference_graph(fixture.image, fixture.data,
                                                        fixture.analysis);
  ASSERT_TRUE(built.has_value()) << built.diagnostic().message;
  const donkey::DataRefGraph& graph = built.value();
  EXPECT_FALSE(graph.partial);
  ASSERT_EQ(graph.edges.size(), 3U);
  EXPECT_TRUE(has_edge(graph.edges, 0x1004, 0x3000, donkey::DataRefEdgeKind::CodeToData));
  EXPECT_TRUE(has_edge(graph.edges, 0x3000, 0x2000, donkey::DataRefEdgeKind::RelocationPointer));
  EXPECT_TRUE(has_edge(graph.edges, 0x3008, 0x1020, donkey::DataRefEdgeKind::RelocationPointer));

  for (const donkey::DataRefEdge& edge : graph.edges) {
    if (edge.kind == donkey::DataRefEdgeKind::CodeToData) {
      EXPECT_EQ(edge.from_function, 0x1000U);
    }
  }

  ASSERT_NE(graph.find_node(0x1004), nullptr);
  EXPECT_EQ(graph.find_node(0x1004)->kind, donkey::DataRefNodeKind::Code);
  ASSERT_NE(graph.find_node(0x3000), nullptr);
  EXPECT_EQ(graph.find_node(0x3000)->kind, donkey::DataRefNodeKind::Data);
  EXPECT_EQ(graph.find_node(0x3000)->incoming_count, 1U);
  EXPECT_EQ(graph.find_node(0x3000)->outgoing_count, 1U);
  ASSERT_NE(graph.find_node(0x2000), nullptr);
  EXPECT_EQ(graph.find_node(0x2000)->kind, donkey::DataRefNodeKind::String);
  EXPECT_EQ(graph.find_node(0x2000)->name, "hello_data");
  ASSERT_NE(graph.find_node(0x1020), nullptr);
  EXPECT_EQ(graph.find_node(0x1020)->kind, donkey::DataRefNodeKind::Code);

  EXPECT_EQ(graph.incoming_to(0x3000).size(), 1U);
  EXPECT_EQ(graph.outgoing_from(0x3000).size(), 1U);

  // Depth 1 outgoing from 0x1004 reaches 0x3000 only.
  donkey::DataRefExpandOptions out1;
  out1.direction = donkey::DataRefDirection::Outgoing;
  out1.max_depth = 1;
  const auto sub1 = donkey::expand_data_references(graph, 0x1004, out1);
  ASSERT_TRUE(sub1.has_value());
  EXPECT_TRUE(sub1.value().root_found);
  EXPECT_EQ(sub1.value().nodes.size(), 2U);
  EXPECT_EQ(sub1.value().edges.size(), 1U);

  // Depth 2 outgoing from 0x1004 reaches 0x3000 -> 0x2000.
  donkey::DataRefExpandOptions out2;
  out2.direction = donkey::DataRefDirection::Outgoing;
  out2.max_depth = 2;
  const auto sub2 = donkey::expand_data_references(graph, 0x1004, out2);
  ASSERT_TRUE(sub2.has_value());
  EXPECT_EQ(sub2.value().nodes.size(), 3U);
  EXPECT_EQ(sub2.value().edges.size(), 2U);

  // Incoming from 0x2000 at depth 2 walks back through 0x3000 to 0x1004.
  donkey::DataRefExpandOptions in2;
  in2.direction = donkey::DataRefDirection::Incoming;
  in2.max_depth = 2;
  const auto sub_in = donkey::expand_data_references(graph, 0x2000, in2);
  ASSERT_TRUE(sub_in.has_value());
  EXPECT_EQ(sub_in.value().nodes.size(), 3U);
  EXPECT_EQ(sub_in.value().edges.size(), 2U);

  // Missing root returns root_found = false without error.
  const auto missing = donkey::expand_data_references(graph, 0xdeadbeef);
  ASSERT_TRUE(missing.has_value());
  EXPECT_FALSE(missing.value().root_found);
}

TEST(DataRefs, PeBaseRelocationsLinkDataToDataAndCode) {
  constexpr std::uint64_t kBase = 0x140000000;
  donkey::BinaryImage image;
  std::vector<std::byte> data(0x300, std::byte{0});
  image.format = donkey::BinaryFormat::Pe;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.image_base = kBase;
  image.entry_point = kBase + 0x1000;
  image.file_size = data.size();
  image.sections.push_back(make_section(".text", kBase + 0x1000, 0x000, 0x100, true));
  image.sections.push_back(make_section(".data", kBase + 0x2000, 0x100, 0x100, false));
  image.sections.push_back(make_section(".reloc", kBase + 0x3000, 0x200, 12, false));

  put64(data, 0x100, kBase + 0x2080);  // data -> data
  put64(data, 0x108, kBase + 0x1010);  // data -> code
  put32(data, 0x200, 0x2000);          // page RVA
  put32(data, 0x204, 12);              // block size
  put16(data, 0x208, static_cast<std::uint16_t>((10U << 12U) | 0U));
  put16(data, 0x20a, static_cast<std::uint16_t>((10U << 12U) | 8U));

  donkey::AnalysisResult analysis;
  const auto built = donkey::build_data_reference_graph(image, data, analysis);
  ASSERT_TRUE(built.has_value()) << built.diagnostic().message;
  EXPECT_FALSE(built.value().partial);
  ASSERT_EQ(built.value().edges.size(), 2U);
  EXPECT_TRUE(has_edge(built.value().edges, kBase + 0x2000, kBase + 0x2080,
                       donkey::DataRefEdgeKind::RelocationPointer));
  EXPECT_TRUE(has_edge(built.value().edges, kBase + 0x2008, kBase + 0x1010,
                       donkey::DataRefEdgeKind::RelocationPointer));
}

TEST(DataRefs, RawWordPointersAreOptInAndNeverShadowRelocations) {
  SyntheticElf fixture = make_elf_chain();
  // Add an unrelocated raw pointer at 0x3010 -> 0x2040.
  put64(fixture.data, 0x2010, 0x2040);

  const auto default_graph =
      donkey::build_data_reference_graph(fixture.image, fixture.data, fixture.analysis);
  ASSERT_TRUE(default_graph.has_value());
  EXPECT_FALSE(has_edge(default_graph.value().edges, 0x3010, 0x2040,
                        donkey::DataRefEdgeKind::RawWordPointer));

  donkey::DataRefGraphOptions with_raw;
  with_raw.include_raw_word_pointers = true;
  const auto raw_graph = donkey::build_data_reference_graph(fixture.image, fixture.data,
                                                            fixture.analysis, with_raw);
  ASSERT_TRUE(raw_graph.has_value());
  EXPECT_TRUE(has_edge(raw_graph.value().edges, 0x3010, 0x2040,
                       donkey::DataRefEdgeKind::RawWordPointer));
  // Relocation-proven pairs (0x3000->0x2000, 0x3008->0x1020) are not duplicated as raw words.
  EXPECT_FALSE(has_edge(raw_graph.value().edges, 0x3000, 0x2000,
                        donkey::DataRefEdgeKind::RawWordPointer));
  EXPECT_FALSE(has_edge(raw_graph.value().edges, 0x3008, 0x1020,
                        donkey::DataRefEdgeKind::RawWordPointer));
}

TEST(DataRefs, RespectsEdgeCapNodeCapUnreadableRelocAndCancellation) {
  const SyntheticElf fixture = make_elf_chain();

  donkey::DataRefGraphOptions edge_cap;
  edge_cap.max_edges = 2;
  const auto capped = donkey::build_data_reference_graph(fixture.image, fixture.data,
                                                         fixture.analysis, edge_cap);
  ASSERT_TRUE(capped.has_value());
  EXPECT_TRUE(capped.value().partial);
  EXPECT_EQ(capped.value().edges.size(), 2U);
  EXPECT_TRUE(std::any_of(capped.value().diagnostics.begin(), capped.value().diagnostics.end(),
                          [](const donkey::Diagnostic& d) {
                            return d.code == "analysis.data_refs_limit";
                          }));

  // Corrupt PE .reloc block size.
  donkey::BinaryImage pe;
  std::vector<std::byte> pe_data(0x100, std::byte{0});
  pe.format = donkey::BinaryFormat::Pe;
  pe.architecture = donkey::Architecture::X86_64;
  pe.bits = 64;
  pe.image_base = 0x140000000;
  pe.sections.push_back(make_section(".reloc", 0x140003000, 0x0, 12, false));
  put32(pe_data, 0, 0x2000);
  put32(pe_data, 4, 64);  // past section size 12
  donkey::AnalysisResult empty_analysis;
  const auto bad_reloc = donkey::build_data_reference_graph(pe, pe_data, empty_analysis);
  ASSERT_TRUE(bad_reloc.has_value());
  EXPECT_TRUE(bad_reloc.value().partial);
  EXPECT_TRUE(std::any_of(bad_reloc.value().diagnostics.begin(),
                          bad_reloc.value().diagnostics.end(),
                          [](const donkey::Diagnostic& d) {
                            return d.code == "analysis.data_refs_unreadable";
                          }));

  // Expansion truncation on max_nodes.
  const auto full =
      donkey::build_data_reference_graph(fixture.image, fixture.data, fixture.analysis);
  ASSERT_TRUE(full.has_value());
  donkey::DataRefExpandOptions node_cap;
  node_cap.direction = donkey::DataRefDirection::Both;
  node_cap.max_depth = 3;
  node_cap.max_nodes = 2;
  const auto trunc = donkey::expand_data_references(full.value(), 0x1004, node_cap);
  ASSERT_TRUE(trunc.has_value());
  EXPECT_TRUE(trunc.value().truncated);
  EXPECT_EQ(trunc.value().nodes.size(), 2U);

  // Zero edge cap must not attach unreachable neighbor nodes.
  donkey::DataRefExpandOptions zero_edges;
  zero_edges.direction = donkey::DataRefDirection::Both;
  zero_edges.max_depth = 2;
  zero_edges.max_edges = 0;
  const auto no_edges = donkey::expand_data_references(full.value(), 0x1004, zero_edges);
  ASSERT_TRUE(no_edges.has_value());
  EXPECT_TRUE(no_edges.value().truncated);
  EXPECT_EQ(no_edges.value().nodes.size(), 1U);
  EXPECT_TRUE(no_edges.value().edges.empty());

  // Cancellation.
  donkey::CancellationToken cancelled;
  cancelled.cancel();
  donkey::DataRefGraphOptions cancel_opts;
  cancel_opts.cancellation_token = cancelled;
  const auto cancel_build = donkey::build_data_reference_graph(fixture.image, fixture.data,
                                                               fixture.analysis, cancel_opts);
  ASSERT_FALSE(cancel_build.has_value());
  EXPECT_EQ(cancel_build.diagnostic().code, "analysis.data_refs_cancelled");
  donkey::DataRefExpandOptions cancel_expand;
  cancel_expand.cancellation_token = cancelled;
  const auto cancel_sub = donkey::expand_data_references(full.value(), 0x1004, cancel_expand);
  ASSERT_FALSE(cancel_sub.has_value());
  EXPECT_EQ(cancel_sub.diagnostic().code, "analysis.data_refs_cancelled");
}

}  // namespace
