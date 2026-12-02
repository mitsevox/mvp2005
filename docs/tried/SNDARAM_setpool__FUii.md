# SNDARAM_setpool (GV4E69-rev0)

The allocator uses 32-byte ARAM blocks. Pool setup reserves block zero, rounds the lower bound up and rounds the upper bound down.

| Form | Measurement |
| --- | --- |
| Clear the intermediate endpoint bit and apply the minimum with a ternary | 90.19% objdiff, 21 instructions. The compiler compares against 32 and places the compare after the endpoint store. |
| Store the byte endpoint and use an explicit minimum guard | 95.24% objdiff, 20 instructions. The 21-instruction target also clears bit 2 before storing the byte endpoint. |

The conversion to blocks discards that endpoint bit. The reason for the intermediate mask is unresolved. The source uses the byte endpoint directly, and the unit remains `NonMatching`.
