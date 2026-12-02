# AEMS compatibility registration (GV4E69-rev0)

The packed class table is bound to CSIS after each encoded interface name
is resolved relative to the descriptor.

| Form | Measurement |
| --- | --- |
| Interpret the encoded names as offsets from a character pointer | 99.333% objdiff, 75 instructions. Five additions have reversed operands. |
| Resolve the serialized names as 32-bit addresses, then use normal typed indexing for the class table | 99.867% objdiff, 74 of 75 instructions alike in the trial. The final difference is the class record's address addition. |
| Use integer address arithmetic to index the already-typed class table | 75 of 75 instructions in the trial. Discarded because it serves only to choose an instruction operand order. |

The typed class record traversal remains in source.
