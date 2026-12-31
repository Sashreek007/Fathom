// The settings for building an index. Uses pattern P9.
#pragma once

#include <cstdint>

namespace fathom::common {

// Pattern P9 (Configuration object).
// Every build setting lives here. It is filled in once at start-up and handed
// to the code that needs it, so no setting hides in a global variable.
struct BuildConfig {
  uint32_t partitions = 1024;  // clusters the vectors are split into
  uint32_t sample = 100'000;   // vectors k-means looks at to find the centroids
  uint32_t rounds = 20;        // rounds of k-means
  uint32_t border_copies = 2;  // most partitions one vector is stored in
  float epsilon = 0.1F;        // how near a second partition must be to get a copy
  uint32_t shards = 8;         // servers that share the partitions
  uint64_t seed = 42;          // the same seed always builds the same index
};

// Returns true if an index can be built with these settings.
bool is_valid(const BuildConfig& config);

}  // namespace fathom::common
