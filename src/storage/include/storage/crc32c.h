// A checksum that shows if a file has been damaged.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace fathom::storage {

// Turns any number of bytes into one number. Save it with the data and work it
// out again when reading. If the two are different, the data is damaged.
//
// This one is called CRC32C. It always notices when a single byte has changed.
// Bigger damage gets past it about once in four billion times.
uint32_t crc32c(std::span<const std::byte> bytes);

}  // namespace fathom::storage
