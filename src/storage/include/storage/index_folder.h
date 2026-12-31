// Saves a whole index in one folder.
#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "common/dataset.h"
#include "common/partition.h"
#include "common/result.h"

namespace fathom::storage {

// Everything the servers need to answer a search.
struct Index {
  common::Dataset centroids;  // centroid i belongs to partition i
  std::vector<common::Partition> partitions;
  std::vector<size_t> groups;                 // the group of each partition
  std::vector<std::array<size_t, 2>> shards;  // the two shards that hold each group
};

// Says whether there's a finished index in this folder.
bool holds_index(const std::string& folder);

// Makes the folder and puts the index in it. Returns what went wrong, or nothing if
// it worked. A folder that already holds an index is left alone, because a server
// might be using it.
//
//   0.fpart, 1.fpart, ...   the partitions
//   centroids.fvecs         the centroids
//   placement.json          which shard holds which groups, and which partitions
//                           are in each group
[[nodiscard]] std::optional<common::Error> write_index(const std::string& folder,
                                                       const Index& index);

}  // namespace fathom::storage
