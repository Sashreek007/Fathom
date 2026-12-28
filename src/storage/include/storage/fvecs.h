// Reads the .fvecs and .ivecs files that public vector datasets come in.
#pragma once

#include <string>
#include <vector>

#include "common/dataset.h"
#include "common/ids.h"
#include "common/result.h"

namespace fathom::storage {

// Both return an error if the file is missing or damaged.

// Reads vectors.
common::Result<common::Dataset> read_fvecs(const std::string& path);

// Reads the right answers: for each query, the ids of its nearest vectors, closest first.
common::Result<std::vector<std::vector<common::VectorId>>> read_ivecs(const std::string& path);

}  // namespace fathom::storage
