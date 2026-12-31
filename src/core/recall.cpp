// How good a search's answer is.
#include "core/recall.h"

#include <cassert>

namespace fathom::core {

double recall(size_t k, const std::vector<Neighbor>& found, float kth_distance) {
  assert(k > 0);
  assert(found.size() <= k);

  size_t right = 0;
  for (const Neighbor& neighbor : found) {
    if (neighbor.distance <= kth_distance) ++right;
  }
  return static_cast<double>(right) / static_cast<double>(k);
}

}  // namespace fathom::core
