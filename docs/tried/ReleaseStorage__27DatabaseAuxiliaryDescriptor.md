# DatabaseAuxiliaryDescriptor::ReleaseStorage

Target `GV4E69-rev0`, `0x80094F9C–0x80095178` (119 instructions). The destructor calls this method at `0x800948F8`, and slot `+0x34` of the auxiliary descriptor table at `0x8064A6C8` points to the same entry. The retail method deletes the hash and primary index first, then the secondary pair, both groups and their companions, all five slot indexes, and the tail. Each pointer is cleared after its deleting call.

The retained form in `src/common/database/database_all.cpp` scores **99.579834%** in the complete pinned objdiff report. Its closest standalone form emitted **119/119 instructions** with **93.28%** alignment when comparing instruction words with linker operands masked. That comparison retains physical register numbers. The standalone form uses `r28` where retail uses `r26` for the secondary and slot counters, including the first null stores after deleting the hash and primary index. The group traversal, branch destinations and cleanup order agree. The retail executable still links the original body.

## Preliminary forms

Separate unsigned counters in all loops with direct null guards emitted 122/119 instructions and scored 74.69%. The first sweep crossed companion and slot counter types with direct guards versus the existing two-store release helper. Both guard forms gave the same scores below, including when the neighboring constructor's field initialization order was reversed (16 compiles).

| Companion counter | Slot counter | Emitted instructions · alignment |
| --- | --- | --- |
| unsigned | unsigned | 122 · 74.69% |
| unsigned | signed | 120 · 65.27% |
| signed | unsigned | 121 · 80.00% |
| signed | signed | 119 · 75.63% |

The next 48 forms used a signed companion counter. They crossed secondary counter lifetime, spelling of the initial null value, and the group-field access shape. Each cell covers both direct and cached tail-pointer guards, which measured identically.

| Secondary counter | Initial null | First two deletes | Direct group field | Group reference |
| --- | --- | --- | --- | --- |
| Declared in each loop | literal zero | explicit guards | 121 · 80.00% | 119 · 41.18% |
| Declared in each loop | literal zero | existing helper | 121 · 80.00% | 119 · 41.18% |
| Declared in each loop | null pointer local | explicit guards | 120 · 80.33% | 118 · 53.16% |
| Declared in each loop | null pointer local | existing helper | 119 · 80.67% | 117 · 56.78% |
| Declared in each loop | constant zero local | explicit guards | 121 · 80.00% | 119 · 41.18% |
| Declared in each loop | constant zero local | existing helper | 121 · 80.00% | 119 · 41.18% |
| Initialized before deletes and reused | literal zero | explicit guards | 119 · 87.39% | 117 · 64.41% |
| Initialized before deletes and reused | literal zero | existing helper | 119 · 87.39% | 117 · 64.41% |
| Initialized before deletes and reused | null pointer local | explicit guards | 119 · 87.39% | 117 · 64.41% |
| Initialized before deletes and reused | null pointer local | existing helper | 119 · 72.27% | 117 · 53.39% |
| Initialized before deletes and reused | constant zero local | explicit guards | 119 · 87.39% | 117 · 64.41% |
| Initialized before deletes and reused | constant zero local | existing helper | 119 · 87.39% | 117 · 64.41% |

## Final loop and guard sweep

The 72 forms below use a signed inner companion counter and cross the group and slot loop forms with two pointer guards and three secondary loop placements. Every cell gives the emitted instruction count out of 119 and the standalone alignment.

- The group loop uses a reused-counter `for`, a separately declared group counter, a reused-counter `do` loop, or a reused-counter `for` with a reference to the group's index field.
- The slot loop uses a reused-counter `for`, a separately declared slot counter, or a reused-counter `do` loop.
- In each three-column set, **early** initializes the secondary counter before deleting the hash and primary index. **Late** declares it just before the secondary loop. **Do** initializes it early and uses a secondary `do` loop. The direct guard reads each first pointer from its member. The cached guard puts each first pointer in a local.

| Group loop | Slot loop | Direct early | Direct late | Direct do | Cached early | Cached late | Cached do |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Reused for | Reused for | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% |
| Reused for | Separate counter | 119 · 87.39% | 121 · 75.00% | 119 · 87.39% | 119 · 87.39% | 121 · 75.00% | 119 · 87.39% |
| Reused for | Reused do | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% |
| Separate counter | Reused for | 119 · 88.24% | 121 · 67.50% | 119 · 88.24% | 119 · 88.24% | 121 · 67.50% | 119 · 88.24% |
| Separate counter | Separate counter | 119 · 93.28% | 121 · 80.00% | 119 · 93.28% | 119 · 93.28% | 121 · 80.00% | 119 · 93.28% |
| Separate counter | Reused do | 119 · 88.24% | 121 · 67.50% | 119 · 88.24% | 119 · 88.24% | 121 · 67.50% | 119 · 88.24% |
| Reused do | Reused for | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% |
| Reused do | Separate counter | 119 · 87.39% | 121 · 75.00% | 119 · 87.39% | 119 · 87.39% | 121 · 75.00% | 119 · 87.39% |
| Reused do | Reused do | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% | 119 · 87.39% | 121 · 72.50% | 119 · 87.39% |
| Reused for, index reference | Reused for | 120 · 75.31% | 122 · 63.90% | 120 · 75.31% | 120 · 75.31% | 122 · 63.90% | 120 · 75.31% |
| Reused for, index reference | Separate counter | 120 · 75.31% | 122 · 67.22% | 120 · 75.31% | 120 · 75.31% | 122 · 67.22% | 120 · 75.31% |
| Reused for, index reference | Reused do | 120 · 75.31% | 122 · 63.90% | 120 · 75.31% | 120 · 75.31% | 122 · 63.90% | 120 · 75.31% |

The retained form uses the direct early guard column and distinct group and slot counters. Explicit early initialization reflects the retail shared zero at `0x80094FB0`, `0x80094FDC` and `0x80095008`.
