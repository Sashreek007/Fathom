# Design patterns in use

Each pattern is marked in the code with its ID, so searching for `P6` finds every place it's used.

| ID | Pattern | Where | Why |
|---|---|---|---|
| P1 | RAII and move-only ownership | [unique_fd.h](../src/common/include/common/unique_fd.h), [mapped_file.h](../src/storage/include/storage/mapped_file.h) | An open file or a mapped one belongs to exactly one object, which gives it back by itself. That happens even when a function returns early with an error. |
| P2 | Strong types | [ids.h](../src/common/include/common/ids.h) | A vector's id can't be mixed up with a count or a position. |
| P3 | Non-owning view | [dataset.h](../src/common/include/common/dataset.h), [partition.h](../src/common/include/common/partition.h), [mapped_file.h](../src/storage/include/storage/mapped_file.h), [distance.h](../src/core/include/core/distance.h) | Reading or comparing vectors doesn't copy their numbers. A search works the same on memory and on files. |
| P4 | Result type | [result.h](../src/common/include/common/result.h) | A missing or damaged file is an error the caller has to deal with, not a crash or a wrong answer. |
| P5 | Compile-time strategy | [distance.h](../src/core/include/core/distance.h), [brute_force.cpp](../src/core/brute_force.cpp), [ivf.cpp](../src/core/ivf.cpp) | The compiler writes one copy of each search for each metric, so the loop never checks which one it's using. |
| P6 | Layered modules | [src/CMakeLists.txt](../src/CMakeLists.txt) | Each layer can be tested alone, and search code never gets mixed up with sockets. |
| P7 | Functional core | [distance.h](../src/core/include/core/distance.h), [recall.h](../src/core/include/core/recall.h), [kmeans.h](../src/core/include/core/kmeans.h), [ivf.h](../src/core/include/core/ivf.h), [placement.h](../src/core/include/core/placement.h) | The maths only takes numbers in and gives a number back, so testing it needs no files or servers. |
| P8 | Dependency injection | [kmeans.h](../src/core/include/core/kmeans.h), [placement.h](../src/core/include/core/placement.h) | K-means gets its random generator from the caller, so a test can choose the seed and get the same groups every time. |
| P9 | Configuration object | [build_config.h](../src/common/include/common/build_config.h), [build_options.h](../src/tools/include/tools/build_options.h) | Every build setting is in one place, and none hides in a global variable. `fathom-build` fills it in once from the command line. |
| P15 | Tagged union with visit | [message.h](../src/net/include/net/message.h), [codec.cpp](../src/net/codec.cpp) | One type can hold any message. If you add a kind of message and forget to handle it somewhere, that place won't compile. |
| P16 | Codec | [codec.h](../src/net/include/net/codec.h) | One place turns messages into bytes and back. It never touches a socket, so the tests can check every byte. |
| P23 | Fixed partitions | [placement.h](../src/core/include/core/placement.h) | The vectors are split into 1,024 partitions once. Servers get whole partitions, so sharing them out differently never means splitting the vectors again. |
