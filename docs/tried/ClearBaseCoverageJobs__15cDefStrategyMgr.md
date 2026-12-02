# cDefStrategyMgr::ClearBaseCoverageJobs

The routine at 0x801AB2EC clears the three base-coverage job words beginning at +0x2C. The caller at 0x801AA05C runs it with the rest of the strategy reset.

| Source form | Result |
| --- | --- |
| Bounded loop over the three base jobs | 36.736843% in objdiff and 21.4% instruction similarity in trial.py, using 9 compiled instructions versus 19 in retail. |

The compiled loop uses CTR and steps an array byte index. Retail homes the index at sp+8, compares it with 3 when incrementing, and compares it with 2 to end the loop. Whether the bounded increment came from the game's base-index type is unresolved. The simple loop preserves the observed writes.
