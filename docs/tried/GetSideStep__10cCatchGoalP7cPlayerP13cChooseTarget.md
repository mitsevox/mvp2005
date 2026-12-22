# cCatchGoal::GetSideStep (0x80281078)

**406 of 406 instructions, 97.3% alike (trial.py), 99.7% in the report, 2026-12-22, animation
lane.** Only the cross product near the end differs: six of its loads and products use the
floating point registers in another order, and two of the products have their factors swapped.

- **Tried for the cross product** (all 406 instructions unless noted): the way to the point in a
  local (89.7%), and before the forward direction (86.5%); the factors swapped (90.9%), with the
  way in a local (88.7%) and with the way turned around (90.4%); the product written out by
  components (400, 84.6%); the first length stored and then divided (405, 83.8%).
