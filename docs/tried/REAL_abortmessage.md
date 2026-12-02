# REAL_abortmessage

GV4E69-rev0, `src/realcore/realsystem/abortmsg.cpp`, 0x804002BC,
ProDG 3.9.3 with the existing RealSystem profile.

- Starting the variadic cursor before the null-format check scored 81.34545%
  in objdiff. The compiler stores the cursor before the message and copies
  it before the null check.
- Limiting the variadic cursor to the format branch gives 86.58182% in
  objdiff. The candidate still places the cursor copy beyond the message
  and shares the message-pointer calculation across both branches.
- Giving the output a named pointer used 54 instructions against 55,
  scoring 77.1% in trial.py. The cursor and saved message pointer still
  differed from the target.
