# SymbolPool::Search (0x803E9F50)

**Not committed; stays in asm. Best plausible form 78.3% (trial.py; the match as the loop test, below), 2026-12-01, EAGL lane.**
70 instructions. The target probes from the name's hash like RemoveSymbol, but it is laid out
as a rotated loop whose test is the match itself: the entry jumps straight to the match test,
the "give up" check and the step come before it, and the give-up path (found = false, return 0)
sits after the found path. After strcmp succeeds the target reads the slot again, and a null
slot there goes back to the step rather than out of the loop.

**Exact (70/70) in trial, not kept.** The form below matches every instruction, but its loop
test checks the slot for null twice, and it needs a goto to put the give-up path last. The
second null check is there only for the codegen, so it fails the plausibility test
(docs/fidelity.md):

    while (mpSymbolTable[position] == 0 || strcmp(name, NAME(position)) != 0 ||
           mpSymbolTable[position] == 0) {
        if (tries > mTableLength)
            goto notFound;
        if (++position >= mTableLength)
            position = 0;
        tries++;
    }
    SymbolEntry* entry;
    entry = mpSymbolTable[position];
    found = true;
    return entry->Address;
    notFound: found = false; return 0;

**Tried (trial.py):**
- `for (;;)` with the match and its own null check first, then the give-up check and the step
  (RemoveSymbol's shape with the found path inside): 66.7; the same with `break` and the
  give-up path after the loop: 66.7;
- `while (tries <= mTableLength)` with the match inside, as a `while` or a `for`: 59.4;
- an outer `for (;;)` around RemoveSymbol's inner `while` and the null check: 69.5; the same
  with the give-up as a goto to the end: 70.9;
- the match as the loop test (two conditions) with an `entry` set in a third: 78.3 (goto to the
  give-up path) and 65.2 (a `tries <= mTableLength` test after the loop);
- the double null check with the found path reading the slot again after `found = true`: 90.1.

**Tried 2026-12-22 (trial.py, `-O3 -G0`):**
- `while (<match fails> || slot == 0)` with the give-up path inside the loop: 70 instructions, 94.3.
  Only the place of the give-up path differs: ours follows the first early return, the target's is
  at the end;
- a `do`/`while` around RemoveSymbol's inner loop: 71 instructions, 87.9;
- an inline helper returning the matching slot: 69 instructions, 83.5.
