// debugsettings.h: the state of the programmers' menu (debugmenu.cpp), and what its pages set for the rest
// of the game (debugpages.cpp, and stadiumpages.cpp for the ballpark, the crowd and the particles). The hits
// are in debughit.h, the batter and the defense in battingpages.h. The file name is ours.
#ifndef DEBUGSETTINGS_H
#define DEBUGSETTINGS_H

#include "common/database/pitches.h"

// Whether the menu is up, and whether it can be brought up.
extern int gIsDebugMenuUp;
extern int gCanOpenDebugMenu;
// The controller that has the menu, -1 for any.
extern int gDebugMenuController;

// Whether figures for the programmers are on the screen: the AI's states during a play, and from the game
// loop the free memory, the time played and the frame rates.
extern bool gDisplayFullPerfInfo;
// Whether the game loop writes the build's date and the time played on the screen. Nothing sets it.
extern int gShowBuildDate;
// Whether a restart of a play draws its random numbers anew, so that it goes another way each time.
extern bool gDifferentRandomWhenReloading;

// The offense's play for every pitch, or -1.
extern int gForcedOffensiveStrategy;
// The steps of lead that runners start with, plus one; 0 leaves it to them.
extern int gForceRunnerLeadoffLength;
// The points to give in the pitching mini game, or 0. Used once.
extern int gForcePMGScore;

// Whether every rating of every pitch is the number behind it.
extern bool gOverridePitchAttributes;
extern float gPitchAttributes;
// How much each pitch spins and how fast all of them are, next to their own numbers.
extern float gPitchSpinScales[NUM_PITCHES];
extern float gOverallPitchSpeedMod;

// How much less memory the crowd's sounds get, in kilobytes.
extern int gReduceStreamBufferSize;

// Whether the menu or the demo started the script. The end of the script clears it.
extern int gScriptStartedByMenu;
// Whether the demo of the scripts runs.
extern bool gScriptDemoLoopOn;
// The camera of a script, counted from 1, and how big the end of the game is, each with its switch.
extern bool gOverRideCameraSelection;
extern int gCameraSelection;
extern bool gOverRideGameIntensity;
extern int gGameIntensity;

// The uniforms that the menu has chosen: whether they are used, and whether they have just changed.
extern int gTeamUniformForced;
extern int gTeamUniformChanged;
// Whether the game goes through the values of the textures' tags.
extern bool gCycleGeometry;

// The spectators: as models, as models during plays too, without the flat ones, and all in one frame.
extern bool gDraw3DCrowd;
extern bool gDraw3DCrowdInPlays;
extern int gHide2DCrowd;
extern bool gOverride3DCrowdFrame;
extern int g3DOverrideFrame;
// Whether the markers of the ballpark are drawn, and how much of its memory is used.
extern bool gDisplayStadiumMarkers;
extern bool gEnableStadiumMemoryQuota;
// Whether only the ballpark is drawn. The pitcher does not pitch then.
extern bool gStadiumViewer;
// Whether particles are drawn: in the view being drawn, and at all.
extern int gShowParticles;
extern bool gDrawParticles;

#endif
