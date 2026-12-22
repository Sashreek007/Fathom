cmake_minimum_required(VERSION 3.28)
project(fathom LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)  # Fathom uses headers, not C++20 modules

# Turn on the compiler's warnings, and treat each one as an error.
add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
