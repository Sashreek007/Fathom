// The index that lets a search skip most of the vectors. Uses pattern P5.
#include "core/ivf.h"

#include <cassert>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

#include "core/brute_force.h"

namespace fathom::core {

std::vector<common::Partition> make_partitions(const common::Dataset& vectors,
                                               const common::Dataset& centroids,
                                               const common::BuildConfig& config) {
  // Distances are squared, so how much further a centroid may be is squared too.
  const float times_further = (1 + config.epsilon) * (1 + config.epsilon);

  assert(vectors.dimension() == centroids.dimension());
  std::vector<std::vector<common::VectorId>> ids(centroids.size());
  std::vector<std::vector<float>> numbers(centroids.size());
  for (size_t i = 0; i < vectors.size(); ++i) {
    const std::span<const float> vector = vectors.get(i);
    const auto closest = brute_force_search(Metric::kL2, centroids, vector, config.border_copies);
    for (const Neighbor& centroid : closest) {
      if (centroid.distance > closest[0].distance * times_further) break;
      const size_t partition = centroid.id.value;  // centroid i has partition i
      ids[partition].push_back(common::VectorId{i});
      numbers[partition].insert(numbers[partition].end(), vector.begin(), vector.end());
    }
  }

  std::vector<common::Partition> partitions;
  partitions.reserve(centroids.size());
  for (size_t i = 0; i < centroids.size(); ++i) {
    common::Dataset in_partition(std::move(numbers[i]), vectors.dimension());
    partitions.push_back(common::Partition{std::move(ids[i]), std::move(in_partition)});
  }
  return partitions;
}

// Pattern P5 (Compile-time strategy). One copy for each metric, like brute force.
template <Metric metric>
static std::vector<Neighbor> search(const common::Dataset& centroids,
                                    const std::vector<common::Partition>& partitions,
                                    std::span<const float> query, IvfSettings settings) {
  TopK closest(settings.k);
  const auto to_open = brute_force_search(metric, centroids, query, settings.nprobe);
  for (const Neighbor& centroid : to_open) {
    const common::Partition& partition =
        partitions[centroid.id.value];  // centroid i has partition i
    for (size_t i = 0; i < partition.ids.size(); ++i) {
      closest.add(partition.ids[i], distance<metric>(query, partition.vectors.get(i)));
    }
  }
  return closest.sorted();
}

std::vector<Neighbor> ivf_search(Metric metric, const common::Dataset& centroids,
                                 const std::vector<common::Partition>& partitions,
                                 std::span<const float> query, IvfSettings settings) {
  assert(centroids.size() == partitions.size());
  if (metric == Metric::kInnerProduct) {
    return search<Metric::kInnerProduct>(centroids, partitions, query, settings);
  }
  return search<Metric::kL2>(centroids, partitions, query, settings);
}

}  // namespace fathom::core
