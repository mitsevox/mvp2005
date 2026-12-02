# SetDestination__14cMovementGoal4G6COORD3 (0x8028ED30)

The caller supplies a COORD3 by value. Retail zeroes the copied argument's y and uses two aggregate
copies, one to save the outer destination and one to supply the inner request. Direct aggregate
assignment compiles to 34 instructions versus 40, with no first stack copy. Naming a separate
projected copy gives 39 instructions but selects different registers and moves several stores
(17.7% normalized instruction sequence similarity versus direct assignment's 43.2%). The natural
direct form stays in the source.

The submitted source measures 69.15% in GV4E69-rev0 objdiff and remains in the
NonMatching `animation_all` object.
