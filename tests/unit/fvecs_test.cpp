// Tests for reading .fvecs and .ivecs files.
#include "storage/fvecs.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace common = fathom::common;
namespace storage = fathom::storage;

// Writes one vector: how many numbers it has, then the numbers.
void write_vector(std::ofstream& file, const std::vector<float>& vector) {
  const uint32_t dimension = vector.size();
  file.write(reinterpret_cast<const char*>(&dimension), sizeof(dimension));
  const auto bytes = static_cast<std::streamsize>(dimension * sizeof(float));
  file.write(reinterpret_cast<const char*>(vector.data()), bytes);
}

TEST(Fvecs, ReadsEveryVector) {
  const std::string path = testing::TempDir() + "two_vectors.fvecs";
  std::ofstream file(path, std::ios::binary);
  write_vector(file, {1, 2});
  write_vector(file, {4, 6});
  file.close();

  const common::Result<common::Dataset> result = storage::read_fvecs(path);

  ASSERT_TRUE(result.ok()) << result.error();
  const common::Dataset& data = result.value();
  ASSERT_EQ(data.size(), 2);
  ASSERT_EQ(data.dimension(), 2);
  EXPECT_EQ(data.get(0)[0], 1);
  EXPECT_EQ(data.get(0)[1], 2);
  EXPECT_EQ(data.get(1)[0], 4);
  EXPECT_EQ(data.get(1)[1], 6);
}

TEST(Fvecs, RefusesAMissingFile) {
  const auto result = storage::read_fvecs("no_such_file.fvecs");

  EXPECT_FALSE(result.ok());
  EXPECT_EQ(result.error(), "can't open no_such_file.fvecs");
}

TEST(Fvecs, RefusesAFileThatIsCutShort) {
  const std::string path = testing::TempDir() + "cut_short.fvecs";
  std::ofstream file(path, std::ios::binary);
  write_vector(file, {1, 2});
  write_vector(file, {4, 6});
  file.close();
  std::filesystem::resize_file(path, 20);  // it was 24 bytes, so the 6 is gone

  const auto result = storage::read_fvecs(path);

  EXPECT_FALSE(result.ok());
  EXPECT_EQ(result.error(), path + " is cut short");
}

TEST(Fvecs, RefusesVectorsOfDifferentLengths) {
  const std::string path = testing::TempDir() + "different_lengths.fvecs";
  std::ofstream file(path, std::ios::binary);
  write_vector(file, {1, 2});
  write_vector(file, {4, 6, 8});
  file.close();

  const auto result = storage::read_fvecs(path);

  EXPECT_FALSE(result.ok());
  EXPECT_EQ(result.error(), "wrong row length in " + path);
}

TEST(Ivecs, ReadsEveryRow) {
  const std::string path = testing::TempDir() + "two_rows.ivecs";
  const std::vector<uint32_t> numbers = {2, 7, 9, 2, 5, 3};  // two rows: (7, 9) and (5, 3)
  std::ofstream file(path, std::ios::binary);
  const auto bytes = static_cast<std::streamsize>(numbers.size() * sizeof(uint32_t));
  file.write(reinterpret_cast<const char*>(numbers.data()), bytes);
  file.close();

  const auto result = storage::read_ivecs(path);

  ASSERT_TRUE(result.ok()) << result.error();
  const auto& rows = result.value();
  ASSERT_EQ(rows.size(), 2);
  EXPECT_EQ(rows[0], (std::vector{common::VectorId{7}, common::VectorId{9}}));
  EXPECT_EQ(rows[1], (std::vector{common::VectorId{5}, common::VectorId{3}}));
}

TEST(Ivecs, RefusesAMissingFile) {
  const auto result = storage::read_ivecs("no_such_file.ivecs");

  EXPECT_FALSE(result.ok());
  EXPECT_EQ(result.error(), "can't open no_such_file.ivecs");
}
