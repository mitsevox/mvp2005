# Reset script track frames

All fifteen tracks have their selected frame deactivated and their top index reset before context cleanup.

| Form | GV4E69-rev0 result |
| --- | --- |
| Indexed loop | 72.86364% objdiff. |
| Pre-tested pointer loop through the last record | 88.181816% objdiff, 24 instructions against 22. |
| Post-tested pointer loop stopping at the one-past pointer | 59.09% instruction likeness, 22 instructions. |
| Post-tested index or remaining-track count | 65.22% and 72.73% instruction likeness, respectively. |
| Post-tested pointer loop through the last record | 97.27273% objdiff, 22 instructions. |

The retained form visits the same fifteen elements and stops after advancing from the last element to the legal one-past pointer, without dereferencing it. Its only instruction difference is the unsigned pointer comparison where retail uses a signed comparison.
