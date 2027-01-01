// Turns messages into bytes and back.
#include "net/codec.h"

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <string>
#include <variant>

#include "common/ids.h"

namespace fathom::net {

// Numbers go over the network exactly as they are in memory, as in header.cpp.
static_assert(std::endian::native == std::endian::little);

// How each payload starts. The lists come right after it, in the order of the counts.
struct SearchStart {
  uint32_t k;
  common::Metric metric;
  uint32_t partition_count;
  uint32_t dimension;
};
static_assert(sizeof(SearchStart) == 16);

struct ResultStart {
  Status status;
  uint32_t count;
};
static_assert(sizeof(ResultStart) == 8);

static_assert(sizeof(Pong) == 8);  // this one is always the same size

// Adds bytes to the end of the payload.
static void append(std::vector<std::byte>& payload, std::span<const std::byte> bytes) {
  payload.insert(payload.end(), bytes.begin(), bytes.end());
}

// Takes a list of numbers off the front of the payload. They have to be there.
template <typename T>
static std::vector<T> take(std::span<const std::byte>& payload, size_t count) {
  std::vector<T> numbers(count);
  const auto bytes = std::as_writable_bytes(std::span(numbers));
  assert(payload.size() >= bytes.size());
  std::ranges::copy(payload.first(bytes.size()), bytes.begin());
  payload = payload.subspan(bytes.size());
  return numbers;
}

static std::vector<std::byte> write_payload(const ShardSearch& search) {
  const SearchStart start{.k = search.k,
                          .metric = search.metric,
                          .partition_count = static_cast<uint32_t>(search.partitions.size()),
                          .dimension = static_cast<uint32_t>(search.query.size())};
  std::vector<std::byte> payload;
  append(payload, std::as_bytes(std::span(&start, 1)));
  append(payload, std::as_bytes(std::span(search.partitions)));
  append(payload, std::as_bytes(std::span(search.query)));
  return payload;
}

static std::vector<std::byte> write_payload(const ShardResult& result) {
  const ResultStart start{.status = result.status,
                          .count = static_cast<uint32_t>(result.neighbors.size())};
  std::vector<common::VectorId> ids;
  std::vector<float> distances;
  for (const common::Neighbor& neighbor : result.neighbors) {
    ids.push_back(neighbor.id);
    distances.push_back(neighbor.distance);
  }
  std::vector<std::byte> payload;
  append(payload, std::as_bytes(std::span(&start, 1)));
  append(payload, std::as_bytes(std::span(ids)));
  append(payload, std::as_bytes(std::span(distances)));
  return payload;
}

static std::vector<std::byte> write_payload(const Ping& /*ping*/) { return {}; }

static std::vector<std::byte> write_payload(const Pong& pong) {
  std::vector<std::byte> payload;
  append(payload, std::as_bytes(std::span(&pong, 1)));
  return payload;
}

static std::vector<std::byte> write_payload(const ErrorReply& error) {
  std::vector<std::byte> payload;
  append(payload, std::as_bytes(std::span(&error.status, 1)));
  append(payload, std::as_bytes(std::span(error.text)));
  return payload;
}

static common::Result<Message> read_shard_search(std::span<const std::byte> payload) {
  const common::Error wrong_size{"a search has the wrong size"};
  if (payload.size() < sizeof(SearchStart)) return wrong_size;
  const SearchStart start = take<SearchStart>(payload, 1)[0];

  // Check the counts before believing them. A damaged one could ask for 16 GB.
  const uint64_t list_bytes = start.partition_count * uint64_t{sizeof(uint32_t)} +
                              start.dimension * uint64_t{sizeof(float)};
  if (payload.size() != list_bytes) return wrong_size;
  if (start.metric > common::Metric::kInnerProduct) {
    return common::Error{"a search has an unknown metric"};
  }

  ShardSearch search{.k = start.k, .metric = start.metric, .partitions = {}, .query = {}};
  search.partitions = take<uint32_t>(payload, start.partition_count);
  search.query = take<float>(payload, start.dimension);
  return Message{search};
}

static common::Result<Message> read_shard_result(std::span<const std::byte> payload) {
  const common::Error wrong_size{"a search result has the wrong size"};
  if (payload.size() < sizeof(ResultStart)) return wrong_size;
  const ResultStart start = take<ResultStart>(payload, 1)[0];

  const uint64_t neighbor_bytes = sizeof(common::VectorId) + sizeof(float);
  if (payload.size() != start.count * neighbor_bytes) return wrong_size;
  if (start.status > Status::kPartial) {
    return common::Error{"a search result has an unknown status"};
  }

  const auto ids = take<common::VectorId>(payload, start.count);
  const auto distances = take<float>(payload, start.count);
  ShardResult result{.status = start.status, .neighbors = {}};
  for (size_t i = 0; i < ids.size(); ++i) {
    result.neighbors.push_back({.id = ids[i], .distance = distances[i]});
  }
  return Message{result};
}

static common::Result<Message> read_ping(std::span<const std::byte> payload) {
  if (!payload.empty()) return common::Error{"a ping has the wrong size"};
  return Message{Ping{}};
}

static common::Result<Message> read_pong(std::span<const std::byte> payload) {
  if (payload.size() != sizeof(Pong)) return common::Error{"a pong has the wrong size"};
  return Message{take<Pong>(payload, 1)[0]};
}

static common::Result<Message> read_error(std::span<const std::byte> payload) {
  if (payload.size() < sizeof(Status)) return common::Error{"an error has the wrong size"};
  const Status status = take<Status>(payload, 1)[0];
  if (status > Status::kPartial) return common::Error{"an error has an unknown status"};

  const auto letters = take<char>(payload, payload.size());  // everything that's left
  return Message{ErrorReply{.status = status, .text = {letters.begin(), letters.end()}}};
}

std::vector<std::byte> write_message(Header header, const Message& message) {
  // std::visit looks at which kind the message is, and runs this with that kind.
  const auto payload = std::visit(
      [&header](const auto& kind) {
        header.type = kind.kType;
        return write_payload(kind);
      },
      message);
  assert(payload.size() <= kMostPayload);
  header.payload_size = static_cast<uint32_t>(payload.size());

  std::vector<std::byte> bytes;
  append(bytes, write_header(header));
  append(bytes, payload);
  return bytes;
}

common::Result<Message> read_message(const Header& header, std::span<const std::byte> payload) {
  assert(payload.size() == header.payload_size);
  switch (header.type) {
    case MessageType::kShardSearch:
      return read_shard_search(payload);
    case MessageType::kShardResult:
      return read_shard_result(payload);
    case MessageType::kPing:
      return read_ping(payload);
    case MessageType::kPong:
      return read_pong(payload);
    case MessageType::kError:
      return read_error(payload);
  }
  // The number came over the network, so it can be one that isn't in the list.
  const auto number = static_cast<uint16_t>(header.type);
  return common::Error{"there's no message type " + std::to_string(number)};
}

}  // namespace fathom::net
