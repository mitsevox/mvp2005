// beastglobals.cpp: cBeastGlobals (beastglobals.h). Built inside exception_all.cpp; the file name
// is ours.
#include "common/spline.h"
#include "gamelib/gamelib.h"
#include "gc/exception/beastglobals.h"
#include <stdio.h>

// The settings, each named after the text it is registered with.
extern bool gDebugText;
extern bool gPBCursorsVisible;
extern bool gPBMetersVisible;
extern float gFEShapeAlpha;
extern bool gViewportTest;
extern bool gDisplayNames;
extern float gBatPlane;
extern bool gSmoothReplayAnims;
extern bool gFrameNumberOnPreview;
extern bool gDisplayBoneEvents;
extern bool gHideIndicators;
extern bool gHideBall;
extern float gMaxAITicksBetweenRenders;
extern bool gDebugEnabled;

// Set from the switch of the whole game when it starts.
bool gDrawDebugText = gDebugEnabled;
// Turns a player's rating into the number that the menus show.
cSpline gPlayerRatingSpline;
extern float gParticleStartDelay;
extern float gParticleEndDelay;
extern float gParticleYOffset;

extern const char* gBeastGlobalsName;

// Files the record under its type id.
cBeastGlobals::cBeastGlobals() : cTunables(0xA22DD41B) {}

// Lists every setting. Some take their current value as the default.
void cBeastGlobals::Register()
{
    char def[24];
    SetTag("gbl");
    AddBool("DebugText", &gDebugText, 0, 0);
    AddBool("PBCursorsVisible", &gPBCursorsVisible, 0, 0);
    AddBool("PBMetersVisible", &gPBMetersVisible, 0, 0);
    AddFloat("gFEShapeAlpha", &gFEShapeAlpha, "0,1,.01", 0);
    AddBool("ViewportTest", &gViewportTest, 0, 0);
    AddBool("DisplayNames", &gDisplayNames, 0, 0);
    BeginGroup("Batter");
    AddFloat("BatPlane", &gBatPlane, "1.0,25.0,3", 0);
    EndGroup("Batter");
    AddBool("SmoothReplayAnims", &gSmoothReplayAnims, 0, 0);
    sprintf(def, "%d", gFrameNumberOnPreview);
    AddBool("FrameNumberOnPreview", &gFrameNumberOnPreview, "0,1", def);
    sprintf(def, "%d", gDisplayBoneEvents);
    AddBool("DisplayBoneEvents", &gDisplayBoneEvents, "0,1", def);
    BeginGroup("Visibility");
    AddBool("HideIndicators", &gHideIndicators, 0, 0);
    AddBool("HideBall", &gHideBall, 0, 0);
    EndGroup("Visibility");
    AddFloat("MaxAITicksBetweenRenders", &gMaxAITicksBetweenRenders, "1,10,0", 0);
    AddParsable("splinedata", "PlayerRatingSpline", &gPlayerRatingSpline, "Time,0,1,Percent,0,1");
    BeginGroup("Global_Particles");
    sprintf(def, "%.3f", gParticleStartDelay);
    AddFloat("StartDelay", &gParticleStartDelay, "-1.0,1.0,3", def);
    sprintf(def, "%.3f", gParticleEndDelay);
    AddFloat("EndDelay", &gParticleEndDelay, "-1.0,1.0,3", def);
    sprintf(def, "%.0f", gParticleYOffset);
    AddFloat("Y_Offset", &gParticleYOffset, "0.0,24.0,0", def);
    EndGroup("Global_Particles");
}

// The class name, as EA wrote it.
const char* cBeastGlobals::GetName()
{
    return gBeastGlobalsName;
}

// The hash of the class name.
unsigned int cBeastGlobals::GetTypeId()
{
    return 0xA22DD41B;
}

// Another record that lists the same globals.
cTunables* cBeastGlobals::Create()
{
    return new (gMainHeap) cBeastGlobals;
}

// There is nothing of its own to put back.
void cBeastGlobals::Slot8() {}
