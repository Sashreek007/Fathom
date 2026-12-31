// Prints how often IVF search is right on SIFT1M, and how long it takes, for
// different nprobe values. Build it in Release mode, as the README shows, or the
// times mean nothing.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <random>
#include <span>
#include <string>
#include <vector>

#include "common/build_config.h"
#include "common/dataset.h"
#include "common/ids.h"
#include "core/brute_force.h"
#include "core/distance.h"
#include "core/ivf.h"
#include "core/kmeans.h"
#include "core/recall.h"
#include "storage/fvecs.h"

namespace common = fathom::common;
namespace core = fathom::core;
namespace storage = fathom::storage;

struct Sift1M {
  common::Dataset base;
  common::Dataset queries;
  std::vector<std::vector<common::VectorId>> answers;
};

using Search = std::function<std::vector<core::Neighbor>(std::span<const float> query)>;

// Runs the first `query_count` queries one at a time, and prints a row of the table.
static void print_row(const std::string& name, const Sift1M& sift, size_t query_count,
                      const Search& search) {
  const size_t k = 10;
  double total_recall = 0;
  std::vector<double> times;
  for (size_t i = 0; i < query_count; ++i) {
    const std::span<const float> query = sift.queries.get(i);
    const auto start = std::chrono::steady_clock::now();
    const auto found = search(query);
    const std::chrono::duration<double, std::milli> time = std::chrono::steady_clock::now() - start;
    times.push_back(time.count());

    const std::span<const float> tenth = sift.base.get(sift.answers[i][k - 1].value);
    total_recall += core::recall(k, found, core::distance<core::Metric::kL2>(query, tenth));
  }

  std::ranges::sort(times);
  const double middle_time = times[query_count / 2];
  const double recall = total_recall / static_cast<double>(query_count);
  std::printf("%-12s %9.4f %8.2f ms\n", name.c_str(), recall, middle_time);
}

int main() {
  const std::string folder = SIFT1M_FOLDER;  // set in tests/CMakeLists.txt
  const auto base = storage::read_fvecs(folder + "/sift_base.fvecs");
  const auto queries = storage::read_fvecs(folder + "/sift_query.fvecs");
  const auto answers = storage::read_ivecs(folder + "/sift_groundtruth.ivecs");
  if (!base.ok() || !queries.ok() || !answers.ok()) {
    std::puts("Couldn't load SIFT1M. See the README.");
    return 1;
  }
  const Sift1M sift{base.value(), queries.value(), answers.value()};

  std::puts("Making the partitions. This takes about a minute.");
  const common::BuildConfig config;
  std::mt19937_64 random(config.seed);
  const auto sample = core::random_vectors(sift.base, 100'000, random);
  const auto centroids = core::kmeans(sample, config.partitions, random, 20);
  const auto partitions = core::make_partitions(sift.base, centroids);

  std::printf("%-12s %9s %11s\n", "nprobe", "recall@10", "time");
  for (const size_t nprobe : {1, 2, 4, 8, 16, 24, 32, 64}) {
    print_row(std::to_string(nprobe), sift, sift.queries.size(), [&](std::span<const float> query) {
      return core::ivf_search(core::Metric::kL2, centroids, partitions, query,
                              {.k = 10, .nprobe = nprobe});
    });
  }
  print_row("brute force", sift, 100, [&](std::span<const float> query) {
    return core::brute_force_search(core::Metric::kL2, sift.base, query, 10);
  });
}
