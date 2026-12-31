// Tests for splitting vectors into groups.
#include "core/kmeans.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

namespace common = fathom::common;
namespace core = fathom::core;

// Checks one centroid of a two-number example.
static void expect_centroid(const common::Dataset& centroids, size_t i, float x, float y) {
  EXPECT_EQ(centroids.get(i)[0], x);
  EXPECT_EQ(centroids.get(i)[1], y);
}

// Three vectors around (2, 2) and three around (8, 6).
static const common::Dataset kVectors({1, 1, 1, 3, 4, 2, 7, 5, 9, 5, 8, 8}, 2);

TEST(KMeansRound, MovesEachCentroidToTheAverageOfItsGroup) {
  const common::Dataset start({1, 1, 4, 2}, 2);

  // (1, 1) and (1, 3) are closest to the first centroid, the other four to the second.
  const common::Dataset once = core::kmeans_round(kVectors, start);
  ASSERT_EQ(once.size(), 2);
  expect_centroid(once, 0, 1, 2);
  expect_centroid(once, 1, 7, 5);

  // Now (4, 2) is closer to the first one, so it changes group.
  const common::Dataset twice = core::kmeans_round(kVectors, once);
  expect_centroid(twice, 0, 2, 2);
  expect_centroid(twice, 1, 8, 6);
}

TEST(KMeansRound, ChangesNothingOnceEveryVectorIsInItsBestGroup) {
  const common::Dataset finished({2, 2, 8, 6}, 2);

  const common::Dataset after = core::kmeans_round(kVectors, finished);
  expect_centroid(after, 0, 2, 2);
  expect_centroid(after, 1, 8, 6);
}

TEST(KMeansRound, KeepsTheCentroidOfAnEmptyGroup) {
  const common::Dataset start({2, 2, 8, 6, 100, 100}, 2);  // nothing is close to (100, 100)

  const common::Dataset after = core::kmeans_round(kVectors, start);
  ASSERT_EQ(after.size(), 3);
  expect_centroid(after, 2, 100, 100);
}

// Every number in the dataset, so two datasets can be compared.
static std::vector<float> all_numbers(const common::Dataset& vectors) {
  std::vector<float> numbers;
  for (size_t i = 0; i < vectors.size(); ++i) {
    numbers.insert(numbers.end(), vectors.get(i).begin(), vectors.get(i).end());
  }
  return numbers;
}

TEST(RandomVectors, NeverPicksTheSameOneTwice) {
  std::mt19937_64 random(42);
  const common::Dataset vectors({1, 2, 3, 4, 5}, 1);

  // Picking all 5 only works if none of them comes up twice.
  std::vector<float> picked = all_numbers(core::random_vectors(vectors, 5, random));
  std::ranges::sort(picked);
  EXPECT_EQ(picked, std::vector<float>({1, 2, 3, 4, 5}));
}

TEST(KMeans, FindsTheTwoGroups) {
  std::mt19937_64 random(42);
  const common::Dataset centroids = core::kmeans(kVectors, 2, random, 20);

  // Every possible start ends in these two groups, but either one can be first.
  ASSERT_EQ(centroids.size(), 2);
  const size_t left = centroids.get(0)[0] < centroids.get(1)[0] ? 0 : 1;
  expect_centroid(centroids, left, 2, 2);
  expect_centroid(centroids, 1 - left, 8, 6);
}

TEST(KMeans, GivesTheSameCentroidsForTheSameSeed) {
  // 1,000 random vectors have no clear groups, so the result depends on the start.
  std::mt19937_64 numbers_random(1);
  std::uniform_real_distribution<float> any_number(0, 100);
  std::vector<float> numbers(4000);
  for (float& number : numbers) number = any_number(numbers_random);
  const common::Dataset vectors(numbers, 4);

  std::mt19937_64 first(42);
  std::mt19937_64 same_seed(42);
  std::mt19937_64 other_seed(43);
  const std::vector<float> centroids = all_numbers(core::kmeans(vectors, 10, first, 20));
  EXPECT_EQ(centroids, all_numbers(core::kmeans(vectors, 10, same_seed, 20)));
  EXPECT_NE(centroids, all_numbers(core::kmeans(vectors, 10, other_seed, 20)));
}
