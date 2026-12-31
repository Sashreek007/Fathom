// Saves partitions as files, so the index doesn't have to be built every time.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "common/partition.h"
#include "common/result.h"

namespace fathom::storage {

// Writes one partition to a new file, or over an old one. `number` says which
// partition it is. Returns what went wrong, or nothing if it worked.
//
// The file has four parts:
//   header    64 bytes: "FPRT", version, number, dimension, how many vectors
//   ids       8 bytes for each vector
//   vectors   4 bytes for each number, starting at a multiple of 64 bytes
//   footer    8 bytes: a CRC32C of everything before it, then "FEND"
[[nodiscard]] std::optional<common::Error> write_partition(const std::string& path, uint32_t number,
                                                           const common::Partition& partition);

// Reads partition `number` back. Returns an error if the file is missing, damaged,
// or holds another partition.
common::Result<common::Partition> read_partition(const std::string& path, uint32_t number);

}  // namespace fathom::storage
