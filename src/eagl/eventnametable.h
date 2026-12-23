#ifndef EAGL_EVENTNAMETABLE_H
#define EAGL_EVENTNAMETABLE_H

namespace EAGLAnim {

// In progress. Holds the sorted name-to-index entries used when an event is loaded.
class EventNameTable {
public:
    int Find(const char* name, int* insertionIndex) const;

private:
    struct Entry {
        char* name;
        int index;
    };

    char mPad00[2]; // Unknown leading halfword.
    unsigned short mCount;
    Entry* mEntries;
};

} // namespace EAGLAnim

#endif
