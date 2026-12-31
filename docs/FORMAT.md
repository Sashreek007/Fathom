# How an index is saved

An index is one folder, and `fathom-build` makes it. For SIFT1M it's 911 MB.

| File | What's in it |
|---|---|
| `0.fpart`, `1.fpart`, … | The partitions, one file each |
| `centroids.fvecs` | The centroids. Number `i` belongs to partition `i`. |
| `placement.json` | Which servers hold which partitions |

`placement.json` is written last. If a folder doesn't have one, the index in it isn't complete.

Fathom never changes an index after saving it. It refuses to write into a folder that already has one.

## Partition files (.fpart)

Every number is stored lowest byte first.

| Part | Starts at | Size | What's in it |
|---|---|---|---|
| Header | 0 | 64 bytes | See below |
| Ids | 64 | 8 bytes for each vector | Which vectors these are, as whole numbers |
| Vectors | The next multiple of 64 | 4 bytes for each number | The numbers of the first vector, then the second, and so on, as 32-bit floats |
| Footer | Right after the vectors | 8 bytes | A CRC32C checksum of everything before it (4 bytes), then `FEND` |

If the ids don't end on a multiple of 64, zeros fill the gap.

The header:

| Starts at | Size | What's in it |
|---|---|---|
| 0 | 4 | `FPRT` |
| 4 | 4 | Version of this format, which is 1 |
| 8 | 4 | Which partition this is |
| 12 | 4 | Dimension, which is how many numbers each vector has |
| 16 | 8 | How many vectors there are |
| 24 | 40 | Zeros, kept for later |

Fathom checks a file before it uses any of it, and refuses it if something is wrong. The file has to start with `FPRT`, have a version it knows, end with `FEND`, match its checksum, and be the partition it asked for.

A search uses the ids and vectors right where they are in the file. Fathom asks Linux to make the file look like memory, which is called mapping it, so nothing gets copied. That's why both lists start at a multiple of 64. It's also why a saved file must never change: if one gets shorter while Fathom is using it, the program crashes.

## placement.json

This is a small index with 5 partitions on 2 shards. A shard is one server.

```json
{
  "dim": 128,
  "partitions": 5,
  "centroids": "centroids.fvecs",
  "shards": [
    {"id": 0, "addr": "127.0.0.1:7001", "groups": [0, 1]},
    {"id": 1, "addr": "127.0.0.1:7002", "groups": [1, 0]}
  ],
  "groups": {
    "0": [0, 3],
    "1": [1, 2, 4]
  }
}
```

`groups` lists the partitions in each group. Each shard lists the groups it holds, its own first and then the one it keeps a copy of. For now, every address is on the computer that saved the index.
