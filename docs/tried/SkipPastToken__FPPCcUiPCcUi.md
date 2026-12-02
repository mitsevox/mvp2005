# SkipPastToken

Retail `GV4E69-rev0` at `0x80379004` uses the strict unsigned span bound and preserves the offset of the first match for the cursor update.

| Form | Objdiff | Compiled size |
| --- | ---: | ---: |
| Break on a match and update the cursor after the bounded loop | 88.30556% | 132 bytes |
| Let the flag end the loop and increment on a mismatch | 64.166664% | 152 bytes |
| Update the cursor and return from inside the bounded loop | 58.0% | 128 bytes |

The retained form preserves the cursor behavior and omits the target's redundant loop flag test. The target's original 144-byte body remains linked.
