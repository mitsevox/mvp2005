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

A second look, with changes in the collider manager's class as well. The third column is the share of equal
lines when the names of r14 to r31 are left out, worked out by a script of our own, not by trial.py; the
committed code has 91.2% there.

| Form | Instructions | Registers aside |
| --- | --- | --- |
| `const cEntry* GetEntries() const { return mEntries; }` in the class, and `colliders->GetEntries()[j]` and `[k]`. The three loops count and step as the target's do, but the address is still made again in each | 221 | 91.6% |
| The entries and their number as a list object inside the manager (at 0x28), reached through a reference: `list.GetEntries()[j]` or `list.GetEntry(j)` in the outer loop and `list.mEntries[k]` in the inner ones. The address is made once, but the number is read through it and the outer loop steps a pointer | 220 | 95.9%, the best |
| 900 drawn at random out of all mixes of: the entries as a local pointer, the list, or the manager itself; element by index, by accessor or by `*(entries + k)`; the entry as a reference, a pointer, a copy, one pointer for all loops, or none; `j` and `k` declared inside or outside of the loops; an unsigned number of entries. Not all of them compile | | 95.9% at most |
