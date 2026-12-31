// choice.h: the result of choosing animations for a player. Every name here is ours (evidence.tsv).
#ifndef CHOICE_H
#define CHOICE_H

#include "realcore/realmath.h"

class cAnimAsset;

// How a choice bends its animation so that it fits: moved over by an offset, turned, or played
// faster, each during its own part of the animation (0 to 1).
struct cChoiceFit {
    cChoiceFit() {
        mHasOffset = 0;
        mHasTurn = 0;
        mHasRate = 0;
    }

    int mHasOffset;                 // 0x00
    int mHasTurn;                   // 0x04
    int mHasRate;                   // 0x08
    COORD3 mOffset;                 // 0x0C in inches
    float mOffsetStart;             // 0x18
    float mOffsetEnd;               // 0x1C
    float mTurn;                    // 0x20 in radians
    float mTurnStart;               // 0x24
    float mTurnEnd;                 // 0x28
    float mRate;                    // 0x2C the speed is multiplied by it
    float mRateStart;               // 0x30
    float mRateEnd;                 // 0x34
};

// The result of a choice: the animations to play together and how much of each.
struct cChoice {
    cChoice() : mAssetCount(0) {}

    int mAssetCount : 4;            // 0x00 how many of the animations are used, 0 for none
    cAnimAsset* mAssets[4];         // 0x04
    float mWeights[4];              // 0x14 each animation's share; together they make 1
    cChoiceFit mFit;                // 0x24
};

#endif
