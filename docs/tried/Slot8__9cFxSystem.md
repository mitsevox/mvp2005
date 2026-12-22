# cFxSystem::Slot8

Target GV4E69-rev0, 0x8030CCC4 to 0x8030CE18. It makes an effect ready: it works out the middle of
each emitter's colours, doubles their brightness and loads the emitters. The committed code is 75
instructions against 85, 56.2% alike (77.99% in objdiff). Percentages below are trial.py's.

The target copies the doubled colour once more, from one place on the stack to another, before it calls
cFloatColor's constructor (0x8030CD88 to 0x8030CDA8). Nothing in the committed code asks for that copy.

| Form | Result |
| --- | --- |
| Double three members of a COORD4 and pass it to cFloatColor's constructor (committed) | 75 instructions, 56.2% |
| The same with the COORD4 cast to COORD4 in the call | 85 instructions, identical. Not used: a cast to the type the value has already serves only to make the copy. |
| Copy the doubled colour to a second COORD4 and pass that | 85 instructions, 95.3%. Not used: the second name would be there only for the score. |
| Copy the cFloatColor, double its red, green and blue with a member function written for it, and pass GetColor() of the copy | 89 instructions |
| Double the members of the cFloatColor in place | 84 instructions |
| A member function that returns the doubled copy | 86 instructions |
| A helper that takes the colour by value or by reference | not identical |

A macro or an inline of EA's that turns a COORD4 into a cFloatColor would explain the copy. None is known
from the functions matched so far.
