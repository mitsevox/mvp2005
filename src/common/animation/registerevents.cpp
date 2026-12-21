// registerevents.cpp: the one instance of each animation event class the tuning system needs before
// it can load events of that class from the game's data. Its code runs between nodelist.cpp's and
// swingevents.cpp's (0x802A66E8..0x802A79BC); the file and its name are ours (evidence.tsv).
#include "common/animation/swingevents.h"
#include "common/animation/blendevents.h"
#include "common/animation/exitevents.h"

// Makes the marker classes an animation's event list can name known to the tuning system. Called
// once while the game starts.
void RegisterAnimationEvents()
{
    static cReleaseBall releaseBall;
    static cSwingContactPhase swingContactPhase;
    static cSwingMisTimedNonContactPhase swingMisTimedNonContactPhase;
    static cSwingBreaksStrikePlane swingBreaksStrikePlane;
    static cSwingSweetSpot swingSweetSpot;
    static cSwingComplete swingComplete;
    static cEndCheckSwing endCheckSwing;
    static cCatchBall catchBall;
    static cBlend1 blend1;
    static cBlend2 blend2;
    static cBlend3 blend3;
    static cBeginWarp beginWarp;
    static cEndWarp endWarp;
    static cLeft left;
    static cSlide slide;
    static cRight right;
    static cHitByPitch hitByPitch;
    static cStartSwing startSwing;
    static cEndSlide endSlide;
    static cAccessorize accessorize;
    static cDirtEvent dirtEvent;
    static cSpectacularAnimation spectacularAnimation;
    static cSignatureHRToFirstCelebration signatureHRToFirstCelebration;
    static cTouchBase touchBase;
    static cTagRunner tagRunner;
    static cHeadTracking headTracking;
    static cSwitchBallHand switchBallHand;
    static cAudioTrigger audioTrigger;
    static cNoPlayerCollisions noPlayerCollisions;
    static cFacialAnim facialAnim;
    static cHandAnim handAnim;
    static cHandAnimIdle handAnimIdle;
    static cHandAnimClosed handAnimClosed;
    static cHandAnimHoldBall handAnimHoldBall;
    static cHatAnim hatAnim;
    static cLaunchTwoManMove launchTwoManMove;
    static cDropBall dropBall;
    static cFirstTouchBase firstTouchBase;
    static cLooseBall looseBall;
    static cLeaveToStand leaveToStand;
    static cLeaveToRun leaveToRun;
    static cLeaveToThrow leaveToThrow;
    static cLeaveToTag leaveToTag;
    static cEnterLate enterLate;
    static cChangeActionState changeActionState;
    static cCollisionSyncPoint collisionSyncPoint;
}
