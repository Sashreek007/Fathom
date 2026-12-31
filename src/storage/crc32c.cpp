// A checksum that shows if a file has been damaged.
#include "storage/crc32c.h"

#include <array>

namespace fathom::storage {

// A CRC is the remainder of a long division, done on bits. This is the number that
// CRC32C divides by, written with its lowest bit first.
constexpr uint32_t kDivisor = 0x82F63B78;

// The remainder for each possible byte. Looking it up is almost three times as
// fast as going through the data bit by bit.
static constexpr std::array<uint32_t, 256> make_remainders() {
  std::array<uint32_t, 256> remainders{};
  for (uint32_t byte = 0; byte < 256; ++byte) {
    uint32_t remainder = byte;
    for (int bit = 0; bit < 8; ++bit) {
      const bool divides = (remainder & 1) == 1;
      remainder >>= 1;
      if (divides) remainder ^= kDivisor;
    }
    remainders[byte] = remainder;
  }
  return remainders;
}

uint32_t crc32c(std::span<const std::byte> bytes) {
  static constexpr auto kRemainders = make_remainders();  // worked out by the compiler

  // The standard starts with all ones and flips every bit at the end. Without that,
  // extra or missing zeros could go unnoticed.
  uint32_t checksum = 0xFFFFFFFF;
  for (const std::byte byte : bytes) {
    const uint32_t lowest_byte = (checksum ^ std::to_integer<uint32_t>(byte)) & 0xFF;
    checksum = (checksum >> 8) ^ kRemainders[lowest_byte];
  }
  return ~checksum;
}

}  // namespace fathom::storage
