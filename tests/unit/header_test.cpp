// Tests the first 24 bytes of a message.
#include "net/header.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string>

namespace net = fathom::net;

using HeaderBytes = std::array<std::byte, net::kHeaderSize>;

// Every byte is different, so a field in the wrong place can't go unnoticed.
static net::Header some_header() {
  return {.type = net::MessageType::kShardSearch,
          .request_id = 0x0807060504030201,
          .deadline_us = 0x0C0B0A09,
          .payload_size = 0x00131415};
}

TEST(Header, PutsEveryFieldInItsPlace) {
  const std::array<unsigned char, net::kHeaderSize> right = {
      'F',  'T',  'H',  '1',               // magic
      1,    0,                             // version
      0x11, 0,                             // type
      1,    2,    3,    4,    5, 6, 7, 8,  // request_id
      9,    0x0A, 0x0B, 0x0C,              // deadline_us
      0x15, 0x14, 0x13, 0x00,              // payload_size
  };
  const HeaderBytes bytes = net::write_header(some_header());
  EXPECT_TRUE(std::ranges::equal(bytes, std::as_bytes(std::span(right))));
}

TEST(Header, ComesBackTheSame) {
  const auto header = net::read_header(net::write_header(some_header()));
  ASSERT_TRUE(header.ok()) << header.error();
  EXPECT_EQ(header.value(), some_header());
}

TEST(Header, RefusesAnotherProgram) {
  const std::string web_page = "GET /index.html HTTP/1.1\r\n";  // what a browser sends
  HeaderBytes bytes{};
  std::ranges::copy(std::as_bytes(std::span(web_page)).first<net::kHeaderSize>(), bytes.begin());
  EXPECT_EQ(net::read_header(bytes).error(), "this isn't a Fathom message");
}

TEST(Header, RefusesAnotherVersion) {
  net::Header header = some_header();
  header.version = 2;
  EXPECT_EQ(net::read_header(net::write_header(header)).error(),
            "this message uses version 2 of the protocol, but we use 1");
}

TEST(Header, RefusesAPayloadThatIsTooBig) {
  net::Header header = some_header();
  header.payload_size = net::kMostPayload;
  EXPECT_TRUE(net::read_header(net::write_header(header)).ok());

  header.payload_size = net::kMostPayload + 1;
  EXPECT_EQ(net::read_header(net::write_header(header)).error(),
            "a message can't have 16777217 bytes after its header. The most is 16777216");
}
