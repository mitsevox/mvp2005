# DatabasePairedRowArray::Sort (0x8052C1C8)

Puts the games of a schedule in the order of their days and times. All 114 instructions are there. Two
loads, of the day (`lhzx`) and of the header with the time (`lwzx`), have the row's offset before its base
in the target, and the base before the offset in the compiled form. The third use of the same address, for
the copy of the row, is the same in both.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `GetRow(i)` in all three places, with `row += index` in it | 99.8% objdiff; 98.2%, 114 instructions. |
| `row = index + row` in GetRow | 98.2%, 114 instructions. |
| `return mRows[index]`, `return row[index]` or `row = mRows + index` in GetRow | 70.8%, 112 instructions. |
| `mRows[i]` in all three places | 70.8%, 112 instructions. |
| `GetDay(i)` and `GetTime(i)` of the schedule | 70.8%, 112 instructions. |
| The row in a reference | 71.7%, 112 instructions. |
| The day and the time read from the bit fields, without the getters of the row | 92.0%, 112 instructions. |
| The record in a reference | 98.2%, 114 instructions. |
| The copy of the row first | 85.1%, 114 instructions. |
| `int i` | 98.2%, 114 instructions. |
| `GetRow(i)` in the last loop too | 98.2%, 114 instructions. |
| `GetRow(i)` through an inline that takes the address, `RowAt(mRows + i)` | 70.8%, 112 instructions. The offset comes first, as in the target, but `mRows` is read once where the target copies it for each use. |
| The row walking in the inline, `row = Same(row + i)`, where `Same` is an inline that returns its argument | 74.6%, 114 instructions. |
| An empty `do { } while (0)`, as a removed debug macro leaves one, before the key or before the second key | 89.5%, 114 instructions, and 82.8%, 113. |

GCC puts the offset first when the sum is the argument of an inline function, or `this`. It copies `mRows` when the
row it is read into is changed afterwards. No form that has both was found: an iterator class with 4,160 forms of
its members, 1,440 bodies of GetRow and 816 pairs of getters gave one or the other. The first form is kept.
