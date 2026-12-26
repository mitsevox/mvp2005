// battingpages.h: what the menu's pages of the batter and of the defense set (battingpages.cpp). The file
// name is ours.
#ifndef BATTINGPAGES_H
#define BATTINGPAGES_H

#include "realcore/realmath.h"

// The menu's own ratings for every batter, with the hot and cold zones, and whether they are used.
extern bool gOverrideBatterAttributes;
extern float gOverriddenPower;
extern float gOverriddenContact;
extern float gOverriddenBuntingAbility;
extern int gBatterZoneRatings[9];

// The menu's own aim and timing for the CPU batter, each with its switch. With the timing taken over the
// batter always swings, off by a draw between the two ends.
extern bool gOverrideCPUBatterTiming;
extern float gCPUTimingMin;
extern float gCPUTimingMax;
extern bool gOverrideCPUBatterLRIntent;
extern float gLRIntent;
extern bool gOverrideCPUBatterUDIntent;
extern float gUDIntent;

// Which lines of a swing are drawn.
extern bool gDisplaySwingLines;
extern bool gDisplayCheckSwingLines;
extern bool gDisplayBatBallContactLines;

// What a swing is worked out with, each with its switch.
extern bool gOverrideSwingClass;
extern int gSwingClass;
extern bool gOverrideContactQuality;
extern float gContactQuality;
extern bool gOverrideSwingTimingWindow;
extern float gSwingTimingWindow;
extern bool gOverrideTimingWindowSweetSpot;
extern float gTimingWindowSweetSpot;
// Keeps the batter's power and the rest from changing a hit's speed.
extern bool gIgnorePowerAttribute;
// Leaves every swing without a result, while the menu tries out where the bat would go.
extern bool gDoBattingPredictionTest;
// Where the bat was aimed on the last hit.
extern COORD2 gPredictionTestSwingTarget;

// The choices that the defense is made to make. Automatic leaves a choice alone.
extern bool gForceDefensiveStrategy;
extern unsigned int gForcedInfieldAlignment;
extern unsigned int gForcedInfieldOverride;
extern unsigned int gForcedInfieldJobs[4];
extern unsigned int gForcedOutfieldAlignment;
extern unsigned int gForcedOutfieldDepth;

#endif
