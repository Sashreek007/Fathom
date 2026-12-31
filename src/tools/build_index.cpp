// Builds a whole index from a set of vectors.
#include "tools/build_index.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <format>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "common/partition.h"
#include "core/ivf.h"
#include "core/kmeans.h"
#include "core/placement.h"

namespace fathom::tools {

common::Result<storage::Index> build_index(const common::Dataset& vectors,
                                           const common::BuildConfig& config) {
  assert(common::is_valid(config));
  const size_t sample_size = std::min<size_t>(config.sample, vectors.size());
  if (sample_size < config.partitions) {
    return common::Error{"can't make " + std::to_string(config.partitions) + " partitions from " +
                         std::to_string(sample_size) + " vectors"};
  }

  // K-means is slow, so it only looks at a sample.
  std::mt19937_64 random(config.seed);
  const auto sample = core::random_vectors(vectors, sample_size, random);
  auto centroids = core::kmeans(sample, config.partitions, random, config.rounds);
  auto partitions = core::make_partitions(vectors, centroids, config);

  std::vector<size_t> sizes;
  for (const common::Partition& partition : partitions) sizes.push_back(partition.ids.size());
  auto groups = core::group_partitions(centroids, sizes, config.shards, random);

  return storage::Index{std::move(centroids), std::move(partitions), std::move(groups),
                        core::place_groups(config.shards)};
}

std::string describe(const storage::Index& index, size_t vector_count) {
  size_t stored = 0;
  std::vector<size_t> group_sizes(index.shards.size(), 0);  // one group for each shard
  for (size_t i = 0; i < index.partitions.size(); ++i) {
    const size_t size = index.partitions[i].ids.size();
    stored += size;
    group_sizes[index.groups[i]] += size;
  }

  const size_t copies = stored - vector_count;
  const double percent = 100.0 * static_cast<double>(copies) / static_cast<double>(vector_count);
  std::string text = std::format("{} partitions, {} border copies ({:.1f}% more to store)\n",
                                 index.partitions.size(), copies, percent);
  for (size_t group = 0; group < group_sizes.size(); ++group) {
    text += std::format("group {}: {} vectors, on shards {} and {}\n", group, group_sizes[group],
                        index.shards[group][0], index.shards[group][1]);
  }
  return text;
}

}  // namespace fathom::tools
