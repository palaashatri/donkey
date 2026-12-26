#include "donkey/ir/overrides.h"

#include <gtest/gtest.h>

namespace donkey {
namespace {

TEST(DecompilerOverrides, StoresDeduplicatesAndValidatesByKind) {
  DecompilerOverrideStore store;

  DecompilerOverride bad_addr;
  bad_addr.kind = CallOverrideKind::NoReturn;
  EXPECT_EQ(store.set(bad_addr).status(), Status::InvalidInput);

  DecompilerOverride bad_sig;
  bad_sig.address = 0x401000;
  bad_sig.kind = CallOverrideKind::CallSignature;
  EXPECT_EQ(store.set(bad_sig).status(), Status::InvalidInput);

  DecompilerOverride sig;
  sig.address = 0x401000;
  sig.kind = CallOverrideKind::CallSignature;
  sig.signature = "int(const char *)";
  sig.note = "analyst override";
  ASSERT_TRUE(store.set(sig).has_value());

  DecompilerOverride tgt;
  tgt.address = 0x401020;
  tgt.kind = CallOverrideKind::IndirectTarget;
  tgt.targets = {0x402010, 0x402000, 0x402010};
  ASSERT_TRUE(store.set(tgt).has_value());

  const auto* found_tgt = store.find(0x401020, CallOverrideKind::IndirectTarget);
  ASSERT_NE(found_tgt, nullptr);
  EXPECT_EQ(found_tgt->targets, (std::vector<std::uint64_t>{0x402000, 0x402010}));
  EXPECT_EQ(store.size(), 2u);
  EXPECT_TRUE(store.remove(0x401000, CallOverrideKind::CallSignature));
  EXPECT_EQ(store.size(), 1u);
}

}  // namespace
}  // namespace donkey
