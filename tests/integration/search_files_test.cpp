// Tests that searching an index in files gives the same answers as searching it in memory.
#include <gtest/gtest.h>

#include <filesystem>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "core/ivf.h"
#include "core/kmeans.h"
#include "core/placement.h"
#include "storage/fvecs.h"
#include "storage/index_folder.h"
#include "storage/partition_file.h"

namespace common = fathom::common;
namespace core = fathom::core;
namespace storage = fathom::storage;

// Random vectors, split into partitions with border copies and shared by two shards.
static storage::Index build_index(const common::Dataset& vectors, std::mt19937_64& random) {
  auto centroids = core::kmeans(vectors, 20, random, 5);
  auto partitions = core::make_partitions(vectors, centroids, {});
  std::vector<size_t> sizes;
  for (const common::Partition& partition : partitions) sizes.push_back(partition.ids.size());
  auto groups = core::group_partitions(centroids, sizes, 2, random);
  return {std::move(centroids), std::move(partitions), std::move(groups), core::place_groups(2)};
}

TEST(SearchFiles, GivesTheSameAnswersAsMemory) {
  std::mt19937_64 random(1);
  std::uniform_real_distribution<float> any_number(0, 1);
  std::vector<float> numbers(32'000);
  for (float& number : numbers) number = any_number(random);
  const common::Dataset vectors(numbers, 16);
  const storage::Index index = build_index(vectors, random);

  const std::string folder = testing::TempDir() + "searched_index";
  std::filesystem::remove_all(folder);  // an earlier run may have left one
  ASSERT_FALSE(storage::write_index(folder, index).has_value());

  const auto centroids = storage::read_fvecs(folder + "/centroids.fvecs");
  ASSERT_TRUE(centroids.ok()) << centroids.error();
  std::vector<storage::MappedPartition> files;
  std::vector<common::PartitionView> in_files;
  for (uint32_t i = 0; i < centroids.value().size(); ++i) {
    auto file = storage::open_partition(folder + "/" + std::to_string(i) + ".fpart", i);
    ASSERT_TRUE(file.ok()) << file.error();
    files.push_back(std::move(file).value());
    in_files.push_back(files.back().view);
  }

  const auto in_memory = common::views_of(index.partitions);
  for (const core::Metric metric : {core::Metric::kL2, core::Metric::kInnerProduct}) {
    for (size_t i = 0; i < 100; ++i) {
      const auto query = vectors.get(i);
      const core::IvfSettings settings{.k = 10, .nprobe = 1 + i % 20};
      const auto right = core::ivf_search(metric, index.centroids, in_memory, query, settings);
      const auto found = core::ivf_search(metric, centroids.value(), in_files, query, settings);
      ASSERT_EQ(found.size(), right.size());
      for (size_t j = 0; j < right.size(); ++j) {
        EXPECT_EQ(found[j].id, right[j].id);
        EXPECT_EQ(found[j].distance, right[j].distance);
      }
    }
  }
}
