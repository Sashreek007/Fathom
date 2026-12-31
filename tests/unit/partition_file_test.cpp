// Tests for saving partitions as files.
#include "storage/partition_file.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "storage/crc32c.h"

namespace common = fathom::common;
namespace storage = fathom::storage;

// Everything in a file, as one string of bytes.
static std::string read_all(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

// The number that starts at this byte.
template <typename T>
static T number_at(const std::string& bytes, size_t start) {
  T number{};
  std::memcpy(&number, bytes.substr(start, sizeof(T)).data(), sizeof(T));
  return number;
}

TEST(WritePartition, PutsEverythingInItsPlace) {
  const std::string path = testing::TempDir() + "in_its_place.fpart";
  const common::Partition partition{{{5}, {70}}, common::Dataset({1, 2, 3, 4, 5, 6}, 3)};

  const auto error = storage::write_partition(path, 9, partition);

  ASSERT_FALSE(error.has_value());
  const std::string bytes = read_all(path);
  ASSERT_EQ(bytes.size(), 160);  // 64 + 16, rounded up to 128, then 24 and 8

  EXPECT_EQ(bytes.substr(0, 4), "FPRT");
  EXPECT_EQ(number_at<uint32_t>(bytes, 4), 1);   // version
  EXPECT_EQ(number_at<uint32_t>(bytes, 8), 9);   // which partition
  EXPECT_EQ(number_at<uint32_t>(bytes, 12), 3);  // dimension
  EXPECT_EQ(number_at<uint64_t>(bytes, 16), 2);  // how many vectors
  EXPECT_EQ(bytes.substr(24, 40), std::string(40, '\0'));

  EXPECT_EQ(number_at<uint64_t>(bytes, 64), 5);
  EXPECT_EQ(number_at<uint64_t>(bytes, 72), 70);
  EXPECT_EQ(bytes.substr(80, 48), std::string(48, '\0'));

  for (size_t i = 0; i < 6; ++i) {
    EXPECT_EQ(number_at<float>(bytes, 128 + i * 4), static_cast<float>(i + 1));
  }

  const auto before_footer = std::as_bytes(std::span(bytes).first(152));
  EXPECT_EQ(number_at<uint32_t>(bytes, 152), storage::crc32c(before_footer));
  EXPECT_EQ(bytes.substr(156, 4), "FEND");
}

TEST(WritePartition, LeavesNoGapWhenTheIdsFillTheirBlock) {
  const std::string path = testing::TempDir() + "no_gap.fpart";
  const std::vector<common::VectorId> ids(8);  // exactly 64 bytes
  const common::Partition partition{ids, common::Dataset({1, 2, 3, 4, 5, 6, 7, 8}, 1)};

  ASSERT_FALSE(storage::write_partition(path, 0, partition).has_value());

  const std::string bytes = read_all(path);
  ASSERT_EQ(bytes.size(), 64 + 64 + 32 + 8);
  EXPECT_EQ(number_at<float>(bytes, 128), 1);
}

TEST(WritePartition, WritesAnEmptyPartition) {
  const std::string path = testing::TempDir() + "empty.fpart";
  const common::Partition partition{{}, common::Dataset({}, 128)};

  ASSERT_FALSE(storage::write_partition(path, 3, partition).has_value());

  const std::string bytes = read_all(path);
  ASSERT_EQ(bytes.size(), 64 + 8);
  EXPECT_EQ(number_at<uint32_t>(bytes, 12), 128);
  EXPECT_EQ(number_at<uint64_t>(bytes, 16), 0);
}

TEST(WritePartition, SaysWhenItCantWrite) {
  const common::Partition partition{{{5}}, common::Dataset({1, 2, 3}, 3)};
  const common::Error no_error{"no error"};

  const auto no_folder = storage::write_partition("no_such_folder/0.fpart", 0, partition);
  EXPECT_EQ(no_folder.value_or(no_error).message, "can't create no_such_folder/0.fpart");

  // Linux has a pretend file that acts like a full disk.
  const auto full_disk = storage::write_partition("/dev/full", 0, partition);
  EXPECT_EQ(full_disk.value_or(no_error).message, "can't write all of /dev/full");
}

static const common::Partition kPartition{{{5}, {70}}, common::Dataset({1, 2, 3, 4, 5, 6}, 3)};

TEST(OpenPartition, GivesBackWhatWasWritten) {
  const std::string path = testing::TempDir() + "there_and_back.fpart";
  ASSERT_FALSE(storage::write_partition(path, 9, kPartition).has_value());

  const auto result = storage::open_partition(path, 9);

  ASSERT_TRUE(result.ok()) << result.error();
  const common::PartitionView& view = result.value().view;
  ASSERT_EQ(view.ids.size(), 2);
  EXPECT_EQ(view.ids[0], common::VectorId{5});
  EXPECT_EQ(view.ids[1], common::VectorId{70});
  ASSERT_EQ(view.dimension, 3);
  ASSERT_EQ(view.numbers.size(), 6);
  for (size_t i = 0; i < 2; ++i) {
    for (size_t j = 0; j < 3; ++j) EXPECT_EQ(view.get(i)[j], kPartition.vectors.get(i)[j]);
  }
}

TEST(OpenPartition, UsesTheFileWithoutCopyingIt) {
  const std::string path = testing::TempDir() + "in_place.fpart";
  ASSERT_FALSE(storage::write_partition(path, 9, kPartition).has_value());

  auto result = storage::open_partition(path, 9);
  ASSERT_TRUE(result.ok()) << result.error();
  std::vector<storage::MappedPartition> partitions;
  partitions.push_back(std::move(result).value());

  // Still true after a move, because the file stays where it is in memory.
  const storage::MappedPartition& partition = partitions[0];
  const std::byte* start = partition.file.bytes().data();
  EXPECT_EQ(std::as_bytes(partition.view.ids).data(), start + 64);
  EXPECT_EQ(std::as_bytes(partition.view.numbers).data(), start + 128);
  EXPECT_EQ(partition.view.get(1)[2], 6);
}

TEST(OpenPartition, GivesBackAnEmptyPartition) {
  const std::string path = testing::TempDir() + "empty_and_back.fpart";
  const common::Partition empty{{}, common::Dataset({}, 128)};
  ASSERT_FALSE(storage::write_partition(path, 3, empty).has_value());

  const auto result = storage::open_partition(path, 3);

  ASSERT_TRUE(result.ok()) << result.error();
  EXPECT_TRUE(result.value().view.ids.empty());
  EXPECT_TRUE(result.value().view.numbers.empty());
  EXPECT_EQ(result.value().view.dimension, 128);
}

TEST(OpenPartition, RefusesAFileWithAnyChangedByte) {
  const std::string path = testing::TempDir() + "changed.fpart";
  ASSERT_FALSE(storage::write_partition(path, 9, kPartition).has_value());
  const std::string right = read_all(path);

  for (size_t i = 0; i < right.size(); ++i) {
    std::string changed = right;
    changed[i] = static_cast<char>(changed[i] + 1);
    std::ofstream(path, std::ios::binary) << changed;
    EXPECT_FALSE(storage::open_partition(path, 9).ok()) << "changed byte " << i;
  }

  std::string changed = right;
  changed[130] = 9;  // inside the first vector
  std::ofstream(path, std::ios::binary) << changed;
  EXPECT_EQ(storage::open_partition(path, 9).error(), path + " is damaged");
}

TEST(OpenPartition, RefusesAFileThatIsCutShort) {
  const std::string path = testing::TempDir() + "short.fpart";
  ASSERT_FALSE(storage::write_partition(path, 9, kPartition).has_value());

  for (size_t size = std::filesystem::file_size(path); size-- > 0;) {
    std::filesystem::resize_file(path, size);
    EXPECT_EQ(storage::open_partition(path, 9).error(), path + " is cut short");
  }
}

TEST(OpenPartition, RefusesTheWrongFile) {
  const std::string path = testing::TempDir() + "wrong.fpart";
  EXPECT_EQ(storage::open_partition("no_such_file.fpart", 9).error(),
            "can't open no_such_file.fpart: No such file or directory");

  ASSERT_FALSE(storage::write_partition(path, 9, kPartition).has_value());
  EXPECT_EQ(storage::open_partition(path, 8).error(), path + " holds another partition");

  std::string newer = read_all(path);
  newer[4] = 2;  // the version
  std::ofstream(path, std::ios::binary) << newer;
  EXPECT_EQ(storage::open_partition(path, 9).error(), path + " has an unknown version");

  std::ofstream(path, std::ios::binary) << std::string(200, 'x');
  EXPECT_EQ(storage::open_partition(path, 9).error(), path + " isn't a partition file");
}
