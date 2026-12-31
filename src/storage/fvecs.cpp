// Reads and writes the .fvecs and .ivecs files that public vector datasets come in.
#include "storage/fvecs.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <span>
#include <utility>

#include "write_file.h"

namespace fathom::storage {

// No real dataset has rows longer than this, so a bigger length means damage.
constexpr uint32_t kMaxLength = 4096;

// Reads the whole file into one long list. Each row in the file is a whole
// number saying how many numbers follow, then the numbers themselves. T is the
// kind of number: float or uint32_t. Returns the length of a row.
template <typename T>
static common::Result<uint32_t> read_rows(const std::string& path, std::vector<T>& numbers) {
  std::ifstream file(path, std::ios::binary);
  if (!file) return common::Error{"can't open " + path};

  uint32_t row_length = 0;  // the first row's length, which the rest must match
  uint32_t length = 0;

  while (file.read(reinterpret_cast<char*>(&length), sizeof(length))) {
    if (numbers.empty()) row_length = length;
    if (length == 0 || length > kMaxLength || length != row_length) {
      return common::Error{"wrong row length in " + path};
    }

    const size_t start = numbers.size();
    numbers.resize(start + length);
    const auto bytes = static_cast<std::streamsize>(length * sizeof(T));
    if (!file.read(reinterpret_cast<char*>(&numbers[start]), bytes)) {
      return common::Error{path + " is cut short"};
    }
  }

  // The last read should find nothing at all, not part of a length.
  if (numbers.empty() || file.gcount() > 0) return common::Error{path + " is cut short"};
  return row_length;
}

common::Result<common::Dataset> read_fvecs(const std::string& path) {
  std::vector<float> numbers;
  const auto dimension = read_rows(path, numbers);
  if (!dimension.ok()) return common::Error{dimension.error()};

  return common::Dataset(std::move(numbers), dimension.value());
}

common::Result<std::vector<std::vector<common::VectorId>>> read_ivecs(const std::string& path) {
  std::vector<uint32_t> numbers;
  const auto row_length = read_rows(path, numbers);
  if (!row_length.ok()) return common::Error{row_length.error()};

  std::vector<std::vector<common::VectorId>> rows;
  for (size_t i = 0; i < numbers.size(); ++i) {
    if (i % row_length.value() == 0) rows.emplace_back();  // a new row starts here
    rows.back().push_back(common::VectorId{numbers[i]});
  }
  return rows;
}

std::optional<common::Error> write_fvecs(const std::string& path, const common::Dataset& vectors) {
  const auto length = static_cast<uint32_t>(vectors.dimension());
  const auto length_bytes = std::as_bytes(std::span(&length, 1));

  std::vector<std::byte> bytes;
  for (size_t i = 0; i < vectors.size(); ++i) {
    const auto vector_bytes = std::as_bytes(vectors.get(i));
    bytes.insert(bytes.end(), length_bytes.begin(), length_bytes.end());
    bytes.insert(bytes.end(), vector_bytes.begin(), vector_bytes.end());
  }
  return write_file(path, bytes);
}

}  // namespace fathom::storage
