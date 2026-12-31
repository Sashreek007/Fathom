// A set of vectors that all have the same length. Uses pattern P3.
#pragma once

#include <cassert>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

namespace fathom::common {

// Keeps every vector's numbers side by side in one long list. A million small
// lists would be scattered around memory, and slow to go through.
class Dataset {
 public:
  Dataset(std::vector<float> numbers, size_t dimension)
      : numbers_(std::move(numbers)), dimension_(dimension) {
    assert(dimension_ > 0);
    assert(numbers_.size() % dimension_ == 0);
  }

  // How many vectors there are.
  size_t size() const { return numbers_.size() / dimension_; }

  // How many numbers each vector has.
  size_t dimension() const { return dimension_; }

  // Pattern P3 (Non-owning view).
  // Points at vector i without copying it. Only use it while the Dataset exists.
  std::span<const float> get(size_t i) const {
    assert(i < size());
    return std::span<const float>(&numbers_[i * dimension_], dimension_);
  }

  // The numbers of every vector, one after another.
  std::span<const float> numbers() const { return numbers_; }

 private:
  std::vector<float> numbers_;
  size_t dimension_;
};

}  // namespace fathom::common
