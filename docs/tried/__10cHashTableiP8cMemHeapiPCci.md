# cHashTable's constructor from a capacity (0x803779B8)

Allocates and clears the entries.

| Variant | objdiff | Result |
|---|---:|---|
| Members set in the body, a test for a zero capacity | 45.3% | Kept. The target makes the capacity in r31 without a branch; ours branches. |
