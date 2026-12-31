// Writes a whole file at once. Only the code in this folder uses it.
#include "write_file.h"

#include <fstream>

namespace fathom::storage {

std::optional<common::Error> write_file(const std::string& path, std::span<const std::byte> bytes) {
  std::ofstream file(path, std::ios::binary);
  if (!file) return common::Error{"can't create " + path};

  file.write(reinterpret_cast<const char*>(bytes.data()),
             static_cast<std::streamsize>(bytes.size()));
  file.close();  // a full disk may only show up here
  if (!file) return common::Error{"can't write all of " + path};
  return std::nullopt;
}

}  // namespace fathom::storage
