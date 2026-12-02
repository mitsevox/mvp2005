# MAD column inverse transform

Target `GV4E69-rev0`, `IdctColumn` at `0x80390EC0`. The retained form scores 75.10577% in objdiff with the existing ProDG 3.9.3 object profile.

- The retained expression groups the even and odd parts and uses the target's DC-only fill and five fixed-point multiplications. The arithmetic schedule and temporary registers differ; the caller's eight direct column and row passes are exact.
