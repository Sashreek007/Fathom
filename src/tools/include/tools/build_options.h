// Reads the settings for building an index from the command line. Uses pattern P9.
#pragma once

#include <string>
#include <vector>

#include "common/build_config.h"
#include "common/result.h"

namespace fathom::tools {

// What to build, and where to save it.
struct BuildOptions {
  std::string base;  // the .fvecs file with the vectors
  std::string out;   // the folder for the index
  common::BuildConfig config;
};

// Pattern P9 (Configuration object).
// Turns {"--base", "a.fvecs", "--shards", "4", ...} into settings. `--base` and
// `--out` have to be there. The rest keep their defaults if they're left out.
// Returns an error if something is missing, unknown or makes no sense.
common::Result<BuildOptions> read_build_options(const std::vector<std::string>& arguments);

}  // namespace fathom::tools
