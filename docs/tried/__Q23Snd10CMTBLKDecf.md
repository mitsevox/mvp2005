# Snd::CMTBLKDecf constructor (GV4E69-rev0)

The constructor starts the MT codec at version 1 with no packet, no seed samples and no buffered frames.

| Form | Measurement |
| --- | --- |
| Clear the seed flag first and reset the header flag after the two seed halfwords | 83.33% trial likeness, 12 instructions. The compiler hoists the header reset over the other stores. |
| Reset the header flag before the seed halfwords and clear the seed-present flag first | 75.00% trial likeness, 12 instructions. The compiler hoists the second seed store ahead of the codec version store. |
| Move one initialization at a time earlier or later in the assignment sequence | Best trial likeness was 91.67%, 12 instructions, with the seed-present reset last in source and the header reset before the two seed samples. No tested ordering reproduced every store. |
| Retain that assignment order with the supported codec-state fields | 83.33% objdiff, 12 instructions. The header-reset store is scheduled before both seed halfword stores. |
