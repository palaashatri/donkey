#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/link_calls.h"
#include "donkey/binary/image.h"
#include "donkey/binary/link.h"
#include "donkey/binary/plt.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/link/" + name;
}

const donkey::Symbol* export_named(const donkey::BinaryImage& image, const std::string& name) {
  for (const donkey::Symbol& symbol : image.symbols) {
    if (symbol.exported && symbol.name == name) {
      return &symbol;
    }
  }
  return nullptr;
}

const donkey::ImportCall* call_named(const std::vector<donkey::ImportCall>& calls,
                                     const std::string& name) {
  for (const donkey::ImportCall& call : calls) {
    if (call.name == name) {
      return &call;
    }
  }
  return nullptr;
}

/// The IAT slot address of the PE import `name`, or 0.
std::uint64_t slot_of(const donkey::BinaryImage& image, const std::string& name) {
  std::uint64_t slot = 0;
  for (const donkey::Symbol& symbol : image.symbols) {
    if (symbol.imported && symbol.name == name) {
      slot = symbol.address;
    }
  }
  return slot;
}

}  // namespace

TEST(PltStubs, NamesEachStubByTheImportItCalls) {
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  ASSERT_TRUE(consumer.has_value());
  const std::map<std::uint64_t, std::string> stubs =
      donkey::plt_stub_imports(consumer.value().image, consumer.value().data);
  std::map<std::string, int> by_name;
  for (const auto& [address, name] : stubs) {
    EXPECT_NE(address, 0U);
    ++by_name[name];
  }
  EXPECT_EQ(by_name["provided_fn"], 1);
  EXPECT_EQ(by_name["missing_fn"], 1);
}

TEST(PltStubs, EveryStubNamesAnImportOfItsOwnImage) {
  // The provider exports provided_fn and imports __cxa_finalize, so its stub can only name the
  // latter. An export of the image itself must never be given a stub.
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(provider.has_value());
  const std::map<std::uint64_t, std::string> stubs =
      donkey::plt_stub_imports(provider.value().image, provider.value().data);
  ASSERT_FALSE(stubs.empty());
  for (const auto& [address, name] : stubs) {
    bool imported = false;
    for (const donkey::Symbol& symbol : provider.value().image.symbols) {
      imported = imported || (symbol.name == name && symbol.imported);
    }
    EXPECT_TRUE(imported) << name;
  }
  EXPECT_EQ(donkey::plt_stub_imports(provider.value().image, provider.value().data).count(0U), 0U);
}

TEST(LinkCalls, ACallThroughAPltStubIsBoundToTheExportItsImporterNeeds) {
  // libother.so.1 is listed before libprovider.so.1 and exports the same name. The consumer needs
  // libprovider.so.1, so its call to provided_fn must go to that export.
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  auto other = donkey::load_binary(fixture("libother.so.1"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && other.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&other.value().image, other.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto other_analysis = donkey::analyze(other.value().image, other.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && other_analysis.has_value() &&
              provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{
      consumer_analysis.value(), other_analysis.value(), provider_analysis.value()};

  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const std::vector<donkey::ImportCall>& calls = resolved.value();

  const donkey::ImportCall* bound = call_named(calls, "provided_fn");
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->importer, 0U);
  EXPECT_EQ(bound->provider, 2U);
  const donkey::Symbol* exported = export_named(provider.value().image, "provided_fn");
  ASSERT_NE(exported, nullptr);
  EXPECT_EQ(bound->to, exported->address);
  EXPECT_NE(bound->to, 0U);
  // The call is a real call instruction of the consumer, and it goes to the stub the PLT names.
  EXPECT_EQ(bound->kind, donkey::XrefKind::Call);
  bool is_an_xref = false;
  for (const donkey::Xref& xref : consumer_analysis.value().xrefs) {
    is_an_xref = is_an_xref || (xref.from == bound->from && xref.to == bound->stub &&
                                xref.kind == donkey::XrefKind::Call);
  }
  EXPECT_TRUE(is_an_xref);
}

TEST(LinkCalls, ACallToAnImportNoInputExportsIsListedUnbound) {
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const donkey::ImportCall* missing = call_named(resolved.value(), "missing_fn");
  ASSERT_NE(missing, nullptr);
  EXPECT_EQ(missing->provider, donkey::kUnboundImport);
  EXPECT_EQ(missing->to, 0U);
}

TEST(LinkCalls, OneAnalysisIsNeededForEachInput) {
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  ASSERT_TRUE(consumer_analysis.has_value());
  const std::vector<donkey::AnalysisResult> one{consumer_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, one);
  ASSERT_FALSE(resolved.has_value());
  EXPECT_EQ(resolved.diagnostic().code, "link.analyses_mismatch");
}

// libconsumer_got.so is built with -fno-plt, so its calls to provided_fn and missing_fn read their
// GOT slots (`call *slot(%rip)`) and have no PLT stub. It also loads provided_fn's slot without
// calling it (address_of_provided), and calls __gmon_start__ through a register it loaded.

TEST(GotSlots, NamesEachSlotByTheImportItLoads) {
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  ASSERT_TRUE(consumer.has_value());
  const std::map<std::uint64_t, std::string> slots =
      donkey::got_import_slots(consumer.value().image, consumer.value().data);
  std::map<std::string, int> by_name;
  for (const auto& [address, name] : slots) {
    EXPECT_NE(address, 0U);
    ++by_name[name];
  }
  EXPECT_EQ(by_name["provided_fn"], 1);
  EXPECT_EQ(by_name["missing_fn"], 1);
}

TEST(LinkCalls, ACallThroughAGotSlotIsBoundToTheExportItsImporterNeeds) {
  // libother.so.1 is listed before libprovider.so.1 and exports the same name. The consumer needs
  // libprovider.so.1, so the call through its GOT slot must go to that export.
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  auto other = donkey::load_binary(fixture("libother.so.1"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && other.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&other.value().image, other.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto other_analysis = donkey::analyze(other.value().image, other.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && other_analysis.has_value() &&
              provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{
      consumer_analysis.value(), other_analysis.value(), provider_analysis.value()};

  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const donkey::ImportCall* bound = call_named(resolved.value(), "provided_fn");
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->importer, 0U);
  EXPECT_EQ(bound->provider, 2U);
  const donkey::Symbol* exported = export_named(provider.value().image, "provided_fn");
  ASSERT_NE(exported, nullptr);
  EXPECT_EQ(bound->to, exported->address);
  EXPECT_NE(bound->to, 0U);
  EXPECT_EQ(bound->kind, donkey::XrefKind::Call);

  // The slot the call reads is the one the GLOB_DAT relocation names for provided_fn, and the
  // call instruction reads it: a data xref from the call to the slot.
  std::uint64_t slot = 0;
  for (const auto& [address, name] :
       donkey::got_import_slots(consumer.value().image, consumer.value().data)) {
    if (name == "provided_fn") {
      slot = address;
    }
  }
  ASSERT_NE(slot, 0U);
  EXPECT_EQ(bound->stub, slot);
  bool reads_slot = false;
  for (const donkey::Xref& xref : consumer_analysis.value().xrefs) {
    reads_slot = reads_slot || (xref.from == bound->from && xref.to == slot &&
                                xref.kind == donkey::XrefKind::Data);
  }
  EXPECT_TRUE(reads_slot);
}

TEST(LinkCalls, ACallThroughAGotSlotToAnImportNoInputExportsIsListedUnbound) {
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const donkey::ImportCall* missing = call_named(resolved.value(), "missing_fn");
  ASSERT_NE(missing, nullptr);
  EXPECT_EQ(missing->kind, donkey::XrefKind::Call);
  EXPECT_EQ(missing->provider, donkey::kUnboundImport);
  EXPECT_EQ(missing->to, 0U);
}

TEST(LinkCalls, ALoadOfAGotSlotThatIsNotCalledIsNotListed) {
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  std::uint64_t slot = 0;
  for (const auto& [address, name] :
       donkey::got_import_slots(consumer.value().image, consumer.value().data)) {
    if (name == "provided_fn") {
      slot = address;
    }
  }
  ASSERT_NE(slot, 0U);
  // Two instructions read the slot: the call in got_consumer_fn and the load in
  // address_of_provided.
  int reads = 0;
  for (const donkey::Xref& xref : consumer_analysis.value().xrefs) {
    reads += (xref.to == slot && xref.kind == donkey::XrefKind::Data) ? 1 : 0;
  }
  EXPECT_EQ(reads, 2);

  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  int listed = 0;
  for (const donkey::ImportCall& call : resolved.value()) {
    listed += (call.stub == slot) ? 1 : 0;
  }
  EXPECT_EQ(listed, 1);
}

TEST(LinkCalls, ACallThroughARegisterLoadedFromAGotSlotIsNotListed) {
  // _init loads __gmon_start__'s slot into rax and calls rax. No instruction calls the slot
  // itself, so the call is not bound to the import: a documented gap, not a guess.
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  EXPECT_EQ(call_named(resolved.value(), "__gmon_start__"), nullptr);
}

// The fixture also calls own_fn, which the image defines and exports. With -fsemantic-interposition
// the call goes through a PLT stub whose JUMP_SLOT names own_fn, and the address the fixture takes
// of own_fn is a GLOB_DAT slot. Neither is an import of the image, so neither may be listed as one.

TEST(GotSlots, ASymbolTheImageDefinesIsNotAnImportSlot) {
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  ASSERT_TRUE(consumer.has_value());
  for (const auto& [address, name] :
       donkey::got_import_slots(consumer.value().image, consumer.value().data)) {
    EXPECT_NE(name, "own_fn") << "slot " << address;
  }
}

TEST(PltStubs, AStubForAFunctionTheImageDefinesIsNotNamedAnImport) {
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  ASSERT_TRUE(consumer.has_value());
  for (const auto& [address, name] :
       donkey::plt_stub_imports(consumer.value().image, consumer.value().data)) {
    EXPECT_NE(name, "own_fn") << "stub " << address;
  }
}

TEST(LinkCalls, ACallToAFunctionTheImageDefinesIsNotListed) {
  auto consumer = donkey::load_binary(fixture("libconsumer_got.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  // The call is really there: the analysis sees a call to the own_fn stub.
  bool calls_own_stub = false;
  for (const donkey::Xref& xref : consumer_analysis.value().xrefs) {
    calls_own_stub = calls_own_stub || xref.kind == donkey::XrefKind::Call;
  }
  EXPECT_TRUE(calls_own_stub);
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  EXPECT_EQ(call_named(resolved.value(), "own_fn"), nullptr);
  // The imports of the same image are still listed.
  EXPECT_NE(call_named(resolved.value(), "provided_fn"), nullptr);
  EXPECT_NE(call_named(resolved.value(), "missing_fn"), nullptr);
}

// PE (G15-T2): an IAT slot is the PE form of a GOT slot. The fixture calls provided_fn through
// its IAT slot, calls provided_thunk_fn through a MinGW import thunk (`jmp *slot(%rip)`), and
// reads provided_value's slot without calling it.

TEST(LinkCalls, APeCallThroughTheIatIsBoundToTheExportItsImporterNeeds) {
  auto consumer = donkey::load_binary(fixture("pe/consumer.exe"));
  auto other = donkey::load_binary(fixture("pe/other.dll"));
  auto provider = donkey::load_binary(fixture("pe/provider.dll"));
  ASSERT_TRUE(consumer.has_value() && other.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&other.value().image, other.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto other_analysis = donkey::analyze(other.value().image, other.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && other_analysis.has_value() &&
              provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{
      consumer_analysis.value(), other_analysis.value(), provider_analysis.value()};

  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const std::vector<donkey::ImportCall>& calls = resolved.value();
  const donkey::Symbol* exported = export_named(provider.value().image, "provided_fn");
  ASSERT_NE(exported, nullptr);
  const std::uint64_t slot = slot_of(consumer.value().image, "provided_fn");
  ASSERT_NE(slot, 0U);
  const donkey::ImportCall* direct = nullptr;
  for (const donkey::ImportCall& call : calls) {
    if (call.name == "provided_fn" && call.kind == donkey::XrefKind::Call && call.stub == slot) {
      direct = &call;
    }
  }
  ASSERT_NE(direct, nullptr);
  EXPECT_EQ(direct->importer, 0U);
  EXPECT_EQ(direct->provider, 2U);
  EXPECT_EQ(direct->to, exported->address);
  EXPECT_NE(direct->to, 0U);
  // The call instruction reads the slot: a data xref from the call to it.
  bool reads_slot = false;
  for (const donkey::Xref& xref : consumer_analysis.value().xrefs) {
    reads_slot = reads_slot || (xref.from == direct->from && xref.to == slot &&
                                xref.kind == donkey::XrefKind::Data);
  }
  EXPECT_TRUE(reads_slot);
}

TEST(LinkCalls, APeCallThroughAnImportThunkIsBoundToTheExportItsImporterNeeds) {
  // provided_thunk_fn is declared without dllimport, so MinGW emits a jmp thunk for it and the
  // call goes to the thunk, not to the IAT slot. The call site is still bound to the import.
  auto consumer = donkey::load_binary(fixture("pe/consumer.exe"));
  auto provider = donkey::load_binary(fixture("pe/provider.dll"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const std::uint64_t slot = slot_of(consumer.value().image, "provided_thunk_fn");
  ASSERT_NE(slot, 0U);
  const donkey::Symbol* exported = export_named(provider.value().image, "provided_thunk_fn");
  ASSERT_NE(exported, nullptr);
  const donkey::ImportCall* through_thunk = nullptr;
  for (const donkey::ImportCall& call : resolved.value()) {
    if (call.name == "provided_thunk_fn" && call.kind == donkey::XrefKind::Call &&
        call.stub != slot) {
      through_thunk = &call;
    }
  }
  ASSERT_NE(through_thunk, nullptr);
  EXPECT_EQ(through_thunk->provider, 1U);
  EXPECT_EQ(through_thunk->to, exported->address);
}

TEST(LinkCalls, APeLoadOfAnIatSlotThatIsNotCalledIsNotListed) {
  auto consumer = donkey::load_binary(fixture("pe/consumer.exe"));
  auto provider = donkey::load_binary(fixture("pe/provider.dll"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  const std::uint64_t slot = slot_of(consumer.value().image, "provided_value");
  ASSERT_NE(slot, 0U);
  int data_reads = 0;
  for (const donkey::Xref& xref : consumer_analysis.value().xrefs) {
    data_reads += (xref.to == slot && xref.kind == donkey::XrefKind::Data) ? 1 : 0;
  }
  EXPECT_GE(data_reads, 1);
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  EXPECT_EQ(call_named(resolved.value(), "provided_value"), nullptr);
}

TEST(LinkCalls, APeCallToAnImportNoInputExportsIsListedUnbound) {
  // abort is imported from a Windows runtime DLL that is not an input: the call is listed, with no
  // provider, rather than dropped.
  auto consumer = donkey::load_binary(fixture("pe/consumer.exe"));
  auto provider = donkey::load_binary(fixture("pe/provider.dll"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.value().image, consumer.value().data);
  auto provider_analysis = donkey::analyze(provider.value().image, provider.value().data);
  ASSERT_TRUE(consumer_analysis.has_value() && provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{consumer_analysis.value(),
                                                     provider_analysis.value()};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const donkey::ImportCall* abort_call = call_named(resolved.value(), "abort");
  ASSERT_NE(abort_call, nullptr);
  EXPECT_EQ(abort_call->provider, donkey::kUnboundImport);
  EXPECT_EQ(abort_call->to, 0U);
}

// A name imported from two DLLs must not be attributed to the first binding. The slots carry the
// DLL, so each call takes its own import's binding.
TEST(LinkCalls, ADuplicateImportNameIsBoundByItsDllNotToTheFirstBinding) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Pe;
  image.path = "consumer.exe";
  donkey::Symbol from_a;
  from_a.name = "foo";
  from_a.imported = true;
  from_a.module = "a.dll";
  from_a.address = 0x1000;
  donkey::Symbol from_b = from_a;
  from_b.module = "b.dll";
  from_b.address = 0x1008;
  image.symbols = {from_a, from_b};

  donkey::AnalysisResult analysis;
  analysis.import_slots = {{0x1000, "foo"}, {0x1008, "foo"}};
  donkey::Instruction first;
  first.address = 0x10;
  first.classification = donkey::InstructionClass::Call;
  donkey::Instruction second;
  second.address = 0x20;
  second.classification = donkey::InstructionClass::Call;
  analysis.instructions = {first, second};
  analysis.xrefs = {{0x10, 0x1000, donkey::XrefKind::Data}, {0x20, 0x1008, donkey::XrefKind::Data}};

  donkey::LinkResult linked;
  donkey::ImportBinding to_a;
  to_a.importer = 0;
  to_a.name = "foo";
  to_a.provider = 1;
  to_a.address = 0x2000;
  to_a.library = "a.dll";
  donkey::ImportBinding to_b = to_a;
  to_b.provider = 2;
  to_b.address = 0x3000;
  to_b.library = "b.dll";
  linked.bindings = {to_a, to_b};

  const std::vector<donkey::LinkInput> inputs{{&image, {}}, {nullptr, {}}};
  const std::vector<donkey::AnalysisResult> analyses{analysis, {}};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  const donkey::ImportCall* call_a = nullptr;
  const donkey::ImportCall* call_b = nullptr;
  for (const donkey::ImportCall& call : resolved.value()) {
    if (call.from == 0x10) {
      call_a = &call;
    } else if (call.from == 0x20) {
      call_b = &call;
    }
  }
  ASSERT_NE(call_a, nullptr);
  ASSERT_NE(call_b, nullptr);
  EXPECT_EQ(call_a->provider, 1U);
  EXPECT_EQ(call_a->to, 0x2000U);
  EXPECT_EQ(call_b->provider, 2U);
  EXPECT_EQ(call_b->to, 0x3000U);
}

// With no DLL to tell two imports of one name apart, the call stays unbound instead of taking the
// first binding.
TEST(LinkCalls, ADuplicateImportNameWithNoDllToTellItApartStaysUnbound) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.path = "consumer.so";
  donkey::AnalysisResult analysis;
  analysis.import_slots = {{0x1000, "foo"}};
  donkey::Instruction call_instruction;
  call_instruction.address = 0x10;
  call_instruction.classification = donkey::InstructionClass::Call;
  analysis.instructions = {call_instruction};
  analysis.xrefs = {{0x10, 0x1000, donkey::XrefKind::Data}};

  donkey::LinkResult linked;
  donkey::ImportBinding first;
  first.importer = 0;
  first.name = "foo";
  first.provider = 1;
  first.address = 0x2000;
  first.library = "a.so";
  donkey::ImportBinding second = first;
  second.provider = donkey::kUnboundImport;
  second.address = 0;
  second.library.clear();
  linked.bindings = {first, second};

  const std::vector<donkey::LinkInput> inputs{{&image, {}}, {nullptr, {}}};
  const std::vector<donkey::AnalysisResult> analyses{analysis, {}};
  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value());
  ASSERT_EQ(resolved.value().size(), 1U);
  EXPECT_EQ(resolved.value().front().provider, donkey::kUnboundImport);
  EXPECT_EQ(resolved.value().front().to, 0U);
}

namespace {

void lc_append_u32(std::vector<std::byte>& buf, std::uint32_t v) {
  for (int i = 0; i < 4; ++i) {
    buf.push_back(static_cast<std::byte>((v >> (8 * i)) & 0xFFU));
  }
}

void lc_append_u64(std::vector<std::byte>& buf, std::uint64_t v) {
  for (int i = 0; i < 8; ++i) {
    buf.push_back(static_cast<std::byte>((v >> (8 * i)) & 0xFFU));
  }
}

void lc_append_fixed(std::vector<std::byte>& buf, const std::string& text, std::size_t width) {
  for (std::size_t i = 0; i < width; ++i) {
    buf.push_back(static_cast<std::byte>(i < text.size() ? text[i] : '\0'));
  }
}

void lc_append_dylib(std::vector<std::byte>& cmds, std::uint32_t lc, const std::string& name) {
  const std::size_t raw = 24U + name.size() + 1U;
  const std::uint32_t padded = static_cast<std::uint32_t>((raw + 7U) & ~std::size_t{7U});
  lc_append_u32(cmds, lc);
  lc_append_u32(cmds, padded);
  lc_append_u32(cmds, 24U);
  lc_append_u32(cmds, 0U);
  lc_append_u32(cmds, 0x00010000U);
  lc_append_u32(cmds, 0x00010000U);
  for (const char ch : name) {
    cmds.push_back(static_cast<std::byte>(ch));
  }
  cmds.push_back(std::byte{0});
  while ((cmds.size() % 8U) != 0U) {
    cmds.push_back(std::byte{0});
  }
}

struct MachoFixture {
  std::vector<std::byte> bytes;
  donkey::BinaryImage image;
};

struct MachoSymSpec {
  std::string name;
  bool defined = false;
  std::uint64_t addr = 0;
};

// Builds a valid 64-bit little-endian Mach-O executable or dylib with __text + __stubs.
MachoFixture build_macho_with_stubs(const std::string& path, bool is_arm64, bool is_dylib,
                                    const std::string& install_name,
                                    const std::vector<std::string>& needed,
                                    const std::vector<std::byte>& text_code,
                                    std::uint32_t stub_stride,
                                    const std::vector<MachoSymSpec>& syms,
                                    const std::vector<std::uint32_t>& indirect_syms) {
  constexpr std::uint64_t kTextBase = 0x100000000ULL;
  constexpr std::uint32_t kTextOff = 0x400U;
  const std::uint32_t text_size =
      static_cast<std::uint32_t>(std::max<std::size_t>(text_code.size(), 16U));
  const std::uint32_t stubs_off = (kTextOff + text_size + 15U) & ~15U;
  const std::uint32_t stubs_size = static_cast<std::uint32_t>(indirect_syms.size()) * stub_stride;
  const std::uint32_t seg_file_end = (stubs_off + stubs_size + 15U) & ~15U;

  std::vector<std::byte> strtab{std::byte{0}};
  std::vector<std::byte> symtab;
  for (const MachoSymSpec& spec : syms) {
    const std::uint32_t strx = static_cast<std::uint32_t>(strtab.size());
    for (const char ch : spec.name) {
      strtab.push_back(static_cast<std::byte>(ch));
    }
    strtab.push_back(std::byte{0});
    lc_append_u32(symtab, strx);
    symtab.push_back(static_cast<std::byte>(spec.defined ? 0x0FU : 0x01U));
    symtab.push_back(static_cast<std::byte>(spec.defined ? 1U : 0U));
    symtab.push_back(std::byte{0});
    symtab.push_back(std::byte{0});
    lc_append_u64(symtab, spec.addr);
  }
  std::vector<std::byte> indtab;
  for (const std::uint32_t idx : indirect_syms) {
    lc_append_u32(indtab, idx);
  }

  const std::uint32_t symoff = seg_file_end;
  const std::uint32_t indoff = symoff + static_cast<std::uint32_t>(symtab.size());
  const std::uint32_t stroff = indoff + static_cast<std::uint32_t>(indtab.size());

  std::vector<std::byte> cmds;
  std::uint32_t ncmds = 0;
  if (!install_name.empty()) {
    lc_append_dylib(cmds, 0x0DU, install_name);
    ++ncmds;
  }
  for (const std::string& dep : needed) {
    lc_append_dylib(cmds, 0x0CU, dep);
    ++ncmds;
  }

  const std::uint32_t nsects = stubs_size > 0U ? 2U : 1U;
  lc_append_u32(cmds, 0x19U);  // LC_SEGMENT_64
  lc_append_u32(cmds, 72U + nsects * 80U);
  lc_append_fixed(cmds, "__TEXT", 16U);
  lc_append_u64(cmds, kTextBase);
  lc_append_u64(cmds, 0x2000U);
  lc_append_u64(cmds, 0U);
  lc_append_u64(cmds, seg_file_end);
  lc_append_u32(cmds, 5U);
  lc_append_u32(cmds, 5U);
  lc_append_u32(cmds, nsects);
  lc_append_u32(cmds, 0U);

  lc_append_fixed(cmds, "__text", 16U);
  lc_append_fixed(cmds, "__TEXT", 16U);
  lc_append_u64(cmds, kTextBase + kTextOff);
  lc_append_u64(cmds, text_size);
  lc_append_u32(cmds, kTextOff);
  lc_append_u32(cmds, 4U);
  lc_append_u32(cmds, 0U);
  lc_append_u32(cmds, 0U);
  lc_append_u32(cmds, 0x80000400U);
  lc_append_u32(cmds, 0U);
  lc_append_u32(cmds, 0U);
  lc_append_u32(cmds, 0U);

  if (stubs_size > 0U) {
    lc_append_fixed(cmds, "__stubs", 16U);
    lc_append_fixed(cmds, "__TEXT", 16U);
    lc_append_u64(cmds, kTextBase + stubs_off);
    lc_append_u64(cmds, stubs_size);
    lc_append_u32(cmds, stubs_off);
    lc_append_u32(cmds, 2U);
    lc_append_u32(cmds, 0U);
    lc_append_u32(cmds, 0U);
    lc_append_u32(cmds, 0x80000408U);  // S_SYMBOL_STUBS | pure/some instructions
    lc_append_u32(cmds, 0U);           // reserved1 = indirect index 0
    lc_append_u32(cmds, stub_stride);  // reserved2 = stub stride
    lc_append_u32(cmds, 0U);
  }
  ++ncmds;

  if (!is_dylib) {
    lc_append_u32(cmds, 0x80000028U);  // LC_MAIN
    lc_append_u32(cmds, 24U);
    lc_append_u64(cmds, kTextOff);
    lc_append_u64(cmds, 0U);
    ++ncmds;
  }

  lc_append_u32(cmds, 0x02U);  // LC_SYMTAB
  lc_append_u32(cmds, 24U);
  lc_append_u32(cmds, symoff);
  lc_append_u32(cmds, static_cast<std::uint32_t>(syms.size()));
  lc_append_u32(cmds, stroff);
  lc_append_u32(cmds, static_cast<std::uint32_t>(strtab.size()));
  ++ncmds;

  lc_append_u32(cmds, 0x0BU);  // LC_DYSYMTAB
  lc_append_u32(cmds, 80U);
  for (int i = 0; i < 12; ++i) {
    lc_append_u32(cmds, 0U);
  }
  lc_append_u32(cmds, indoff);
  lc_append_u32(cmds, static_cast<std::uint32_t>(indirect_syms.size()));
  for (int i = 0; i < 4; ++i) {
    lc_append_u32(cmds, 0U);
  }
  ++ncmds;

  MachoFixture out;
  lc_append_u32(out.bytes, 0xFEEDFACFU);
  lc_append_u32(out.bytes, is_arm64 ? 0x0100000CU : 0x01000007U);
  lc_append_u32(out.bytes, is_arm64 ? 0U : 3U);
  lc_append_u32(out.bytes, is_dylib ? 6U : 2U);
  lc_append_u32(out.bytes, ncmds);
  lc_append_u32(out.bytes, static_cast<std::uint32_t>(cmds.size()));
  lc_append_u32(out.bytes, 0x85U);
  lc_append_u32(out.bytes, 0U);
  out.bytes.insert(out.bytes.end(), cmds.begin(), cmds.end());
  out.bytes.resize(kTextOff, std::byte{0});
  out.bytes.insert(out.bytes.end(), text_code.begin(), text_code.end());
  out.bytes.resize(seg_file_end, is_arm64 ? std::byte{0x00} : std::byte{0x90});
  out.bytes.insert(out.bytes.end(), symtab.begin(), symtab.end());
  out.bytes.insert(out.bytes.end(), indtab.begin(), indtab.end());
  out.bytes.insert(out.bytes.end(), strtab.begin(), strtab.end());

  auto parsed = donkey::parse_binary(out.bytes, path);
  EXPECT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  if (parsed.has_value()) {
    out.image = std::move(parsed.value());
  }
  return out;
}

}  // namespace

TEST(MachoStubs, NamesEachUndefinedStubAndSkipsDefinedOrLocalEntries) {
  const std::vector<MachoSymSpec> syms{
      {"_provided_fn", false, 0},
      {"_own_fn", true, 0x100000400ULL},
      {"_missing_fn", false, 0},
  };
  const std::vector<std::uint32_t> ind{0U, 1U, 0x80000000U, 2U};

  const MachoFixture x64 =
      build_macho_with_stubs("x64_app", false, false, "", {}, {std::byte{0xc3}}, 6U, syms, ind);
  const auto x64_stubs = donkey::macho_stub_imports(x64.image, x64.bytes);
  ASSERT_EQ(x64_stubs.size(), 2U);
  EXPECT_EQ(x64_stubs.at(0x100000410ULL), "_provided_fn");
  EXPECT_EQ(x64_stubs.at(0x100000410ULL + 18U), "_missing_fn");

  const MachoFixture arm64 = build_macho_with_stubs(
      "arm64_app", true, false, "", {},
      {std::byte{0xc0}, std::byte{0x03}, std::byte{0x5f}, std::byte{0xd6}}, 12U, syms, ind);
  const auto arm64_stubs = donkey::macho_stub_imports(arm64.image, arm64.bytes);
  ASSERT_EQ(arm64_stubs.size(), 2U);
  EXPECT_EQ(arm64_stubs.at(0x100000410ULL), "_provided_fn");
  EXPECT_EQ(arm64_stubs.at(0x100000410ULL + 36U), "_missing_fn");
}

TEST(LinkCalls, AMachoCallThroughAStubIsBoundToTheDylibExportItsImporterLoads) {
  const std::vector<std::byte> consumer_code{
      std::byte{0xe8}, std::byte{0x0b}, std::byte{0x00}, std::byte{0x00},
      std::byte{0x00}, std::byte{0xe8}, std::byte{0x0c}, std::byte{0x00},
      std::byte{0x00}, std::byte{0x00}, std::byte{0xc3},
  };
  const MachoFixture consumer = build_macho_with_stubs(
      "consumer", false, false, "", {"@rpath/libprovider.dylib"}, consumer_code, 6U,
      {{"_provided_fn", false, 0}, {"_missing_fn", false, 0}}, {0U, 1U});
  const MachoFixture other =
      build_macho_with_stubs("libother.dylib", false, true, "@rpath/libother.dylib", {},
                             {std::byte{0xc3}}, 6U, {{"_provided_fn", true, 0x100000400ULL}}, {});
  const MachoFixture provider =
      build_macho_with_stubs("libprovider.dylib", false, true, "@rpath/libprovider.dylib", {},
                             {std::byte{0xc3}}, 6U, {{"_provided_fn", true, 0x100000400ULL}}, {});

  const std::vector<donkey::LinkInput> inputs{
      {&consumer.image, consumer.bytes},
      {&other.image, other.bytes},
      {&provider.image, provider.bytes},
  };
  const donkey::LinkResult linked = donkey::resolve_imports(inputs);
  auto consumer_analysis = donkey::analyze(consumer.image, consumer.bytes);
  auto other_analysis = donkey::analyze(other.image, other.bytes);
  auto provider_analysis = donkey::analyze(provider.image, provider.bytes);
  ASSERT_TRUE(consumer_analysis.has_value() && other_analysis.has_value() &&
              provider_analysis.has_value());
  const std::vector<donkey::AnalysisResult> analyses{
      consumer_analysis.value(), other_analysis.value(), provider_analysis.value()};

  auto resolved = donkey::resolve_import_calls(inputs, linked, analyses);
  ASSERT_TRUE(resolved.has_value()) << resolved.diagnostic().message;

  const donkey::ImportCall* bound = call_named(resolved.value(), "_provided_fn");
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->importer, 0U);
  EXPECT_EQ(bound->from, 0x100000400ULL);
  EXPECT_EQ(bound->kind, donkey::XrefKind::Call);
  EXPECT_EQ(bound->stub, 0x100000410ULL);
  EXPECT_EQ(bound->provider, 2U);
  EXPECT_EQ(bound->to, 0x100000400ULL);

  const donkey::ImportCall* missing = call_named(resolved.value(), "_missing_fn");
  ASSERT_NE(missing, nullptr);
  EXPECT_EQ(missing->from, 0x100000405ULL);
  EXPECT_EQ(missing->stub, 0x100000416ULL);
  EXPECT_EQ(missing->provider, donkey::kUnboundImport);
  EXPECT_EQ(missing->to, 0U);
}
