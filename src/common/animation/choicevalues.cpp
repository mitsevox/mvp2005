// Writes the pair of values read back when choosing an animation (0x8026DEF4). The file name
// and placement within the animation translation unit remain provisional.
#include "common/animation/choicevalues.h"

// Supplies the first animation value for this entry.
void cChoiceValueList::SetValue8(int index, float value) {
    mEntries[index].mValue8 = value;
}

// Supplies the second animation value for this entry.
void cChoiceValueList::SetValueC(int index, float value) {
    mEntries[index].mValueC = value;
}
