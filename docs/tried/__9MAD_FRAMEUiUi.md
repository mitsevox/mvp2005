# MAD frame backing allocation

Target `GV4E69-rev0`, `__9MAD_FRAMEUiUi` at `0x8038F7C8`. The retained form scores 99.44681% in objdiff with the existing ProDG 3.9.3 object profile.

- Base and member initializers gave 99.276596%. Explicit initialization and the width-times-scaled-height size expression keep the same layout and get closer. The final mismatch is the operand and store schedule around the allocation call.
