#ifndef UNK_STRINGPREFIXLIST_H
#define UNK_STRINGPREFIXLIST_H

// Advances through the shared starting substring of adjacent string entries. In progress.
class cStringPrefixList {
public:
    int FirstInPrefix(int index) const;
    int LastInPrefix(int index) const;
    void PublishSelection();
    void SelectKey(int key);

private:
    bool HaveSamePrefix(int first, int second) const;

    char mPad00[0x48]; // Object state before the selection fields.
    int* mSelectionOutput;
    int mSelection;
    const char* const* mStrings;
    int mStringCount;
    int mPrefixLimit;
    char mPad5C[4]; // Other state before the parallel lookup keys.
    const int* mKeys;
};

#endif
