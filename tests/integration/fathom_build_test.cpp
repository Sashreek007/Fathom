// Runs the real fathom-build command and looks at what it prints and saves.
#include <gtest/gtest.h>
#include <sys/wait.h>

#include <array>
#include <cstdio>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#include "storage/fvecs.h"
#include "storage/partition_file.h"
#include "tools/build_index.h"

namespace common = fathom::common;
namespace storage = fathom::storage;
namespace tools = fathom::tools;

struct Outcome {
  int code;          // 0 means it worked
  std::string text;  // everything it printed
};

static Outcome run(const std::string& arguments) {
  // FATHOM_BUILD is the path of the program, set in tests/CMakeLists.txt. 2>&1 adds
  // the error messages to the rest of the text.
  FILE* output = ::popen((std::string(FATHOM_BUILD) + " " + arguments + " 2>&1").c_str(), "r");
  std::string text;
  std::array<char, 256> part{};
  while (std::fgets(part.data(), part.size(), output) != nullptr) text += part.data();
  return {WEXITSTATUS(::pclose(output)), text};
}

static common::Dataset random_dataset() {
  std::mt19937_64 random(7);
  std::uniform_real_distribution<float> any_number(0, 1);
  std::vector<float> numbers(2000);
  for (float& number : numbers) number = any_number(random);
  return {numbers, 4};
}

TEST(FathomBuild, SavesTheIndexItDescribes) {
  const auto vectors = random_dataset();
  const std::string base = testing::TempDir() + "to_build.fvecs";
  const std::string folder = testing::TempDir() + "built_index";
  ASSERT_FALSE(storage::write_fvecs(base, vectors).has_value());
  std::filesystem::remove_all(folder);  // an earlier run may have left one

  const std::string arguments =
      "--base " + base + " --partitions 10 --shards 3 --seed 5 --out " + folder;
  const Outcome outcome = run(arguments);

  const auto index = tools::build_index(vectors, {.partitions = 10, .shards = 3, .seed = 5});
  ASSERT_TRUE(index.ok()) << index.error();
  EXPECT_EQ(outcome.code, 0);
  EXPECT_EQ(outcome.text, "Building an index of 500 vectors. A million takes about a minute.\n" +
                              tools::describe(index.value(), 500) + "Saved in " + folder + "\n");
  EXPECT_TRUE(storage::holds_index(folder));
  for (uint32_t i = 0; i < 10; ++i) {
    const auto partition = storage::open_partition(folder + "/" + std::to_string(i) + ".fpart", i);
    ASSERT_TRUE(partition.ok()) << partition.error();
    EXPECT_TRUE(std::ranges::equal(partition.value().view.ids, index.value().partitions[i].ids));
  }

  // The folder is taken now, and it says so before doing any work.
  const Outcome again = run(arguments);
  EXPECT_EQ(again.code, 1);
  EXPECT_EQ(again.text, "fathom-build: " + folder + " already holds an index\n");
}

TEST(FathomBuild, SaysWhatWentWrong) {
  const Outcome bad_option = run("--base some.fvecs --shard 4 --out idx");
  EXPECT_EQ(bad_option.code, 1);
  EXPECT_EQ(bad_option.text,
            "fathom-build: there's no option called --shard\n"
            "To see every option: fathom-build --help\n");

  const Outcome no_file = run("--base no_such_file.fvecs --out no_such_folder");
  EXPECT_EQ(no_file.code, 1);
  EXPECT_NE(no_file.text.find("no_such_file.fvecs"), std::string::npos);
  EXPECT_FALSE(std::filesystem::exists("no_such_folder"));
}

TEST(FathomBuild, ShowsItsOptions) {
  const Outcome help = run("--help");
  EXPECT_EQ(help.code, 0);
  for (const char* option :
       {"--base", "--out", "--partitions", "--border-copies", "--epsilon", "--shards", "--seed"}) {
    EXPECT_NE(help.text.find(option), std::string::npos) << option;
  }
}
