// Splits vectors into groups that are close together. Uses patterns P7 and P8.
#pragma once

#include <cstddef>
#include <random>

#include "common/dataset.h"

namespace fathom::core {

// Pattern P7 (Functional core).
// One round of k-means. Puts every vector in the group of its closest centroid,
// then returns the average of each group as its new centroid.
//
// A group that gets no vectors keeps its old centroid.
common::Dataset kmeans_round(const common::Dataset& vectors, const common::Dataset& centroids);

// Pattern P8 (Dependency injection).
// The two functions below don't make their own random generator, the caller
// passes one in. Starting it with the same seed gives the same result every time.

// Copies `count` of the vectors, picked at random. Never picks the same one twice.
common::Dataset random_vectors(const common::Dataset& vectors, size_t count,
                               std::mt19937_64& random);

// Splits the vectors into `group_count` groups and returns the centroid of each.
// Starts from random vectors, then does `rounds` rounds.
common::Dataset kmeans(const common::Dataset& vectors, size_t group_count, std::mt19937_64& random,
                       size_t rounds);

}  // namespace fathom::core
