# GCDriver::OpenFile

GV4E69-rev0, `0x803F7958..0x803F7BE8`, `gc_driver.cpp`, pinned Realmemcard profile.

| Form | Instruction likeness |
|---|---:|
| Initialize the file index before the SDK-open retry loop | 88.41% normalized, 164 of 164 instructions |
| Initialize that index when a Sports Bio lookup is performed | 99.57317% objdiff, 164 of 164 instructions |
| Reorder initial declarations and test a signed block count, a named CARDFileInfo pointer, and an integer translation flag | Best 92.07% normalized with helper relocation names aligned, 164 of 164 instructions |

The retained form preserves the raw and buffered paths, including header checks and rejection cleanup. It still allocates different registers to the return handle, the result-conversion flag, and the creation block count and SDK handle. The original routine stays linked.
