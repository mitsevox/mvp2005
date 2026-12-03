# DatabaseAuxiliaryDescriptor::PrepareSecondaryRows

`GV4E69-rev0`, `0x8009532C–0x80095460` (77 original instructions). The native entry at table `0x8064A6C8` slot `+0x44` exchanges both groups and the first two slot indexes. It copies four original source names before calling the secondary clear slot at `0x80095448`.

The retained source in `src/common/database/database_all.cpp` scores **91.987015%** in the complete pinned objdiff report. The source keeps the aggregate exchanges before copying the names. After the exchange, each name moves from the primary index to its corresponding secondary index, and the primary name becomes empty. The original body remains linked.

The raw standalone trials below compare normalized instruction alignment, with the emitted count alongside the percent. The sweep crossed 16- and 20-byte temporaries, three declaration orders, direct member loads versus a cached first-name pointer, and four spellings of the group exchange. The declaration-order column describes whether the scratch array was declared immediately before the group temporary, immediately after it, or after the group exchange.

| Scratch bytes | Scratch declaration | Name access | Copy init | Assignment | Copy ctor | Fixed-size copy |
| --- | --- | --- | --- | --- | --- | --- |
| 16 | before group temporary | direct | 76 · 67.97% | 76 · 67.97% | 76 · 67.97% | 76 · 67.97% |
| 16 | before group temporary | cached first name | 80 · 52.23% | 80 · 52.23% | 80 · 52.23% | 80 · 52.23% |
| 16 | after group temporary | direct | 77 · 53.25% | 77 · 53.25% | 77 · 53.25% | 77 · 53.25% |
| 16 | after group temporary | cached first name | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% |
| 16 | after exchange | direct | 77 · 53.25% | 77 · 53.25% | 77 · 53.25% | 77 · 53.25% |
| 16 | after exchange | cached first name | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% |
| 20 | before group temporary | direct | 76 · 60.13% | 76 · 60.13% | 76 · 60.13% | 76 · 60.13% |
| 20 | before group temporary | cached first name | 80 · 47.13% | 80 · 47.13% | 80 · 47.13% | 80 · 47.13% |
| 20 | after group temporary | direct | 77 · 48.05% | 77 · 48.05% | 77 · 48.05% | 77 · 48.05% |
| 20 | after group temporary | cached first name | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% |
| 20 | after exchange | direct | 77 · 48.05% | 77 · 48.05% | 77 · 48.05% | 77 · 48.05% |
| 20 | after exchange | cached first name | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% | 81 · 44.30% |

A follow-up kept the declaration after the group temporary and used a 16-byte scratch array. It compared the existing empty-name label, a direct literal, a named constant pointer, and separate scratch scopes.

| Empty name and scratch form | Emitted instructions · alignment |
| --- | --- |
| existing empty label | 77 · 53.25% |
| named pointer to existing empty label | 78 · 59.35% |
| separate scratch scopes with existing label | 77 · 53.25% |
| direct empty literal | 77 · 55.84% |
| named pointer to an empty literal | 78 · 59.35% |
| separate scratch scopes with an empty literal | 77 · 55.84% |

The named pointer to the existing empty-name label gives the retained form. It conveys the shared source of the empty names while preserving the original address. Register allocation and aggregate-copy scheduling account for the remaining differences. The existing index layout bounds its inline source-name prefix at 16 bytes, and each observed original source name fits the local scratch array. The full capacity of the stored name remains unresolved.
