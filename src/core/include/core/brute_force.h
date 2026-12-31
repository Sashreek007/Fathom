// Search that looks at every vector. Slow, but never misses one.
#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "common/dataset.h"
#include "core/distance.h"
#include "core/top_k.h"

namespace fathom::core {

// The k vectors closest to the query, closest first. This is always the right
// answer, so every faster search is checked against it.
std::vector<Neighbor> brute_force_search(Metric metric, const common::Dataset& vectors,
                                         std::span<const float> query, size_t k);

}  // namespace fathom::core
