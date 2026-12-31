// Search that looks at every vector.
#include "core/brute_force.h"

namespace fathom::core {

std::vector<Neighbor> brute_force_search(Metric metric, const common::Dataset& vectors,
                                         std::span<const float> query, size_t k) {
  TopK closest(k);
  for (size_t i = 0; i < vectors.size(); ++i) {
    closest.add(common::VectorId{i}, distance(metric, query, vectors.get(i)));
  }
  return closest.sorted();
}

}  // namespace fathom::core
