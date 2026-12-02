# Unk8023ECD4__7cPlayeriP6COORD3 at 0x8023ECD4

The chooser asks for one of the four points in the occupied animation slot with
the lowest priority number below 4. The body supplies a zero vector when the
player has no scene or no selected slot. Equal priorities preserve the first
selection.

| Source form | Trial instructions | Trial similarity | Whole-unit objdiff |
| --- | ---: | ---: | ---: |
| Initialize the output, return if the scene is absent, and scan all six slots | 37 / 37 | 86.5% | 87.24% |

The scene pointer load and compare follow the zero stores in this form. The
target schedules them ahead of the stores. The loop updates and point copying
agree with the target.
