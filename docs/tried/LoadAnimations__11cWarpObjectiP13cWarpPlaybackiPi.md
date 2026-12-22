# cWarpObject::LoadAnimations (0x80388490)

Finds or loads the animation of each playback and notes its slot.

| Variant | objdiff | Result |
|---|---:|---|
| Slots and playbacks indexed each time | 94.8% | Kept. 164 instructions against 163: the target walks the playbacks at +4 in the second loop, ours keeps two more registers. |
| A pointer to the playback in the second loop, or to the slot | below 94.8% | Fewer registers are saved, but the loads of the name and the settings move. |
| `found = 0` after the missing slot is cleared | 165 instructions | Gives the zero a register of its own, as in the target, but one instruction too many. |
| The settings, the event list, the name or the slot in a local, or the list by reference; the flags tested again; a helper for one playback | 161 to 169 instructions | About 60 combinations. The target works out the playback's address again for the second read of its settings, which none of them does. |
