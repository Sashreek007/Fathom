# The tests. Run them all with ctest.
find_package(GTest REQUIRED)

add_executable(fathom_tests unit/placeholder_test.cpp)
target_link_libraries(fathom_tests PRIVATE GTest::gtest_main)

# Finds every TEST in the program and gives each one its own line in ctest.
include(GoogleTest)
gtest_discover_tests(fathom_tests)
