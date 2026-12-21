// registerrecords.cpp: the one instance of each animation, chooser and warp record class the tuning
// system needs before it can load records of that class from the game's data. Its code follows
// exitevents.cpp's (0x802A9C60..0x802AA7A4); the file and its name are ours (evidence.tsv).
#include "gamelib/animlib/animinfo.h"
#include "gamelib/animlib/animgraph.h"
#include "common/animation/matrixchooser.h"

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
