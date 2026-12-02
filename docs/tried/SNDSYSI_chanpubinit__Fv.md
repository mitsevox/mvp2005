# Sound voice-table initialization (GV4E69-rev0)

| Form | Measurement |
| --- | --- |
| Cache the output-channel count before the voice loop and multiply by the sample count before scaling for floats | 82.46875% objdiff. The count loads before the outer loop's conditional branch, and the initialization loop's registers differ. |
| Read the configured output count within the two loops and group the per-voice effects byte expression with the voice count | 91.640625% objdiff. The compiler hoists the inner count into the retail position but factors the allocation size into a single multiply. |

The voice descriptors and output-level arrays share one allocation. The retail load at `0x803AC76C` reads `1.0f` from `0x80609700` for the initial effects levels. The corrected source still measures 91.640625%. The retail body remains linked.
