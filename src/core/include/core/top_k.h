// The k closest vectors a search has seen so far.
#pragma once

#include <algorithm>
#include <cstddef>
#include <queue>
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

  // Keeps this vector if it's one of the k closest so far.
  void add(common::VectorId id, float distance) {
    if (k_ == 0) return;

    // Most vectors are too far away. Skipping them here saves changing the heap.
    const bool is_full = heap_.size() == k_;
    if (is_full && distance > heap_.top().distance) return;

    heap_.push(Neighbor{id, distance});
    if (heap_.size() > k_) heap_.pop();  // throws out the farthest
  }

  // The vectors it kept, closest first.
  std::vector<Neighbor> sorted() const {
    auto heap = heap_;  // a copy, because the only way to read a heap is to empty it
    std::vector<Neighbor> result;
    while (!heap.empty()) {
      result.push_back(heap.top());
      heap.pop();
    }
    std::reverse(result.begin(), result.end());  // the farthest came out first
    return result;
  }

 private:
  size_t k_;
  std::priority_queue<Neighbor, std::vector<Neighbor>, FarthestOnTop> heap_;
};

}  // namespace fathom::core
