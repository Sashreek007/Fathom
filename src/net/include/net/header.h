// The start of every message Fathom sends over the network.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "common/result.h"

namespace fathom::net {

// What kind of message it is. These numbers go over the network, so they never change.
enum class MessageType : uint16_t {
  kShardSearch = 0x11,
  kShardResult = 0x12,
  kPing = 0x21,
  kPong = 0x22,
  kError = 0x7F,
};

constexpr size_t kHeaderSize = 24;
constexpr uint32_t kMostPayload = 16 * 1024 * 1024;  // 16 MiB

// TCP delivers a stream of bytes, and doesn't say where one message ends and the next
// begins. So every message starts with this, and it says how long the rest is.
// The fields go over the network in this order.
struct Header {
  std::array<char, 4> magic = {'F', 'T', 'H', '1'};  // says it's a Fathom message
  uint16_t version = 1;
  MessageType type = MessageType::kPing;
  uint64_t request_id = 0;    // a reply has the same one as its request
  uint32_t deadline_us = 0;   // how many microseconds the sender will still wait
  uint32_t payload_size = 0;  // how many bytes come after the header

  bool operator==(const Header&) const = default;
};
static_assert(sizeof(Header) == kHeaderSize);

std::array<std::byte, kHeaderSize> write_header(const Header& header);

// Returns an error if this isn't a Fathom message, if it's from another version, or if
// it says that more than kMostPayload is coming.
common::Result<Header> read_header(std::span<const std::byte, kHeaderSize> bytes);

}  // namespace fathom::net
