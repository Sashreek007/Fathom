# Benchmarks

Every number here was measured. The README says how to time one distance call yourself.

## One distance call

How long it takes to compare two vectors of 128 numbers, the size used in SIFT1M.

| Date | Metric | One number at a time | Several at a time |
|---|---|---|---|
| 28 Dec 2026 | L2 | 69 ns | 24 ns |
| 28 Dec 2026 | Inner product | 69 ns | 25 ns |

"Several at a time" is the loop we use. "One number at a time" is the same loop without the `omp simd` line in [distance.h](../src/core/include/core/distance.h). The two took turns under the same conditions, so the comparison is fair.

Measured on an Apple M2 Pro laptop on battery in Low Power Mode, inside the Linux container, with GCC 13.3 in Release mode. Each time is the middle one of 7 runs, and three rounds agreed to within 1 ns. Plugged in, the "one number at a time" version took about 50 ns. The two vectors are already in the processor's cache, so a search through a million vectors will be slower per call.

SAS-80 turned the two distances into one template. Plugged in, a call was no slower afterwards:

| Date | Metric | Before | After |
|---|---|---|---|
| 31 Dec 2026 | L2 | 16.7 ns | 16.3 ns |
| 31 Dec 2026 | Inner product | 17.7 ns | 16.0 ns |

## One brute-force search

How long it takes to find the 10 closest of SIFT1M's 1,000,000 vectors.

| Date | Metric | Metric checked for every vector | Metric chosen once |
|---|---|---|---|
| 31 Dec 2026 | L2 | 19.9 ms | 18.1 ms |
| 31 Dec 2026 | Inner product | 19.8 ms | 19.7 ms |

"Metric chosen once" is the code as it is now. The versions took turns on the same queries and gave identical answers. L2 got about 9% faster. Inner product didn't really change, because times vary by more than 0.1 ms from run to run. We don't know why only one of them gained.

Measured on the same laptop, plugged in, with GCC 13.3 in Release mode. Each time is the middle one of 60 queries. Six rounds agreed to within 0.6 ms. This came from a one-off program that isn't in the repo.

## Making 1,024 groups with k-means

How long it takes to split a random sample of 100,000 SIFT1M vectors into 1,024 groups, in 20 rounds with seed 42.

| Date | Time | Average squared distance to the closest centroid, at the start | After 20 rounds |
|---|---|---|---|
| 31 Dec 2026 | 38 s | 75,974 | 49,816 |

Three runs took 37.8 to 38.0 s. The first round does most of the work: it brings the distance down to 53,354. Rounds 11 to 20 only improve it by about 0.5%.

Putting all 1,000,000 vectors in their closest group gives these sizes:

| Smallest | Middle one | Average | Largest | Empty |
|---|---|---|---|---|
| 2 | 907 | 977 | 4,467 | 0 |

Measured on the same laptop, plugged in, with GCC 13.3 in Release mode. K-means uses one processor core. This came from a one-off program that isn't in the repo.

Putting those 1,000,000 vectors into their partitions takes about 20 s, also on one core.

## IVF search

How often IVF search is right on SIFT1M, and how long one query takes. There are 1,024 partitions, and `nprobe` is how many of them a query opens. No vector is copied. Measured on 31 Dec 2026.

| nprobe | Vectors it looks at, on average | recall@10 | Time |
|---|---|---|---|
| 1 | 1,135 | 0.372 | 0.05 ms |
| 2 | 2,262 | 0.534 | 0.07 ms |
| 4 | 4,489 | 0.698 | 0.11 ms |
| 8 | 8,860 | 0.837 | 0.21 ms |
| 16 | 17,463 | 0.931 | 0.39 ms |
| 21 | 22,769 | 0.954 | 0.51 ms |
| 24 | 25,927 | 0.964 | 0.59 ms |
| 32 | 34,273 | 0.979 | 0.77 ms |
| 64 | 66,937 | 0.996 | 1.49 ms |
| Brute force | 1,000,000 | 1.000 | 18.3 ms |

Our target is a recall of at least 0.95. 21 is the smallest `nprobe` that reaches it. At 24, a search is about 30 times faster than brute force. A query also compares itself with all 1,024 centroids first, which isn't in the second column.

The recall is the average over all 10,000 queries. Each time is the middle one of those queries, one at a time on one core. Brute force only ran the first 100 queries. Same laptop, plugged in, with GCC 13.3 in Release mode. The README says how to print this table yourself. The second column was worked out separately in Python.

## Border copies

A vector near a border is also stored in its second-closest partition. `epsilon` says how near: 0.1 means that centroid is at most 10% further away than the closest one. This compares the smallest `nprobe` that reaches a recall of 0.95:

| epsilon | Vectors stored | nprobe | recall@10 | Vectors it looks at, on average | Time |
|---|---|---|---|---|---|
| 0 (no copies) | 1,000,000 | 21 | 0.954 | 22,769 | 0.52 ms |
| 0.02 | 1,248,794 | 16 | 0.951 | 21,930 | 0.49 ms |
| 0.05 | 1,511,524 | 13 | 0.952 | 21,730 | 0.49 ms |
| 0.1 | 1,752,529 | 11 | 0.952 | 21,410 | 0.47 ms |

With an `epsilon` of 0.1, 75% of the vectors get a copy. That's far more than we expected. A query then opens half as many partitions, but they're fuller, so it looks at almost as many vectors. On one machine that's 8% faster for 75% more memory.

Measured like the table above. The times are from searches that took turns, four rounds each, and the rounds agreed to within 3%.

## Groups per query

The 1,024 partitions are sorted into 8 groups, one for each server. This is how many groups a query needs, on average, at the settings from the table above:

| epsilon | nprobe | Similar partitions together | Partitions grouped at random |
|---|---|---|---|
| 0 (no copies) | 21 | 2.45 | 7.51 |
| 0.02 | 16 | 2.30 | 7.05 |
| 0.05 | 13 | 2.19 | 6.59 |
| 0.1 | 11 | 2.10 | 6.17 |

The biggest and smallest groups are within 10% of the average number of vectors. Grouping takes under 0.2 seconds.

Our C++ code made the groups. A Python script then counted how many each of the 10,000 queries needs. No servers were involved yet, so this says nothing about time.

## Searching the files

The same search, once with the partitions in memory and once using the partition files where they are. `epsilon` is 0.1. All 10,000 queries got exactly the same ids and distances both ways.

| nprobe | recall@10 in memory | recall@10 in files |
|---|---|---|
| 1 | 0.488 | 0.488 |
| 11 | 0.952 | 0.952 |
| 32 | 0.995 | 0.995 |

At an `nprobe` of 11, a query took 0.45 to 0.52 ms in memory and 0.46 to 0.50 ms in files, so there's no difference we can measure. The two took turns for five rounds of 3,000 queries.

What changes is the cost of getting the 1,024 files (911 MB) ready:

| | Copying them into memory | Using them where they are |
|---|---|---|
| Time, with every checksum checked | 3.9 to 6.8 s | 2.7 to 4.7 s |
| Extra memory of our own | About 800 MB | None |

The times come from four rounds, and copying always went first, so trust the memory more than the time.

Checking the checksums reads every file once, so Linux already had them all in its cache when the searches started. If a computer doesn't have enough memory for that, some searches have to wait for the disk. We haven't measured that.

Same laptop, plugged in, with GCC 13.3 in Release mode, on 31 Dec 2026. These came from one-off programs that aren't in the repo.

## The Sprint 1 demo

Two indexes of SIFT1M, saved by `fathom-build` and searched in their files. One has no border copies, and the other uses an `epsilon` of 0.1. Measured on 31 Dec 2026.

| nprobe | recall@10, no copies | Time | recall@10, with copies | Time |
|---|---|---|---|---|
| 1 | 0.372 | 0.04 ms | 0.488 | 0.06 ms |
| 2 | 0.534 | 0.07 ms | 0.665 | 0.10 ms |
| 4 | 0.698 | 0.11 ms | 0.818 | 0.18 ms |
| 8 | 0.837 | 0.20 ms | 0.922 | 0.34 ms |
| 11 | 0.886 | 0.27 ms | 0.952 | 0.47 ms |
| 13 | 0.907 | 0.31 ms | 0.964 | 0.58 ms |
| 16 | 0.931 | 0.38 ms | 0.976 | 0.66 ms |
| 21 | 0.954 | 0.52 ms | 0.986 | 0.87 ms |
| 24 | 0.964 | 0.56 ms | 0.989 | 1.01 ms |
| 32 | 0.979 | 0.76 ms | 0.995 | 1.36 ms |
| 64 | 0.996 | 1.49 ms | 0.999 | 2.59 ms |

Brute force took 18.77 ms. With copies, each partition is fuller, so a search with the same `nprobe` takes longer but finds more.

The recall is the average over all 10,000 queries, and each time is the middle one. This is one run, on the same laptop, plugged in, with GCC 13.3 in Release mode. The README says how to do it yourself.
