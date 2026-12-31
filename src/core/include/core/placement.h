// Decides which partitions go on which shard. Uses patterns P7 and P23.
#pragma once

#include <array>
#include <cstddef>
#include <random>
#include <vector>

#include "common/dataset.h"

namespace fathom::core {

// Pattern P7 (Functional core).
// Splits the partitions into groups, one for each shard, which is one server.
// Returns the group of each partition. `sizes` says how many vectors each
// partition holds.
//
// Partitions that are close together share a group, so most queries only need a
// few shards. Every group ends up within 10% of the average number of vectors,
// so the shards get about the same work. If the partitions are too big to share
// out that evenly, it stops when no single move helps.
std::vector<size_t> group_partitions(const common::Dataset& centroids,
                                     const std::vector<size_t>& sizes, size_t group_count,
                                     std::mt19937_64& random);

// Pattern P23 (Fixed partitions).
// Says which two shards hold each group. Group 0 is on shards 0 and 1, group 1
// on shards 1 and 2, and so on. The last group's copy goes on shard 0.
//
// Losing one shard never loses a group, because its two shards are always
// different. That needs at least two shards.
std::vector<std::array<size_t, 2>> place_groups(size_t shard_count);

}  // namespace fathom::core
