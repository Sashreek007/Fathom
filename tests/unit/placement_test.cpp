// Tests for deciding which partitions go on which shard.
#include "core/placement.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <numeric>
#include <random>
#include <vector>

namespace common = fathom::common;
namespace core = fathom::core;

TEST(GroupPartitions, PutsClosePartitionsTogether) {
  std::mt19937_64 random(42);
  const common::Dataset centroids({0, 10, 1, 11, 2, 12}, 1);

  const auto group_of = core::group_partitions(centroids, {5, 5, 5, 5, 5, 5}, 2, random);

  // 0, 1 and 2 share a group, and 10, 11 and 12 share the other one.
  const size_t low = group_of[0];
  const size_t high = 1 - low;
  EXPECT_EQ(group_of, std::vector<size_t>({low, high, low, high, low, high}));
}

TEST(GroupPartitions, AnUnluckyStartDoesNotMatter) {
  // Started from 0, 1 and 100, k-means never finds these three pairs.
  const common::Dataset centroids({0, 1, 100, 101, 200, 201}, 1);
  for (uint64_t seed = 0; seed < 20; ++seed) {
    std::mt19937_64 random(seed);

    const auto group_of = core::group_partitions(centroids, {5, 5, 5, 5, 5, 5}, 3, random);

    EXPECT_EQ(group_of[0], group_of[1]);
    EXPECT_EQ(group_of[2], group_of[3]);
    EXPECT_EQ(group_of[4], group_of[5]);
  }
}

TEST(GroupPartitions, MovesTheClosestPartitionWhenAGroupIsTooBig) {
  std::mt19937_64 random(42);
  const common::Dataset centroids({0, 1, 2, 3, 10, 11}, 1);

  const auto group_of = core::group_partitions(centroids, {5, 5, 5, 5, 5, 5}, 2, random);

  // K-means puts 0 to 3 together, which is too many. 3 is the closest to the others.
  const size_t low = group_of[0];
  const size_t high = 1 - low;
  EXPECT_EQ(group_of, std::vector<size_t>({low, low, low, high, high, high}));
}

TEST(GroupPartitions, KeepsEveryGroupWithinTenPercentOfTheAverage) {
  // Most of the partitions are near 0, so k-means alone makes very uneven groups.
  std::mt19937_64 random(1);
  std::exponential_distribution<float> near_zero(1);
  std::uniform_int_distribution<size_t> any_size(0, 100);
  std::vector<float> numbers(600);
  for (float& number : numbers) number = near_zero(random);
  std::vector<size_t> sizes(300);
  for (size_t& size : sizes) size = any_size(random);

  const auto group_of = core::group_partitions(common::Dataset(numbers, 2), sizes, 8, random);

  std::vector<size_t> totals(8);
  for (size_t i = 0; i < sizes.size(); ++i) totals[group_of[i]] += sizes[i];
  const double average = std::accumulate(sizes.begin(), sizes.end(), 0.0) / 8;
  for (const size_t total : totals) {
    EXPECT_GE(static_cast<double>(total), 0.9 * average);
    EXPECT_LE(static_cast<double>(total), 1.1 * average);
  }
}

TEST(GroupPartitions, StopsWhenAPartitionIsTooBigForAnyGroup) {
  std::mt19937_64 random(42);
  const common::Dataset centroids({0, 1, 10, 11}, 1);

  // The first one alone is more than half of all the vectors.
  const auto group_of = core::group_partitions(centroids, {100, 0, 10, 10}, 2, random);

  // No move helps, so it keeps the groups k-means made.
  const size_t low = group_of[0];
  const size_t high = 1 - low;
  EXPECT_EQ(group_of, std::vector<size_t>({low, low, high, high}));
}

TEST(PlaceGroups, PutsTheCopyOnTheNextShard) {
  const std::vector<std::array<size_t, 2>> expected = {{0, 1}, {1, 2}, {2, 0}};
  EXPECT_EQ(core::place_groups(3), expected);
}

TEST(PlaceGroups, LosingAnyShardLosesNoGroup) {
  for (size_t shard_count = 2; shard_count <= 16; ++shard_count) {
    const auto shards_of = core::place_groups(shard_count);

    ASSERT_EQ(shards_of.size(), shard_count);
    for (const auto& [shard, copy] : shards_of) {
      EXPECT_NE(shard, copy);  // so one of them is still there
      EXPECT_LT(shard, shard_count);
      EXPECT_LT(copy, shard_count);
    }
  }
}
