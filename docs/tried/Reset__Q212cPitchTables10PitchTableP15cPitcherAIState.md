# Per-side pitch table reset

GV4E69-rev0 `0x8022FE34`. The reset supplies the owning state, clears the count and group words,
and restores each pitch and weighted-choice record to its initial values. It leaves the choice
count at +0x1DC and the unmodeled tail alone.

The submitted loop with named fields measured 65.41936% in objdiff, with 62 instructions on
each side. The compiler allocates two fewer nonvolatile registers and schedules the independent
field stores and address calculations differently. The constructor that calls this reset is exact.

Exact (100% objdiff) with the entry's constructor calling an inline `Reset` that is defined after the class, and the loop calling `mEntries[i].Reset()`.
