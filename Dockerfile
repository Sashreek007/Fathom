# The Linux machine Fathom is built and tested in.
# Start it with scripts/dev.sh.
FROM ubuntu:24.04

# cmake, ninja        describe and run the build
# g++, clang          two compilers, since each catches mistakes the other misses
# libclang-rt         the sanitizers for clang (g++ brings its own)
# llvm                turns addresses in clang's crash reports into file and line
# clang-format, tidy  code style and common mistakes
# gdb                 the debugger
# libbenchmark        Google Benchmark, for timing small pieces of code
# libgtest            GoogleTest, for writing tests
RUN apt-get update \
    && apt-get install --yes --no-install-recommends \
        ca-certificates \
        clang \
        clang-format \
        clang-tidy \
        cmake \
        g++ \
        gdb \
        git \
        libbenchmark-dev \
        libclang-rt-18-dev \
        libgtest-dev \
        llvm \
        ninja-build \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /fathom
