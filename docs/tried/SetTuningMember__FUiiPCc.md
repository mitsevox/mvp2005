# SetTuningMember (0x8037BFCC)

Stores the text of one member of a tuning file in the registered record, read the way the member's type asks for.

The percentages after the first row are `trial.py`'s; the kept form has 97.0% there.

| Variant | Match | Result |
|---|---:|---|
| Each type stores through `mValue`, read from the list again | 99.8% in objdiff | Kept. 267 of 267 instructions: in the search through a list of choices (type 13) the target has the text in r30 and the length of a choice in r29, ours has them the other way round. |
| The list's text or the length declared in another order, or outside the loop | 97.0% | The same two registers. |
| The step to the next choice as an index, as two additions, or before the count | 97.0% | The same two registers. |
| The end of the list tested in an else | 92.9% | The branches move. |
| The choice (type 13) stored through the local `value` | 75.1% | 263 instructions: the target reads the list again for each store. |
| Every store through the local `value` | 52.0% | 225 instructions, for the same reason. |
