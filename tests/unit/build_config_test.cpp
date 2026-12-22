// Tests for the build settings.
#include "common/build_config.h"

#include <gtest/gtest.h>

namespace common = fathom::common;

TEST(BuildConfig, DefaultsAreValid) {
  common::BuildConfig config;
  EXPECT_TRUE(common::is_valid(config));
}

TEST(BuildConfig, OneShardIsNotValid) {
  common::BuildConfig config;
  config.shards = 1;
  EXPECT_FALSE(common::is_valid(config));
}
