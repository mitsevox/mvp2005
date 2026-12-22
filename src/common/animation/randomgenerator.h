// randomgenerator.h: cRandomGenerator, the game's source of random numbers. The class and header
// names are ours.
#ifndef RANDOMGENERATOR_H
#define RANDOMGENERATOR_H

#include "realcore/realmem.h"

// The game's random number generator. In progress: its code is outside the gameplay objects.
// A six-word generator state with the last bounded result.
class cRandomGenerator {
public:
    cRandomGenerator() { Reset(); }

    void Reset();
    void SetSeed(unsigned int seed);

    // A number from 0 to range - 1. file and line name the caller (__FILE__, __LINE__).
    unsigned int Random(unsigned int range, const char* file, int line);
    void SetSeedWords(const unsigned int* words) { MEM_copy(mSeedWords, words, sizeof(mSeedWords)); }

private:
    unsigned int mLastResult;
    unsigned int mSeedWords[6];
};

#endif
