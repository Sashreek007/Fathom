// What a search finds.
#pragma once

#include "common/ids.h"

namespace fathom::common {

// A vector the search looked at, and how far it is from the query.
struct Neighbor {
  VectorId id;
  float distance;

  bool operator==(const Neighbor&) const = default;
};

}  // namespace fathom::common
