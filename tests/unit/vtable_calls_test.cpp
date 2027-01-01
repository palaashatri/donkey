#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"

// Virtual call-site naming (G10-T3): the pass reads a vtable slot computed from IR values and
// names the call. The fixture is the committed AArch64 build of tests/fixtures/rtti/hierarchy.cpp
// (tests/fixtures/rtti/PROVENANCE.md): its use_hierarchy() stores each object's vptr as a
// constant, then calls through the loaded slot, so the expected names come from the source.

namespace {

using donkey::IrBlock;
using donkey::IrFunction;
using donkey::IrOp;
using donkey::IrOperand;
using donkey::IrStatement;

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/" + name;
}

/// One class, Foo, whose vtable's two slots are at 0x4000 and 0x4008, with names.
donkey::RttiInfo foo_rtti() {
  donkey::RttiInfo info;
  donkey::RttiClass cls;
  cls.name = "Foo";
  cls.typeinfo_address = 0x3000;
  cls.vtable_address = 0x3ff0;
  donkey::RttiVtableGroup group;
  group.address = 0x4000;
  donkey::RttiSlot first;
  first.name = "Foo::first()";
  donkey::RttiSlot second;
  second.name = "Foo::second()";
  group.slots = {first, second};
  cls.groups = {group};
  info.classes = {cls};
  return info;
}

IrStatement assign(IrOperand dest, IrOperand source) {
  IrStatement statement;
  statement.op = IrOp::Assign;
  statement.dest = std::move(dest);
  statement.a = std::move(source);
  statement.width = 8;
  return statement;
}

IrStatement load(IrOperand dest, IrOperand address) {
  IrStatement statement;
  statement.op = IrOp::Load;
  statement.dest = std::move(dest);
  statement.a = std::move(address);
  statement.width = 8;
  return statement;
}

IrStatement store(IrOperand address, IrOperand value) {
  IrStatement statement;
  statement.op = IrOp::Store;
  statement.a = std::move(address);
  statement.b = std::move(value);
  statement.width = 8;
  return statement;
}

IrStatement call(IrOperand target) {
  IrStatement statement;
  statement.op = IrOp::Call;
  statement.a = std::move(target);
  statement.width = 8;
  return statement;
}

IrStatement finish() {
  IrStatement statement;
  statement.op = IrOp::Return;
  statement.width = 8;
  statement.a = IrOperand::register_ref("rax", 8);
  return statement;
}

/// `*(rsp + 8) = 0x4000; rcx = *(rsp + 8);` then `between`, then `call *(rcx + 8)`: the vptr is
/// stored in a stack cell, and the call through its second slot is named unless a call in
/// between may write the cell.
IrFunction slot_call_function(const std::vector<IrStatement>& between = {}) {
  IrFunction function;
  function.address = 0x1000;
  IrBlock block;
  block.address = 0x1000;
  block.statements.push_back(
      assign(IrOperand::register_ref("rax", 8), IrOperand::constant_value(0x4000, 8)));
  block.statements.push_back(
      store(IrOperand::memory_reference("rsp", "", 1, 8, 8), IrOperand::register_ref("rax", 8)));
  for (const IrStatement& statement : between) {
    block.statements.push_back(statement);
  }
  block.statements.push_back(
      load(IrOperand::register_ref("rcx", 8), IrOperand::memory_reference("rsp", "", 1, 8, 8)));
  block.statements.push_back(call(IrOperand::memory_reference("rcx", "", 1, 8, 8)));
  block.statements.push_back(finish());
  function.blocks.push_back(std::move(block));
  return function;
}

/// `rdi = rsp + offset`, the first argument of a System V call.
IrStatement address_argument(std::int64_t offset) {
  IrStatement statement;
  statement.op = IrOp::Lea;
  statement.dest = IrOperand::register_ref("rdi", 8);
  statement.a = IrOperand::memory_reference("rsp", "", 1, offset, 8);
  statement.width = 8;
  return statement;
}

IrOperand frame(std::int64_t offset) {
  return IrOperand::memory_reference("rsp", "", 1, offset, 8);
}

IrOperand reg(const std::string& name) {
  return IrOperand::register_ref(name, 8);
}

IrOperand value(std::uint64_t constant) {
  return IrOperand::constant_value(constant, 8);
}

/// Four blocks: block 0 runs `first` and branches (true target block 2, fallthrough block 1);
/// blocks 1 and 2 run their statements and jump to block 3, which runs `merge`.
IrFunction joined_function(const std::vector<IrStatement>& first,
                           const std::vector<IrStatement>& second,
                           const std::vector<IrStatement>& merge) {
  IrFunction function;
  function.address = 0x1000;
  IrStatement to_merge;
  to_merge.op = IrOp::Branch;
  to_merge.a = IrOperand::block_ref(3);
  to_merge.width = 8;
  IrBlock entry;
  entry.address = 0x1000;
  entry.statements = first;
  IrStatement branch;
  branch.op = IrOp::CondBranch;
  branch.b = IrOperand::block_ref(2);
  branch.width = 8;
  entry.statements.push_back(branch);
  IrBlock left;
  left.address = 0x1010;
  left.statements = second;
  left.statements.push_back(to_merge);
  IrBlock right;
  right.address = 0x1020;
  right.statements.push_back(to_merge);
  IrBlock end;
  end.address = 0x1030;
  end.statements = merge;
  end.statements.push_back(finish());
  function.blocks = {entry, left, right, end};
  return function;
}

/// One block that runs `statements`, then returns.
IrFunction straight_line_function(const std::vector<IrStatement>& statements) {
  IrFunction function;
  function.address = 0x1000;
  IrBlock block;
  block.address = 0x1000;
  block.statements = statements;
  block.statements.push_back(finish());
  function.blocks.push_back(std::move(block));
  return function;
}

std::vector<std::string> virtual_call_names(const IrFunction& function) {
  std::vector<std::string> names;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == IrOp::Call && !statement.virtual_call_name.empty()) {
        names.push_back(statement.virtual_call_name);
      }
    }
  }
  return names;
}

const donkey::RttiClass* named_class(const donkey::RttiInfo& info, const std::string& name) {
  for (const donkey::RttiClass& cls : info.classes) {
    if (cls.name == name) {
      return &cls;
    }
  }
  return nullptr;
}

}  // namespace

TEST(RttiSlot, FindsASlotByItsAddress) {
  auto loaded = donkey::load_binary(fixture("rtti/hierarchy-aarch64-nopie"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  auto info = donkey::read_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;

  const donkey::RttiClass* square = named_class(info.value(), "Square");
  ASSERT_NE(square, nullptr);
  ASSERT_EQ(square->groups.size(), 1U);
  ASSERT_GE(square->groups[0].slots.size(), 3U);
  // Slot 2 of Square's primary table is its area() override.
  const std::uint64_t area_slot = square->groups[0].address + 2 * 8;
  const auto match = donkey::find_rtti_slot(info.value(), area_slot);
  ASSERT_TRUE(match.has_value());
  EXPECT_EQ(match->cls, square);
  EXPECT_EQ(match->group, 0U);
  EXPECT_EQ(match->slot, 2U);
  EXPECT_EQ(donkey::rtti_slot_name(*match->cls, match->group, match->slot), "Square::area() const");

  EXPECT_FALSE(donkey::find_rtti_slot(info.value(), area_slot + 1).has_value());
  EXPECT_FALSE(donkey::find_rtti_slot(info.value(), 0).has_value());
}

TEST(RttiSlot, FindsAnMsvcSlotThatHasNoSymbol) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  auto info = donkey::read_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;
  const donkey::RttiClass* square = named_class(info.value(), "Square");
  ASSERT_NE(square, nullptr);
  ASSERT_FALSE(square->groups.empty());
  ASSERT_FALSE(square->groups[0].slots.empty());
  const auto match = donkey::find_rtti_slot(info.value(), square->groups[0].address);
  ASSERT_TRUE(match.has_value());
  EXPECT_EQ(match->cls, square);
  EXPECT_EQ(match->slot, 0U);
  // The image has no symbols, so the slot is named by its class and index.
  EXPECT_EQ(donkey::rtti_slot_name(*match->cls, match->group, match->slot), "Square::vtable[0]");
}

TEST(VtableCall, AnInterveningCallStopsTheNamingOnTheAArch64HierarchyFixture) {
  // use_hierarchy() stores the vptrs, then calls Lone::ping() before the virtual calls. A call
  // may write memory reachable from its pointer argument (the Lone object at sp+0x30), and the
  // vptr cells lie at or after it, so nothing is named: exact-cell forgetting would be unsound.
  auto loaded = donkey::load_binary(fixture("rtti/hierarchy-aarch64-nopie"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().code;
  const donkey::Function* use_hierarchy = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x400a84) {  // _Z13use_hierarchyi, tests/fixtures/rtti/PROVENANCE.md
      use_hierarchy = &function;
      break;
    }
  }
  ASSERT_NE(use_hierarchy, nullptr);
  auto rtti = donkey::read_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(rtti.has_value()) << rtti.diagnostic().code;

  donkey::LiftOptions options;
  options.rtti = std::make_shared<const donkey::RttiInfo>(std::move(rtti.value()));
  auto lifted =
      donkey::lift_function(loaded.value().image, analyzed.value(), *use_hierarchy, options);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().code;
  EXPECT_TRUE(virtual_call_names(lifted.value()).empty());
}

TEST(VtableCall, NamesNothingWithoutRtti) {
  auto loaded = donkey::load_binary(fixture("rtti/hierarchy-aarch64-nopie"));
  ASSERT_TRUE(loaded.has_value());
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value());
  const donkey::Function* use_hierarchy = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x400a84) {
      use_hierarchy = &function;
      break;
    }
  }
  ASSERT_NE(use_hierarchy, nullptr);
  auto lifted = donkey::lift_function(loaded.value().image, analyzed.value(), *use_hierarchy);
  ASSERT_TRUE(lifted.has_value());
  EXPECT_TRUE(virtual_call_names(lifted.value()).empty());
}

TEST(VtableCall, NamesASlotReadThroughAStackCell) {
  IrFunction function = slot_call_function();
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_EQ(virtual_call_names(function), (std::vector<std::string>{"Foo::second()"}));
}

TEST(VtableCall, ACallThatMayWriteTheCellForgetsIt) {
  // The callee is given the cell's address, so it may have written the vptr: nothing is named.
  IrFunction function =
      slot_call_function({address_argument(8), call(IrOperand::constant_value(0x9000, 8))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, ACallThatCannotReachTheCellKeepsIt) {
  // The callee is given another cell's address: the vptr cell is unchanged and the call is named.
  IrFunction function =
      slot_call_function({address_argument(0x40), call(IrOperand::constant_value(0x9000, 8))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_EQ(virtual_call_names(function), (std::vector<std::string>{"Foo::second()"}));
}

TEST(VtableCall, DoesNotNameASlotWhenTheVptrCellIsOverwritten) {
  donkey::IrStatement overwrite =
      store(IrOperand::memory_reference("rsp", "", 1, 8, 8), IrOperand::constant_value(0x1234, 8));
  IrFunction function = slot_call_function({overwrite});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, DoesNotNameAJoinOfASlotAndAnotherValue) {
  // rcx is a slot on one path and 0x9999 on the other: not every alternative is a slot.
  IrFunction function =
      joined_function({assign(reg("rax"), value(0x4000)),
                       load(reg("rcx"), IrOperand::memory_reference("rax", "", 1, 0, 8))},
                      {assign(reg("rcx"), value(0x9999))}, {call(reg("rcx"))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, DoesNotNameAMemoryCallWhoseAddressIsOneOfSeveralValues) {
  // rcx is vtable slot 0 on one path and 0x9000 on the other: only one address is a slot.
  IrFunction function =
      joined_function({assign(reg("rcx"), value(0x4000))}, {assign(reg("rcx"), value(0x9000))},
                      {call(IrOperand::memory_reference("rcx", "", 1, 8, 8))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, AStoreThroughAJoinedPointerWritesNoCell) {
  // rax is one of two addresses, so the store went to one of them, not both: neither keeps it.
  IrFunction function = joined_function(
      {assign(reg("rax"), frame(0))}, {assign(reg("rax"), frame(8))},
      {store(IrOperand::memory_reference("rax", "", 1, 0, 8), value(0x4000)),
       load(reg("rcx"), frame(0)), call(IrOperand::memory_reference("rcx", "", 1, 8, 8))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, ACallForgetsLaterCellsOfTheSameFrame) {
  // The vptr is at rsp+16 and the callee is given rsp+0: it may write the vptr.
  IrFunction function = straight_line_function(
      {store(frame(16), value(0x4000)), address_argument(0),
       call(IrOperand::constant_value(0x9000, 8)), load(reg("rcx"), frame(16)),
       call(IrOperand::memory_reference("rcx", "", 1, 8, 8))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, ACallKeepsCellsBeforeItsArgument) {
  // The same, but the callee is given rsp+0x40: the vptr at rsp+16 is before it and stays.
  IrFunction function = straight_line_function(
      {store(frame(16), value(0x4000)), address_argument(0x40),
       call(IrOperand::constant_value(0x9000, 8)), load(reg("rcx"), frame(16)),
       call(IrOperand::memory_reference("rcx", "", 1, 8, 8))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_EQ(virtual_call_names(function), (std::vector<std::string>{"Foo::second()"}));
}

TEST(VtableCall, ACellFactBeatsTheStaticSlotName) {
  // 0x4008 is a slot address, but the cell there was overwritten with junk: the load is junk.
  IrFunction function = straight_line_function(
      {assign(reg("rax"), value(0x4008)),
       store(IrOperand::memory_reference("rax", "", 1, 0, 8), value(0x9999)),
       load(reg("rcx"), IrOperand::memory_reference("", "", 1, 0x4008, 8)), call(reg("rcx"))});
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, DoesNotNameCallsOnX86) {
  // x86-32 passes arguments on the stack and its caller-saved set is not modelled here.
  IrFunction function = slot_call_function();
  donkey::name_vtable_calls(function, foo_rtti(), donkey::Architecture::X86,
                            donkey::BinaryFormat::Pe);
  EXPECT_TRUE(virtual_call_names(function).empty());
}

TEST(VtableCall, NamesAnMsvcVirtualCallWhoseVptrIsWrittenInTheFunction) {
  // tests/fixtures/rtti/msvc/virtual_call.cpp: at /O2 the constructor is inlined and a volatile
  // Base* keeps the call virtual, so the slot is proved from the IR of one function.
  auto loaded = donkey::load_binary(fixture("rtti/msvc/virtual_call.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().code;
  auto rtti = donkey::read_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(rtti.has_value()) << rtti.diagnostic().code;
  const donkey::RttiClass* derived = named_class(rtti.value(), "Derived");
  ASSERT_NE(derived, nullptr);
  ASSERT_FALSE(derived->groups.empty());
  EXPECT_EQ(derived->groups[0].address, loaded.value().image.image_base + 0x2028);
  const auto slot = donkey::find_rtti_slot(rtti.value(), loaded.value().image.image_base + 0x2030);
  ASSERT_TRUE(slot.has_value());
  EXPECT_EQ(donkey::rtti_slot_name(*slot->cls, slot->group, slot->slot), "Derived::vtable[1]");
  donkey::LiftOptions options;
  options.rtti = std::make_shared<const donkey::RttiInfo>(std::move(rtti.value()));
  std::vector<std::string> names;
  for (const donkey::Function& function : analyzed.value().functions) {
    auto lifted = donkey::lift_function(loaded.value().image, analyzed.value(), function, options);
    if (!lifted.has_value()) {
      continue;
    }
    for (const std::string& name : virtual_call_names(lifted.value())) {
      names.push_back(name);
    }
  }
  EXPECT_EQ(names, (std::vector<std::string>{"Derived::vtable[1]"}));
}

TEST(VtableCall, EmptyBlockAndOverflowingArithmeticDoNotCrashOrAlias) {
  // An empty fallthrough block must not call back() on an empty statement vector, and
  // subtracting INT64_MIN from a cell address must turn it unknown without signed overflow.
  IrFunction empty_flow;
  empty_flow.blocks.resize(2);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  empty_flow.blocks[1].statements.push_back(ret);
  donkey::name_vtable_calls(empty_flow, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(empty_flow).empty());

  donkey::IrStatement sub_min;
  sub_min.op = donkey::IrOp::Sub;
  sub_min.width = 8;
  sub_min.dest = reg("rax");
  sub_min.a = reg("rsp");
  sub_min.b = IrOperand::constant_value(0x8000000000000000ULL, 8);
  IrFunction overflow =
      straight_line_function({store(frame(0), value(0x4000)), sub_min,
                              load(reg("rcx"), IrOperand::memory_reference("rax", "", 1, 0, 8)),
                              call(IrOperand::memory_reference("rcx", "", 1, 8, 8))});
  donkey::name_vtable_calls(overflow, foo_rtti(), donkey::Architecture::X86_64,
                            donkey::BinaryFormat::Elf);
  EXPECT_TRUE(virtual_call_names(overflow).empty());
}
