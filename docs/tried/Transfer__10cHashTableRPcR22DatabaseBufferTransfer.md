# cHashTable::Transfer (0x80378290)

Writes the table to a buffer, or reads it back.

| Variant | objdiff | Result |
|---|---:|---|
| Two loops with one counter each | 98.3% | Kept. The target keeps a zero in r29 next to the counter in r28; ours uses the counter for both. The store of the moved position is also one instruction later. |
