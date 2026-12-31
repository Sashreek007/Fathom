// Tests for the index that lets a search skip most of the vectors.
#include "core/ivf.h"

#include <gtest/gtest.h>

#include <random>
#include <vector>

#include "core/brute_force.h"
#include "core/kmeans.h"

namespace common = fathom::common;
namespace core = fathom::core;

// Three vectors around (2, 2), with ids 0, 3 and 4, and three around (8, 6).
static const common::Dataset kVectors({1, 1, 7, 5, 9, 5, 1, 3, 4, 2, 8, 8}, 2);

// Checks that a partition holds exactly the vectors with these ids.
static void expect_partition(const core::Partition& partition,
                             const std::vector<common::VectorId>& ids) {
  EXPECT_EQ(partition.ids, ids);
  ASSERT_EQ(partition.vectors.size(), ids.size());
  for (size_t i = 0; i < ids.size(); ++i) {
    EXPECT_EQ(partition.vectors.get(i)[0], kVectors.get(ids[i].value)[0]);
    EXPECT_EQ(partition.vectors.get(i)[1], kVectors.get(ids[i].value)[1]);
  }
}

TEST(MakePartitions, PutsEveryVectorWithItsClosestCentroid) {
  const common::Dataset centroids({2, 2, 8, 6}, 2);

  const auto partitions = core::make_partitions(kVectors, centroids);

  ASSERT_EQ(partitions.size(), 2);
  expect_partition(partitions[0], {{0}, {3}, {4}});
  expect_partition(partitions[1], {{1}, {2}, {5}});
}

TEST(MakePartitions, LeavesAPartitionEmptyIfNothingIsClose) {
  const common::Dataset centroids({2, 2, 100, 100, 8, 6}, 2);

  const auto partitions = core::make_partitions(kVectors, centroids);

  ASSERT_EQ(partitions.size(), 3);
  expect_partition(partitions[0], {{0}, {3}, {4}});
  expect_partition(partitions[1], {});
  expect_partition(partitions[2], {{1}, {2}, {5}});
}

// Checks that a search found exactly these ids, in this order.
static void expect_ids(const std::vector<core::Neighbor>& found,
                       const std::vector<common::VectorId>& ids) {
  ASSERT_EQ(found.size(), ids.size());
  for (size_t i = 0; i < ids.size(); ++i) EXPECT_EQ(found[i].id, ids[i]);
}

TEST(IvfSearch, FindsMoreWhenItOpensMorePartitions) {
  const common::Dataset centroids({2, 2, 8, 6}, 2);
  const auto partitions = core::make_partitions(kVectors, centroids);
  const std::vector<float> query = {5, 3};  // the closest are (4, 2), then (7, 5)

  // (7, 5) is in the second partition. Opening only the first one misses it, and
  // finds (1, 3) instead.
  expect_ids(
      core::ivf_search(core::Metric::kL2, centroids, partitions, query, {.k = 2, .nprobe = 1}),
      {{4}, {3}});
  expect_ids(
      core::ivf_search(core::Metric::kL2, centroids, partitions, query, {.k = 2, .nprobe = 2}),
      {{4}, {1}});
}

TEST(IvfSearch, UsesTheChosenMetricToPickPartitions) {
  const common::Dataset centroids({2, 2, 8, 6}, 2);
  const auto partitions = core::make_partitions(kVectors, centroids);
  const std::vector<float> query = {1, 2};  // closest to (2, 2), but (8, 6) has the higher product

  expect_ids(core::ivf_search(core::Metric::kInnerProduct, centroids, partitions, query,
                              {.k = 1, .nprobe = 1}),
             {{5}});
}

TEST(IvfSearch, MatchesBruteForceWhenItOpensEveryPartition) {
  // Small whole numbers, so many vectors are equally far from a query.
  std::mt19937_64 random(1);
  std::uniform_int_distribution<int> any_number(0, 9);
  std::vector<float> numbers(3000);
  for (float& number : numbers) number = static_cast<float>(any_number(random));
  const common::Dataset vectors(numbers, 3);
  const common::Dataset centroids = core::kmeans(vectors, 20, random, 5);
  const auto partitions = core::make_partitions(vectors, centroids);

  for (const core::Metric metric : {core::Metric::kL2, core::Metric::kInnerProduct}) {
    for (size_t i = 0; i < 50; ++i) {
      const auto query = vectors.get(i);
      const auto right = core::brute_force_search(metric, vectors, query, 10);
      const auto found =
          core::ivf_search(metric, centroids, partitions, query, {.k = 10, .nprobe = 20});
      ASSERT_EQ(found.size(), right.size());
      for (size_t j = 0; j < right.size(); ++j) {
        EXPECT_EQ(found[j].id, right[j].id);
        EXPECT_EQ(found[j].distance, right[j].distance);
      }
    }
  }
}
