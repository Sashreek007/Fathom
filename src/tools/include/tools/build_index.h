// Builds a whole index from a set of vectors.
#pragma once

#include <cstddef>
#include <string>

#include "common/build_config.h"
#include "common/dataset.h"
#include "common/result.h"
#include "storage/index_folder.h"

namespace fathom::tools {

// Splits the vectors into partitions and decides which shards hold them. It's all in
// memory. write_index saves it. The same vectors and settings always give the same
// index.
//
// The settings have to be valid. Returns an error if there are fewer vectors than
// partitions.
common::Result<storage::Index> build_index(const common::Dataset& vectors,
                                           const common::BuildConfig& config);

// A few lines about an index made from `vector_count` vectors: how many border copies
// it has, and how many vectors are in each group.
std::string describe(const storage::Index& index, size_t vector_count);

}  // namespace fathom::tools
