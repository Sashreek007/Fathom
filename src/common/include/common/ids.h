// Ids that can't be mixed up with other numbers. Uses pattern P2.
#pragma once

#include <cstdint>

namespace fathom::common {

// Pattern P2 (Strong types).
// Which vector this is, counting from 0. It has its own type, so passing a
// count or a position where an id belongs is a compile error.
struct VectorId {
  uint64_t value;

  bool operator==(const VectorId&) const = default;
};

}  // namespace fathom::common
