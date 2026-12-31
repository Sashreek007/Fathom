// Times one distance call. Build it in Release mode, as the README shows, or
// the times mean nothing.
#include <benchmark/benchmark.h>

#include <vector>

#include "core/distance.h"

namespace core = fathom::core;

template <core::Metric metric>
static void time_distance(benchmark::State& state) {
  // As long as the vectors in SIFT1M.
  const std::vector<float> a(128, 1);
  const std::vector<float> b(128, 2);

  while (state.KeepRunning()) {
    benchmark::DoNotOptimize(core::distance<metric>(a, b));
  }
}

BENCHMARK(time_distance<core::Metric::kL2>);
BENCHMARK(time_distance<core::Metric::kInnerProduct>);

BENCHMARK_MAIN();
