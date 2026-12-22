# Design patterns in use

Each pattern is marked in the code with its ID, so searching for `P6` finds every place it's used.

| ID | Pattern | Where | Why |
|---|---|---|---|
| P6 | Layered modules | [src/CMakeLists.txt](../src/CMakeLists.txt) | Each layer can be tested alone, and search code never gets mixed up with sockets. |
| P9 | Configuration object | [build_config.h](../src/common/include/common/build_config.h) | Every build setting is in one place, and none hides in a global variable. |
