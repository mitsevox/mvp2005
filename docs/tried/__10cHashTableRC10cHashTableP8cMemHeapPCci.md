# cHashTable's copy constructor (0x80377944)

Copies the capacity and count and allocates the entries on the caller's heap.

| Variant | objdiff | Result |
|---|---:|---|
| Members copied in the body, then the allocation | 90.0% | Kept. 29 instructions on both sides. Ours keeps the source in r29 and the object in r30, the target in r30 and r31, and the two size loads are in another order. |
