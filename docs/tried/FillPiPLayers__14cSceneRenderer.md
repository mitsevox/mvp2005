# cSceneRenderer::FillPiPLayers

Target GV4E69-rev0, 0x80321D70 to 0x803220E0. It decides which players are drawn in the small pictures of
the bases: the runner whom the picture follows and the players within 20 feet of him. The committed code is
221 instructions against 220, 69.4% alike (92.1% in objdiff). Percentages below are trial.py's.

The target takes the address of the first entry of the collider's list once, before the loops
(0x80321DF8), and adds the number times 16 to it in each loop. In the two inner loops it keeps the product
in a register and steps it by 16. The committed code makes one pointer that steps through the entries in
each loop.

| Form | Result |
| --- | --- |
| `colliders->GetEntry(k).mPlayer` and `.mDistance` (committed) | 221 instructions, 69.4% |
| The distance read before the player | 221 instructions, 69.8% |
| A reference or a pointer to the entry first, in the inner loops or in all three | 221 instructions, 69.4% |
| The first inner loop as `while (--k >= 0)` | 221 instructions, 69.4% |
| `break` first in the inner loops, when the player is out of range, in place of the `else` | 221 instructions, 59.4% |
| 240 and 57600 written in the tests | 217 instructions, 33.9% |
| `const cEntry* entries = &colliders->GetEntry(0);` before the loops, or before the loop over the entries, and `entries[j]` and `entries[k]` in all three | 224 instructions, 60.8% |
| A pointer to the first entry, made again in each place, with the number as its index | 221 instructions, 63.5% |
| A `short` as the number of the entry in the inner loops | 226 instructions, 58.7% |
| The number of entries read in each test, no `entryCount` | 224 instructions, 55.9% |
| `entry = entries; entry += k;` in the inner loops | 220 instructions, 70.5%. Not used: the two steps would be there only for the score. |
