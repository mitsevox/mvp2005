// debughit.h: the hit that the programmers' menu makes the batter make, and the last hit of the game. The
// pages that set it are in debughitpage.h. The file name is ours.
#ifndef DEBUGHIT_H
#define DEBUGHIT_H

#include "realcore/realmath.h"

// How the hit that the batter is made to make changes from one hit to the next, and the hit itself.
extern int gDebugHitVariance; // 0 for no change, 1 at random, 2 step by step
extern const char* gDebugHitVarianceNames[3];
extern float gLeftRightAngleVariance; // degrees either way
extern float gUpDownAngleVariance;    // degrees either way
extern float gVelocityMPHVariance;
extern float gVarianceIncrement;
extern int gLeftRightSweepSteps; // how many steps to go through
extern int gUpDownSweepSteps;
extern int gVelocitySweepSteps;
extern bool gDebugHitActive;       // whether to use the hit below
extern float gLeftRightAngleToHit; // degrees
extern float gUpDownAngleToHit;    // degrees
extern float gVelocityMPHToHit;
extern float gDebugHitIncrement;
extern COORD3 gHitSpin;
extern COORD3 gDefaultHitSpin;
extern bool gUseContactPt; // whether to hit it from the point below
extern COORD3 gContactPt;

// How many hits of a sweep have been stepped through.
extern int gSweepStep;
// Breaks the bat on every hit.
extern bool gBatAlwaysBreaks;

// The last hit of the game.
extern float gLastLeftRightAngle; // degrees
extern float gLastUpDownAngle;    // degrees
extern float gLastVelocityMPH;

#endif
