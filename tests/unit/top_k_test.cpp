// Tests for keeping the k closest vectors.
#include "core/top_k.h"

#include <gtest/gtest.h>

#include <vector>

namespace common = fathom::common;
namespace core = fathom::core;

TEST(TopK, KeepsTheClosestOnes) {
  core::TopK closest(3);
  closest.add(common::VectorId{0}, 8);
  closest.add(common::VectorId{1}, 3);
  closest.add(common::VectorId{2}, 9);
  closest.add(common::VectorId{3}, 5);
  closest.add(common::VectorId{4}, 12);
  closest.add(common::VectorId{5}, 1);

  const std::vector<core::Neighbor> result = closest.sorted();

  ASSERT_EQ(result.size(), 3);
  EXPECT_EQ(result[0].id.value, 5);  // distance 1
  EXPECT_EQ(result[1].id.value, 1);  // distance 3
  EXPECT_EQ(result[2].id.value, 3);  // distance 5
}

TEST(TopK, KeepsEverythingWhenThereAreFewerThanK) {
  core::TopK closest(3);
  closest.add(common::VectorId{0}, 8);
  closest.add(common::VectorId{1}, 3);

  const std::vector<core::Neighbor> result = closest.sorted();

  ASSERT_EQ(result.size(), 2);
  EXPECT_EQ(result[0].id.value, 1);
  EXPECT_EQ(result[1].id.value, 0);
}

TEST(TopK, KeepsNothingWhenKIsZero) {
  core::TopK closest(0);
  closest.add(common::VectorId{0}, 8);
  EXPECT_TRUE(closest.sorted().empty());
}

TEST(TopK, KeepsTheLowestIdsInATie) {
  core::TopK closest(2);
  closest.add(common::VectorId{4}, 5);
  closest.add(common::VectorId{9}, 5);
  closest.add(common::VectorId{2}, 5);

  const std::vector<core::Neighbor> result = closest.sorted();

  ASSERT_EQ(result.size(), 2);
  EXPECT_EQ(result[0].id.value, 2);
  EXPECT_EQ(result[1].id.value, 4);
}

TEST(TopK, KeepsAVectorOnlyOnce) {
  core::TopK closest(2);
  closest.add(common::VectorId{4}, 5);
  closest.add(common::VectorId{4}, 5);
  closest.add(common::VectorId{9}, 8);

  const std::vector<core::Neighbor> result = closest.sorted();

  ASSERT_EQ(result.size(), 2);
  EXPECT_EQ(result[0].id.value, 4);
  EXPECT_EQ(result[1].id.value, 9);
}
