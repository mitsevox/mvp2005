# cWarpObject::LoadAnimations (0x80388490)

Finds or loads the animation of each playback and notes its slot.

| Variant | objdiff | Result |
|---|---:|---|
| Slots and playbacks indexed each time | 94.8% | Kept. 164 instructions against 163: the target walks the playbacks at +4 in the second loop, ours keeps two more registers. |
| A pointer to the playback in the second loop, or to the slot | below 94.8% | Fewer registers are saved, but the loads of the name and the settings move. |
