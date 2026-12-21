# CPU batter decision for a wide pitch (0x801D094C)

The retained source checks the active strategy first, then checks each component of the target.
A successful first draw enables the decision and a second draw chooses its immediate or delayed
timing. This scores 88.20473% in the GV4E69-rev0 report. The focused comparison shows a different
stack frame, branch layout for the inline strategy check, and random setup schedule.

Exact (100% objdiff) with the flag declared before the target, a mutable 0.15 chance, stores in each arm, and `HasStrategyFlag` with an early return. A const chance stayed in a register.
In trial.py: a const chance 76.9% alike, the literal 0.15 in the comparison 70.6%, the target declared before the flag 96.9%.
