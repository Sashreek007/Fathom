// Checks the settings for building an index.
#include "common/build_config.h"

namespace fathom::common {

bool is_valid(const BuildConfig& config) {
  // Every partition is stored on two different shards.
  const bool enough_shards = config.shards >= 2;

  // A shard with no partitions would have nothing to search.
  const bool enough_partitions = config.partitions >= config.shards;

  // One copy means the vector is only in its nearest partition.
  const bool copies_fit = config.border_copies >= 1 && config.border_copies <= config.partitions;

  return enough_shards && enough_partitions && copies_fit && config.epsilon >= 0.0F;
}

}  // namespace fathom::common
