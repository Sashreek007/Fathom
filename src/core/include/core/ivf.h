// The index that lets a search skip most of the vectors. Uses pattern P7.
#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "common/dataset.h"
#include "common/ids.h"
#include "core/distance.h"
#include "core/top_k.h"

namespace fathom::core {

// The vectors that are closest to one centroid. They're copied here so they sit
// side by side in memory, because a search goes through all of them in order.
struct Partition {
  std::vector<common::VectorId> ids;  // ids[i] says which vector vectors.get(i) is
  common::Dataset vectors;
};

// Pattern P7 (Functional core).
// Puts every vector in the partition of its closest centroid. Partition i belongs
// to centroid i, and is empty if no vector is closest to that one.
std::vector<Partition> make_partitions(const common::Dataset& vectors,
                                       const common::Dataset& centroids);

// How to search. Both are plain numbers, so naming them in a struct stops a call
// from mixing them up.
struct IvfSettings {
  size_t k;       // how many vectors to find
  size_t nprobe;  // how many partitions to open
};

// The k vectors closest to the query, closest first, looking only in the `nprobe`
// partitions whose centroids are closest to it. It can miss a vector that's in
// another partition. A higher nprobe misses fewer, but takes longer.
std::vector<Neighbor> ivf_search(Metric metric, const common::Dataset& centroids,
                                 const std::vector<Partition>& partitions,
                                 std::span<const float> query, IvfSettings settings);

}  // namespace fathom::core
