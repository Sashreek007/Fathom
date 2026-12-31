# Sprint 1: search on one machine

**Goal:** find the 10 nearest vectors out of a million, reading them from partition files, and measure how often the answer is right.

## Plan

| Story | Done when |
|---|---|
| SAS-76 Load SIFT1M | A test loads all three files and checks their sizes |
| SAS-77 L2 and inner-product distance | Both pass their tests, and a benchmark reports a time per call |
| SAS-78 Top-k heap | Its tests pass, including the edge cases from the review |
| SAS-79 Brute force and recall@10 | recall@10 is 1.0 on 100 queries |
| SAS-80 Distance template | Both distances still pass their tests, and the benchmark is no slower |
| SAS-81 k-means | Two runs with the same seed give the same centroids |
| SAS-82 IVF search | The table of recall for each nprobe exists |
| SAS-83 Border copies and placement | Tests check the border rule, and that every group's two copies are on different shards |
| SAS-84 Partition files | A file reads back identical, and changing one byte makes the checksum fail |
| SAS-85 Mapped files | Searching the files gives the same recall as searching in memory |
| SAS-108 The `fathom-build` command | One command builds SIFT1M's index, and prints the share of copies and the group sizes |
| SAS-86 Review and retro | The demo ran and the notes are written |

## Daily check-in

**Mon 28 Dec.** Started the sprint with SAS-76: the `Dataset` class, reading `.fvecs` and `.ivecs` files, refusing missing and damaged ones, and a test that loads the real SIFT1M files. Wrote both distances (SAS-77) and timed them. The compiler wasn't using vector instructions, so we allowed it to: a call went from 69 ns to 24 ns, with the same answers on SIFT1M. Next: the best-10 heap (SAS-78). The sprint was planned for 25 to 27 December, so it's starting three days late.

**Tue 29 Dec.** Wrote the top-k heap (SAS-78), which keeps the 10 closest vectors during a search. In a tie it keeps the lower id, so a search always gives the same answer. It skips vectors that are too far away before touching the heap, which took a query over SIFT1M from about 28 ms to 21 ms. Ties also affect the recall score: once in 100 queries, the published answer has a different vector at the same distance as ours, so the score has to count that as correct. Then wrote brute-force search and recall@10 (SAS-79). On 100 SIFT1M queries it scores 1.0, at about 20 ms a query. Next: one distance template for both metrics (SAS-80).

**Thu 31 Dec.** Turned the two distances into one template (SAS-80), and the search now chooses its metric once instead of once per vector. A query over SIFT1M with L2 went from 19.9 ms to 18.1 ms. Inner product stayed at about 19.7 ms. The answers are identical. Then wrote k-means (SAS-81), which splits the vectors into 1,024 groups. It takes 38 seconds on a sample of 100,000, and the same seed gives exactly the same centroids. A separate Python version gets the same ones. The groups are uneven: over all 1,000,000 vectors, the smallest has 2 and the largest has 4,467. Then wrote the first fast search (SAS-82). It only looks in the partitions closest to the query. Opening 24 of the 1,024 finds 96% of the right answers in 0.63 ms, where brute force takes 18.2 ms. Opening 16 finds 93%, which is under our target of 95%. Then stored each vector near a border in two partitions (SAS-83), which gives 75% of the vectors a copy. A search opens 11 partitions instead of 21 for the same recall, but it's only 8% faster. Sorted the partitions into 8 groups of similar ones, so a query needs about 2 groups instead of 6 or 7, and gave each group two servers. The seed we use gave k-means a bad start here, so the grouping tries ten starts and keeps the best. Then saved the index in a folder (SAS-84). Each partition is its own file, with a checksum at the end, and a file with even one changed byte is refused. SIFT1M's index takes 911 MB. Saving it takes 8 seconds and reading it back takes 3 to 5, where building it takes about a minute. Then made the search use the files right where they are, without copying them into memory first (SAS-85). Linux makes a file look like memory and only reads the parts we look at. On all 10,000 SIFT1M queries, the answers from files are exactly the same as from memory, and take the same time. Then wrote `fathom-build` (SAS-108), the command that builds an index and saves it. It was in the design but we'd forgotten to plan it, and the demo needs it. It takes a little over a minute for SIFT1M. Next: the review and retro (SAS-86).
