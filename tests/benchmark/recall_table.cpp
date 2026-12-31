// Prints how often IVF search is right on SIFT1M, and how long it takes, for
// different nprobe values. It searches indexes that fathom-build saved, so give it
// one or more of their folders. Build it in Release mode, as the README shows, or the
// times mean nothing.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "common/dataset.h"
#include "common/ids.h"
#include "common/partition.h"
#include "common/result.h"
#include "core/brute_force.h"
#include "core/distance.h"
#include "core/ivf.h"
#include "core/recall.h"
#include "storage/fvecs.h"
#include "storage/index_folder.h"
#include "storage/partition_file.h"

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

// Prints the table for one saved index. Returns what went wrong, or nothing if it worked.
static std::optional<common::Error> print_table(const Sift1M& sift, const std::string& folder) {
  if (!storage::holds_index(folder)) return common::Error{"there's no index in " + folder};
  const auto centroids = storage::read_fvecs(folder + "/centroids.fvecs");
  if (!centroids.ok()) return common::Error{centroids.error()};

  std::vector<storage::MappedPartition> files;  // keeps them mapped while we search
  std::vector<common::PartitionView> partitions;
  size_t stored = 0;
  for (uint32_t i = 0; i < centroids.value().size(); ++i) {
    auto file = storage::open_partition(folder + "/" + std::to_string(i) + ".fpart", i);
    if (!file.ok()) return common::Error{file.error()};
    files.push_back(std::move(file).value());
    partitions.push_back(files.back().view);
    stored += partitions.back().ids.size();
  }

  std::printf("\n%s, %zu vectors in %zu files\n", folder.c_str(), stored, files.size());
  std::printf("%-12s %9s %11s\n", "nprobe", "recall@10", "time");
  // 11, 13, 16 and 21 are the first to reach 0.95, for epsilon 0.1, 0.05, 0.02 and 0.
  for (const size_t nprobe : {1, 2, 4, 8, 11, 13, 16, 21, 24, 32, 64}) {
    print_row(std::to_string(nprobe), sift, sift.queries.size(), [&](std::span<const float> query) {
      return core::ivf_search(core::Metric::kL2, centroids.value(), partitions, query,
                              {.k = 10, .nprobe = nprobe});
    });
  }
  return std::nullopt;
}

int main(int argc, char** argv) {
  const std::vector<std::string> folders(argv + 1, argv + argc);
  if (folders.empty()) {
    std::puts("Which index? Give the folder where fathom-build saved it.");
    return 1;
  }

  const std::string data = SIFT1M_FOLDER;  // set in tests/CMakeLists.txt
  const auto base = storage::read_fvecs(data + "/sift_base.fvecs");
  const auto queries = storage::read_fvecs(data + "/sift_query.fvecs");
  const auto answers = storage::read_ivecs(data + "/sift_groundtruth.ivecs");
  if (!base.ok() || !queries.ok() || !answers.ok()) {
    std::puts("Couldn't load SIFT1M. See the README.");
    return 1;
  }
  const Sift1M sift{base.value(), queries.value(), answers.value()};

  for (const std::string& folder : folders) {
    if (const auto problem = print_table(sift, folder)) {
      std::puts(problem->message.c_str());
      return 1;
    }
  }

  std::puts("");
  print_row("brute force", sift, 100, [&](std::span<const float> query) {
    return core::brute_force_search(core::Metric::kL2, sift.base, query, 10);
  });
}
