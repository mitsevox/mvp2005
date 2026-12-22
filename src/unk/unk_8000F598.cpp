#include "unk/unk_8000F598.h"

#include "common/ai/general/basedirections.h"
#include "unk/sndmixer.h"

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
#include "unk/tpevents.cpp"
#include "unk/soundbank.cpp"
#include "unk/speechparms.cpp"
#include "unk/commentary.cpp"
#include "unk/commentator.cpp"
#include "unk/speechrequest.cpp"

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

// Empties the history. Every entry keeps its place, and has no event.
void EntryRing::Reset()
{
    mWrite = 0;
    mRead = 0;
    for (unsigned int i = 0; i < mCapacity; i++) {
        mpEntries[i].Clear(i);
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
        entry = At(GetIndexBefore(mWrite));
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
        previous = At(GetIndexBefore(entry->mIndex));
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

// The part of the history to search for the play that is on: from the newest entry back to the last play that was
// left to the computer, or, without one, to the last start of a play. When the newest entry is itself such a play,
// the search starts before it. An empty history goes the same way and is read through a null pointer.
void EntryRing::FindPlayRange(RingEntry** stop, RingEntry** current)
{
    *stop = 0;
    *current = Latest();
    if (*current && (*current)->mKey != SPEECH_EVENT_AFTER_AUTO_PLAY) {
        *stop = FindLatest(SPEECH_EVENT_AFTER_AUTO_PLAY, 0);
    } else {
        unsigned int previous = GetIndexBefore((*current)->mIndex);
        *stop = FindLatest(SPEECH_EVENT_AFTER_AUTO_PLAY, &previous);
    }
    if (!*stop) {
        *stop = FindLatest(SPEECH_EVENT_START_PLAY, 0);
    }
}

// Searches backward from the current position through the boundary entry, inclusive.
RingEntry* EntryRing::FindInLatestRange(int key)
{
    RingEntry* stop;
    RingEntry* current;
    FindPlayRange(&stop, &current);
    while (current && current->mKey != key && current != stop)
        current = Previous(current);
    if (current && current->mKey != key)
        current = 0;
    return current;
}


// Notes when a line was said, in the game's seconds.
void RecordSpeechEvent(int event)
{
    if (lbl_80687604) {
        lbl_80687604->Append(gFirstGameLoop->mScenes[0]->GetLiveTime(), event);
    }
}

// Both histories must be clear of the requested key.
bool IsKeyAbsentFromHistories(int key)
{
    bool found = false;
    if (lbl_80687600->FindLatest(key, 0) || lbl_80687604->FindLatest(key, 0)) {
        found = true;
    }
    return !found;
}

#include "unk/speechdb.cpp"
#include "unk/soundstream.cpp"
#include "unk/songplayer.cpp"
#include "unk/streamplayer.cpp"
#include "unk/speechcandidates.cpp"
#include "unk/speechconstraints.cpp"
#include "unk/virtualspeech.cpp"
#include "unk/playernames.cpp"
#include "unk/batterintros.cpp"
