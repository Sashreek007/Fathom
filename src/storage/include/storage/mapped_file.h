// Reads a file as if it were already in memory. Uses patterns P1 and P3.
#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <utility>

#include "common/result.h"

namespace fathom::storage {

// Pattern P1 (RAII and move-only ownership).
// Asks Linux to make a file look like memory, which is called mapping it, and undoes
// that when the object goes away. Linux only reads a part of the file from disk when
// something looks at it, and nothing gets copied.
//
// The file must not get shorter while it's mapped. Looking at a part that's gone
// crashes the program. Partition files never change, so that's fine for them.
class MappedFile {
 public:
  // Returns an error if the file can't be opened or mapped.
  static common::Result<MappedFile> open(const std::string& path);
  ~MappedFile();

  MappedFile(const MappedFile&) = delete;
  MappedFile& operator=(const MappedFile&) = delete;

  MappedFile(MappedFile&& other) noexcept : bytes_(std::exchange(other.bytes_, {})) {}
  MappedFile& operator=(MappedFile&&) = delete;  // nothing needs it yet

  // Pattern P3 (Non-owning view).
  // Everything in the file. Only use it while the MappedFile exists.
  std::span<const std::byte> bytes() const { return bytes_; }

 private:
  explicit MappedFile(std::span<const std::byte> bytes) : bytes_(bytes) {}

  std::span<const std::byte> bytes_;
};

}  // namespace fathom::storage
