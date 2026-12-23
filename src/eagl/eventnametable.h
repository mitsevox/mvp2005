#ifndef EAGL_EVENTNAMETABLE_H
#define EAGL_EVENTNAMETABLE_H

namespace EAGLAnim {

// In progress. Holds the sorted name-to-index entries used when an event is loaded.
class EventNameTable {
public:
    EventNameTable() : mCount(0), mEntries(0), mNames(0), mCapacity(0), mGrowBy(50) {}
    virtual ~EventNameTable() { FreeEntries(); }
    int Find(const char* name, int* insertionIndex) const;
    bool GetEventIndex(const char* variable, int* index);
    void FreeEntries();

private:
    struct Entry {
        char* name;
        int index;
    };

    char mPad00[2]; // Unknown leading halfword.
    unsigned short mCount;
    Entry* mEntries; // By name.
    char** mNames; // By index.
    int mCapacity;
    int mGrowBy;
};

} // namespace EAGLAnim

#endif
