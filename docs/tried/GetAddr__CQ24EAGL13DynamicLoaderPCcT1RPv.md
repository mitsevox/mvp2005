# DynamicLoader::GetAddr (0x803E910C)

GV4E69-rev0, ProDG 3.9.3, `-O3 -G0`. Compiled as `NonMatching`: 99.916% in objdiff, 119 of 119
instructions. The one difference is a register: the target scales the hash into r9 where ours uses
r0, in the two instructions that load the first index from `hashBuckets`.

Ratios are of matching instructions (difflib, relocations masked):

| Form | Ratio |
| --- | ---: |
| the type found by a static inline that returns early (`FindType`, retained) | 0.983 |
| `entryType = end + 2; if (end[1] != 0x7F) entryType = end;` | 0.908 |
| `entryType = end + 1`, step on or fall back to `end` (GetSymbol's form) | 0.908 |
| the inline with the test turned round (`== 0x7F`, return `end + 2` first) | 0.899 |
| the inline as a conditional expression | 0.852 |
| `end[1] == 0x7F ? end + 2 : end`, or adding 2 in place | 0.852 |
| the inline stepping to `end + 1` first | 0.828 |
| the bucket array through a local pointer | 0.882 |
| no local for the symbol table (`object->symbols[i]`) | 0.678 |
| a copy of the entry | 0.559 |
| the whole search as a static inline returning bool | 0.835 |

With `FindType` in place, about 30 ways to write the hash and the first index (the hash inline or
written out, `% 256`, `& 0xFF`, a cast, an `int` or `unsigned char` index, a local for the hash or
the bucket) and 480 random combinations of them with the order of the locals and the loop's form
all give 0.983 or less.
