// Animation asset lookups and value access. The file name and placement within the animation
// translation unit remain provisional.
#include "common/animation/choicevalues.h"
#include "common/animation/chooser.h"

// Releases the parsed entries and the separate auxiliary byte buffer.
cChoiceValueList::~cChoiceValueList()
{
    if (mCount) {
        mCount = 0;
        delete[] mEntries;
        mEntries = 0;
    }
    if (mExtraCount) {
        mExtraCount = 0;
        delete[] mExtraBytes;
        mExtraBytes = 0;
    }
}

// Reads the asset and its two values after resolving the list's asset names.
int cChoiceValueList::GetEntry(int index, cAnimAsset** asset, float* first, float* second)
{
    ResolveAssets();
    if (index >= 0 && index < mCount) {
        *asset = mEntries[index].mpAsset->GetAsset();
        *first = mEntries[index].mValue8;
        *second = mEntries[index].mValueC;
        return 1;
    }
    return 0;
}

// Supplies the first animation value for this entry.
void cChoiceValueList::SetValue8(int index, float value) {
    mEntries[index].mValue8 = value;
}

// Supplies the second animation value for this entry.
void cChoiceValueList::SetValueC(int index, float value) {
    mEntries[index].mValueC = value;
}

// Resolves the named assets once for this version of the list.
void cChoiceValueList::ResolveAssets()
{
    if (!mAssetsResolved) {
        for (int i = 0; i < mCount; ++i)
            mEntries[i].mpAsset = cAnimAsset::Find(mEntries[i].mNameHash);
        mAssetsResolved = 1;
    }
}
