# The tests. Run them all with ctest.
find_package(GTest REQUIRED)

add_executable(fathom_tests
    integration/fathom_build_test.cpp
    integration/search_files_test.cpp
    integration/sift1m_test.cpp
    unit/brute_force_test.cpp
    unit/build_config_test.cpp
    unit/build_index_test.cpp
    unit/build_options_test.cpp
    unit/codec_test.cpp
    unit/crc32c_test.cpp
    unit/dataset_test.cpp
    unit/distance_test.cpp
    unit/fvecs_test.cpp
    unit/header_test.cpp
    unit/index_folder_test.cpp
    unit/ivf_test.cpp
    unit/kmeans_test.cpp
    unit/mapped_file_test.cpp
    unit/partition_file_test.cpp
    unit/placement_test.cpp
    unit/recall_test.cpp
    unit/top_k_test.cpp
    unit/unique_fd_test.cpp)
target_link_libraries(fathom_tests PRIVATE fathom_common fathom_core fathom_net fathom_storage
                      fathom_tools GTest::gtest_main)
target_compile_definitions(fathom_tests PRIVATE SIFT1M_FOLDER="${CMAKE_SOURCE_DIR}/data/sift"
                           FATHOM_BUILD="$<TARGET_FILE:fathom-build>")
add_dependencies(fathom_tests fathom-build)  # one test runs it

# Finds every TEST in the program and gives each one its own line in ctest.
include(GoogleTest)
gtest_discover_tests(fathom_tests)

# Times small pieces of code. It isn't a test, so ctest doesn't run it.
find_package(benchmark REQUIRED)
add_executable(fathom_benchmarks benchmark/distance_benchmark.cpp)
target_link_libraries(fathom_benchmarks PRIVATE fathom_core benchmark::benchmark)

# Prints recall and speed on SIFT1M for different nprobe values. It needs a saved index
# and takes a while, so it's a separate program.
add_executable(fathom_recall_table benchmark/recall_table.cpp)
target_link_libraries(fathom_recall_table PRIVATE fathom_common fathom_core fathom_storage)
target_compile_definitions(fathom_recall_table PRIVATE SIFT1M_FOLDER="${CMAKE_SOURCE_DIR}/data/sift")
