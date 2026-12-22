# AllocateFromHeapSlot (0x8037704C)

Allocates from the small-object pool of a numbered heap, or from the heap itself. The pool's Allocate and its helpers are inline.

| Variant | objdiff | Result |
|---|---:|---|
| Helpers that index the lists, the list returned through a reference | 94.6% | Kept. 106 instructions against 107: the target writes the list's index through its address in r10 before it reads the free list, ours writes it to the stack slot directly and later. |
| A pointer that walks the block sizes | 93.0% | The size loop loses its index. |
| The list returned by value, or worked out in Allocate itself | 86.7% | No write to the stack slot before the first test. |
