// The k closest vectors a search has seen so far.
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

#include "common/ids.h"

namespace fathom::core {

// A vector the search looked at, and how far it is from the query.
struct Neighbor {
  common::VectorId id;
  float distance;
};

// Tells the heap how to order two vectors, so the farthest one is on top. In a
// tie the higher id is on top, so the same search always gives the same answer.
struct FarthestOnTop {
  bool operator()(const Neighbor& a, const Neighbor& b) const {
    if (a.distance == b.distance) return a.id.value < b.id.value;
    return a.distance < b.distance;
  }
};

// Keeps only k vectors, however many it's shown, so a search through a million
// of them never has to store or sort a million distances.
class TopK {
 public:
  explicit TopK(size_t k) : k_(k) {}

  // Keeps this vector if it's one of the k closest so far. Showing it the same
  // vector again changes nothing.
  void add(common::VectorId id, float distance) {
    if (k_ == 0) return;

    // Most vectors are too far away. Skipping them here saves changing the heap.
    const bool is_full = heap_.size() == k_;
    if (is_full && distance > heap_.front().distance) return;

    // A vector near a border is in two partitions, so a search can see it twice.
    for (const Neighbor& kept : heap_) {
      if (kept.id == id) return;
    }

    heap_.push_back(Neighbor{id, distance});
    std::push_heap(heap_.begin(), heap_.end(), FarthestOnTop{});
    if (heap_.size() > k_) {  // throw out the farthest
      std::pop_heap(heap_.begin(), heap_.end(), FarthestOnTop{});
      heap_.pop_back();
    }
  }

  // The vectors it kept, closest first.
  std::vector<Neighbor> sorted() const {
    auto result = heap_;
    std::sort(result.begin(), result.end(), FarthestOnTop{});
    return result;
  }

 private:
  size_t k_;
  std::vector<Neighbor> heap_;  // the farthest is always first
};

}  // namespace fathom::core
