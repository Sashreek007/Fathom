// Turns a message's header into bytes and back.
#include "net/header.h"

#include <bit>
#include <cstring>
#include <string>

namespace fathom::net {

// Numbers go over the network exactly as they are in memory, lowest byte first. Nearly
// every computer does it that way. On one that doesn't, this won't compile.
static_assert(std::endian::native == std::endian::little);

std::array<std::byte, kHeaderSize> write_header(const Header& header) {
  return std::bit_cast<std::array<std::byte, kHeaderSize>>(header);
}

common::Result<Header> read_header(std::span<const std::byte, kHeaderSize> bytes) {
  Header header;
  std::memcpy(&header, bytes.data(), kHeaderSize);

  const Header expected;
  if (header.magic != expected.magic) return common::Error{"this isn't a Fathom message"};
  if (header.version != expected.version) {
    return common::Error{"this message uses version " + std::to_string(header.version) +
                         " of the protocol, but we use " + std::to_string(expected.version)};
  }
  if (header.payload_size > kMostPayload) {
    return common::Error{"a message can't have " + std::to_string(header.payload_size) +
                         " bytes after its header. The most is " + std::to_string(kMostPayload)};
  }
  return header;
}

}  // namespace fathom::net
