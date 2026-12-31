// A group of vectors that are close together.
#pragma once

#include <vector>

#include "common/dataset.h"
#include "common/ids.h"

namespace fathom::common {

// The vectors that belong to one centroid. They're copied here so they sit
// side by side in memory, because a search goes through all of them in order.
struct Partition {
  std::vector<VectorId> ids;  // ids[i] says which vector vectors.get(i) is
  Dataset vectors;
};

}  // namespace fathom::common
