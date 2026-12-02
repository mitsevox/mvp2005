# Texture EndFrame (GV4E69-rev0)

At `0x803E0458`, the texture context copies the GX framebuffer into its texture, then restores the screen filter, pixel format, and draw state. The unit builds at the EAGL `-O2 -G0` profile.

| Source form | Objdiff |
| --- | ---: |
| Static context getter used directly, texture payload chosen by a conditional expression | 93.96875% |
| Explicit device lookups and separate branches for relative and adjacent payloads | 98.46094% |
| Shared dimension helper emitted out of line | 93.53906% |

The separate branches also match the exact screen copy helper. The target keeps a private subobject address in `r28` and uses a 72-byte frame, compared with 64 bytes in the compiled source. The placement of the temporary for converting the copy offset also differs. The unit remains `NonMatching`.
