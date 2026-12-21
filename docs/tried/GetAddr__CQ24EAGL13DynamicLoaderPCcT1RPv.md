# DynamicLoader::GetAddr (0x803E910C)

GV4E69-rev0, ProDG 3.9.3, `-O3 -G0`. Compiled as `NonMatching`: 97.857% in objdiff, 119 of 119
instructions. The lookup, the string ("Bad i value", the target's own text, 0x8060D86C) and the
search callback agree. Two address computations differ. The target scales the hash into r9 where
ours uses r0. It also adds the symbol table's address to `i * 16` a second time after the two
string compares, where ours computes the sum once before `strlen` and keeps it in r28.

Ratios are of matching instructions (difflib, relocations masked):

| Form | Ratio |
| --- | ---: |
| `entryType = end + 2; if (end[1] != 0x7F) entryType = end;` (retained) | 0.908 |
| `entryType = end + 1`, step on or fall back to `end` (GetSymbol's form) | 0.908 |
| `end[1] == 0x7F ? end + 2 : end`, or adding 2 in place | 0.852 |
| hash in a static inline, `% 256`, `& 0xFF`, an `int` or `unsigned char` hash or index | 0.908 |
| the bucket array through a local pointer | 0.882 |
| `(symbols + i)->`, a reference to the entry, the entry in a pointer, nested ifs, a `for` loop | 0.908 |
| the name through a static inline | 0.908 |
| no local for the symbol table (`object->symbols[i]`) | 0.678 |
| a copy of the entry | 0.559 |
| the whole search as a static inline returning bool | 0.835 |

At `-O2 -G0` the retained form gives the same 0.908.
