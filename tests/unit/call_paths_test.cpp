#include "donkey/analysis/call_paths.h"

#include <gtest/gtest.h>

#include <vector>

namespace donkey {
namespace {

CallGraph make_diamond_graph() {
  CallGraph g;
  g.edges = {
      {.caller = 0x1000, .callee = 0x2000, .site = 0x1010},
      {.caller = 0x1000, .callee = 0x3000, .site = 0x1020},
      // Duplicate call site to 0x2000 with higher address; lowest site (0x1010) must win.
      {.caller = 0x1000, .callee = 0x2000, .site = 0x1030},
      {.caller = 0x2000, .callee = 0x4000, .site = 0x2010},
      {.caller = 0x3000, .callee = 0x4000, .site = 0x3010},
      // Cycle back to entry to prove simple-path handling never loops forever.
      {.caller = 0x4000, .callee = 0x1000, .site = 0x4010},
      // Shortcut edge directly from 0x1000 -> 0x4000? Not here; test depth via 0x5000.
      {.caller = 0x4000, .callee = 0x5000, .site = 0x4020},
  };
  return g;
}

TEST(CallPaths, FindsShortestFirstSimplePathsAndRespectsLowestSite) {
  const CallGraph g = make_diamond_graph();
  const auto res = find_call_paths(g, 0x1000, 0x5000);
  ASSERT_TRUE(res.has_value());
  EXPECT_FALSE(res.value().truncated);
  EXPECT_FALSE(res.value().endpoint_excluded);
  ASSERT_EQ(res.value().paths.size(), 2u);

  const auto& p0 = res.value().paths[0];
  EXPECT_EQ(p0.nodes, (std::vector<std::uint64_t>{0x1000, 0x2000, 0x4000, 0x5000}));
  ASSERT_EQ(p0.edges.size(), 3u);
  EXPECT_EQ(p0.edges[0].site, 0x1010u);

  const auto& p1 = res.value().paths[1];
  EXPECT_EQ(p1.nodes, (std::vector<std::uint64_t>{0x1000, 0x3000, 0x4000, 0x5000}));
}

TEST(CallPaths, ExclusionsFilterIntermediateAndEndpointNodes) {
  const CallGraph g = make_diamond_graph();

  CallPathOptions mid_excl;
  mid_excl.excluded_functions.insert(0x2000);
  const auto r1 = find_call_paths(g, 0x1000, 0x5000, mid_excl);
  ASSERT_TRUE(r1.has_value());
  ASSERT_EQ(r1.value().paths.size(), 1u);
  EXPECT_EQ(r1.value().paths[0].nodes,
            (std::vector<std::uint64_t>{0x1000, 0x3000, 0x4000, 0x5000}));

  CallPathOptions end_excl;
  end_excl.excluded_functions.insert(0x5000);
  const auto r2 = find_call_paths(g, 0x1000, 0x5000, end_excl);
  ASSERT_TRUE(r2.has_value());
  EXPECT_TRUE(r2.value().endpoint_excluded);
  EXPECT_TRUE(r2.value().paths.empty());
}

TEST(CallPaths, DepthAndMaxPathsBoundsWork) {
  const CallGraph g = make_diamond_graph();

  CallPathOptions shallow;
  shallow.max_depth = 2;
  const auto r1 = find_call_paths(g, 0x1000, 0x5000, shallow);
  ASSERT_TRUE(r1.has_value());
  EXPECT_TRUE(r1.value().paths.empty());

  CallPathOptions capped;
  capped.max_paths = 1;
  const auto r2 = find_call_paths(g, 0x1000, 0x5000, capped);
  ASSERT_TRUE(r2.has_value());
  EXPECT_TRUE(r2.value().truncated);
  EXPECT_EQ(r2.value().paths.size(), 1u);

  CallPathOptions zero_depth;
  zero_depth.max_depth = 0;
  const auto same = find_call_paths(g, 0x1000, 0x1000, zero_depth);
  ASSERT_TRUE(same.has_value());
  ASSERT_EQ(same.value().paths.size(), 1u);
  EXPECT_EQ(same.value().paths[0].nodes, (std::vector<std::uint64_t>{0x1000}));
  EXPECT_TRUE(same.value().paths[0].edges.empty());
}

TEST(CallPaths, ReachableCalleesRespectsDepthAndExclusions) {
  const CallGraph g = make_diamond_graph();

  CallPathOptions opt;
  opt.max_depth = 1;
  const auto r1 = find_reachable_callees(g, 0x1000, opt);
  ASSERT_TRUE(r1.has_value());
  EXPECT_EQ(r1.value(), (std::vector<std::uint64_t>{0x1000, 0x2000, 0x3000}));

  opt.max_depth = 4;
  opt.excluded_functions.insert(0x4000);
  const auto r2 = find_reachable_callees(g, 0x1000, opt);
  ASSERT_TRUE(r2.has_value());
  EXPECT_EQ(r2.value(), (std::vector<std::uint64_t>{0x1000, 0x2000, 0x3000}));
}

TEST(CallPaths, CancellationReturnsCancelledStatus) {
  const CallGraph g = make_diamond_graph();
  CancellationToken token;
  token.cancel();

  CallPathOptions opt;
  opt.cancellation_token = token;
  const auto r1 = find_call_paths(g, 0x1000, 0x5000, opt);
  EXPECT_FALSE(r1.has_value());
  EXPECT_EQ(r1.status(), Status::Cancelled);

  const auto r2 = find_reachable_callees(g, 0x1000, opt);
  EXPECT_FALSE(r2.has_value());
  EXPECT_EQ(r2.status(), Status::Cancelled);
}

TEST(CallPaths, PendingPathLimitAndReachabilityExpansionLimitSignalTruncation) {
  CallGraph layered;
  layered.edges = {
      {.caller = 0x1000, .callee = 0x2000, .site = 0x1010},
      {.caller = 0x1000, .callee = 0x2010, .site = 0x1014},
      {.caller = 0x1000, .callee = 0x2020, .site = 0x1018},
      {.caller = 0x2000, .callee = 0x3000, .site = 0x2010},
      {.caller = 0x2010, .callee = 0x3000, .site = 0x2014},
      {.caller = 0x2020, .callee = 0x3000, .site = 0x2018},
  };
  CallPathOptions pending_opt;
  pending_opt.max_pending_paths = 1;
  const auto pending = find_call_paths(layered, 0x1000, 0x3000, pending_opt);
  ASSERT_TRUE(pending.has_value());
  EXPECT_TRUE(pending.value().truncated);

  CallGraph chain;
  chain.edges = {
      {.caller = 0x1000, .callee = 0x2000, .site = 0x1010},
      {.caller = 0x2000, .callee = 0x3000, .site = 0x2010},
  };
  CallPathOptions reach_opt;
  reach_opt.max_expansions = 1;
  const auto reach = find_reachable_callees(chain, 0x1000, reach_opt);
  ASSERT_FALSE(reach.has_value());
  EXPECT_EQ(reach.status(), Status::ResourceLimit);
  EXPECT_EQ(reach.diagnostic().code, "call_paths.expansion_limit");
}

TEST(CallPaths, LargeGraphSetupRespectsCancellationAndCompletesWhenActive) {
  CallGraph large;
  constexpr std::uint64_t kEdges = 1024;
  large.edges.reserve(kEdges);
  for (std::uint64_t i = 0; i < kEdges; ++i) {
    const std::uint64_t caller = 0x10000 + i * 0x10;
    const std::uint64_t callee = 0x10000 + (i + 1) * 0x10;
    large.edges.push_back({.caller = caller, .callee = callee, .site = caller + 4});
  }

  CallPathOptions active;
  active.max_depth = 2048;
  active.max_expansions = 4096;
  const auto path_ok = find_call_paths(large, 0x10000, 0x10000 + kEdges * 0x10, active);
  ASSERT_TRUE(path_ok.has_value());
  ASSERT_EQ(path_ok.value().paths.size(), 1u);
  EXPECT_EQ(path_ok.value().paths[0].edges.size(), kEdges);

  const auto reach_ok = find_reachable_callees(large, 0x10000, active);
  ASSERT_TRUE(reach_ok.has_value());
  EXPECT_EQ(reach_ok.value().size(), kEdges + 1);

  CancellationToken token;
  token.cancel();
  CallPathOptions cancelled = active;
  cancelled.cancellation_token = token;
  const auto path_cancelled = find_call_paths(large, 0x10000, 0x10000 + kEdges * 0x10, cancelled);
  ASSERT_FALSE(path_cancelled.has_value());
  EXPECT_EQ(path_cancelled.status(), Status::Cancelled);
  EXPECT_EQ(path_cancelled.diagnostic().code, "call_paths.cancelled");

  const auto reach_cancelled = find_reachable_callees(large, 0x10000, cancelled);
  ASSERT_FALSE(reach_cancelled.has_value());
  EXPECT_EQ(reach_cancelled.status(), Status::Cancelled);
  EXPECT_EQ(reach_cancelled.diagnostic().code, "call_paths.cancelled");
}

TEST(CallPaths, ReachingCallersRespectsDepthExclusionsCyclesAndLimits) {
  const CallGraph g = make_diamond_graph();

  CallPathOptions depth0;
  depth0.max_depth = 0;
  const auto r0 = find_reaching_callers(g, 0x5000, depth0);
  ASSERT_TRUE(r0.has_value());
  EXPECT_EQ(r0.value(), (std::vector<std::uint64_t>{0x5000}));

  CallPathOptions depth1;
  depth1.max_depth = 1;
  const auto r1 = find_reaching_callers(g, 0x5000, depth1);
  ASSERT_TRUE(r1.has_value());
  EXPECT_EQ(r1.value(), (std::vector<std::uint64_t>{0x4000, 0x5000}));

  CallPathOptions full;
  full.max_depth = 10;
  const auto r_full = find_reaching_callers(g, 0x5000, full);
  ASSERT_TRUE(r_full.has_value());
  EXPECT_EQ(r_full.value(), (std::vector<std::uint64_t>{0x1000, 0x2000, 0x3000, 0x4000, 0x5000}));

  CallPathOptions mid_excl = full;
  mid_excl.excluded_functions.insert(0x2000);
  const auto r_mid = find_reaching_callers(g, 0x5000, mid_excl);
  ASSERT_TRUE(r_mid.has_value());
  EXPECT_EQ(r_mid.value(), (std::vector<std::uint64_t>{0x1000, 0x3000, 0x4000, 0x5000}));

  CallPathOptions target_excl = full;
  target_excl.excluded_functions.insert(0x5000);
  const auto r_target = find_reaching_callers(g, 0x5000, target_excl);
  ASSERT_TRUE(r_target.has_value());
  EXPECT_TRUE(r_target.value().empty());

  CallPathOptions limited;
  limited.max_depth = 10;
  limited.max_expansions = 1;
  const auto r_lim = find_reaching_callers(g, 0x5000, limited);
  ASSERT_FALSE(r_lim.has_value());
  EXPECT_EQ(r_lim.status(), Status::ResourceLimit);
  EXPECT_EQ(r_lim.diagnostic().code, "call_paths.expansion_limit");

  CancellationToken token;
  token.cancel();
  CallPathOptions cancelled;
  cancelled.cancellation_token = token;
  const auto r_cancel = find_reaching_callers(g, 0x5000, cancelled);
  ASSERT_FALSE(r_cancel.has_value());
  EXPECT_EQ(r_cancel.status(), Status::Cancelled);
  EXPECT_EQ(r_cancel.diagnostic().code, "call_paths.cancelled");
}

}  // namespace
}  // namespace donkey
