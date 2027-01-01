# Sprint 2: shards talk over the network

**Goal:** a shard is a real server. It answers searches over the network, and shuts down without cutting off a reply.

**Demo:** a test client searches a running shard. Then we stop the shard while it's busy, and count the replies.

## Plan

| Story | Done when |
|---|---|
| SAS-165 Messages as bytes | Every message comes back the same, and `PROTOCOL.md` is written |
| SAS-166 Frame parser | It works even if a message arrives one byte at a time |
| SAS-167 TCP connections | Two programs exchange bytes |
| SAS-168 A shard loads its partitions | It opens only its own, and refuses a damaged file |
| SAS-169 `fathom-shard` answers one client | The answers are the same as when searching the files directly |
| SAS-170 Blocking queue | A full queue refuses new work |
| SAS-171 Thread pool | 64 clients at once all get the right answers |
| SAS-172 Deadlines and `PING` | A request that's too late gets told so |
| SAS-173 Test client | It counts good, failed and cut-off replies |
| SAS-174 Clean shutdown | Stopping under load cuts off nothing |
| SAS-175 Simpler `placement.cpp` | The groups are as good as before, with less code |
| SAS-176 Decision records D1 to D8 | Each says what we chose, and why |
| SAS-177 Review and retro | The demo ran and the notes are written |

At the Sprint 1 retro we decided to walk through the demo while planning. That's how we found SAS-168 and SAS-173. Nothing could read `placement.json` yet, and nothing could show whether a reply was cut off.

## Daily check-in

**Thu 31 Dec.** Planned the sprint, and started with the messages (SAS-165). The sprint was planned for 28 to 30 December. It now ends on 1 January.

**Fri 1 Jan.** Finished the messages (SAS-165). The protocol is frozen, and a Python program written from `PROTOCOL.md` understands our bytes.
