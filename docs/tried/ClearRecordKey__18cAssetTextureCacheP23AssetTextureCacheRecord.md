# Clear the texture-cache lookup key

The target clears the three lookup words together, then clears the last-use word and owner. Its lookup compares the three key words as one group at `0x802C5450`–`0x802C548C`. Writing the three adjacent key elements first emits seven instructions with the owner clear scheduled before the key stores. This source scores 99.28571% in the full objdiff report and 85.7% in the standalone instruction-line comparison.

In the standalone comparison, owner-first assignments scored 57.1%, chained key assignments scored 57.1% or 85.7% depending on their order, and clearing the array with `memset` introduced a call and scored 16.7%. The source keeps the key assignments together, and the original routine remains linked.
