// Decides which partitions go on which shard.
#include "core/placement.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "core/brute_force.h"
#include "core/distance.h"
#include "core/kmeans.h"

namespace fathom::core {

// How far the centroids are from the closest middle, added up.
static double total_distance(const common::Dataset& centroids, const common::Dataset& middles) {
  double total = 0;
  for (size_t i = 0; i < centroids.size(); ++i) {
    total += brute_force_search(Metric::kL2, middles, centroids.get(i), 1)[0].distance;
  }
  return total;
}

// K-means starts from random centroids, and an unlucky start can put half of all
// the partitions in one group. So this tries ten starts and keeps the best one.
static common::Dataset find_middles(const common::Dataset& centroids, size_t group_count,
                                    std::mt19937_64& random) {
  common::Dataset best = kmeans(centroids, group_count, random, 20);
  for (int start = 1; start < 10; ++start) {
    common::Dataset middles = kmeans(centroids, group_count, random, 20);
    if (total_distance(centroids, middles) < total_distance(centroids, best)) {
      best = std::move(middles);
    }
  }
  return best;
}

struct Groups {
  std::vector<size_t> group_of;  // the group of each partition
  std::vector<double> totals;    // how many vectors each group has
  double least;                  // the fewest a group should have
  double most;                   // the most a group should have
};

struct Move {
  size_t partition;
  size_t to;  // the group it goes to
};

// Whether moving this many vectors fixes a group that's too big or too small,
// without making another one too big or too small.
static bool helps(const Groups& groups, size_t size, const Move& move) {
  const double from_total = groups.totals[groups.group_of[move.partition]];
  const double to_total = groups.totals[move.to];
  const auto vectors = static_cast<double>(size);

  const bool is_needed = from_total > groups.most || to_total < groups.least;
  const bool breaks_nothing =
      from_total - vectors >= groups.least && to_total + vectors <= groups.most;
  return size > 0 && is_needed && breaks_nothing;
}

// Of the moves that help, the one where the partition ends up the least further
// from the middle of its group. Empty if no move helps.
static std::optional<Move> best_move(const common::Dataset& centroids,
                                     const common::Dataset& middles,
                                     const std::vector<size_t>& sizes, const Groups& groups) {
  std::optional<Move> best;
  float least_further = std::numeric_limits<float>::infinity();
  for (size_t i = 0; i < centroids.size(); ++i) {
    const auto centroid = centroids.get(i);
    const float now = distance<Metric::kL2>(centroid, middles.get(groups.group_of[i]));
    for (size_t to = 0; to < middles.size(); ++to) {
      const Move move{.partition = i, .to = to};
      const float further = distance<Metric::kL2>(centroid, middles.get(to)) - now;
      if (further < least_further && helps(groups, sizes[i], move)) {
        least_further = further;
        best = move;
      }
    }
  }
  return best;
}

std::vector<size_t> group_partitions(const common::Dataset& centroids,
                                     const std::vector<size_t>& sizes, size_t group_count,
                                     std::mt19937_64& random) {
  assert(centroids.size() == sizes.size());

  // K-means again, but on the centroids. That puts close partitions together.
  const common::Dataset middles = find_middles(centroids, group_count, random);
  const double average =
      std::accumulate(sizes.begin(), sizes.end(), 0.0) / static_cast<double>(group_count);
  Groups groups{.group_of = {},
                .totals = std::vector<double>(group_count),
                .least = 0.9 * average,
                .most = 1.1 * average};
  for (size_t i = 0; i < centroids.size(); ++i) {
    const auto closest = brute_force_search(Metric::kL2, middles, centroids.get(i), 1);
    const size_t group = closest[0].id.value;
    groups.group_of.push_back(group);
    groups.totals[group] += static_cast<double>(sizes[i]);
  }

  // K-means doesn't make groups of the same size, so move partitions one at a time.
  while (const auto move = best_move(centroids, middles, sizes, groups)) {
    const auto vectors = static_cast<double>(sizes[move->partition]);
    groups.totals[groups.group_of[move->partition]] -= vectors;
    groups.totals[move->to] += vectors;
    groups.group_of[move->partition] = move->to;
  }
  return groups.group_of;
}

std::vector<std::array<size_t, 2>> place_groups(size_t shard_count) {
  assert(shard_count >= 2);
  std::vector<std::array<size_t, 2>> shards_of;
  for (size_t group = 0; group < shard_count; ++group) {
    shards_of.push_back({group, (group + 1) % shard_count});
  }
  return shards_of;
}

}  // namespace fathom::core
