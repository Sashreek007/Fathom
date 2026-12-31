// How good a search's answer is. Uses pattern P7.
#pragma once

#include <cstddef>
#include <vector>

#include "core/top_k.h"

namespace fathom::core {

// Pattern P7 (Functional core).
// The share of the true k closest vectors that a search found, from 0 to 1.
// `kth_distance` is how far away the last of those k is. `found` holds at most k
// vectors, all different.
//
// Anything as close as `kth_distance` counts as right. Two vectors can be equally
// close, and then finding either one is right.
double recall(size_t k, const std::vector<Neighbor>& found, float kth_distance);

}  // namespace fathom::core
