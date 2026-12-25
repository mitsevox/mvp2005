# SNDAEMS_addmodulebank (GV4E69-rev0)

Adds a bank of sound events: its two sample banks, the block that stays in memory, and the connections of its events.

The committed form scores 90.51% in objdiff and 70.3% in trial.py, 109 instructions for the target's 110. The target keeps the offset
of the second sample bank in a register of its own although it is equal to the size so far, and it reaches the clean-up with a
plain conditional branch where ours jumps over a jump. Both `goto fail` lines and the block around the second half are part of
the form that comes closest.
