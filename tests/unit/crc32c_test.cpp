// Tests for the checksum that shows if a file has been damaged.
#include "storage/crc32c.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace storage = fathom::storage;

TEST(Crc32c, MatchesTheStandard) {
  // The examples in RFC 3720, appendix B.4.
  const std::vector<std::byte> zeros(32, std::byte{0});
  const std::vector<std::byte> ones(32, std::byte{0xFF});
  std::vector<std::byte> counting_up;
  for (uint8_t i = 0; i < 32; ++i) counting_up.push_back(std::byte{i});

  EXPECT_EQ(storage::crc32c(zeros), 0x8A9136AA);
  EXPECT_EQ(storage::crc32c(ones), 0x62A8AB43);
  EXPECT_EQ(storage::crc32c(counting_up), 0x46DD794E);

  // The usual example for any CRC.
  const std::string digits = "123456789";
  EXPECT_EQ(storage::crc32c(std::as_bytes(std::span(digits))), 0xE3069283);
}

TEST(Crc32c, NoticesEveryFlippedBit) {
  std::vector<std::byte> bytes(100, std::byte{7});
  const uint32_t right = storage::crc32c(bytes);

  for (std::byte& byte : bytes) {
    for (int bit = 0; bit < 8; ++bit) {
      byte ^= std::byte{1} << bit;  // damage it
      EXPECT_NE(storage::crc32c(bytes), right);
      byte ^= std::byte{1} << bit;  // put it back
    }
  }
  EXPECT_EQ(storage::crc32c(bytes), right);
}

TEST(Crc32c, NoticesMissingAndExtraZeros) {
  const uint32_t right = storage::crc32c(std::vector<std::byte>(10));

  EXPECT_NE(storage::crc32c(std::vector<std::byte>(9)), right);
  EXPECT_NE(storage::crc32c(std::vector<std::byte>(11)), right);
}
