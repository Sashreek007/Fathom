# Pattern P6 (Layered modules).
# Each folder is one library. Its public headers live in <layer>/include, and
# target_link_libraries names the only layers it may use. Including a header
# from any other layer is a compile error.
#
#     shard  coord  tools     servers and commands
#          |   |   |
#     core  storage  net      building blocks
#             |
#           common            shared by everything

add_library(fathom_common common/build_config.cpp)
target_include_directories(fathom_common PUBLIC common/include)

add_library(fathom_core core/brute_force.cpp core/ivf.cpp core/kmeans.cpp core/placement.cpp
            core/recall.cpp)
target_include_directories(fathom_core PUBLIC core/include)
target_link_libraries(fathom_core PUBLIC fathom_common)
target_compile_options(fathom_core PUBLIC -fopenmp-simd)  # allows "omp simd" in distance.h

add_library(fathom_storage storage/crc32c.cpp storage/fvecs.cpp storage/index_folder.cpp
            storage/mapped_file.cpp storage/partition_file.cpp storage/write_file.cpp)
target_include_directories(fathom_storage PUBLIC storage/include)
target_link_libraries(fathom_storage PUBLIC fathom_common)

add_library(fathom_net net/codec.cpp net/header.cpp)
target_include_directories(fathom_net PUBLIC net/include)
target_link_libraries(fathom_net PUBLIC fathom_common)

add_library(fathom_shard shard/placeholder.cpp)
target_include_directories(fathom_shard PUBLIC shard/include)
target_link_libraries(fathom_shard PUBLIC fathom_core fathom_storage fathom_net)

add_library(fathom_coord coord/placeholder.cpp)
target_include_directories(fathom_coord PUBLIC coord/include)
target_link_libraries(fathom_coord PUBLIC fathom_core fathom_storage fathom_net)

add_library(fathom_tools tools/build_index.cpp tools/build_options.cpp)
target_include_directories(fathom_tools PUBLIC tools/include)
target_link_libraries(fathom_tools PUBLIC fathom_core fathom_storage)

add_executable(fathom-build tools/fathom_build.cpp)
target_link_libraries(fathom-build PRIVATE fathom_tools)
