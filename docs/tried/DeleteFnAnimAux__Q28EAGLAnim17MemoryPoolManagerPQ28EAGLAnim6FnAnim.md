# MemoryPoolManager::DeleteFnAnimAux

GV4E69-rev0 at `0x803BE0FC`, `0x88` bytes. The embedded quaternion, position and palette players share their loaded map's storage. For a separately allocated player, the pool runs its virtual destructor and recycles the storage under the original allocation kind.

- Separate early checks reproduce the three distinct kind branches. A combined boolean test folds the adjacent kinds 22 and 23 into a range, and a switch introduces a range branch.
- Retail reads the kind's low halfword at `0x803BE154` after the destructor call. Reading the C++ member at that point gave an instruction match but accessed the object after its lifetime had ended. Saving the kind before destruction keeps it in a saved register. This changes the register allocation and generates a halfword mask in place of the later load.

The retained form scores **91.7647%** in the full objdiff report. The retail executable continues to link the original assembly.
