// Saves partitions as files, so the index doesn't have to be built every time.
#include "storage/partition_file.h"

#include <array>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <span>
#include <system_error>
#include <utility>
#include <vector>

#include "storage/crc32c.h"
#include "write_file.h"

namespace fathom::storage {

// Numbers go in the file exactly as they are in memory, lowest byte first. Nearly
// every computer does it that way. On one that doesn't, this won't compile.
static_assert(std::endian::native == std::endian::little);

// The start of the file. It's always 64 bytes, so there's room for more later.
struct Header {
  std::array<char, 4> magic = {'F', 'P', 'R', 'T'};  // says what kind of file this is
  uint32_t version = 1;
  uint32_t number = 0;
  uint32_t dimension = 0;
  uint64_t count = 0;
  std::array<char, 40> unused = {};
};
static_assert(sizeof(Header) == 64);

// The end of the file. If it's missing, the file was only partly written.
struct Footer {
  uint32_t checksum = 0;
  std::array<char, 4> magic = {'F', 'E', 'N', 'D'};
};
static_assert(sizeof(Footer) == 8);

// Where the vectors start. The processor reads memory in blocks of 64 bytes, so
// starting at a new block means it never reads half a block for nothing.
static size_t vectors_start(size_t count) {
  const size_t ids_end = sizeof(Header) + count * sizeof(common::VectorId);
  return (ids_end + 63) / 64 * 64;  // rounded up to a multiple of 64
}

std::optional<common::Error> write_partition(const std::string& path, uint32_t number,
                                             const common::Partition& partition) {
  const size_t count = partition.ids.size();
  const size_t dimension = partition.vectors.dimension();
  assert(partition.vectors.size() == count);

  // Build the whole file in memory first, because the checksum covers all of it.
  const size_t vector_bytes = dimension * sizeof(float);
  const size_t footer_start = vectors_start(count) + count * vector_bytes;
  std::vector<std::byte> bytes(footer_start + sizeof(Footer));

  const Header header{
      .number = number, .dimension = static_cast<uint32_t>(dimension), .count = count};
  std::memcpy(bytes.data(), &header, sizeof(header));
  for (size_t i = 0; i < count; ++i) {
    const size_t id_start = sizeof(Header) + i * sizeof(common::VectorId);
    const size_t vector_start = vectors_start(count) + i * vector_bytes;
    std::memcpy(&bytes[id_start], &partition.ids[i], sizeof(common::VectorId));
    std::memcpy(&bytes[vector_start], partition.vectors.get(i).data(), vector_bytes);
  }

  const Footer footer{.checksum = crc32c(std::span(bytes).first(footer_start))};
  std::memcpy(&bytes[footer_start], &footer, sizeof(footer));

  return write_file(path, bytes);
}

// Copies a header or footer out of a file's bytes.
template <typename T>
static T copy_from(std::span<const std::byte> bytes) {
  T result;
  std::memcpy(&result, bytes.data(), sizeof(T));
  return result;
}

// What's wrong with a file, or nothing if it's fine. The sizes in the header are
// only used after this, so a damaged one can't make us read past the end.
static std::optional<common::Error> find_problem(const std::string& path, uint32_t number,
                                                 std::span<const std::byte> bytes) {
  if (bytes.size() < sizeof(Header) + sizeof(Footer)) return common::Error{path + " is cut short"};
  const auto header = copy_from<Header>(bytes);
  const auto footer = copy_from<Footer>(bytes.last(sizeof(Footer)));

  if (header.magic != Header{}.magic) return common::Error{path + " isn't a partition file"};
  if (header.version != Header{}.version) return common::Error{path + " has an unknown version"};
  if (footer.magic != Footer{}.magic) return common::Error{path + " is cut short"};
  if (footer.checksum != crc32c(bytes.first(bytes.size() - sizeof(Footer)))) {
    return common::Error{path + " is damaged"};
  }
  if (header.number != number) return common::Error{path + " holds another partition"};
  return std::nullopt;
}

common::Result<common::Partition> read_partition(const std::string& path, uint32_t number) {
  std::error_code no_size;
  const auto size = std::filesystem::file_size(path, no_size);
  std::ifstream file(path, std::ios::binary);
  if (no_size || !file) return common::Error{"can't open " + path};

  std::vector<std::byte> bytes(size);
  if (!file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size))) {
    return common::Error{"can't read all of " + path};
  }
  if (const auto problem = find_problem(path, number, bytes)) return *problem;

  const auto header = copy_from<Header>(bytes);
  const size_t start = vectors_start(header.count);
  std::vector<common::VectorId> ids(header.count);
  std::vector<float> numbers(header.count * header.dimension);
  assert(bytes.size() == start + numbers.size() * sizeof(float) + sizeof(Footer));
  if (header.count > 0) {  // memcpy doesn't allow an empty list
    std::memcpy(ids.data(), &bytes[sizeof(Header)], ids.size() * sizeof(common::VectorId));
    std::memcpy(numbers.data(), &bytes[start], numbers.size() * sizeof(float));
  }
  return common::Partition{std::move(ids), common::Dataset(std::move(numbers), header.dimension)};
}

}  // namespace fathom::storage
