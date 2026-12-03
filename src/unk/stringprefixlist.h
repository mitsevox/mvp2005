#ifndef UNK_STRINGPREFIXLIST_H
#define UNK_STRINGPREFIXLIST_H

// Advances through the shared starting substring of adjacent string entries. In progress.
class cStringPrefixList {
public:
    int FirstInPrefix(int index) const;
    int LastInPrefix(int index) const;

private:
    bool HaveSamePrefix(int first, int second) const;

    char mPad00[0x50]; // Source object fields before the stored string span.
    const char* const* mStrings;
    int mStringCount;
    int mPrefixLimit;
};

#endif
