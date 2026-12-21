# cBatterAIUnk8::Reset (0x801D7918)

The routine clears all nine labels and writes the duplicate-free secondary index list
5, 1, 7, 3, 0, 4, 6, 2, 8. Both the batter constructor and Init call it before using the boxes.

| Form | GV4E69-rev0 result |
| --- | --- |
| One clearing loop and layout-order index assignments | 59.4688% objdiff, 26 instructions against 32 in the single-function trial. |

Retail mixes indexed stores for the first, second, third and fifth secondary indices with
ordinary immediate-offset stores for the rest.

Exact (100% objdiff) with the clearing loop, then an inline setter taking the index, called in the order 6, 7, 8, 3, 4, 5, 0, 1, 2. A setter taking the key instead of the index did not match.

The order is needed: the same setter called for 0 to 8 in turn is 46.9% alike in trial.py. It follows the grid
the nine entries make. The boxes `Unk801D7AC4` sets put entries 0 to 2 in the column with x from -1 to -1/3, top to
bottom, 3 to 5 in the middle column and 6 to 8 in the column from 1/3 to 1, so the calls go column by column, highest
x first.
