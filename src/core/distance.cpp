// How close two vectors are.
#include "core/distance.h"

#include <cassert>
#include <cstddef>

namespace fathom::core {

// "omp simd" lets the compiler add several numbers at once. It needs our
// permission because adding in a different order can change the rounding.

float l2_squared(std::span<const float> a, std::span<const float> b) {
  assert(a.size() == b.size());

  float sum = 0;
#pragma omp simd reduction(+ : sum)
  for (size_t i = 0; i < a.size(); ++i) {
    const float difference = a[i] - b[i];
    sum += difference * difference;
  }
  return sum;
}

float inner_product(std::span<const float> a, std::span<const float> b) {
  assert(a.size() == b.size());

  float sum = 0;
#pragma omp simd reduction(+ : sum)
  for (size_t i = 0; i < a.size(); ++i) {
    sum += a[i] * b[i];
  }
  return sum;
}

float distance(Metric metric, std::span<const float> a, std::span<const float> b) {
  if (metric == Metric::kInnerProduct) return -inner_product(a, b);
  return l2_squared(a, b);
}

}  // namespace fathom::core
