# SFILTER_unpackpf (GV4E69-rev0)

The PCM packet filter releases frames from the preceding request, refills its packet when needed, and returns how many frames the new request consumed.

| Form | Measurement |
| --- | --- |
| Check the requested frame count in a while loop | 44.79% objdiff, 75 instructions. The refill path moves after the conversion block. |
| Reject empty requests first and process the remaining positive frame count in a do-while loop | 99.21% objdiff, 76 instructions. The compiler doubles the typed sample index with `add`; retail uses `slwi`. |

The source keeps signed 16-bit sample indexing. The unit remains `NonMatching`.
