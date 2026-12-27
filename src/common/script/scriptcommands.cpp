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
    new (cMemHeap::sMain) cScript;
    new (cMemHeap::sMain) cTeleportActor;
    new (cMemHeap::sMain) cPlayAnimation;
    new (cMemHeap::sMain) cScriptUmpireSignal;
    new (cMemHeap::sMain) cScriptRunGoal;
    new (cMemHeap::sMain) cScriptReachGoal;
    new (cMemHeap::sMain) cScriptIdleGoal;
    new (cMemHeap::sMain) cGoto;
    new (cMemHeap::sMain) cLoop;
    new (cMemHeap::sMain) cGosub;
    new (cMemHeap::sMain) cPlayManagerArgumentScript;
    new (cMemHeap::sMain) cPause;
    new (cMemHeap::sMain) cDebugPrint;
    new (cMemHeap::sMain) cAssignOnDeckBatter;
    new (cMemHeap::sMain) cSimToEndOfPlay;
    new (cMemHeap::sMain) cScriptStopSavingReplay;
    new (cMemHeap::sMain) cScriptCrowdCameraFlash;
    new (cMemHeap::sMain) cScriptWaitGoal;
    new (cMemHeap::sMain) cSetCamera;
    new (cMemHeap::sMain) cScriptPIP;
    new (cMemHeap::sMain) cScriptViewport;
    new (cMemHeap::sMain) cLocationObject;
    new (cMemHeap::sMain) cWaitForAnimation;
    new (cMemHeap::sMain) cSetOverlay;
    new (cMemHeap::sMain) cGeneralScriptConditional;
    new (cMemHeap::sMain) cActorScriptConditional;
    new (cMemHeap::sMain) cGosubRandom;
    new (cMemHeap::sMain) cScriptReplay;
    new (cMemHeap::sMain) cBlendCameras;
    new (cMemHeap::sMain) cTransitionWipe;
    new (cMemHeap::sMain) cWait;
    new (cMemHeap::sMain) cHomerunCelebration;
    new (cMemHeap::sMain) cScriptParticleEffect;
    new (cMemHeap::sMain) cWaitForActiveActors;
    new (cMemHeap::sMain) cPlayerAttributes;
    new (cMemHeap::sMain) cSpawnProcess;
    new (cMemHeap::sMain) cSetDepthOfField;
    new (cMemHeap::sMain) cBlendDepthOfField;
    new (cMemHeap::sMain) cScriptLoadAnimations;
}
