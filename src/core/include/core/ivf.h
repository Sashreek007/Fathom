// The index that lets a search skip most of the vectors. Uses pattern P7.
#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "common/build_config.h"
#include "common/dataset.h"
#include "common/ids.h"
#include "core/distance.h"
#include "core/top_k.h"

namespace fathom::core {

// The vectors that belong to one centroid. They're copied here so they sit
// side by side in memory, because a search goes through all of them in order.
struct Partition {
  std::vector<common::VectorId> ids;  // ids[i] says which vector vectors.get(i) is
  common::Dataset vectors;
};

// Pattern P7 (Functional core).
// Puts every vector in the partition of its closest centroid. Partition i belongs
// to centroid i, and is empty if no vector is close to that one.
//
// A vector near a border also gets a copy in the next closest partition, so a
// search that opens only that one still finds it. A border is near if the other
// centroid is at most `epsilon` further away: 0.1 means 10%. `border_copies` is
// the most partitions one vector can be in, so 1 means no copies.
std::vector<Partition> make_partitions(const common::Dataset& vectors,
                                       const common::Dataset& centroids,
                                       const common::BuildConfig& config);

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
