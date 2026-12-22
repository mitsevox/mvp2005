#include "unk/unk_8000F598.h"

#include "common/assetmanager/assetmanager.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"

#include "unk/speechevents.cpp"
#include "unk/speechstate.cpp"
#include "unk/audio.cpp"
#include "unk/sndmixer.cpp"
#include "unk/scenesounds.cpp"
#include "unk/baseballsounds.cpp"
#include "unk/gamesounds.cpp"
#include "unk/minigamesounds.cpp"
#include "unk/crowdplayer.cpp"
#include "unk/crowddatabase.cpp"
#include "unk/crowdsounds.cpp"
#include "unk/ambientmixer.cpp"
#include "unk/soundbank.cpp"
#include "unk/speechparms.cpp"

// Allocates the backing entries before initializing their slot indexes.
EntryRing::EntryRing(unsigned int capacity)
{
    mCapacity = capacity;
    mWrite = 0;
    mRead = 0;
    mpEntries = new ((cMemHeap*)0) RingEntry[capacity];
    MEM_validateclasses();
    Reset();
}

// The ring owns its backing array independently of the receiver's lifetime.
EntryRing::~EntryRing()
{
    if (mpEntries) {
        delete[] mpEntries;
        mpEntries = 0;
    }
}

// Inserting into a full history discards its oldest entry.
void EntryRing::Append(float timestamp, int key)
{
    mpEntries[mWrite].Set(timestamp, key);
    mWrite = (mWrite + 1) % mCapacity;
    if (mWrite == mRead) {
        mRead = (mWrite + 1) % mCapacity;
    }
}

// The newest entry is immediately before the next insertion slot.
RingEntry* EntryRing::Latest()
{
    RingEntry* entry = 0;
    if (HasEntries()) {
        entry = At(mWrite ? mWrite - 1 : mCapacity - 1);
    }
    return entry;
}

// The read cursor marks the oldest entry still in the history.
RingEntry* EntryRing::Oldest()
{
    RingEntry* entry = 0;
    if (HasEntries()) {
        entry = At(mRead);
    }
    return entry;
}

// Before the write cursor wraps, only the interval between the two cursors is addressable.
RingEntry* EntryRing::At(unsigned int index)
{
    RingEntry* entry = 0;
    bool valid;
    if (mWrite < mRead) {
        valid = index < mCapacity;
    } else {
        valid = index < mWrite && index >= mRead;
    }
    if (valid) {
        entry = &mpEntries[index];
    }
    return entry;
}

// An entry carries its slot index so the scan can step back across the wrap.
RingEntry* EntryRing::Previous(const RingEntry* entry)
{
    RingEntry* previous = 0;
    if (entry && mWrite != mRead) {
        previous = At(entry->mIndex ? entry->mIndex - 1 : mCapacity - 1);
    }
    return previous;
}

// Search backward from a supplied slot or the newest entry, stopping at the read cursor.
RingEntry* EntryRing::FindLatest(int key, const unsigned int* firstIndex)
{
    RingEntry* entry = Latest();
    if (HasEntries()) {
        if (firstIndex) {
            entry = At(*firstIndex);
        }
        RingEntry* oldest = Oldest();
        while (entry && entry->mKey != key && entry != oldest) {
            entry = Previous(entry);
        }
        if (entry && entry->mKey != key) {
            entry = 0;
        }
    }
    return entry;
}

extern "C" void fn_80056D78(EntryRing* ring, RingEntry** stop, RingEntry** current);

// Searches backward from the current position through the boundary entry, inclusive.
RingEntry* EntryRing::FindInLatestRange(int key)
{
    RingEntry* stop;
    RingEntry* current;
    fn_80056D78(this, &stop, &current);
    while (current && current->mKey != key && current != stop)
        current = Previous(current);
    if (current && current->mKey != key)
        current = 0;
    return current;
}

// A category's range encodes the first slot and one past the last slot.
cSpeechTracker* cSpeechDB::FindTracker(int category, int selector)
{
    unsigned int range = mTrackerIndex.mpRanges[category];
    int first = range >> 16;
    int end = range & 0xFFFF;
    for (int index = first; index < end; ++index) {
        if (mTrackerIndex.mpSelectors[index] == selector) {
            return mpTrackers[index];
        }
    }
    return 0;
}

// Tracker traversal is available once the tracker array has been allocated.
bool cSpeechDB::HasTrackerStorage() const
{
    if (mpTrackers) {
        return true;
    }
    return false;
}

extern EntryRing* lbl_80687600;
extern EntryRing* lbl_80687604;

// Both histories must be clear of the requested key.
bool IsKeyAbsentFromHistories(int key)
{
    bool found = false;
    if (lbl_80687600->FindLatest(key, 0) || lbl_80687604->FindLatest(key, 0)) {
        found = true;
    }
    return !found;
}

// Reads the archive header for the bank registration paths.
void* ArchiveBankLoader::LoadArchiveHeader(const char* path)
{
    return LoadResourceArchiveHeader(path, 0);
}
