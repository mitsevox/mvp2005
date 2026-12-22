# Trailing steal update at 0x802683CC

The update handles an active steal after checking the other three steal records for a blocking runner.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Fixed-start bottom-tested traversal and a negated movement-state field | 97.10526% objdiff. The traversal and branch agree. ProDG normalizes the final bool argument with xor and extract; retail uses a condition-register extraction. |

The runner unit remains NonMatching.

Exact (100% objdiff) with the flag read through `GetFlag04_2()`, which returns an int.
