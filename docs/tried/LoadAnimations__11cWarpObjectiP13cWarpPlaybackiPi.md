# cWarpObject::LoadAnimations (0x80388490)

Finds or loads the animation of each playback and notes its slot.

| Variant | objdiff | Result |
|---|---:|---|
| Slots and playbacks indexed each time | 94.8% | The best plausible form, 72.2% in trial.py. 164 instructions against 163: the target walks the playbacks at +4 in the second loop, ours keeps two more registers. |
| A pointer to the playback in the second loop, or to the slot | below 94.8% | Fewer registers are saved, but the loads of the name and the settings move. |
| `found = 0` after the missing slot is cleared | 165 instructions | Gives the zero a register of its own, as in the target, but one instruction too many. |
| The settings, the event list, the name or the slot in a local, or the list by reference; the flags tested again; a helper for one playback | 161 to 169 instructions | About 60 combinations. The target works out the playback's address again for the second read of its settings, which none of them does. |

In round 14 (2026-12-31) many more forms were tried, small fakes included. The percentages are from trial.py, and the ones in brackets leave the registers out. The nearest form has all 163 instructions of the target and differs in registers and in the order of two instructions (`addi r25,r27,4`, `li r24,0`): 83.4% (99.4%). It needs all of these at once:

- `found = 0;` behind the three stores that clear the missing slot;
- `float& d = bank[slot].mDuration;` in front of the test for a second bank, with the test and the last store through it;
- `while (slot < 0) found = 0;` as the first line in that test, which GCC drops late and which makes it work out the playback's address again;
- `bank[slot].mKey` stored behind the test.

| On top of it | Match |
|---|---:|
| A pointer that walks the playbacks in the first loop | 86.5% (98.8%): the first loop has the target's registers, but its `mr` moves. |
| `if (flags * 2 & 1) flags = 0;` before or behind the first loop | 79.8% (99.4%): the registers of the flags and the slots change places. |
| Dead tests that use the slot once more | 80.1% or less, 164 instructions or the same number with other registers. |

That is a stack of odd lines and still not exact, so none of it is used.

Exact since round 15 (2026-12-31), with one small fake: a test that is never true, `if (slot < 0 && !info) found = 0;`,
behind the call that loads the animation. It needs the settings in a local ahead of `TakeSlot` and `found = 0;`
behind the stores that clear the missing slot. The percentages are from trial.py:

| Without a part of it | Match |
|---|---:|
| Without the test | 61.3%, 163 instructions |
| Without the test and the local | 68.3%, 165 instructions |
| `found = 0;` ahead of the stores | 88.0%, 162 instructions |
| The test on `found`, without the local | 98.8%, 163 instructions |
| An empty `do` and `while` in place of the test, without the local | 97.5%, 163 instructions |
