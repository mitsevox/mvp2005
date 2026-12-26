# cBallActor::RaiseCollisionEvents (0x8018D460)

270 instructions against 269, 95.7% alike, 99.29% in objdiff. Everything up to the foul pole agrees.
There, ours keeps the address of the event in a register from before the call for the ball's speed,
and the target works it out after the call. The extra instruction moves the copy of the position.

- The position set straight from `mPosition`: 263 instructions, 89.8%. The target copies it twice.
- The position copied before the event is made: 270, 90.5%.
- The position stored in the event's field instead of through the setter: 269, 96.3%. The count is
  right, but the second copy comes from registers and the target reads it from the stack.
- The speed stored in the field: 268, 94.2%. In a local of its own: 272, 94.3%.
- The setter taking the position by value: 270, 88.7%.
- One setter for the position and the speed: 270, 91.7%. A constructor that takes the position: 270,
  90.5%, or 269, 88.8% by value.
- The speed in a local and stored in the field, with the position set through the setter: 270, 95.0%;
  with both stored in the fields: 269, 95.5%. The event's address still stays in a register.
- The position through an inline that returns a copy: 266 to 273, 88.6% to 91.8%.
- An empty `do { } while (0)`, as an emptied message leaves, between the ball's velocity in a local and
  the setting of the speed: 269, 98.5%. The event's address is right with it. The start of the
  position's second copy is still in another order, and the three parts of the velocity are now loaded
  in another order too, so it is not what stood there. It is not in the source.
- 10,140 mixes of ways to copy the position, set the speed and raise the event, setters by value,
  reference and pointer among them: at most 269, 96.3%.
