# cDatabaseTableManager::ExtendedDescriptor::PrepareSecondaryRows

`GV4E69-rev0`, `0x80095EE4–0x80095FE4` (64 original instructions). The native entry at table `0x8064A650` slot `+0x44` exchanges both groups. It copies three original source names before calling the secondary clear slot at `0x80095FCC`.

The retained source in `src/common/database/database_all.cpp` scores **92.781250%** in the complete pinned objdiff report. The source keeps the aggregate exchanges before copying the names. After the exchange, each name moves from the primary index to its corresponding secondary index, and the primary name becomes empty. The original body remains linked.

The raw standalone trials below compare normalized instruction alignment, with the emitted count alongside the percent. The sweep crossed 16- and 20-byte temporaries, three declaration orders, direct member loads versus a cached first-name pointer, and four spellings of the group exchange. The declaration-order column describes whether the scratch array was declared immediately before the group temporary, immediately after it, or after the group exchange.

| Scratch bytes | Scratch declaration | Name access | Copy init | Assignment | Copy ctor | Fixed-size copy |
| --- | --- | --- | --- | --- | --- | --- |
| 16 | before group temporary | direct | 63 · 66.14% | 63 · 66.14% | 63 · 66.14% | 63 · 66.14% |
| 16 | before group temporary | cached first name | 66 · 50.77% | 66 · 50.77% | 66 · 50.77% | 66 · 50.77% |
| 16 | after group temporary | direct | 64 · 51.56% | 64 · 51.56% | 64 · 51.56% | 64 · 51.56% |
| 16 | after group temporary | cached first name | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% |
| 16 | after exchange | direct | 64 · 51.56% | 64 · 51.56% | 64 · 51.56% | 64 · 51.56% |
| 16 | after exchange | cached first name | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% |
| 20 | before group temporary | direct | 63 · 56.69% | 63 · 56.69% | 63 · 56.69% | 63 · 56.69% |
| 20 | before group temporary | cached first name | 66 · 44.62% | 66 · 44.62% | 66 · 44.62% | 66 · 44.62% |
| 20 | after group temporary | direct | 64 · 45.31% | 64 · 45.31% | 64 · 45.31% | 64 · 45.31% |
| 20 | after group temporary | cached first name | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% |
| 20 | after exchange | direct | 64 · 45.31% | 64 · 45.31% | 64 · 45.31% | 64 · 45.31% |
| 20 | after exchange | cached first name | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% | 67 · 39.69% |

A follow-up kept the declaration after the group temporary and used a 16-byte scratch array. It compared the existing empty-name label, a direct literal, a named constant pointer, and separate scratch scopes.

| Empty name and scratch form | Emitted instructions · alignment |
| --- | --- |
| existing empty label | 64 · 51.56% |
| named pointer to existing empty label | 65 · 72.87% |
| separate scratch scopes with existing label | 64 · 51.56% |
| direct empty literal | 64 · 53.12% |
| named pointer to an empty literal | 65 · 72.87% |
| separate scratch scopes with an empty literal | 64 · 53.12% |

The named pointer to the existing empty-name label gives the retained form. It conveys the shared source of the empty names while preserving the original address. Register allocation and aggregate-copy scheduling account for the remaining differences. The existing index layout bounds its inline source-name prefix at 16 bytes, and each observed original source name fits the local scratch array. The full capacity of the stored name remains unresolved.
