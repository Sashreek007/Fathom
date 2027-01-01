// Turns messages into bytes and back. Uses pattern P16.
#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "common/result.h"
#include "net/header.h"
#include "net/message.h"

namespace fathom::net {

// Pattern P16 (Codec).
// This is the only place that knows how a message looks as bytes. It never touches a
// socket, so a test can check every byte.

// The header and then the message. Fills in the header's type and payload size, so the
// caller only sets the request id and the deadline.
std::vector<std::byte> write_message(Header header, const Message& message);

// The payload is everything after the header. Returns an error if its size doesn't fit
// what it says is in it, or if it has a type, a metric or a status we don't know.
common::Result<Message> read_message(const Header& header, std::span<const std::byte> payload);

}  // namespace fathom::net
