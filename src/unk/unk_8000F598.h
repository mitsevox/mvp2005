#ifndef UNK_8000F598_H
#define UNK_8000F598_H

// Each entry belongs to a fixed storage slot even when its contents are replaced.
struct RingEntry
{
    explicit RingEntry(unsigned int index = (unsigned int)-1);

    void Set(float timestamp, int key)
    {
        mTimestamp = timestamp;
        mKey = key;
    }

    float mTimestamp;
    int mKey;
    unsigned int mIndex;
};

// Fixed-capacity entry history with one cursor for insertion and one for the oldest entry.
class EntryRing
{
public:
    explicit EntryRing(unsigned int capacity);
    virtual ~EntryRing();

    void Reset();
    void Append(float timestamp, int key);
    RingEntry* Latest();
    RingEntry* Oldest();
    RingEntry* At(unsigned int index);
    RingEntry* Previous(const RingEntry* entry);
    RingEntry* FindLatest(int key, const unsigned int* firstIndex);
    RingEntry* FindInLatestRange(int key);

private:
    bool HasEntries() const { return mWrite != mRead; }

    unsigned int mWrite;
    unsigned int mRead;
    unsigned int mCapacity;
    RingEntry* mpEntries;
};

// The lines that were said lately, by their numbers.
extern EntryRing* lbl_80687600;
extern EntryRing* lbl_80687604;

// In progress. The bank registration owner loads headers before reading entries.
class ArchiveBankLoader
{
public:
    void* LoadArchiveHeader(const char* path);
};

#endif
