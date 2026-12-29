// Tests for how close two vectors are.
#include "core/distance.h"

#include <gtest/gtest.h>

#include <vector>

namespace core = fathom::core;

TEST(L2Squared, AddsUpTheSquaredDifferences) {
  const std::vector<float> a = {1, 2};
  const std::vector<float> b = {4, 6};
  EXPECT_EQ(core::l2_squared(a, b), 25);  // 3 * 3 + 4 * 4
}

TEST(L2Squared, IsZeroForTheSameVector) {
  const std::vector<float> a = {1, 2};
  EXPECT_EQ(core::l2_squared(a, a), 0);
}

TEST(InnerProduct, AddsUpTheProducts) {
  const std::vector<float> a = {1, 2};
  const std::vector<float> b = {4, 6};
  EXPECT_EQ(core::inner_product(a, b), 16);  // 1 * 4 + 2 * 6
}

TEST(Distance, UsesTheChosenMetric) {
  const std::vector<float> a = {1, 2};
  const std::vector<float> b = {4, 6};
  EXPECT_EQ(core::distance(core::Metric::kL2, a, b), 25);
  EXPECT_EQ(core::distance(core::Metric::kInnerProduct, a, b), -16);
}

TEST(Distance, IsSmallerForABiggerInnerProduct) {
  const std::vector<float> query = {1, 2};
  const std::vector<float> good = {4, 6};  // inner product 16
  const std::vector<float> bad = {1, 0};   // inner product 1
  EXPECT_LT(core::distance(core::Metric::kInnerProduct, query, good),
            core::distance(core::Metric::kInnerProduct, query, bad));
}

// The compiler works through long vectors 4 numbers at a time. 130 isn't a
// multiple of 4, so this also checks the 2 left over at the end.
TEST(Distance, CountsEveryNumberInALongVector) {
  const std::vector<float> a(130, 1);
  const std::vector<float> b(130, 3);
  EXPECT_EQ(core::l2_squared(a, b), 520);     // 130 * (2 * 2)
  EXPECT_EQ(core::inner_product(a, b), 390);  // 130 * (1 * 3)
}
