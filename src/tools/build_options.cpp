// Reads the settings for building an index from the command line. Uses pattern P9.
#include "tools/build_options.h"

#include <charconv>
#include <cstddef>
#include <optional>
#include <system_error>

namespace fathom::tools {

// Turns text into a number. Returns false unless all of it is a number that fits,
// so "12abc" and "-5" don't pass for a uint32_t.
template <typename T>
static bool read_number(const std::string& text, T& number) {
  const char* end = text.data() + text.size();
  const auto result = std::from_chars(text.data(), end, number);
  return result.ec == std::errc() && result.ptr == end;
}

// Goes through the arguments two at a time: a name, then its value.
static std::optional<common::Error> fill_in(BuildOptions& options,
                                            const std::vector<std::string>& arguments) {
  common::BuildConfig& config = options.config;
  for (size_t i = 0; i < arguments.size(); i += 2) {
    const std::string& name = arguments[i];
    if (i + 1 == arguments.size()) return common::Error{name + " needs a value"};
    const std::string& value = arguments[i + 1];

    bool fits = true;
    if (name == "--base") {
      options.base = value;
    } else if (name == "--out") {
      options.out = value;
    } else if (name == "--partitions") {
      fits = read_number(value, config.partitions);
    } else if (name == "--border-copies") {
      fits = read_number(value, config.border_copies);
    } else if (name == "--epsilon") {
      fits = read_number(value, config.epsilon);
    } else if (name == "--shards") {
      fits = read_number(value, config.shards);
    } else if (name == "--seed") {
      fits = read_number(value, config.seed);
    } else {
      return common::Error{"there's no option called " + name};
    }
    if (!fits) return common::Error{name + " can't be '" + value + "'"};
  }
  return std::nullopt;
}

common::Result<BuildOptions> read_build_options(const std::vector<std::string>& arguments) {
  BuildOptions options;
  if (const auto problem = fill_in(options, arguments)) return *problem;
  if (options.base.empty()) return common::Error{"--base is missing"};
  if (options.out.empty()) return common::Error{"--out is missing"};
  if (!common::is_valid(options.config)) {
    return common::Error{
        "these settings don't work together. There have to be at least 2 shards, at least as "
        "many partitions as shards, from 1 to that many border copies, and an epsilon of 0 or "
        "more"};
  }
  return options;
}

}  // namespace fathom::tools
