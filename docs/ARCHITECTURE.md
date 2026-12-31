# How the code is laid out

Fathom is split into layers. Each folder in `src/` is one layer, and each layer is one library.

| Layer | What it does | May use |
|---|---|---|
| `shard` | The server that searches the partitions it holds | `core`, `storage`, `net` |
| `coord` | The server that sends a query to the right shards and merges the answers | `core`, `storage`, `net` |
| `tools` | The commands you run yourself. For now that's `fathom-build`, which builds an index | `core`, `storage` |
| `core` | Vectors, distances, top-k, search and k-means. No files, sockets or threads | `common` |
| `storage` | Reading and writing files: datasets and partitions | `common` |
| `net` | Sockets and messages. Knows nothing about search | `common` |
| `common` | Small things every layer needs, such as settings, ids, the set of vectors and errors | nothing |

`common` can be used by every layer. Using any other layer that isn't listed is a compile error, because CMake only shows a layer the headers it's allowed to see. The rules are in [src/CMakeLists.txt](../src/CMakeLists.txt).

Inside a layer:

- `src/<layer>/include/<layer>/` holds the headers other layers may use.
- `src/<layer>/` holds everything else.

So `#include "common/build_config.h"` says which layer a header comes from.

The tests are in `tests/`, outside `src/`. Tests use the engine, and the engine never uses the tests.
