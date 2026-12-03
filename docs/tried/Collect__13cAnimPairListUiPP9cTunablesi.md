# cAnimPairList::Collect (0x80385220)

Retail collects the resolved record payloads of one hash run. A nonzero capacity limits the number copied. Without a map it stores the default record and returns whether one exists.

| Variant | Instruction similarity | Result |
|---|---:|---|
| Map branch first, guarded countdown loop | 79.6% | Retained. All 49 instructions have the retail shape, but the count and output cursor use opposite saved registers. Full objdiff reports 98.87755%. |
| Map branch first, countdown loop conditioned on greater than zero | 77.6% | Adds a count move before the guard and changes the loop's terminating branch. |
| Early default return | 55.1% | Emits the default block ahead of the hash-run block and retains the exchanged saved registers. |

The unit's pinned compiler profile and original function extent are unchanged. The object remains `NonMatching`.
