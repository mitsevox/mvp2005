# determineaction (GV4E69-rev0)

Chooses whether the next block of a stretched sound is copied, lengthened or shortened. It compares the timing error of a
plain copy with the error of the next splice of the recipe, then takes the smaller one.

The committed form has the target's 83 instructions: 99.40% in objdiff, 88.0% in trial.py. What differs is the
registers of the recipe pointer and the splice length. The original object stays linked.
