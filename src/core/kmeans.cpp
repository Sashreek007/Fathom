// Splits vectors into groups that are close together.
#include "core/kmeans.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <limits>
#include <numeric>
#include <random>
#include <span>
#include <utility>
#include <vector>

#include "core/distance.h"

namespace fathom::core {

// The number of the centroid closest to this vector. In a tie, the first one.
static size_t closest_centroid(std::span<const float> vector, const common::Dataset& centroids) {
  size_t closest = 0;
  float smallest = std::numeric_limits<float>::infinity();
  for (size_t i = 0; i < centroids.size(); ++i) {
    const float how_far = distance<Metric::kL2>(vector, centroids.get(i));
    if (how_far < smallest) {
      smallest = how_far;
      closest = i;
    }
  }
  return closest;
}

common::Dataset kmeans_round(const common::Dataset& vectors, const common::Dataset& centroids) {
  assert(vectors.dimension() == centroids.dimension());
  const size_t dimension = centroids.dimension();

  // Add up the vectors in each group. A big group's total can need more digits
  // than a float has, so the totals are doubles.
  std::vector<double> totals(centroids.size() * dimension);
  std::vector<size_t> counts(centroids.size());
  for (size_t i = 0; i < vectors.size(); ++i) {
    const std::span<const float> vector = vectors.get(i);
    const size_t group = closest_centroid(vector, centroids);
    ++counts[group];
    for (size_t j = 0; j < dimension; ++j) totals[group * dimension + j] += vector[j];
  }

  std::vector<float> averages;
  averages.reserve(totals.size());
  for (size_t group = 0; group < centroids.size(); ++group) {
    const auto count = static_cast<double>(counts[group]);
    for (size_t j = 0; j < dimension; ++j) {
      const double total = totals[group * dimension + j];
      averages.push_back(count == 0 ? centroids.get(group)[j] : static_cast<float>(total / count));
    }
  }
  return common::Dataset(std::move(averages), dimension);
}

common::Dataset random_vectors(const common::Dataset& vectors, size_t count,
                               std::mt19937_64& random) {
  assert(count <= vectors.size());
  std::vector<size_t> positions(vectors.size());
  std::iota(positions.begin(), positions.end(), size_t{0});  // 0, 1, 2, ...

  std::vector<size_t> picked;
  std::sample(positions.begin(), positions.end(), std::back_inserter(picked), count, random);

  std::vector<float> numbers;
  numbers.reserve(count * vectors.dimension());
  for (const size_t position : picked) {
    const std::span<const float> vector = vectors.get(position);
    numbers.insert(numbers.end(), vector.begin(), vector.end());
  }
  return common::Dataset(std::move(numbers), vectors.dimension());
}

common::Dataset kmeans(const common::Dataset& vectors, size_t group_count, std::mt19937_64& random,
                       size_t rounds) {
  assert(group_count > 0);
  common::Dataset centroids = random_vectors(vectors, group_count, random);
  for (size_t i = 0; i < rounds; ++i) centroids = kmeans_round(vectors, centroids);
  return centroids;
}

}  // namespace fathom::core
