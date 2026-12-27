// skeletonnodes.h: the number of each bone of the players' skeleton, for asking an animation where the bone is. The
// asset manager finds them by name when it loads the first model of a player (cAssetSkeletonCache::FindBones); -1 is a bone
// that the skeleton does not have. The names behind the s are EA's.
#ifndef SKELETONNODES_H
#define SKELETONNODES_H

// How many bones a pose has room for.
enum { kPoseBoneCount = 90 };

// One number for each bone. The class's name is ours.
class cSkeletonNodes {
public:
    static signed char sHips;
    static signed char sBat;
    static signed char sLConstraint;
    static signed char sRConstraint;
    static signed char sLEye;
    static signed char sREye;
    static signed char sHat;
    static signed char sHead;
    static signed char sNeck;
    static signed char sTrajectory;
    static signed char sLFoot;
    static signed char sRFoot;
    static signed char sLHand;
    static signed char sRHand;
    static signed char sRShin;
    static signed char sRLeg;
    static signed char sLShin;
    static signed char sLLeg;
    static signed char sUpperSpine;
    static signed char sLowerSpine;
    static signed char sRForearm;
    static signed char sLForearm;
    static signed char sRArm;
    static signed char sLArm;
    static signed char sMiddleSpine;
    static signed char sRCollerBone;
    static signed char sRArmTwist;
    static signed char sRForearmTwist;
    static signed char sLCollerBone;
    static signed char sLArmTwist;
    static signed char sLForearmTwist;
    static signed char sJaw;
    static signed char sRThumb;
    static signed char sLThumb;
    static signed char sRThumbB;
    static signed char sLThumbB;
    static signed char sRIndex;
    static signed char sLIndex;
    static signed char sRIndexB;
    static signed char sLIndexB;
    static signed char sRMiddle;
    static signed char sLMiddle;
    static signed char sRMiddleB;
    static signed char sLMiddleB;
    static signed char sRRing;
    static signed char sLRing;
    static signed char sRRingB;
    static signed char sLRingB;

    // The bones that have a shape, in the order they were asked for; gNumShapedNodes counts them.
    static int sShapedNodes[kPoseBoneCount];
};

// Stands where a bone number goes when no bone is meant.
extern signed char gNoNode;

#endif
