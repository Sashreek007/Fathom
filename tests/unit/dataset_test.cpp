// Tests for the set of vectors.
#include "common/dataset.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace common = fathom::common;

TEST(Dataset, KnowsHowManyVectorsItHas) {
  const common::Dataset data({1, 2, 4, 6}, 2);
  EXPECT_EQ(data.size(), 2);
  EXPECT_EQ(data.dimension(), 2);
}

TEST(Dataset, GetsTheSecondVector) {
  const common::Dataset data({1, 2, 4, 6}, 2);
  const std::span<const float> second = data.get(1);
  ASSERT_EQ(second.size(), 2);
  EXPECT_EQ(second[0], 4);
  EXPECT_EQ(second[1], 6);
}

TEST(Dataset, GivesAllTheNumbersAtOnce) {
  const common::Dataset data({1, 2, 4, 6}, 2);
  EXPECT_TRUE(std::ranges::equal(data.numbers(), std::vector<float>{1, 2, 4, 6}));
}
