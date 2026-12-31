// Tests for the index that lets a search skip most of the vectors.
#include "core/ivf.h"

#include <gtest/gtest.h>

#include <random>
#include <vector>

#include "common/build_config.h"
#include "core/brute_force.h"
#include "core/kmeans.h"

namespace common = fathom::common;
namespace core = fathom::core;

// Puts every vector in one partition only.
static const common::BuildConfig kNoCopies{.border_copies = 1};

// Three vectors around (2, 2), with ids 0, 3 and 4, and three around (8, 6).
static const common::Dataset kVectors({1, 1, 7, 5, 9, 5, 1, 3, 4, 2, 8, 8}, 2);

// Checks that a partition holds exactly the vectors with these ids.
static void expect_partition(const common::Partition& partition,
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

  const auto partitions = core::make_partitions(kVectors, centroids, kNoCopies);

  ASSERT_EQ(partitions.size(), 2);
  expect_partition(partitions[0], {{0}, {3}, {4}});
  expect_partition(partitions[1], {{1}, {2}, {5}});
}

TEST(MakePartitions, LeavesAPartitionEmptyIfNothingIsClose) {
  const common::Dataset centroids({2, 2, 100, 100, 8, 6}, 2);

  const auto partitions = core::make_partitions(kVectors, centroids, kNoCopies);

  ASSERT_EQ(partitions.size(), 3);
  expect_partition(partitions[0], {{0}, {3}, {4}});
  expect_partition(partitions[1], {});
  expect_partition(partitions[2], {{1}, {2}, {5}});
}

TEST(MakePartitions, CopiesAVectorThatIsNearABorder) {
  // The centroids are at 0, 10 and 21. Vector 0 is 4.8 from the first and 5.2 from
  // the second, only 8% further. For vector 1 it's 4.6 and 5.4, which is 17%.
  const common::Dataset vectors({4.8F, 4.6F}, 1);
  const common::Dataset centroids({0, 10, 21}, 1);

  const auto partitions =
      core::make_partitions(vectors, centroids, {.border_copies = 2, .epsilon = 0.1F});

  EXPECT_EQ(partitions[0].ids, std::vector<common::VectorId>({{0}, {1}}));
  EXPECT_EQ(partitions[1].ids, std::vector<common::VectorId>({{0}}));
  ASSERT_EQ(partitions[1].vectors.size(), 1);
  EXPECT_EQ(partitions[1].vectors.get(0)[0], 4.8F);
  EXPECT_TRUE(partitions[2].ids.empty());
}

TEST(MakePartitions, NeverMakesMoreCopiesThanAllowed) {
  const common::Dataset vectors({0, 0}, 2);
  const common::Dataset centroids({1, 0, 0, 1, -1, 0}, 2);  // all equally far from (0, 0)

  const auto partitions =
      core::make_partitions(vectors, centroids, {.border_copies = 2, .epsilon = 0.1F});

  EXPECT_EQ(partitions[0].ids.size(), 1);
  EXPECT_EQ(partitions[1].ids.size(), 1);
  EXPECT_EQ(partitions[2].ids.size(), 0);
}

// Checks that a search found exactly these ids, in this order.
static void expect_ids(const std::vector<core::Neighbor>& found,
                       const std::vector<common::VectorId>& ids) {
  ASSERT_EQ(found.size(), ids.size());
  for (size_t i = 0; i < ids.size(); ++i) EXPECT_EQ(found[i].id, ids[i]);
}

TEST(IvfSearch, FindsMoreWhenItOpensMorePartitions) {
  const common::Dataset centroids({2, 2, 8, 6}, 2);
  const auto partitions = core::make_partitions(kVectors, centroids, kNoCopies);
  const auto views = common::views_of(partitions);
  const std::vector<float> query = {5, 3};  // the closest are (4, 2), then (7, 5)

  // (7, 5) is in the second partition. Opening only the first one misses it, and
  // finds (1, 3) instead.
  expect_ids(core::ivf_search(core::Metric::kL2, centroids, views, query, {.k = 2, .nprobe = 1}),
             {{4}, {3}});
  expect_ids(core::ivf_search(core::Metric::kL2, centroids, views, query, {.k = 2, .nprobe = 2}),
             {{4}, {1}});
}

TEST(IvfSearch, UsesTheChosenMetricToPickPartitions) {
  const common::Dataset centroids({2, 2, 8, 6}, 2);
  const auto partitions = core::make_partitions(kVectors, centroids, kNoCopies);
  const auto views = common::views_of(partitions);
  const std::vector<float> query = {1, 2};  // closest to (2, 2), but (8, 6) has the higher product

  expect_ids(
      core::ivf_search(core::Metric::kInnerProduct, centroids, views, query, {.k = 1, .nprobe = 1}),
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
  // With copies, so a search sees many of the vectors twice.
  const auto partitions =
      core::make_partitions(vectors, centroids, {.border_copies = 2, .epsilon = 0.1F});
  const auto views = common::views_of(partitions);

  for (const core::Metric metric : {core::Metric::kL2, core::Metric::kInnerProduct}) {
    for (size_t i = 0; i < 50; ++i) {
      const auto query = vectors.get(i);
      const auto right = core::brute_force_search(metric, vectors, query, 10);
      const auto found = core::ivf_search(metric, centroids, views, query, {.k = 10, .nprobe = 20});
      ASSERT_EQ(found.size(), right.size());
      for (size_t j = 0; j < right.size(); ++j) {
        EXPECT_EQ(found[j].id, right[j].id);
        EXPECT_EQ(found[j].distance, right[j].distance);
      }
    }
  }
}
