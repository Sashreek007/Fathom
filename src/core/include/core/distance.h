// How close two vectors are. Uses patterns P3 and P7.
#pragma once

#include <span>

namespace fathom::core {

// The ways to measure how close two vectors are.
enum class Metric { kL2, kInnerProduct };

// Pattern P7 (Functional core).
// The straight-line distance between a and b, squared. Leaving out the square
// root saves work, and doesn't change which vector is closest.
float l2_squared(std::span<const float> a, std::span<const float> b);

// How much a and b point the same way. Bigger means closer.
float inner_product(std::span<const float> a, std::span<const float> b);

// Measures with the chosen metric. Smaller always means closer, so a search can
// treat every metric the same way.
float distance(Metric metric, std::span<const float> a, std::span<const float> b);

}  // namespace fathom::core
