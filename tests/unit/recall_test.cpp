// Tests for scoring a search's answer.
#include "core/recall.h"

#include <gtest/gtest.h>

#include <vector>

namespace core = fathom::core;

using fathom::common::VectorId;
using Neighbors = std::vector<core::Neighbor>;

// In these tests, the true 4 closest vectors are 0, 1, 2 and 3, at distances 1,
// 2, 4 and 5. So k is 4 and the last distance is 5.

TEST(Recall, IsOneWhenEveryAnswerIsRight) {
  const Neighbors found = {{VectorId{0}, 1}, {VectorId{1}, 2}, {VectorId{2}, 4}, {VectorId{3}, 5}};
  EXPECT_EQ(core::recall(4, found, 5), 1);
}

TEST(Recall, DropsWhenAnAnswerIsTooFar) {
  const Neighbors found = {{VectorId{0}, 1}, {VectorId{1}, 2}, {VectorId{3}, 5}, {VectorId{9}, 7}};
  EXPECT_EQ(core::recall(4, found, 5), 0.75);  // missed vector 2, and found 9 instead
}

TEST(Recall, CountsATieAsRight) {
  const Neighbors found = {{VectorId{0}, 1}, {VectorId{1}, 2}, {VectorId{2}, 4}, {VectorId{8}, 5}};
  EXPECT_EQ(core::recall(4, found, 5), 1);  // vector 8 is as close as vector 3
}

TEST(Recall, CountsMissingAnswersAsWrong) {
  const Neighbors found = {{VectorId{0}, 1}, {VectorId{1}, 2}};
  EXPECT_EQ(core::recall(4, found, 5), 0.5);
  EXPECT_EQ(core::recall(4, {}, 5), 0);
}
