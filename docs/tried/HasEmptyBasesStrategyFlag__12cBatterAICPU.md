# CPU batting strategy with empty runner slots (0x801D3798)

The inline strategy query and three existing scene player queries score 51.75472% on
GV4E69-rev0. Retail calls GetPlayer out of line for slots 10 through 12. The canonical project's
inline declaration expands those lookups with constant indices, removing the calls and their
register saves. Existing consumers depend on the inline form.

Exact (100% objdiff) with three out-of-line `GetPlayer(ePlayerSlot)` calls kept as bools, one OR and its negation, and `HasStrategyFlag` with an early return.
Returning the negated OR directly gives 50 instructions against 53 and 89.3% in trial.py.
