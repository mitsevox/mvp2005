# cFEDailyFinance::AddExpense (0x804CCB58)

GV4E69-rev0, `src/common/frontend/screens/fedailyfinance.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`.

- Adds the lines of one kind of expense. 242 instructions of 242, 97.5% alike, 98.8% in objdiff.
- What differs is one call, `mGrid->SetRowSelected(line, true)` for the name's line when the single
  items show: the target loads `mGrid` into r3 and the function into r9; ours loads `mGrid` into
  r11 and the offset into r3. The next call, on `grid`, is the same in both.
- No change: a local for `mGrid`; `else if (showsItems)`; an if (showsItems) of its own for each of
  the two calls; `showsItems` passed in place of true.
- Further away, alike with the target: the two calls in the other order 95.9%; the first one in a
  `do while (0)` 97.1%; behind `if (mGrid)` 93.8% (244 instructions); with `*row` for the line 95.0%,
  in both calls 91.3%; the branch with the items first 92.1%; both calls on `grid` 87.0%, both on `mGrid` 89.1%.
- The end stands twice, once for an account without items: written once behind an `if (items)` 86.4%.
- The last line is marked twice too, in `mGrid` and in `grid`: only in `grid` 232 instructions, 74.3%;
  only in `mGrid` 234 instructions, 93.7%.
- The amount of an item is read above `if (showsItems)`: read inside it 243 instructions, 76.3%.
- `ROUND_MONEY` of the whole amount of an item: without it 228 instructions, 91.1% alike.
