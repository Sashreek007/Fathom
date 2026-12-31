// How close two vectors are. Uses patterns P3, P5 and P7.
#pragma once

#include <cassert>
#include <cstddef>
#include <span>

namespace fathom::core {

// The ways to measure how close two vectors are.
enum class Metric { kL2, kInnerProduct };

// Pattern P5 (Compile-time strategy) and P7 (Functional core).
// How far apart a and b are. Smaller always means closer, so a search can treat
// every metric the same way. The compiler writes one copy for each metric, so
// the loop never has to check which one it's using.
//
// kL2 is the straight-line distance, squared. Leaving out the square root saves
// work, and doesn't change which vector is closest.
// kInnerProduct is how much a and b point the same way, with a minus sign.
template <Metric metric>
float distance(std::span<const float> a, std::span<const float> b) {
  assert(a.size() == b.size());

  // "omp simd" lets the compiler add several numbers at once. It needs our
  // permission because adding in a different order can change the rounding.
  float sum = 0;
#pragma omp simd reduction(+ : sum)
  for (size_t i = 0; i < a.size(); ++i) {
    if constexpr (metric == Metric::kL2) {
      const float difference = a[i] - b[i];
      sum += difference * difference;
    } else {
      sum -= a[i] * b[i];
    }
  }
  return sum;
}

}  // namespace fathom::core
