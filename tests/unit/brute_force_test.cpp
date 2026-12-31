// Tests for the search that looks at every vector.
#include "core/brute_force.h"

#include <gtest/gtest.h>

#include <vector>

namespace common = fathom::common;
namespace core = fathom::core;

TEST(BruteForceSearch, FindsTheClosestVectors) {
  const common::Dataset vectors({4, 6, 1, 0, 2, 2}, 2);  // (4, 6), (1, 0) and (2, 2)
  const std::vector<float> query = {1, 2};

  const auto result = core::brute_force_search(core::Metric::kL2, vectors, query, 2);

  ASSERT_EQ(result.size(), 2);
  EXPECT_EQ(result[0].id.value, 2);  // (2, 2)
  EXPECT_EQ(result[0].distance, 1);
  EXPECT_EQ(result[1].id.value, 1);  // (1, 0)
  EXPECT_EQ(result[1].distance, 4);
}

TEST(BruteForceSearch, UsesTheChosenMetric) {
  const common::Dataset vectors({4, 6, 1, 0, 2, 2}, 2);
  const std::vector<float> query = {1, 2};

  const auto result = core::brute_force_search(core::Metric::kInnerProduct, vectors, query, 2);

  ASSERT_EQ(result.size(), 2);
  EXPECT_EQ(result[0].id.value, 0);  // (4, 6), inner product 16
  EXPECT_EQ(result[1].id.value, 2);  // (2, 2), inner product 6
}
