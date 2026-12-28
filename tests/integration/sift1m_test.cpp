// Loads the real SIFT1M files. Skipped on machines that don't have them, such as GitHub's.
#include <gtest/gtest.h>

#include <filesystem>
#include <string>

#include "storage/fvecs.h"

namespace storage = fathom::storage;

TEST(Sift1M, LoadsAllThreeFiles) {
  const std::string folder = SIFT1M_FOLDER;  // set in tests/CMakeLists.txt
  if (!std::filesystem::exists(folder)) GTEST_SKIP() << "No SIFT1M here. See the README.";

  const auto base = storage::read_fvecs(folder + "/sift_base.fvecs");
  ASSERT_TRUE(base.ok()) << base.error();
  EXPECT_EQ(base.value().size(), 1'000'000);
  EXPECT_EQ(base.value().dimension(), 128);

  const auto queries = storage::read_fvecs(folder + "/sift_query.fvecs");
  ASSERT_TRUE(queries.ok()) << queries.error();
  EXPECT_EQ(queries.value().size(), 10'000);
  EXPECT_EQ(queries.value().dimension(), 128);

  const auto answers = storage::read_ivecs(folder + "/sift_groundtruth.ivecs");
  ASSERT_TRUE(answers.ok()) << answers.error();
  EXPECT_EQ(answers.value().size(), 10'000);
  EXPECT_EQ(answers.value()[0].size(), 100);
}
