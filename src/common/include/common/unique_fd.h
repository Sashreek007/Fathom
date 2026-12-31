// Closes a file or socket when we're done with it. Uses pattern P1.
#pragma once

#include <unistd.h>

#include <utility>

namespace fathom::common {

// Pattern P1 (RAII and move-only ownership).
// Linux gives every open file and socket a number, called a file descriptor. This
// owns one, and closes it when the object goes away, however a function ends.
//
// It can't be copied, because then two objects would close the same one. Moving it
// hands it over, and leaves the old object with nothing to close.
class UniqueFd {
 public:
  // Takes what open() returned. A negative number means it failed, so there's nothing
  // to close.
  explicit UniqueFd(int fd) : fd_(fd) {}
  ~UniqueFd() { reset(); }

  UniqueFd(const UniqueFd&) = delete;
  UniqueFd& operator=(const UniqueFd&) = delete;

  UniqueFd(UniqueFd&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
  UniqueFd& operator=(UniqueFd&& other) noexcept {
    if (this != &other) {
      reset();  // close the one it had
      fd_ = std::exchange(other.fd_, -1);
    }
    return *this;
  }

  // The number to pass to Linux. Don't close it yourself.
  int get() const { return fd_; }

 private:
  void reset() {
    if (fd_ >= 0) ::close(fd_);
    fd_ = -1;
  }

  int fd_;
};

}  // namespace fathom::common
