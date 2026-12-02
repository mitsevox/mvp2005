# cMoveGoal::SetDestination (0x8028B194)

The caller passes a three-float coordinate by value, prepares the argument in a separate stack slot
and consumes the returned goal in chained movement calls. Retail clears the coordinate's middle word,
copies the three words through a 0x18-byte frame, writes the goal's position, and sets the destination
marker. The natural aggregate assignment keeps those source-level effects and reaches 46.695652%
in objdiff. The unit remains unlinked.

| Source form | Pinned ProDG trial instructions | Sequence similarity |
| --- | ---: | ---: |
| Clear the by-value argument's middle component and assign the aggregate | 14 of 23 | 37.8% |
| Clear it, make a named coordinate copy, then assign that copy | 21 of 23 | 31.8% |
| Clear it and assign a coordinate copy expressed as a temporary | 21 of 23 | 31.8% |
| Clear it, then copy each component individually | 13 of 23 | 22.2% |

The named and temporary copies produce a frame but forward two registers instead of reloading all
three coordinates from it. The direct assignment remains the submitted form.
