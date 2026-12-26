// entryring.h: a ring of the lines that were said lately, each with its time. The file name is ours.
#ifndef ENTRYRING_H
#define ENTRYRING_H

#include "common/audio/speechevents.h"

// Each entry belongs to a fixed storage slot even when its contents are replaced.
struct RingEntry
{
    explicit RingEntry(unsigned int index = (unsigned int)-1) { Clear(index); }

    void Set(float timestamp, int key)
    {
        mTimestamp = timestamp;
        mKey = key;
    }
    void Clear(unsigned int index)
    {
        mTimestamp = -1.0f;
        mKey = SPEECH_EVENTS_NUM;
        mIndex = index;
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
    void FindPlayRange(RingEntry** stop, RingEntry** current);
    RingEntry* FindInLatestRange(int key);

private:
    bool HasEntries() const { return mWrite != mRead; }
    unsigned int GetIndexBefore(unsigned int index) const { return index ? index - 1 : mCapacity - 1; }

    unsigned int mWrite;
    unsigned int mRead;
    unsigned int mCapacity;
    RingEntry* mpEntries;
};

// The lines that the database let through, and those that the commentators noted themselves, by their numbers.
extern EntryRing* gSaidLineHistory;
extern EntryRing* gSpeechEventHistory;

#endif
