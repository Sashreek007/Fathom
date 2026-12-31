// Tests for saving a whole index in one folder.
#include "storage/index_folder.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "storage/fvecs.h"
#include "storage/partition_file.h"

namespace common = fathom::common;
namespace storage = fathom::storage;

// A folder that isn't there yet, even if an earlier run left one behind.
static std::string new_folder(const std::string& name) {
  const std::string folder = testing::TempDir() + name;
  std::filesystem::remove_all(folder);
  return folder;
}

static std::string read_all(const std::string& path) {
  std::ifstream file(path);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

// Four partitions in three groups. Partition 2 is empty.
static storage::Index small_index() {
  return {.centroids = common::Dataset({0, 1, 10, 11, 20, 21, 30, 31}, 2),
          .partitions = {{{{5}, {8}}, common::Dataset({0, 0, 0, 2}, 2)},
                         {{{6}}, common::Dataset({10, 12}, 2)},
                         {{}, common::Dataset({}, 2)},
                         {{{7}}, common::Dataset({30, 30}, 2)}},
          .groups = {1, 0, 2, 1},
          .shards = {{{0, 1}, {1, 2}, {2, 0}}}};
}

TEST(WriteIndex, SavesThePartitionsAndCentroids) {
  const std::string folder = new_folder("whole_index");
  const storage::Index index = small_index();

  const auto error = storage::write_index(folder, index);

  ASSERT_FALSE(error.has_value());
  for (uint32_t i = 0; i < 4; ++i) {
    const auto partition = storage::open_partition(folder + "/" + std::to_string(i) + ".fpart", i);
    ASSERT_TRUE(partition.ok()) << partition.error();
    EXPECT_TRUE(std::ranges::equal(partition.value().view.ids, index.partitions[i].ids));
  }

  const auto centroids = storage::read_fvecs(folder + "/centroids.fvecs");
  ASSERT_TRUE(centroids.ok()) << centroids.error();
  ASSERT_EQ(centroids.value().size(), 4);
  ASSERT_EQ(centroids.value().dimension(), 2);
  for (size_t i = 0; i < 4; ++i) {
    EXPECT_EQ(centroids.value().get(i)[0], index.centroids.get(i)[0]);
    EXPECT_EQ(centroids.value().get(i)[1], index.centroids.get(i)[1]);
  }
}

TEST(WriteIndex, SaysWhereEverythingIs) {
  const std::string folder = new_folder("placement");

  ASSERT_FALSE(storage::write_index(folder, small_index()).has_value());

  EXPECT_EQ(read_all(folder + "/placement.json"), R"({
  "dim": 2,
  "partitions": 4,
  "centroids": "centroids.fvecs",
  "shards": [
    {"id": 0, "addr": "127.0.0.1:7001", "groups": [0, 2]},
    {"id": 1, "addr": "127.0.0.1:7002", "groups": [1, 0]},
    {"id": 2, "addr": "127.0.0.1:7003", "groups": [2, 1]}
  ],
  "groups": {
    "0": [1],
    "1": [0, 3],
    "2": [2]
  }
}
)");
}

TEST(WriteIndex, LeavesAnOldIndexAlone) {
  const std::string folder = new_folder("old_index");
  ASSERT_FALSE(storage::write_index(folder, small_index()).has_value());
  storage::Index other = small_index();
  other.partitions[0].ids[0] = common::VectorId{99};

  const common::Error no_error{"no error"};
  EXPECT_EQ(storage::write_index(folder, other).value_or(no_error).message,
            folder + " already holds an index");

  const auto partition = storage::open_partition(folder + "/0.fpart", 0);
  ASSERT_TRUE(partition.ok()) << partition.error();
  EXPECT_EQ(partition.value().view.ids[0], common::VectorId{5});
}

TEST(WriteIndex, LeavesNoPlacementWhenAFileFails) {
  const std::string folder = new_folder("half_index");
  const std::string in_the_way = folder + "/3.fpart";
  std::filesystem::create_directories(in_the_way);  // a folder where a file should go

  const common::Error no_error{"no error"};
  EXPECT_EQ(storage::write_index(folder, small_index()).value_or(no_error).message,
            "can't create " + in_the_way);
  EXPECT_FALSE(std::filesystem::exists(folder + "/placement.json"));

  std::filesystem::remove(in_the_way);
  EXPECT_FALSE(storage::write_index(folder, small_index()).has_value());  // now it works
}

TEST(WriteIndex, SaysWhenItCantMakeTheFolder) {
  const std::string file = new_folder("not_a_folder");
  std::ofstream(file) << "just a file";

  const common::Error no_error{"no error"};
  EXPECT_EQ(storage::write_index(file + "/index", small_index()).value_or(no_error).message,
            "can't create " + file + "/index");
}
