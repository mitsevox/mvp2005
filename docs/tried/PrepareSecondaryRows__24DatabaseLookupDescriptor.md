# DatabaseLookupDescriptor::PrepareSecondaryRows

Target `GV4E69-rev0`, `0x80091574–0x800915F0`. The routine swaps the two indexes, transiently saves the old secondary source name, copies it to the other index, then uses the original empty name before clearing the new secondary index.

Using the saved-name array and the existing empty string directly emits 30 instructions against the original 31. The standalone instruction-line comparison scores 68.9%, and the complete pinned objdiff report scores 85.935486%. The emitted frame is 32 bytes instead of 40 and computes the array address for each copy instead of holding it in r29. The empty string load also swaps order with the receiver load.

Caching both addresses in separate pointer aliases emitted 31 instructions and matched exactly under the pinned build. The native sources give no independent reason for those two aliases. The retained direct source remains a comparison partial with the original routine linked.
