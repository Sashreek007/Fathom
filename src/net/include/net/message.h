// The messages a shard gets and sends. Uses pattern P15.
#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "common/metric.h"
#include "common/neighbor.h"
#include "net/header.h"

namespace fathom::net {

// How a request went. These numbers go over the network, so they never change.
enum class Status : uint32_t {
  kOk = 0,
  kDeadlineExceeded = 1,  // it took too long, so nobody is waiting any more
  kUnavailable = 2,       // the shard is too busy
  kBadRequest = 3,        // the request makes no sense
  kPartial = 4,           // some shards didn't answer, so this isn't everything
};

// Asks a shard for the k vectors closest to the query, in these partitions.
struct ShardSearch {
  static constexpr MessageType kType = MessageType::kShardSearch;
  uint32_t k = 10;
  common::Metric metric = common::Metric::kL2;
  std::vector<uint32_t> partitions;
  std::vector<float> query;

  bool operator==(const ShardSearch&) const = default;
};

// The shard's answer. It only has neighbors if the status is kOk.
struct ShardResult {
  static constexpr MessageType kType = MessageType::kShardResult;
  Status status = Status::kOk;
  std::vector<common::Neighbor> neighbors;  // closest first

  bool operator==(const ShardResult&) const = default;
};

// Asks a shard if it's there.
struct Ping {
  static constexpr MessageType kType = MessageType::kPing;

  bool operator==(const Ping&) const = default;
};

// It's there, and this is how busy it is.
struct Pong {
  static constexpr MessageType kType = MessageType::kPong;
  uint32_t waiting = 0;      // requests in the queue
  uint32_t in_progress = 0;  // requests it's working on

  bool operator==(const Pong&) const = default;
};

// The answer to a message that makes no sense.
struct ErrorReply {
  static constexpr MessageType kType = MessageType::kError;
  Status status = Status::kBadRequest;
  std::string text;  // what's wrong, for a person to read

  bool operator==(const ErrorReply&) const = default;
};

// Pattern P15 (Tagged union with visit).
// Any one of these messages. Code that handles a Message has to handle every kind. If
// you add one and forget it somewhere, that place won't compile.
using Message = std::variant<ShardSearch, ShardResult, Ping, Pong, ErrorReply>;

}  // namespace fathom::net
