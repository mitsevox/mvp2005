# GetThrowRatingScale at 0x8024E804

The retained form uses a named float temporary and normal array indexing. Both
the target and the trial produce the same instruction count and read the same
table. The only remaining difference in the normalized
trial is the order of the interchangeable registers in the indexed load.

| Source form | Trial instructions | Trial similarity | Full-unit objdiff |
| --- | ---: | ---: | ---: |
| Named float temporary and indexed array read | 23 / 23 | 95.7% | 99.565216% |
