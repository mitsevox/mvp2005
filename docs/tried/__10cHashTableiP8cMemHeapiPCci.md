# cHashTable's constructor from a capacity (0x803779B8)

Allocates room for the entries and starts with none in use.

| Variant | objdiff | Result |
|---|---:|---|
| Members set in the body, the entries allocated as bytes | 45.3% | Kept. 24 instructions against 23: the target multiplies the capacity where it arrives, in r4, and saves only the object, in r31. Ours copies the capacity to r0 first and saves two registers. |

By `tools/match/trial.py` the kept form is 51.1% alike. These give the same 24 instructions: the
entries allocated as `Entry[capacity]`, the first two members set in an initialiser list, the size
worked out from the member, and the first two stores exchanged.
