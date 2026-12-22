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
