// A group of vectors that are close together. Uses pattern P3.
#pragma once

#include <cassert>
#include <cstddef>
#include <span>
#include <vector>

#include "common/dataset.h"
#include "common/ids.h"

namespace fathom::common {

// Pattern P3 (Non-owning view).
// Says where a partition's ids and numbers are, without owning them. They can be in
// memory or in a mapped file, and a search doesn't need to know which. Only use it
// while the partition or file it points at exists.
struct PartitionView {
  std::span<const VectorId> ids;   // ids[i] says which vector get(i) is
  std::span<const float> numbers;  // the numbers of every vector, one after another
  size_t dimension;

  std::span<const float> get(size_t i) const {
    assert((i + 1) * dimension <= numbers.size());
    return numbers.subspan(i * dimension, dimension);
  }
};

// The vectors that belong to one centroid. They're copied here so they sit
// side by side in memory, because a search goes through all of them in order.
struct Partition {
  std::vector<VectorId> ids;  // ids[i] says which vector vectors.get(i) is
  Dataset vectors;

  PartitionView view() const {
    return {.ids = ids, .numbers = vectors.numbers(), .dimension = vectors.dimension()};
  }
};

// A view of each partition, in the same order.
inline std::vector<PartitionView> views_of(const std::vector<Partition>& partitions) {
  std::vector<PartitionView> views;
  for (const Partition& partition : partitions) views.push_back(partition.view());
  return views;
}

}  // namespace fathom::common
