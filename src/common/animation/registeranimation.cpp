// registeranimation.cpp: the one instance of each animation record class the tuning system needs
// before it can load records of that class from the game's data. The file's name and place are ours
// (evidence.tsv).
#include "gamelib/animlib/animinfo.h"
#include "gamelib/animlib/animgraph.h"
#include "common/animation/matrixchooser.h"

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

// Makes the animation, graph, chooser and warp records known to the tuning system. Called once
// while the game starts, after the events.
void RegisterAnimationRecords()
{
    static cAnimInfo animInfo;
    static cAnimation animation;
    static cSubContainer subContainer;
    static cState state;
    static cTransition transition;
    static cConnection connection;
    static cEventChooser eventChooser;
    static cHandChooser handChooser;
    static cMatrixChooser matrixChooser;
    static cPitchChooser pitchChooser;
    static ICommonPlayerID commonPlayerID;
    static cSignatureChooser signatureChooser;
    static cRandom random;
    static cRandomLoaded randomLoaded;
    static cLinearChooser linearChooser;
    static cCircleChooser circleChooser;
    static cShortestPathChooser shortestPathChooser;
    static cCycleTimeWarp cycleTimeWarp;
    static cGeneralRotationWarp generalRotationWarp;
    static cSetPosRotWarp setPosRotWarp;
    static cFudgePosRotWarp fudgePosRotWarp;
    static cSwingTimeWarp swingTimeWarp;
    static cTimeWarp timeWarp;
    static cFitnessChooser fitnessChooser;
    static cGenericTimeWarp genericTimeWarp;
    static cCycleTimeSpaceWarp cycleTimeSpaceWarp;
    static cLimbLockWarp limbLockWarp;
    static cHeadingWarp headingWarp;
    static cTranslationWarp translationWarp;
}
