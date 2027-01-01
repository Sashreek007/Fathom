// Tests turning messages into bytes and back.
#include "net/codec.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace common = fathom::common;
namespace net = fathom::net;

// Nothing in these is a default, so a field that gets lost can't go unnoticed.
static const net::ShardSearch kSearch{.k = 5,
                                      .metric = common::Metric::kInnerProduct,
                                      .partitions = {3, 700},
                                      .query = {1.0F, -2.0F, 0.5F}};
static const net::ShardResult kResult{
    .status = net::Status::kPartial,
    .neighbors = {{.id = {258}, .distance = 0.5F}, {.id = {7}, .distance = 1.0F}}};
static const net::Pong kPong{.waiting = 3, .in_progress = 258};
static const net::ErrorReply kError{.status = net::Status::kUnavailable, .text = "no"};

static std::vector<std::byte> bytes_of(const std::vector<unsigned char>& numbers) {
  const auto bytes = std::as_bytes(std::span(numbers));
  return {bytes.begin(), bytes.end()};
}

// Everything after the header.
static std::vector<std::byte> payload_of(const net::Message& message) {
  auto bytes = net::write_message({}, message);
  bytes.erase(bytes.begin(), bytes.begin() + net::kHeaderSize);
  return bytes;
}

static common::Result<net::Message> read(net::MessageType type,
                                         std::span<const std::byte> payload) {
  const auto size = static_cast<uint32_t>(payload.size());
  return net::read_message({.type = type, .payload_size = size}, payload);
}

// Checks that the payload can't be cut short anywhere, and can't be longer either.
static void expect_only_this_size(const net::Message& message, net::MessageType type,
                                  const std::string& problem) {
  auto payload = payload_of(message);
  for (size_t size = 0; size < payload.size(); ++size) {
    EXPECT_EQ(read(type, std::span(payload).first(size)).error(), problem) << size;
  }
  payload.push_back(std::byte{0});
  EXPECT_EQ(read(type, payload).error(), problem);
}

// A float is 4 bytes too: 1 is 0x3F800000, -2 is 0xC0000000 and 0.5 is 0x3F000000.
TEST(Codec, PutsASearchInItsPlace) {
  const auto right = bytes_of({
      5,    0, 0,    0,     // k
      1,    0, 0,    0,     // metric
      2,    0, 0,    0,     // partition count
      3,    0, 0,    0,     // dimension
      3,    0, 0,    0,     // partitions
      0xBC, 2, 0,    0,     // 700
      0,    0, 0x80, 0x3F,  // query
      0,    0, 0,    0xC0,  //
      0,    0, 0,    0x3F,  //
  });
  EXPECT_EQ(payload_of(kSearch), right);
}

TEST(Codec, PutsAResultInItsPlace) {
  const auto right = bytes_of({
      4, 0, 0,    0,                 // status
      2, 0, 0,    0,                 // count
      2, 1, 0,    0,    0, 0, 0, 0,  // ids
      7, 0, 0,    0,    0, 0, 0, 0,  //
      0, 0, 0,    0x3F,              // distances
      0, 0, 0x80, 0x3F,              //
  });
  EXPECT_EQ(payload_of(kResult), right);
}

TEST(Codec, PutsTheSmallOnesInTheirPlace) {
  EXPECT_EQ(payload_of(net::Ping{}), bytes_of({}));
  EXPECT_EQ(payload_of(kPong), bytes_of({3, 0, 0, 0, 2, 1, 0, 0}));
  EXPECT_EQ(payload_of(kError), bytes_of({2, 0, 0, 0, 'n', 'o'}));
}

// Every kind of message goes out with its own number and comes back the same.
TEST(Codec, GivesBackEveryMessage) {
  const std::vector<std::pair<net::Message, uint16_t>> messages = {{kSearch, 0x11},
                                                                   {kResult, 0x12},
                                                                   {net::Ping{}, 0x21},
                                                                   {kPong, 0x22},
                                                                   {kError, 0x7F},
                                                                   {net::ShardSearch{}, 0x11},
                                                                   {net::ShardResult{}, 0x12},
                                                                   {net::ErrorReply{}, 0x7F}};
  for (const auto& [message, number] : messages) {
    const auto bytes = net::write_message({.request_id = 42, .deadline_us = 50'000}, message);

    const auto header = net::read_header(std::span(bytes).first<net::kHeaderSize>());
    ASSERT_TRUE(header.ok()) << header.error();
    EXPECT_EQ(static_cast<uint16_t>(header.value().type), number);
    EXPECT_EQ(header.value().request_id, 42);
    EXPECT_EQ(header.value().deadline_us, 50'000);
    EXPECT_EQ(header.value().payload_size, bytes.size() - net::kHeaderSize);

    const auto back = net::read_message(header.value(), std::span(bytes).subspan(net::kHeaderSize));
    ASSERT_TRUE(back.ok()) << back.error();
    EXPECT_EQ(back.value(), message);
  }
}

// Other programs rely on these numbers, so changing one has to fail here.
TEST(Codec, HasAFixedNumberForEveryStatus) {
  const std::vector<net::Status> statuses = {net::Status::kOk, net::Status::kDeadlineExceeded,
                                             net::Status::kUnavailable, net::Status::kBadRequest,
                                             net::Status::kPartial};
  for (size_t i = 0; i < statuses.size(); ++i) {
    EXPECT_EQ(payload_of(net::ShardResult{.status = statuses[i], .neighbors = {}})[0],
              std::byte(i));
  }
}

TEST(Codec, RefusesTheWrongSize) {
  expect_only_this_size(kSearch, net::MessageType::kShardSearch, "a search has the wrong size");
  expect_only_this_size(kResult, net::MessageType::kShardResult,
                        "a search result has the wrong size");
  expect_only_this_size(net::Ping{}, net::MessageType::kPing, "a ping has the wrong size");
  expect_only_this_size(kPong, net::MessageType::kPong, "a pong has the wrong size");
  EXPECT_EQ(read(net::MessageType::kError, bytes_of({2, 0, 0})).error(),
            "an error has the wrong size");
}

// 2^30 partitions of 4 bytes each are 2^32 bytes. In 32 bits that's 0, which would match
// a payload without any lists.
TEST(Codec, RefusesACountThatOverflows) {
  const auto payload = bytes_of({1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x40, 0, 0, 0, 0});
  EXPECT_EQ(read(net::MessageType::kShardSearch, payload).error(), "a search has the wrong size");
}

TEST(Codec, RefusesNumbersItDoesntKnow) {
  auto search = payload_of(kSearch);
  search[4] = std::byte{2};
  EXPECT_EQ(read(net::MessageType::kShardSearch, search).error(), "a search has an unknown metric");

  auto result = payload_of(kResult);
  result[0] = std::byte{5};
  EXPECT_EQ(read(net::MessageType::kShardResult, result).error(),
            "a search result has an unknown status");

  auto error = payload_of(kError);
  error[0] = std::byte{5};
  EXPECT_EQ(read(net::MessageType::kError, error).error(), "an error has an unknown status");
}

TEST(Codec, RefusesATypeItDoesntKnow) {
  auto bytes = net::write_message({}, net::Ping{});
  bytes[6] = std::byte{0x99};  // where the header has the type
  const auto header = net::read_header(std::span(bytes).first<net::kHeaderSize>());
  ASSERT_TRUE(header.ok()) << header.error();
  EXPECT_EQ(net::read_message(header.value(), {}).error(), "there's no message type 153");
}
