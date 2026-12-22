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

    void Append(float timestamp, int key);
    RingEntry* Latest();
    RingEntry* Oldest();
    RingEntry* At(unsigned int index);
    RingEntry* Previous(const RingEntry* entry);
    RingEntry* FindLatest(int key, const unsigned int* firstIndex);
    RingEntry* FindInLatestRange(int key);

private:
    void Reset();
    bool HasEntries() const { return mWrite != mRead; }

    unsigned int mWrite;
    unsigned int mRead;
    unsigned int mCapacity;
    RingEntry* mpEntries;
};

class cSpeechTracker;
class PlayState;

// In progress. The tracker index locates the records stored in the parallel tracker array.
class cSpeechDB
{
public:
    cSpeechTracker* FindTracker(int category, int selector);
    bool HasTrackerStorage() const;
    // Remembers that a play starts, or that one the game played on its own is over.
    void RecordPlay(int started);
    // Remembers which replay is shown.
    void RecordReplay(int reason, PlayState* state);

private:
    struct TrackerIndex
    {
        char mPad00[8]; // Two input pointers given to the index constructor.
        unsigned int* mpRanges;
        char mPad0C[4]; // The word after the packed range table.
        int* mpSelectors;
        char mPad14[4]; // The word before the next embedded index.
    };

    char mPad00[0xAC]; // The database inputs and the indexes before the tracker index.
    TrackerIndex mTrackerIndex;
    char mPadC4[0x30]; // Two embedded indexes before the allocated tracker array.
    cSpeechTracker** mpTrackers;
};

// In progress. The bank registration owner loads headers before reading entries.
class ArchiveBankLoader
{
public:
    void* LoadArchiveHeader(const char* path);
};

#endif
