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
