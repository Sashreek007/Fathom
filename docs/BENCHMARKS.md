# Benchmarks

Every number here was measured. The README says how to run it yourself.

## One distance call

How long it takes to compare two vectors of 128 numbers, the size used in SIFT1M.

| Date | Metric | One number at a time | Several at a time |
|---|---|---|---|
| 28 Dec 2026 | L2 | 69 ns | 24 ns |
| 28 Dec 2026 | Inner product | 69 ns | 25 ns |

"Several at a time" is the code as it is now. "One number at a time" is the same loop without the `omp simd` line in [distance.cpp](../src/core/distance.cpp). The two took turns under the same conditions, so the comparison is fair.

Measured on an Apple M2 Pro laptop on battery in Low Power Mode, inside the Linux container, with GCC 13.3 in Release mode. Each time is the middle one of 7 runs, and three rounds agreed to within 1 ns. Plugged in, the "one number at a time" version took about 50 ns. The two vectors are already in the processor's cache, so a search through a million vectors will be slower per call.
