# Design patterns in use

Each pattern is marked in the code with its ID, so searching for `P6` finds every place it's used.

| ID | Pattern | Where | Why |
|---|---|---|---|
| P2 | Strong types | [ids.h](../src/common/include/common/ids.h) | A vector's id can't be mixed up with a count or a position. |
| P3 | Non-owning view | [dataset.h](../src/common/include/common/dataset.h) | Reading a vector doesn't copy its numbers. |
| P4 | Result type | [result.h](../src/common/include/common/result.h) | A missing or damaged file is an error the caller has to deal with, not a crash or a wrong answer. |
| P6 | Layered modules | [src/CMakeLists.txt](../src/CMakeLists.txt) | Each layer can be tested alone, and search code never gets mixed up with sockets. |
| P9 | Configuration object | [build_config.h](../src/common/include/common/build_config.h) | Every build setting is in one place, and none hides in a global variable. |
