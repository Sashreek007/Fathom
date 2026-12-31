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

How often IVF search is right on SIFT1M, and how long one query takes. There are 1,024 partitions, and `nprobe` is how many of them a query opens. Measured on 31 Dec 2026.

| nprobe | Vectors it looks at, on average | recall@10 | Time |
|---|---|---|---|
| 1 | 1,135 | 0.372 | 0.05 ms |
| 2 | 2,262 | 0.534 | 0.07 ms |
| 4 | 4,489 | 0.698 | 0.12 ms |
| 8 | 8,860 | 0.837 | 0.23 ms |
| 16 | 17,463 | 0.931 | 0.43 ms |
| 24 | 25,927 | 0.964 | 0.63 ms |
| 32 | 34,273 | 0.979 | 0.83 ms |
| 64 | 66,937 | 0.996 | 1.64 ms |
| Brute force | 1,000,000 | 1.000 | 18.2 ms |

Our target is a recall of at least 0.95. With `nprobe` 24 we reach it, about 28 times faster than brute force. A query also compares itself with all 1,024 centroids first, which isn't in the second column.

The recall is the average over all 10,000 queries. Each time is the middle one of those queries, one at a time on one core. Brute force only ran the first 100 queries. Three runs of the program gave the same recall, and times within 10% of each other. Same laptop, plugged in, with GCC 13.3 in Release mode. The README says how to print this table yourself. The second column was worked out separately in Python.
