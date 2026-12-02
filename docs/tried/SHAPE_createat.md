# SHAPE_createat (GV4E69-rev0)

The reconstructed image, palette and optional metadata records use the retail SHAPE fields and the target formats. The `creates.cpp` unit stays `NonMatching`.

- The current palette uses chained grayscale byte assignments and a separate alpha write. The whole function scores 87.52287% in objdiff. Both sides contain 153 instructions, with 45.8% exact instruction similarity in the trial. GCC rotates the saved shape, cursor and size registers and increments a palette pointer instead of indexing from its base.
- The palette setup still needs a source form that accounts for the target slot and cursor scheduling.
