# Base snapshot validity at 0x8025C9FC

The target rejects untaken snapshots, the combined field-context condition and a batter movement flag. It then compares the snapshot's expiry with the scene time in seconds.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Invalidity guards followed by named current time and expiry | 91.23% objdiff, 61.2% normalized instructions. The checks agree. This form has a 40-byte frame rather than 48. The target also homes the extra 3-second value and uses a different interleave of the addition and conversion. |
| Name the constant three-second duration before computing current time and expiry | 100% objdiff, 61 of 61 normalized instructions. This gives the original 48-byte frame and single-precision stack homes. |

The reconstructed function is exact. The runner unit as a whole remains NonMatching.
