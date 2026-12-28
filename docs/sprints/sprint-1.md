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
| SAS-86 Review and retro | The demo ran and the notes are written |

## Daily check-in

**Mon 28 Dec.** Started the sprint with SAS-76: the `Dataset` class, reading `.fvecs` and `.ivecs` files, refusing missing and damaged ones, and a test that loads the real SIFT1M files. Next: the distance functions (SAS-77). The sprint was planned for 25 to 27 December, so it's starting three days late.
