// Tests for reading the build settings from the command line.
#include "tools/build_options.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace tools = fathom::tools;

TEST(ReadBuildOptions, ReadsEveryOption) {
  const auto options = tools::read_build_options(
      {"--base", "some.fvecs", "--partitions", "64", "--border-copies", "3", "--epsilon", "0.25",
       "--shards", "4", "--seed", "5000000000", "--out", "idx/"});

  ASSERT_TRUE(options.ok()) << options.error();
  EXPECT_EQ(options.value().base, "some.fvecs");
  EXPECT_EQ(options.value().out, "idx/");
  EXPECT_EQ(options.value().config.partitions, 64);
  EXPECT_EQ(options.value().config.border_copies, 3);
  EXPECT_EQ(options.value().config.epsilon, 0.25F);
  EXPECT_EQ(options.value().config.shards, 4);
  EXPECT_EQ(options.value().config.seed, 5'000'000'000);  // too big for 32 bits
}

TEST(ReadBuildOptions, KeepsTheDefaultsForTheRest) {
  const auto options = tools::read_build_options({"--out", "idx", "--base", "some.fvecs"});

  ASSERT_TRUE(options.ok()) << options.error();
  EXPECT_EQ(options.value().config.partitions, 1024);
  EXPECT_EQ(options.value().config.border_copies, 2);
  EXPECT_EQ(options.value().config.epsilon, 0.1F);
  EXPECT_EQ(options.value().config.shards, 8);
  EXPECT_EQ(options.value().config.seed, 42);
}

// The error for these arguments, after a --base and --out that are fine.
static std::string error_for(std::vector<std::string> arguments) {
  arguments.insert(arguments.begin(), {"--base", "some.fvecs", "--out", "idx"});
  return tools::read_build_options(arguments).error();
}

TEST(ReadBuildOptions, SaysWhatIsMissing) {
  EXPECT_EQ(tools::read_build_options({"--out", "idx"}).error(), "--base is missing");
  EXPECT_EQ(tools::read_build_options({"--base", "some.fvecs"}).error(), "--out is missing");
  EXPECT_EQ(error_for({"--shards"}), "--shards needs a value");
}

TEST(ReadBuildOptions, RefusesAnOptionItDoesntKnow) {
  EXPECT_EQ(error_for({"--shard", "4"}), "there's no option called --shard");
}

TEST(ReadBuildOptions, RefusesAValueThatIsntANumberThatFits) {
  EXPECT_EQ(error_for({"--partitions", "many"}), "--partitions can't be 'many'");
  EXPECT_EQ(error_for({"--partitions", "12abc"}), "--partitions can't be '12abc'");
  EXPECT_EQ(error_for({"--partitions", "5000000000"}), "--partitions can't be '5000000000'");
  EXPECT_EQ(error_for({"--border-copies", "1.5"}), "--border-copies can't be '1.5'");
  EXPECT_EQ(error_for({"--epsilon", "10%"}), "--epsilon can't be '10%'");
  EXPECT_EQ(error_for({"--shards", "-5"}), "--shards can't be '-5'");
  EXPECT_EQ(error_for({"--seed", ""}), "--seed can't be ''");
}

TEST(ReadBuildOptions, RefusesSettingsThatDontWorkTogether) {
  EXPECT_NE(error_for({"--shards", "1"}), "");
  EXPECT_NE(error_for({"--partitions", "4", "--shards", "8"}), "");
  EXPECT_NE(error_for({"--border-copies", "0"}), "");
  EXPECT_NE(error_for({"--epsilon", "-0.1"}), "");
}
