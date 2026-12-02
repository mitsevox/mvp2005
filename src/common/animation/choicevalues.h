// The list whose entries supply two separate animation values. In progress: the list constructor
// at 0x8026DDE8 builds a cParsable base. Only its first array pointer and entry layout are used here.
#ifndef CHOICEVALUES_H
#define CHOICEVALUES_H

#include "common/parsable.h"

// One entry in the 0x18-byte table indexed by the animation chooser. In progress.
struct cChoiceValueEntry {
    char mPad00[8];    // 0x00..0x07: identity and asset words unused by the setters
    float mValue8;     // 0x08: first value returned by the entry query
    float mValueC;     // 0x0C: second value returned by the entry query
    char mPad10[8];    // 0x10..0x17: entry fields unused by the setters
};

// A tuning list with one value pair per entry. In progress: only the field prefix used by the
// setters is declared, for calls on existing lists. Retail has concrete Parse and destructor slots.
class cChoiceValueList : public cParsable {
public:
    void SetValue8(int index, float value);
    void SetValueC(int index, float value);

private:
    char mPad04[4];              // 0x04: count word unused by the setters
    cChoiceValueEntry* mEntries; // 0x08: entry array indexed by the chooser
};

#endif
