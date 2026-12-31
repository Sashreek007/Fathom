// Tests with the real SIFT1M files. Skipped on machines that don't have them, such as GitHub's.
#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <random>
#include <span>
#include <string>
#include <vector>

#include "common/ids.h"
#include "core/brute_force.h"
#include "core/distance.h"
#include "core/ivf.h"
#include "core/kmeans.h"
#include "core/recall.h"
#include "storage/fvecs.h"

namespace common = fathom::common;
namespace core = fathom::core;
namespace storage = fathom::storage;

TEST(Sift1M, LoadsAllThreeFiles) {
  const std::string folder = SIFT1M_FOLDER;  // set in tests/CMakeLists.txt
  if (!std::filesystem::exists(folder)) GTEST_SKIP() << "No SIFT1M here. See the README.";

  const auto base = storage::read_fvecs(folder + "/sift_base.fvecs");
  ASSERT_TRUE(base.ok()) << base.error();
  EXPECT_EQ(base.value().size(), 1'000'000);
  EXPECT_EQ(base.value().dimension(), 128);

  const auto queries = storage::read_fvecs(folder + "/sift_query.fvecs");
  ASSERT_TRUE(queries.ok()) << queries.error();
  EXPECT_EQ(queries.value().size(), 10'000);
  EXPECT_EQ(queries.value().dimension(), 128);

  const auto answers = storage::read_ivecs(folder + "/sift_groundtruth.ivecs");
  ASSERT_TRUE(answers.ok()) << answers.error();
  EXPECT_EQ(answers.value().size(), 10'000);
  EXPECT_EQ(answers.value()[0].size(), 100);
}

using Search = std::function<std::vector<core::Neighbor>(std::span<const float> query)>;

// The average recall@10 of a search over the first 100 queries.
static double average_recall(const common::Dataset& base, const Search& search) {
  const std::string folder = SIFT1M_FOLDER;
  const auto queries = storage::read_fvecs(folder + "/sift_query.fvecs");
  const auto answers = storage::read_ivecs(folder + "/sift_groundtruth.ivecs");

  const size_t query_count = 100;
  const size_t k = 10;
  double total = 0;
  for (size_t i = 0; i < query_count; ++i) {
    const auto query = queries.value().get(i);
    const auto tenth = base.get(answers.value()[i][k - 1].value);
    total += core::recall(k, search(query), core::distance<core::Metric::kL2>(query, tenth));
  }
  return total / query_count;
}

// Checks our search against the right answers that come with SIFT1M.
TEST(Sift1M, BruteForceFindsEveryRightAnswer) {
  const std::string folder = SIFT1M_FOLDER;
  if (!std::filesystem::exists(folder)) GTEST_SKIP() << "No SIFT1M here. See the README.";
#ifndef NDEBUG
  GTEST_SKIP() << "Too slow in this build. Use the release build. See the README.";
#endif

  const auto base = storage::read_fvecs(folder + "/sift_base.fvecs");
  ASSERT_TRUE(base.ok()) << base.error();

  const double recall = average_recall(base.value(), [&](std::span<const float> query) {
    return core::brute_force_search(core::Metric::kL2, base.value(), query, 10);
  });
  EXPECT_EQ(recall, 1);
}

// The average squared distance from a vector to its closest centroid.
static double average_distance(const common::Dataset& vectors, const common::Dataset& centroids) {
  double total = 0;
  for (size_t i = 0; i < vectors.size(); ++i) {
    const auto closest = core::brute_force_search(core::Metric::kL2, centroids, vectors.get(i), 1);
    total += closest[0].distance;
  }
  return total / static_cast<double>(vectors.size());
}

// Makes 1,024 groups, but from a small sample and in few rounds. The full run
// takes 38 seconds.
TEST(Sift1M, KMeansGetsCloserAndCanBeRepeated) {
  const std::string folder = SIFT1M_FOLDER;
  if (!std::filesystem::exists(folder)) GTEST_SKIP() << "No SIFT1M here. See the README.";
#ifndef NDEBUG
  GTEST_SKIP() << "Too slow in this build. Use the release build. See the README.";
#endif

  const auto base = storage::read_fvecs(folder + "/sift_base.fvecs");
  ASSERT_TRUE(base.ok()) << base.error();
  std::mt19937_64 random(42);
  const auto sample = core::random_vectors(base.value(), 10'000, random);

  // Copies of the generator, so all three start from the same random vectors.
  auto random_again = random;
  auto random_for_start = random;
  const auto centroids = core::kmeans(sample, 1024, random, 3);
  const auto again = core::kmeans(sample, 1024, random_again, 3);
  const auto start = core::kmeans(sample, 1024, random_for_start, 0);

  EXPECT_LT(average_distance(sample, centroids), average_distance(sample, start));
  for (size_t i = 0; i < centroids.size(); ++i) {
    EXPECT_TRUE(std::ranges::equal(centroids.get(i), again.get(i))) << "centroid " << i;
  }
}

// Makes only 64 partitions, because 1,024 take a minute. The recall table in
// docs/BENCHMARKS.md has the full-size numbers.
TEST(Sift1M, IvfSearchFindsMoreWhenItOpensMorePartitions) {
  const std::string folder = SIFT1M_FOLDER;
  if (!std::filesystem::exists(folder)) GTEST_SKIP() << "No SIFT1M here. See the README.";
#ifndef NDEBUG
  GTEST_SKIP() << "Too slow in this build. Use the release build. See the README.";
#endif

  const auto base = storage::read_fvecs(folder + "/sift_base.fvecs");
  ASSERT_TRUE(base.ok()) << base.error();
  std::mt19937_64 random(42);
  const auto sample = core::random_vectors(base.value(), 10'000, random);
  const auto centroids = core::kmeans(sample, 64, random, 3);
  const auto partitions = core::make_partitions(base.value(), centroids, {});
  const auto views = common::views_of(partitions);

  const auto recall_with = [&](size_t nprobe) {
    return average_recall(base.value(), [&](std::span<const float> query) {
      return core::ivf_search(core::Metric::kL2, centroids, views, query,
                              {.k = 10, .nprobe = nprobe});
    });
  };
  const double with_eight = recall_with(8);
  EXPECT_LT(recall_with(1), with_eight);
  EXPECT_GE(with_eight, 0.95);
  EXPECT_EQ(recall_with(64), 1);  // opens every partition, so it can't miss
}
