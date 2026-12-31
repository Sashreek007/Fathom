// Tests for reading a file as if it were already in memory.
#include "storage/mapped_file.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

using fathom::storage::MappedFile;

// Makes a file that says "some text", and returns its path.
static std::string make_file(const std::string& name) {
  const std::string path = testing::TempDir() + name;
  std::ofstream(path, std::ios::binary) << "some text";
  return path;
}

static std::string as_text(const MappedFile& file) {
  return {reinterpret_cast<const char*>(file.bytes().data()), file.bytes().size()};
}

// Linux lists everything this program has mapped in a file of its own.
static bool is_mapped(const std::string& path) {
  std::ifstream list("/proc/self/maps");
  const std::string text{std::istreambuf_iterator<char>(list), std::istreambuf_iterator<char>()};
  return text.find(path) != std::string::npos;
}

// How many files this program has open.
static auto open_files() {
  const std::filesystem::directory_iterator files("/proc/self/fd");
  return std::distance(begin(files), end(files));
}

TEST(MappedFile, ReadsAFile) {
  const std::string path = make_file("mapped");

  const auto file = MappedFile::open(path);

  ASSERT_TRUE(file.ok()) << file.error();
  EXPECT_EQ(as_text(file.value()), "some text");
}

TEST(MappedFile, ReadsAnEmptyFile) {
  const std::string path = make_file("mapped_empty");
  std::filesystem::resize_file(path, 0);

  const auto file = MappedFile::open(path);

  ASSERT_TRUE(file.ok()) << file.error();
  EXPECT_TRUE(file.value().bytes().empty());
}

TEST(MappedFile, UnmapsTheFileWhenItGoesAway) {
  const std::string path = make_file("mapped_for_a_while");
  {
    const auto file = MappedFile::open(path);
    EXPECT_TRUE(is_mapped(path));
  }
  EXPECT_FALSE(is_mapped(path));
}

TEST(MappedFile, MovingHandsTheMappingOver) {
  const std::string path = make_file("mapped_and_moved");
  std::vector<MappedFile> files;
  {
    auto file = MappedFile::open(path);
    ASSERT_TRUE(file.ok()) << file.error();
    const std::byte* address = file.value().bytes().data();
    files.push_back(std::move(file).value());
    EXPECT_EQ(files[0].bytes().data(), address);  // moved, not copied
  }
  EXPECT_EQ(as_text(files[0]), "some text");  // the old object is gone, but it's still mapped

  files.clear();
  EXPECT_FALSE(is_mapped(path));
}

TEST(MappedFile, KeepsNoFileOpen) {
  const std::string path = make_file("mapped_then_closed");
  const auto before = open_files();

  const auto file = MappedFile::open(path);

  ASSERT_TRUE(file.ok()) << file.error();
  EXPECT_EQ(open_files(), before);
}

TEST(MappedFile, SaysWhyItFailed) {
  EXPECT_EQ(MappedFile::open("no_such_file").error(),
            "can't open no_such_file: No such file or directory");

  EXPECT_EQ(MappedFile::open("/proc").error(), "/proc isn't a file");  // it's a folder

  // Linux makes this one up when you read it, so there's nothing to map.
  const std::string made_up = "/sys/devices/system/cpu/online";
  EXPECT_EQ(MappedFile::open(made_up).error(), "can't map " + made_up + ": No such device");
}
