# AllocateFromHeapSlot (0x8037704C)

Allocates from the small-object pool of a numbered heap, or from the heap itself. The pool's Allocate and its helpers are inline (heapregistry.h). Exact since 2026-12-31 through one labelled fake match, a volatile reference in the helper's parameters. EA's own form is still open.

The target writes the number of the list to the stack with a plain store, tests the list, and reads the number back behind the call. The percentages are from trial.py. The target has 106 instructions.

| Variant | Match | Result |
|---|---:|---|
| `FindListForSize` indexes `mBlockSize`, the list returned through an `int&` by one helper | 86.4% | 107 instructions. The number is written through its address in r10. |
| The same with `blockSize`, a pointer to the sizes, indexed | 87.3% | 107 instructions. The size loop is right: `lwzu` through r9. |
| `blockSize`, the number through an `int&` behind the read of the list, and a local for it after the test | 78.1% | 104 instructions. |
| The same with `volatile int&` as the parameter (used, `// FAKEMATCH:`) | exact | 106 instructions. |
| The volatile parameter with `mBlockSize` indexed | 98.1% | 106 instructions. The registers of the size loop differ. |
| A pointer that walks the block sizes | 93.0% in objdiff | The size loop loses its index. |
| The list returned by value, or worked out in Allocate itself | 86.7% in objdiff | No write to the stack slot before the first test. |

About 1,800 other forms were tried: pointer or reference, index or list, one helper or two, the number in a small class. A class with a destructor or a copy constructor of its own also keeps the number on the stack with plain stores, but nothing in the binary names one.
