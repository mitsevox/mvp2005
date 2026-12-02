# GCInterface::UpdateTaskFindFile (GV4E69-rev0, 0x803F2000)

| Form | Measured result |
| --- | --- |
| Advance the fixed directory request directly, resetting its secondary state after the first search | 144/144 instructions, 95.14% sequence agreement in trial. The retained build scores 96.604164% in objdiff. The first-search transition materializes the state and request address differently, and the final formatting zero is scheduled earlier. |
| Calculate the next phase in a local variable before writing the transition | 143/144 instructions, 86.41% sequence agreement. This eliminates a target address materialization and shifts the following branch destinations. |
| Clear the secondary state inside each first-search result branch | 146/144 instructions, 84.14% sequence agreement. It expands the no-file arm of the transition. |

All tested forms preserve the first/next directory search and the option to publish each file reply. The implicit assignment uses the same complete reply extent as retail and preserves the destination's virtual table. The original worker and Find implementation remain in the linked unit.
