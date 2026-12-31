// Tests for building a whole index.
#include "tools/build_index.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

#include "common/build_config.h"
#include "core/kmeans.h"
#include "core/placement.h"

namespace common = fathom::common;
namespace core = fathom::core;
namespace storage = fathom::storage;
namespace tools = fathom::tools;

// Small enough to be quick. With only one round, another one would still change the
// centroids, so a test can tell if the number of rounds is right.
static const common::BuildConfig kSmall{.partitions = 10, .sample = 100, .rounds = 1, .shards = 3};

// Most of the numbers are close to 0 and a few are far away, so the partitions come
// out uneven, like real ones.
static common::Dataset random_dataset(size_t count) {
  std::mt19937_64 random(7);
  std::exponential_distribution<float> any_number(1);
  std::vector<float> numbers(count * 4);
  for (float& number : numbers) number = any_number(random);
  return {numbers, 4};
}

// How many vectors are in the partitions, counting copies.
static size_t stored(const storage::Index& index) {
  size_t total = 0;
  for (const common::Partition& partition : index.partitions) total += partition.ids.size();
  return total;
}

TEST(BuildIndex, MakesEveryPart) {
  const auto vectors = random_dataset(500);

  const auto index = tools::build_index(vectors, kSmall);

  ASSERT_TRUE(index.ok()) << index.error();
  EXPECT_EQ(index.value().centroids.size(), 10);
  EXPECT_EQ(index.value().partitions.size(), 10);
  EXPECT_EQ(index.value().shards.size(), 3);

  std::vector<bool> found(500, false);
  for (const common::Partition& partition : index.value().partitions) {
    for (const common::VectorId id : partition.ids) found[id.value] = true;
  }
  EXPECT_EQ(std::ranges::count(found, true), 500);  // no vector got lost

  ASSERT_EQ(index.value().groups.size(), 10);
  for (size_t group = 0; group < 3; ++group) {
    EXPECT_GT(std::ranges::count(index.value().groups, group), 0) << "group " << group;
  }
}

TEST(BuildIndex, FindsTheCentroidsWithTheSampleAndRoundsFromTheSettings) {
  const auto vectors = random_dataset(500);

  const auto index = tools::build_index(vectors, kSmall);

  std::mt19937_64 random(kSmall.seed);
  const auto sample = core::random_vectors(vectors, 100, random);
  const auto centroids = core::kmeans(sample, 10, random, 1);
  ASSERT_TRUE(index.ok()) << index.error();
  EXPECT_TRUE(std::ranges::equal(index.value().centroids.numbers(), centroids.numbers()));
}

TEST(BuildIndex, MakesTheSameIndexFromTheSameSeed) {
  const auto vectors = random_dataset(500);
  common::BuildConfig other_seed = kSmall;
  other_seed.seed = 43;

  const auto index = tools::build_index(vectors, kSmall);
  const auto again = tools::build_index(vectors, kSmall);
  const auto other = tools::build_index(vectors, other_seed);

  ASSERT_TRUE(index.ok() && again.ok() && other.ok());
  EXPECT_EQ(index.value().groups, again.value().groups);
  for (size_t i = 0; i < 10; ++i) {
    EXPECT_EQ(index.value().partitions[i].ids, again.value().partitions[i].ids);
  }
  EXPECT_FALSE(
      std::ranges::equal(index.value().centroids.numbers(), other.value().centroids.numbers()));
}

TEST(BuildIndex, UsesTheBorderSettings) {
  const auto vectors = random_dataset(500);
  common::BuildConfig no_copies = kSmall;
  no_copies.border_copies = 1;
  common::BuildConfig copy_everything = kSmall;
  copy_everything.epsilon = 1000;

  const auto once = tools::build_index(vectors, no_copies);
  const auto twice = tools::build_index(vectors, copy_everything);

  ASSERT_TRUE(once.ok() && twice.ok());
  EXPECT_EQ(stored(once.value()), 500);
  EXPECT_EQ(stored(twice.value()), 1000);
}

TEST(BuildIndex, GivesEveryGroupAboutAsManyVectors) {
  common::BuildConfig config = kSmall;
  config.partitions = 60;

  const auto index = tools::build_index(random_dataset(3000), config);

  ASSERT_TRUE(index.ok()) << index.error();
  std::vector<double> sizes(3, 0);
  for (size_t i = 0; i < 60; ++i) {
    sizes[index.value().groups[i]] += static_cast<double>(index.value().partitions[i].ids.size());
  }
  const double average = static_cast<double>(stored(index.value())) / 3;
  for (const double size : sizes) EXPECT_NEAR(size, average, average * 0.1);
}

TEST(BuildIndex, NeedsAVectorForEveryPartition) {
  EXPECT_TRUE(tools::build_index(random_dataset(10), kSmall).ok());
  EXPECT_EQ(tools::build_index(random_dataset(9), kSmall).error(),
            "can't make 10 partitions from 9 vectors");
}

TEST(DescribeIndex, CountsCopiesAndGroups) {
  // Vectors 0, 1 and 2, with a copy of 1 and of 2.
  storage::Index index{common::Dataset({0, 1, 2}, 1), {}, {1, 0, 1}, core::place_groups(2)};
  index.partitions.push_back({{{0}, {1}}, common::Dataset({0, 0}, 1)});
  index.partitions.push_back({{{1}, {2}}, common::Dataset({0, 0}, 1)});
  index.partitions.push_back({{{2}}, common::Dataset({0}, 1)});

  EXPECT_EQ(tools::describe(index, 3),
            "3 partitions, 2 border copies (66.7% more to store)\n"
            "group 0: 2 vectors, on shards 0 and 1\n"
            "group 1: 3 vectors, on shards 1 and 0\n");
}
