// Reads and writes the .fvecs and .ivecs files that public vector datasets come in.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "common/dataset.h"
#include "common/ids.h"
#include "common/result.h"

namespace fathom::storage {

// Both readers return an error if the file is missing or damaged.

// Reads vectors.
common::Result<common::Dataset> read_fvecs(const std::string& path);

// Reads the right answers: for each query, the ids of its nearest vectors, closest first.
common::Result<std::vector<std::vector<common::VectorId>>> read_ivecs(const std::string& path);

// Writes vectors to a new file, or over an old one. Returns what went wrong, or
// nothing if it worked.
[[nodiscard]] std::optional<common::Error> write_fvecs(const std::string& path,
                                                       const common::Dataset& vectors);

}  // namespace fathom::storage
