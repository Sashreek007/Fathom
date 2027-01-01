# How Fathom's programs talk to each other

Fathom's programs send each other messages over TCP. This page describes every byte, so you can write a client in any language.

This is version 1. What's described here doesn't change any more. A new kind of message gets a new number, and a change to an existing one needs a new version.

Every number is sent lowest byte first. Whole numbers have no sign, and a float is a 32-bit IEEE 754 float.

## A message

TCP delivers a stream of bytes, and doesn't say where one message ends and the next begins. So every message starts with a header that says how long the rest is. The rest is called the payload.

| Part | Size |
|---|---|
| Header | 24 bytes |
| Payload | As many bytes as the header says, up to 16 MiB (16,777,216 bytes) |

The header:

| Starts at | Size | What's in it |
|---|---|---|
| 0 | 4 | `FTH1` |
| 4 | 2 | Version of the protocol, which is 1 |
| 6 | 2 | What kind of message it is, from the next table |
| 8 | 8 | Request id. The sender picks it, and the reply has the same one. |
| 16 | 4 | How many microseconds the sender will still wait. 0 means the time is up. Replies don't use it. |
| 20 | 4 | Size of the payload in bytes |

The kinds of messages:

| Number | Name | Sent by | What it's for |
|---|---|---|---|
| `0x11` | `SHARD_SEARCH` | Coordinator | Search some partitions |
| `0x12` | `SHARD_RESULT` | Shard | The answer to a search |
| `0x21` | `PING` | Coordinator | Is this shard there? |
| `0x22` | `PONG` | Shard | Yes, and this is how busy it is |
| `0x7F` | `ERROR` | Either | The message makes no sense |

These numbers are kept for later: `0x01` and `0x02` for a client's search, `0x31` and `0x32` for statistics, and `0x41` to `0x44` for adding and deleting vectors.

## SHARD_SEARCH

Asks for the `k` vectors closest to the query, in the partitions it lists.

| Size | What's in it |
|---|---|
| 4 | `k`, how many vectors to find |
| 4 | Metric: 0 for L2, 1 for inner product |
| 4 | How many partitions are listed |
| 4 | Dimension, which is how many numbers the query has |
| 4 for each partition | The partitions to search |
| 4 for each number | The query, as floats |

## SHARD_RESULT

| Size | What's in it |
|---|---|
| 4 | Status, from the table below |
| 4 | How many vectors were found |
| 8 for each vector | Their ids, closest first |
| 4 for each vector | Their distances as floats, in the same order |

A smaller distance always means closer. For L2 it's the squared distance. For inner product it's the inner product with a minus sign.

The status:

| Number | Name | What it means |
|---|---|---|
| 0 | `OK` | It worked |
| 1 | `DEADLINE_EXCEEDED` | The time was up before the search started |
| 2 | `UNAVAILABLE` | The shard is too busy |
| 3 | `BAD_REQUEST` | The request makes no sense |
| 4 | `PARTIAL` | Some shards didn't answer, so this isn't everything. Only the coordinator sends this. |

A shard only sends vectors with `OK`.

## PING and PONG

A `PING` has no payload. The `PONG` that answers it has two numbers:

| Size | What's in it |
|---|---|
| 4 | How many requests are waiting |
| 4 | How many requests the shard is working on |

## ERROR

| Size | What's in it |
|---|---|
| 4 | Status, from the same table |
| The rest | What's wrong, as text |

## What to refuse

Check a message before you use any of it. Refuse it if:

- it doesn't start with `FTH1`, or has another version
- the payload is over 16 MiB
- the payload is shorter or longer than its counts say
- the kind, metric or status is a number that isn't on this page

If the header is wrong, close the connection. You can't tell where the next message starts.

## An example

A search for the 5 closest vectors by L2, in partitions 3 and 700, with the query (1, -2, 0.5). The request id is 7 and the sender waits 50,000 microseconds, which is 50 milliseconds.

```
46 54 48 31              FTH1
01 00                    version 1
11 00                    SHARD_SEARCH
07 00 00 00 00 00 00 00  request id 7
50 C3 00 00              50,000 microseconds
24 00 00 00              36 bytes follow

05 00 00 00              k = 5
00 00 00 00              L2
02 00 00 00              2 partitions
03 00 00 00              3 numbers in the query
03 00 00 00              partition 3
BC 02 00 00              partition 700
00 00 80 3F              1
00 00 00 C0              -2
00 00 00 3F              0.5
```
