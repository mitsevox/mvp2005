# cBatterAI::DrawChoice4SwingAngle (0x801C8DB0)

Selection 4 draws between 88 and 85, then independently negates that value if a
second unit draw fails the at-least-0.5 test. The random call operands are
batterai.cpp lines 4227 and 4229.

| Form | GV4E69-rev0 result |
| --- | --- |
| Preserve the first draw in a local and update its sign with a branch | 99.398 percent objdiff, 83 instructions. |
| Return a conditional expression using the second draw | 83 instructions and 86.7 percent likeness in trial.py. |

The branch form keeps the literal values and both call lines, the comparison and the
arithmetic. It allocates the saved receiver and integer-conversion constant to the
opposite registers.

Exact (100% objdiff) with the branch form with both draws through `cTPScene::RandomFloat`.
