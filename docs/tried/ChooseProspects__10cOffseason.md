# cOffseason::ChooseProspects (0x805554C0)

Brings the number of top prospects back to 100. One instruction is missing: the target copies the
player to a second register at the top of the loop (`mr r26,r29`) and appends the copy to the list of
those with four stars. The compiled form appends the player itself.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `unsigned int player`, appended as it is | 99.6% objdiff; 91.6%, 255 instructions of 256. |
| `int player` | 91.6%, 255 instructions. |
| A second variable for the player from the read of the stars on, an `int` or an `unsigned int` | 91.6%, 255 instructions. |
| `player` declared before the loop with 0 as its first value | 91.6%, 255 instructions. |
| The player asked for again with `GetPicked` for each Append | 83.8%, 264 instructions. |
| `IsFull` for both lists, or inside the test of the stars | 91.6%, 255 instructions. |
| No `IsFull`; Append tests it again | 91.6%, 255 instructions, but a player for the full list then skips the test for four stars, which the target makes (0x805556F8). |
| A switch over the stars | 91.2%, 255 instructions. |
| A pointer to the list, and one Append | 75.3%, 254 instructions. |
| The count of the prospects declared after the lists | 70.7%, 256 instructions. |

The first form is kept.
