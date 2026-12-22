# cPlayer::SetTrack (0x80243954)

**92.9% (trial comparison; report 98.69%), 2026-12-22, player lane.** Same 226 instructions. Four
saved registers are numbered otherwise: the target keeps the address of the first stream pointer in
r29, the first header in r28, the slot number in r26 and the second header in r25. The first
pointer is also moved on in the register it came in.

| Source form | Normalized trial similarity |
| --- | ---: |
| the addresses of both stream pointers taken before the first `GetData` (committed) | 92.9% |
| the addresses taken where they are used | 52.3% |

About 60 forms were tried: helpers that read a header, unions and classes for the stream, and other
orders of the statements.
