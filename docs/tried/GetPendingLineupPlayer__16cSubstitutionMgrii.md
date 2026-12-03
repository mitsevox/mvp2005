# Pending lineup lookup

`GV4E69-rev0`, entry `0x801B4368`, existing `ai_all` SN ProDG profile.

The retained source reads the pending player using the fixed club for selectors through two,
the current batting club for selector three, and the other club for higher selectors. Each
club has nine pointer slots. The measured candidate retains the target's 21 instructions and
reaches 80.47619% in objdiff. The retail keeps the incoming side in r4 for its first comparison
and uses r0 for the resolved side. The retained source preserves the same branches and accesses
with a different register schedule.

| Local source form | Normalized instruction similarity |
| --- | ---: |
| Initial resolved side, explicit batting-side flag and flip | 85.71% |
| Separate default and relative-side branches | 74.42% |
| Test the opposing-side selector before reading the batting side | 50.00% |

The canonical caller at `0x801B454C` remains exact with this member declaration.
