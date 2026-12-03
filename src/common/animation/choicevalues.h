// Resolves named animation assets and stores the pair of values attached to each entry.
// The list constructor at 0x8026DDE8 builds a cParsable base.
#ifndef CHOICEVALUES_H
#define CHOICEVALUES_H

#include "common/parsable.h"

class cAnimAsset;

// One entry in the 0x18-byte table indexed by the animation chooser. In progress.
struct cChoiceValueEntry {
    unsigned int mNameHash;
    cAnimAsset* mpAsset;
    float mValue8;     // 0x08: first value returned by the entry query
    float mValueC;     // 0x0C: second value returned by the entry query
    char mPad10[8];    // 0x10..0x17: entry fields unused by the setters
};

// A tuning list with one value pair per entry. In progress: the parser and other list members
// remain unrecovered.
class cChoiceValueList : public cParsable {
public:
    virtual void Parse(const char* text, int size);
    virtual ~cChoiceValueList();
    int GetEntry(int index, cAnimAsset** asset, float* first, float* second);
    void SetValue8(int index, float value);
    void SetValueC(int index, float value);

private:
    void ResolveAssets();

    int mCount;
    cChoiceValueEntry* mEntries; // 0x08: entry array indexed by the chooser
    int mExtraCount;
    unsigned char* mExtraBytes;
    char mPad14[0x30];           // Other list storage and settings.
    int mAssetsResolved;
};

#endif
