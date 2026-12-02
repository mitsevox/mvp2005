# EAGL::ProfilerRegion::ProcessRegion (0x803E24C0)

GV4E69-rev0, ProDG 3.9.3, `-O2 -G0`. The target saturates the inactive-frame
count at 32, updates the cycle and display peaks, and replaces both values
at the current slot in the 32-frame window.

- Writing the updates directly through `mHistory` and computing the display
  value as one expression gives 80.87324% in objdiff.
- Using `History::Record` to replace the slot and update both totals, with the
  normalization spelled before scaling the display value, gives 82.676056%.

The target converts the current count twice: once before the zero-frame
branch and again after setting up the history update. In that update it
forms the `History` base at this+4 and reloads the totals after storing their
subtractions. The source still differs in conversion scheduling and how
the indexed addresses are computed. The window update remains partial.
