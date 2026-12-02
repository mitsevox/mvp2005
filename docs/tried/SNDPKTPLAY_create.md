# SNDPKTPLAY_create

GV4E69-rev0, `spktplay.c`, entry `0x803B4D08`. The linked build uses the original object.

The scan for a free packet slot and a separate driver allocation check score 70.82% in objdiff. The target retains the indexed slot displacement and falls through to the success path after the driver call. The C compiler reloads or recomputes state near both checks and arranges the error paths differently.
