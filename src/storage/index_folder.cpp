// Saves a whole index in one folder.
#include "storage/index_folder.h"

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <span>
#include <system_error>

#include "storage/fvecs.h"
#include "storage/partition_file.h"
#include "write_file.h"

namespace fathom::storage {

// For now every shard runs on this computer, on its own port: 7001, 7002, and so on.
constexpr size_t kFirstPort = 7001;

// Writes a list the way JSON does: [3, 17, 42].
static std::string json_list(const std::vector<size_t>& numbers) {
  std::string text;
  for (const size_t number : numbers) {
    if (!text.empty()) text += ", ";
    text += std::to_string(number);
  }
  return "[" + text + "]";
}

// The text of placement.json.
static std::string placement_json(const Index& index) {
  const size_t group_count = index.shards.size();  // one group for each shard
  std::vector<std::vector<size_t>> partitions_in(group_count);
  std::vector<std::vector<size_t>> groups_on(group_count);
  for (size_t i = 0; i < index.groups.size(); ++i) partitions_in[index.groups[i]].push_back(i);
  // Each shard lists its own group first, then the one it holds a copy of.
  for (size_t group = 0; group < group_count; ++group) {
    groups_on[index.shards[group][0]].push_back(group);
  }
  for (size_t group = 0; group < group_count; ++group) {
    groups_on[index.shards[group][1]].push_back(group);
  }

  std::string shards;
  std::string groups;
  for (size_t i = 0; i < group_count; ++i) {
    const std::string id = std::to_string(i);
    const std::string address = "127.0.0.1:" + std::to_string(kFirstPort + i);
    const std::string end = i + 1 < group_count ? ",\n" : "\n";
    shards += "    {\"id\": " + id + ", \"addr\": \"" + address +
              "\", \"groups\": " + json_list(groups_on[i]) + "}" + end;
    groups += "    \"" + id + "\": " + json_list(partitions_in[i]) + end;
  }
  return "{\n  \"dim\": " + std::to_string(index.centroids.dimension()) +
         ",\n  \"partitions\": " + std::to_string(index.partitions.size()) +
         ",\n  \"centroids\": \"centroids.fvecs\",\n  \"shards\": [\n" + shards +
         "  ],\n  \"groups\": {\n" + groups + "  }\n}\n";
}

bool holds_index(const std::string& folder) {
  std::error_code problem;  // without this, exists() throws if it can't look
  return std::filesystem::exists(folder + "/placement.json", problem);
}

std::optional<common::Error> write_index(const std::string& folder, const Index& index) {
  assert(index.centroids.size() == index.partitions.size());
  assert(index.groups.size() == index.partitions.size());

  if (holds_index(folder)) return common::Error{folder + " already holds an index"};
  std::error_code problem;
  std::filesystem::create_directories(folder, problem);
  if (problem) return common::Error{"can't create " + folder};

  for (uint32_t i = 0; i < index.partitions.size(); ++i) {
    const std::string path = folder + "/" + std::to_string(i) + ".fpart";
    if (auto error = write_partition(path, i, index.partitions[i])) return error;
  }
  if (auto error = write_fvecs(folder + "/centroids.fvecs", index.centroids)) return error;

  // This goes last. If anything above fails, there's no placement.json, so nobody can
  // mistake half an index for a whole one.
  const std::string placement = placement_json(index);
  return write_file(folder + "/placement.json", std::as_bytes(std::span(placement)));
}

}  // namespace fathom::storage
