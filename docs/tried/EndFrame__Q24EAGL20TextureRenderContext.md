# Texture EndFrame (GV4E69-rev0)

At `0x803E0458`, the texture context copies the GX framebuffer into its texture, then restores the screen filter, pixel format, and draw state. The unit builds at the EAGL `-O2 -G0` profile.

| Source form | Objdiff |
| --- | ---: |
| Static context getter used directly, texture payload chosen by a conditional expression | 93.96875% |
| Explicit device lookups and separate branches for relative and adjacent payloads | 98.46094% |
| Shared dimension helper emitted out of line | 93.53906% |

The separate branches also match the exact screen copy helper. Referencing the private state specifically for the size query keeps the target's subobject address in `r28`, restores the 64-byte stack frame, and makes the body exact. The unit remains `NonMatching`.
