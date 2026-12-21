// Makes the script classes known to the tuning files.
#include "scriptactorcommands.h"
#include "scriptconditions.h"
#include "scriptflow.h"
#include "scriptgoals.h"
#include "common/ai/general/locationobject.h"
#include "scriptpresentation.h"

// Creates one of each class a script can be built from. The scripts and their commands are read
// from the tuning files, which copy the object registered here.
void RegisterScriptCommands()
{
    new (gMainHeap) cScript;
    new (gMainHeap) cTeleportActor;
    new (gMainHeap) cPlayAnimation;
    new (gMainHeap) cScriptUmpireSignal;
    new (gMainHeap) cScriptRunGoal;
    new (gMainHeap) cScriptReachGoal;
    new (gMainHeap) cScriptIdleGoal;
    new (gMainHeap) cGoto;
    new (gMainHeap) cLoop;
    new (gMainHeap) cGosub;
    new (gMainHeap) cPlayManagerArgumentScript;
    new (gMainHeap) cPause;
    new (gMainHeap) cDebugPrint;
    new (gMainHeap) cAssignOnDeckBatter;
    new (gMainHeap) cSimToEndOfPlay;
    new (gMainHeap) cScriptStopSavingReplay;
    new (gMainHeap) cScriptCrowdCameraFlash;
    new (gMainHeap) cScriptWaitGoal;
    new (gMainHeap) cSetCamera;
    new (gMainHeap) cScriptPIP;
    new (gMainHeap) cScriptViewport;
    new (gMainHeap) cLocationObject;
    new (gMainHeap) cWaitForAnimation;
    new (gMainHeap) cSetOverlay;
    new (gMainHeap) cGeneralScriptConditional;
    new (gMainHeap) cActorScriptConditional;
    new (gMainHeap) cGosubRandom;
    new (gMainHeap) cScriptReplay;
    new (gMainHeap) cBlendCameras;
    new (gMainHeap) cTransitionWipe;
    new (gMainHeap) cWait;
    new (gMainHeap) cHomerunCelebration;
    new (gMainHeap) cScriptParticleEffect;
    new (gMainHeap) cWaitForActiveActors;
    new (gMainHeap) cPlayerAttributes;
    new (gMainHeap) cSpawnProcess;
    new (gMainHeap) cSetDepthOfField;
    new (gMainHeap) cBlendDepthOfField;
    new (gMainHeap) cScriptLoadAnimations;
}
