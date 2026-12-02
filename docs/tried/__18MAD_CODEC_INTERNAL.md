# MAD adapter construction

Target `GV4E69-rev0`, `__18MAD_CODEC_INTERNAL` at `0x8038F8FC`. The retained form scores 40.863636% in objdiff with the existing ProDG 3.9.3 object profile.

- The retained constructor initializes both circular sentinels once per list and starts with a required frame header. The target has additional intermediate sentinel stores. The constructor retains the evidenced final state.
