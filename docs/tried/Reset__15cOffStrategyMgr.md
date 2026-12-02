# cOffStrategyMgr::Reset (GV4E69-rev0)

The constructor and the AI manager's role init both reset the offense's game state
through this routine. It draws new pitch chances, clears the seven steal count
entries and a separate word, then generates two independent values from 1 to 2.

The counted clear loop emits 38 instructions against 38 in retail and scores 39.68%
in objdiff. It retains the array bound from the seven consecutive retail stores.
The following comparisons use normalized disassembly from the ProDG trial compiler.

- Individual ascending assignments and a descending chain of assignments each emit
  37 instructions, 82.7% alike. GCC places the last slot store before the separate
  word clear, and reloads the low half of the file path for each random call.
- `memset` emits 34 instructions, 72.2% alike. This compiler emits a library call
  where retail has individual stores.

Retail retains the full diagnostic path in a register across both random calls.
The counted clear keeps the count reset independent of how GCC schedules the path
and stores.
