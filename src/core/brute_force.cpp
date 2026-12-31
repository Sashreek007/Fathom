// Search that looks at every vector. Uses pattern P5.
#include "core/brute_force.h"

namespace fathom::core {

// Pattern P5 (Compile-time strategy). There's one copy of this search for each
// metric, so the loop never has to check which one it's using.
template <Metric metric>
static std::vector<Neighbor> search(const common::Dataset& vectors, std::span<const float> query,
                                    size_t k) {
  TopK closest(k);
  for (size_t i = 0; i < vectors.size(); ++i) {
    closest.add(common::VectorId{i}, distance<metric>(query, vectors.get(i)));
  }
  return closest.sorted();
}

std::vector<Neighbor> brute_force_search(Metric metric, const common::Dataset& vectors,
                                         std::span<const float> query, size_t k) {
  if (metric == Metric::kInnerProduct) return search<Metric::kInnerProduct>(vectors, query, k);
  return search<Metric::kL2>(vectors, query, k);
}

}  // namespace fathom::core
