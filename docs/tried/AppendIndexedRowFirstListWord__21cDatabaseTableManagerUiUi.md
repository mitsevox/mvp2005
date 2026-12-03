# cDatabaseTableManager::AppendIndexedRowFirstListWord (0x8007E598)

The retained form resolves the keyed row through the existing inline `GetRow`,
converts the backing-word ordinal to a byte, and writes it to the first list if
the count is below capacity. It emits 32 instructions. Objdiff reports
99.6875%. The only difference is the operand order of the row address addition
at 0x8007E5CC. Both calls resolve to the original providers.

Naming the row as a pointer or reference, expanding the typed key lookup, and
using a signed or unsigned index left the same difference. Repeating the indexed
row expression at both uses changes the address scheduling and adds an
instruction. The unit remains NonMatching.
