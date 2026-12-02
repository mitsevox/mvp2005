# Stadium transform marker insertion

`GV4E69-rev0`, 0x80185728, the existing `ai_all` SN GCC 2.95 profile.

The retained source indexes the next free marker directly and scores **93.37209%** with objdiff.
It copies and terminates the 32-byte name, saves the resource and position, and increments the
count only when there is room. The output uses an indexed `stwx` for the resource pointer where
retail uses an address addition followed by a displacement store. The address addition for
the name terminator also has its operands reversed.

| Source form | Instructions | Trial similarity |
| --- | ---: | ---: |
| Direct repeated indexing | 43 | 88.4% |
| Cache the name pointer for both copying and terminating the string | 41 | 59.5% |
| Reuse a record reference for the resource and position stores | 40 | 72.3% |
| Reuse a record reference for the entire insertion | 34 | 20.8% |
| Introduce a record pointer only for the resource store | 43 | 97.7% |
| Give the terminator and resource store their own one-use pointers | 43 | 100% |

Trial scores use the normalized instruction comparison in `tools/match/trial.py`. The final two
forms were discarded because the separate one-use pointers served only to change instruction
selection.
