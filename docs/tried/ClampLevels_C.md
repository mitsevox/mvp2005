# ClampLevels_C

Retail GV4E69-rev0, 0x80398A78. The trials used the configured VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

| Source form | Normalized instruction score |
| --- | --- |
| Apply the visible-plane offset to the input pointer first | 44/50. The offset adjustments move around the lookup's loop setup and the row-advance registers differ. |
| Apply the offset to the output pointer first | 46/50. Only the input and output advance registers differ. |
| Declare separate pointers for the visible rows, vary the row increments, or move the offset calculations after the lookup loop | At most 46/50. The row-advance allocation remains different. |

The objdiff report scores the retained reconstruction at 99.6%.
