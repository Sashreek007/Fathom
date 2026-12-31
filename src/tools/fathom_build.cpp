// The fathom-build command. Builds an index from a file of vectors, and saves it.
#include <iostream>
#include <string>
#include <vector>

#include "storage/fvecs.h"
#include "storage/index_folder.h"
#include "tools/build_index.h"
#include "tools/build_options.h"

namespace storage = fathom::storage;
namespace tools = fathom::tools;

static const char* const kHelp = R"(Builds an index and saves it in a folder.

  fathom-build --base vectors.fvecs --out folder [options]

  --base           the .fvecs file with the vectors
  --out            the folder for the index, which can't hold one already
  --partitions     how many partitions to make (1024)
  --border-copies  the most partitions one vector can be in (2)
  --epsilon        how near a border is: 0.1 means 10% (0.1)
  --shards         how many shards to share the partitions between (8)
  --seed           the same seed always gives the same index (42)
)";

// Prints what went wrong. A program that returns anything but 0 has failed, and
// scripts check for that.
static int fail(const std::string& problem) {
  std::cerr << "fathom-build: " << problem << "\n";
  return 1;
}

int main(int argc, char** argv) {
  const std::vector<std::string> arguments(argv + 1, argv + argc);  // argv[0] is the program
  if (arguments == std::vector<std::string>{"--help"}) {
    std::cout << kHelp;
    return 0;
  }
  const auto options = tools::read_build_options(arguments);
  if (!options.ok()) return fail(options.error() + "\nTo see every option: fathom-build --help");

  // Checked here too, so nobody waits for an index that can't be saved.
  const std::string& folder = options.value().out;
  if (storage::holds_index(folder)) return fail(folder + " already holds an index");

  const auto vectors = storage::read_fvecs(options.value().base);
  if (!vectors.ok()) return fail(vectors.error());
  const size_t count = vectors.value().size();
  std::cout << "Building an index of " << count << " vectors. A million takes about a minute."
            << std::endl;  // shows it now, not when the program ends

  const auto index = tools::build_index(vectors.value(), options.value().config);
  if (!index.ok()) return fail(index.error());
  std::cout << tools::describe(index.value(), count);

  if (const auto problem = storage::write_index(folder, index.value())) {
    return fail(problem->message);
  }
  std::cout << "Saved in " << folder << "\n";
}
