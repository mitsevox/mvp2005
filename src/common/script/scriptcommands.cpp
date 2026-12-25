// Makes the script classes known to the tuning files.
#include "common/ai/general/locationobject.h"
#include "common/script/actorscriptconditional.h"
#include "common/script/assignondeckbatter.h"
#include "common/script/blendcameras.h"
#include "common/script/blenddepthoffield.h"
#include "common/script/debugprint.h"
#include "common/script/generalscriptconditional.h"
#include "common/script/gosub.h"
#include "common/script/gosubrandom.h"
#include "common/script/goto.h"
#include "common/script/homeruncelebration.h"
#include "common/script/loop.h"
#include "common/script/pause.h"
#include "common/script/playanimation.h"
#include "common/script/playerattributes.h"
#include "common/script/playmanagerargumentscript.h"
#include "common/script/scriptcrowdcameraflash.h"
#include "common/script/scriptrecord.h"
#include "common/script/scriptidlegoal.h"
#include "common/script/scriptloadanimations.h"
#include "common/script/scriptparticleeffect.h"
#include "common/script/scriptpip.h"
#include "common/script/scriptreachgoal.h"
#include "common/script/scriptreplay.h"
#include "common/script/scriptrungoal.h"
#include "common/script/scriptstopsavingreplay.h"
#include "common/script/scriptumpiresignal.h"
#include "common/script/scriptviewport.h"
#include "common/script/scriptwaitgoal.h"
#include "common/script/setcamera.h"
#include "common/script/setdepthoffield.h"
#include "common/script/setoverlay.h"
#include "common/script/simtoendofplay.h"
#include "common/script/spawnprocess.h"
#include "common/script/teleportactor.h"
#include "common/script/transitionwipe.h"
#include "common/script/wait.h"
#include "common/script/waitforactiveactors.h"
#include "common/script/waitforanimation.h"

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
