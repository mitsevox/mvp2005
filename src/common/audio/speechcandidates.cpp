// The list of the lines that fit the moment, from which one is chosen at random. The file's name is ours.
#include "common/audio/speechdb.h"

#include <stdlib.h>

cSpeechCandidateList::cSpeechCandidateList(unsigned int capacity)
{
    mCapacity = capacity;
    mCount = 0;
    mpEntries = 0;
    mpEntries = new ((cMemHeap*)0) SpeechCandidate[capacity];
    MEM_validateclasses();
}

cSpeechCandidateList::~cSpeechCandidateList()
{
    if (mpEntries) {
        delete[] mpEntries;
        mpEntries = 0;
    }
}

void cSpeechCandidateList::Clear()
{
    mCount = 0;
}

// Puts a line in its place and moves the ones after it down. The last one that moves is lost, because the
// new line is written to the end of the list as well.
bool cSpeechCandidateList::Insert(const SpeechCandidate& candidate)
{
    unsigned int i = 0;
    SpeechCandidate moved = candidate;
    for (; i < mCount; i++) {
        if (candidate.mScore > mpEntries[i].mScore) {
            SpeechCandidate next = mpEntries[i];
            mpEntries[i] = moved;
            moved = next;
        }
    }
    if (i < mCapacity) {
        mpEntries[i] = candidate;
    }
    mCount++;
    return true;
}

static inline unsigned int PickBelow(unsigned int count)
{
    return count ? rand() % count : 0;
}

// Picks one of the lines that share the best score.
SpeechCandidate* cSpeechCandidateList::Choose()
{
    float best = mpEntries[0].mScore;
    unsigned int numBest = 0;
    while (numBest < mCount && mpEntries[numBest].mScore >= best) {
        numBest++;
    }
    return &mpEntries[PickBelow(numBest)];
}
