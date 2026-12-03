# cDatabaseTableManager::SetIndexedRowSectionWord (0x8007DD38)

The source uses the existing indexed-row lookup, converts a nonzero word to
its backing byte index, and passes 0xFF for a cleared position. It emits 36
instructions. Objdiff reports 99.72222%. The row-address addition at
0x8007DD74 uses the opposite operand order. The section store and word search
relocations resolve to the original providers.

Explicit keyed lookups with signed and unsigned row indices, typed pointer
addition, and an early return from the nonzero branch all retained the same
address-add difference. The unit remains NonMatching.
