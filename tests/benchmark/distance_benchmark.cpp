// Times one distance call. Build it in Release mode, as the README shows, or
// the times mean nothing.
#include <benchmark/benchmark.h>

#include <vector>

#include "core/distance.h"

namespace core = fathom::core;

static void time_distance(benchmark::State& state, core::Metric metric) {
  // As long as the vectors in SIFT1M.
  const std::vector<float> a(128, 1);
  const std::vector<float> b(128, 2);

  while (state.KeepRunning()) {
    benchmark::DoNotOptimize(core::distance(metric, a, b));
  }
}

BENCHMARK_CAPTURE(time_distance, l2, core::Metric::kL2);
BENCHMARK_CAPTURE(time_distance, inner_product, core::Metric::kInnerProduct);

BENCHMARK_MAIN();
