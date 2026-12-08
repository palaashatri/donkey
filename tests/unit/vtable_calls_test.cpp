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

TEST(VtableCall, NamesTheVirtualCallsOfTheAArch64HierarchyFixture) {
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
  EXPECT_EQ(virtual_call_names(lifted.value()),
            (std::vector<std::string>{"Cube::area() const | Square::area() const",
                                      "Named::rank() const"}));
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
