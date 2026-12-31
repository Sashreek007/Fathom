// Writes a whole file at once. Only the code in this folder uses it.
#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>

#include "common/result.h"

namespace fathom::storage {

// Puts these bytes in a new file, or over an old one. Returns what went wrong, or
// nothing if it worked.
[[nodiscard]] std::optional<common::Error> write_file(const std::string& path,
                                                      std::span<const std::byte> bytes);

}  // namespace fathom::storage
