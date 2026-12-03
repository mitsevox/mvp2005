# SNDPKTPLAYI_freeframes

GV4E69-rev0, `spktplay.c`, entry `0x803B5738`. The linked build uses the original object.

Updating the callback record through an entry pointer scores 92.59% in objdiff. The target writes the frame count word before the slot halfword. The trial schedules the halfword store first and otherwise has the same instruction sequence.

Setting both callback identifiers before assigning the frame payload emits the
target's 27 instructions under the same pinned profile. Objdiff reports 100%.
