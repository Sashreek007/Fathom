// What a function returns when it might fail. Uses pattern P4.
#pragma once

#include <cassert>
#include <optional>
#include <string>
#include <utility>

namespace fathom::common {

// Why something failed, in words.
struct Error {
  std::string message;
};

// Pattern P4 (Result type).
// Holds a value, or the error that explains why there isn't one. Ignoring a
// returned Result is a compile error.
template <typename T>
class [[nodiscard]] Result {
 public:
  Result(T value) : value_(std::move(value)) {}
  Result(Error error) : error_(std::move(error)) {}

  bool ok() const { return value_.has_value(); }

  // Only ask for the value when ok() is true.
  const T& value() const& {
    assert(value_.has_value());
    return *value_;
  }

  // Moves the value out, for things that can't be copied: std::move(result).value().
  T value() && {
    assert(value_.has_value());
    return *std::move(value_);
  }

  // Empty when ok() is true.
  const std::string& error() const { return error_.message; }

 private:
  std::optional<T> value_;
  Error error_;
};

}  // namespace fathom::common
