// audio_all.cpp: the game's sounds and commentary as EA built them, one object that includes its source
// files in turn; the functions not placed in a file of their own yet stand here. The names of the folder
// and of the file are ours: EA's are not in the binary (docs/filemap.md "The remaining game objects").
#include "common/audio/entryring.h"

#include "common/ai/general/basedirections.h"
#include "common/audio/audioaimixer.h"
#include "common/audio/sndmixer.h"

#include "common/assetmanager/assetmanager.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"

#include "common/audio/speechevents.cpp"
#include "common/audio/speechstate.cpp"
#include "common/audio/audio.cpp"
#include "common/audio/sndmixer.cpp"
#include "common/audio/scenesounds.cpp"
#include "common/audio/baseballsounds.cpp"
#include "common/audio/gamesounds.cpp"
#include "common/audio/minigamesounds.cpp"
#include "common/audio/crowdplayer.cpp"
#include "common/audio/crowddatabase.cpp"
#include "common/audio/crowdsounds.cpp"
#include "common/audio/ambientmixer.cpp"
#include "common/audio/tpevents.cpp"
#include "common/audio/soundbank.cpp"
#include "common/audio/speechparms.cpp"
#include "common/audio/commentary.cpp"
#include "common/audio/commentator.cpp"
#include "common/audio/speechrequest.cpp"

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
        lbl_80687604->Append(gFirstGameLoop->mScenes[0]->GetFrameTime(), event);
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

#include "common/audio/speechdb.cpp"
#include "common/audio/soundstream.cpp"
#include "common/audio/songplayer.cpp"
#include "common/audio/streamplayer.cpp"
#include "common/audio/speechcandidates.cpp"
#include "common/audio/speechconstraints.cpp"
#include "common/audio/virtualspeech.cpp"
#include "common/audio/playernames.cpp"
#include "common/audio/batterintros.cpp"
