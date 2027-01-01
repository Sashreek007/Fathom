# Fathom

A distributed vector search engine in C++20. It spreads a large collection of vectors across several servers and finds the ones most similar to a query.

Fathom is at an early stage. It can search a million vectors on one machine. It looks at about 3% of them, finds 96% of the right answers, and is about 30 times faster than comparing the query with every one. Spreading the vectors over several servers comes later.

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

### With the real dataset

Four tests use [SIFT1M](http://corpus-texmex.irisa.fr/), a public set of a million vectors. They're skipped if you don't have the files. To get them (168 MB, or 577 MB unpacked):

```bash
mkdir -p data
```

```bash
curl -o data/sift.tar.gz ftp://ftp.irisa.fr/local/texmex/corpus/sift.tar.gz
```

```bash
tar -xzf data/sift.tar.gz -C data
```

Three of them are too slow in the normal build, so they only run in the release build. The next section sets that up. Then run:

```bash
scripts/dev.sh ctest --test-dir build/release --output-on-failure -R Sift1M
```

## Benchmark

This times one distance call. It uses its own build folder, because the normal build isn't made for speed. Set it up once:

```bash
scripts/dev.sh cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
```

Then build it and run it:

```bash
scripts/dev.sh cmake --build build/release
```

```bash
scripts/dev.sh build/release/tests/fathom_benchmarks
```

The results are in [docs/BENCHMARKS.md](docs/BENCHMARKS.md).

## Build an index

`fathom-build` splits a file of vectors into partitions and saves them in a folder, ready to be searched. This one needs SIFT1M and the release build from above. It takes about a minute, and 911 MB of disk space:

```bash
scripts/dev.sh build/release/src/fathom-build --base data/sift/sift_base.fvecs --out data/sift-index
```

It prints how many vectors got a copy, and how many are in each group. To see the other options:

```bash
scripts/dev.sh build/release/src/fathom-build --help
```

An index never changes once it's saved. To build another one, use a new folder.

This searches the saved files, and shows how often the search is right and how long it takes when it opens more partitions. It takes about a minute and a half:

```bash
scripts/dev.sh build/release/tests/fathom_recall_table data/sift-index
```

You can give it more than one folder. To see what the copies near the borders do, build a second index with `--epsilon 0` and compare the two.

## Checks

GitHub runs these on every push. The steps are in [.github/workflows/ci.yml](.github/workflows/ci.yml).

| Check | What it looks for |
|---|---|
| Test (normal) | Wrong answers |
| Test (release) | Wrong answers in the fast version |
| Test (memory) | Memory mistakes and undefined behaviour |
| Test (threads) | Threads changing the same data at the same time |
| Format | Code that doesn't match our style |
| Lint | Likely bugs, and functions that are too long or tangled |

To fix the formatting of every file:

```bash
scripts/dev.sh bash -c 'find src tests -name "*.h" -o -name "*.cpp" | xargs clang-format -i'
```

To run the lint check yourself:

```bash
scripts/dev.sh bash -c 'cmake -S . -B build/tidy -G Ninja -DCMAKE_CXX_CLANG_TIDY=clang-tidy && cmake --build build/tidy'
```

[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) explains how the code is laid out. [docs/FORMAT.md](docs/FORMAT.md) explains the files an index is saved in. [docs/PROTOCOL.md](docs/PROTOCOL.md) explains the messages the servers will send each other.
