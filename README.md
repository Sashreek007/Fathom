# Fathom

A distributed vector search engine in C++20. It spreads a large collection of vectors across several servers and finds the ones most similar to a query.

Fathom is at the very start: the build setup comes first, then search on one machine.

## Getting started

You need [Docker](https://docs.docker.com/get-docker/). Everything else, including the compilers, is inside the container.

```bash
scripts/dev.sh
```

This opens a shell in a Linux container with the project folder at `/fathom`. To run a single command instead, put it after the script name:

```bash
scripts/dev.sh g++ --version
```

## Build

Run these from the project folder. You only need the first one once, to set up the `build/` folder. Run the second one every time you want to build.

```bash
scripts/dev.sh cmake -S . -B build -G Ninja
```

```bash
scripts/dev.sh cmake --build build
```

## Test

Build first, since this only runs what was built last. If a test fails, it prints why.

```bash
scripts/dev.sh ctest --test-dir build --output-on-failure
```

[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) explains how the code is laid out.
