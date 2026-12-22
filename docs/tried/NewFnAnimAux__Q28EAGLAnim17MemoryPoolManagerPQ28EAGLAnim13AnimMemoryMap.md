# MemoryPoolManager::NewFnAnimAux(AnimMemoryMap*)

GV4E69-rev0, 0x803BDCFC, 0xB8 bytes. It makes the player of a loaded map. 45 instructions of 46, 94.5% alike. In the default case the target clears the upper half of the kind (clrlwi at 0x803BDD60) after it stored the kind at stack +8; ours knows that the halfword load did that already.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| Kinds 22 and 23 on one case | 44 instructions | The two become one range in the compare tree. |
| The kind passed straight from GetTypeId() | 46 instructions, but another register and a copy in place of the clrlwi | |
| The kind in an AnimTypeId first (committed) | 45 instructions, 94.5% | Only the clrlwi is missing. |
| An inline function around the call that takes an AnimTypeId, a Type, a halfword or an int | 45 instructions | The same as the committed form at best. |
