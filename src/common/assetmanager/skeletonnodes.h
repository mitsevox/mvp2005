// skeletonnodes.h: the number of each bone of the players' skeleton, for asking an animation where the bone is. The
// asset manager finds them by name when it loads the first model of a player (cAssetSkeletonCache::FindBones); -1 is a bone
// that the skeleton does not have. The names between g and Node are EA's.
#ifndef SKELETONNODES_H
#define SKELETONNODES_H

extern signed char gHipsNode;
extern signed char gBatNode;
extern signed char gLConstraintNode;
extern signed char gRConstraintNode;
extern signed char gLEyeNode;
extern signed char gREyeNode;
extern signed char gHatNode;
extern signed char gHeadNode;
extern signed char gNeckNode;
extern signed char gTrajectoryNode;
extern signed char gLFootNode;
extern signed char gRFootNode;
extern signed char gLHandNode;
extern signed char gRHandNode;
extern signed char gRShinNode;
extern signed char gRLegNode;
extern signed char gLShinNode;
extern signed char gLLegNode;
extern signed char gUpperSpineNode;
extern signed char gLowerSpineNode;
extern signed char gRForearmNode;
extern signed char gLForearmNode;
extern signed char gRArmNode;
extern signed char gLArmNode;
extern signed char gMiddleSpineNode;
extern signed char gRCollerBoneNode;
extern signed char gRArmTwistNode;
extern signed char gRForearmTwistNode;
extern signed char gLCollerBoneNode;
extern signed char gLArmTwistNode;
extern signed char gLForearmTwistNode;
extern signed char gJawNode;
extern signed char gRThumbNode;
extern signed char gLThumbNode;
extern signed char gRThumbBNode;
extern signed char gLThumbBNode;
extern signed char gRIndexNode;
extern signed char gLIndexNode;
extern signed char gRIndexBNode;
extern signed char gLIndexBNode;
extern signed char gRMiddleNode;
extern signed char gLMiddleNode;
extern signed char gRMiddleBNode;
extern signed char gLMiddleBNode;
extern signed char gRRingNode;
extern signed char gLRingNode;
extern signed char gRRingBNode;
extern signed char gLRingBNode;

// Stands where a bone number goes when no bone is meant.
extern signed char gNoNode;

#endif
