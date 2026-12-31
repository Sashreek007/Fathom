// Tests for the class that closes a file when we're done with it.
#include "common/unique_fd.h"

#include <fcntl.h>
#include <gtest/gtest.h>

#include <type_traits>
#include <utility>
#include <vector>

using fathom::common::UniqueFd;

// Opens a file that's always there, and returns its number.
static int open_something() { return ::open("/dev/null", O_RDONLY); }

// Asking Linux about a number that isn't open gives -1.
static bool is_open(int fd) { return ::fcntl(fd, F_GETFD) != -1; }

// Copying one is a compile error.
static_assert(!std::is_copy_constructible_v<UniqueFd>);
static_assert(!std::is_copy_assignable_v<UniqueFd>);

TEST(UniqueFd, ClosesTheFileWhenItGoesAway) {
  const int number = open_something();
  {
    const UniqueFd file(number);
    EXPECT_EQ(file.get(), number);
    EXPECT_TRUE(is_open(number));
  }
  EXPECT_FALSE(is_open(number));
}

TEST(UniqueFd, MovingHandsTheFileOver) {
  const int number = open_something();
  std::vector<UniqueFd> files;
  {
    UniqueFd file(number);
    files.push_back(std::move(file));
  }
  EXPECT_TRUE(is_open(number));  // the old object is gone, but didn't close it
  EXPECT_EQ(files[0].get(), number);

  files.clear();
  EXPECT_FALSE(is_open(number));
}

TEST(UniqueFd, AssigningHandsTheFileOver) {
  const int number = open_something();
  UniqueFd second(-1);
  {
    UniqueFd first(number);
    second = std::move(first);
  }
  EXPECT_TRUE(is_open(number));
  EXPECT_EQ(second.get(), number);
}

TEST(UniqueFd, ClosesItsOldFileWhenItGetsANewOne) {
  const int old_number = open_something();
  const int new_number = open_something();
  UniqueFd file(old_number);

  file = UniqueFd(new_number);

  EXPECT_FALSE(is_open(old_number));
  EXPECT_TRUE(is_open(new_number));
  EXPECT_EQ(file.get(), new_number);
}

TEST(UniqueFd, MovingToItselfKeepsTheFile) {
  const int number = open_something();
  UniqueFd file(number);
  UniqueFd& same = file;

  file = std::move(same);

  EXPECT_TRUE(is_open(number));
}
