# Reset__14cMovementGoal4 (0x8028ED00)

Retail restores the kind, the base and +0x5C sentinels, and clears three option words. Separate
assignments in the disassembly's store order gave 58.3% normalized instruction sequence similarity.
Grouping the three zero defaults and testing their position among the independent stores gives
91.7% sequence similarity for the earlier form. The difference was the placement of the +0x58
store relative to the other two zero stores.

Grouping all three option words in one assignment with the option at +0x60 outermost
matches the retail store order. GV4E69-rev0 objdiff now reports 100% for the function in
the NonMatching `animation_all` object.
