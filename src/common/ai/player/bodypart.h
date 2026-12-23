// bodypart.h: the parts of a body that the ball can hit. A shape file calls them by the names in
// assetmanager_all.cpp (sBodyPartNames), in this order; the names here are ours, after those.
#ifndef BODYPART_H
#define BODYPART_H

enum eBodyPart {
    BODYPART_HEAD,
    BODYPART_RIGHT_UPPER_ARM,
    BODYPART_LEFT_UPPER_ARM,
    BODYPART_TORSO,
    BODYPART_BELLY,
    BODYPART_RIGHT_FOOT,
    BODYPART_LEFT_FOOT,
    BODYPART_RIGHT_SHIN,
    BODYPART_LEFT_SHIN,
    BODYPART_RIGHT_UPPER_LEG,
    BODYPART_LEFT_UPPER_LEG,
    BODYPART_HELMET,
    BODYPART_SKELETON, // the whole body
    BODYPART_RIGHT_FOREARM,
    BODYPART_LEFT_FOREARM,
    BODYPART_NONE
};

// The parts sorted by where they are (cBallActor::GetBodyRegion).
enum eBodyRegion {
    BODYREGION_LOWER_LEGS, // the feet and shins
    BODYREGION_UPPER_LEGS,
    BODYREGION_TRUNK,
    BODYREGION_ARMS,
    BODYREGION_HEAD,
    BODYREGION_ALL // the pitch comes straight at the batter
};

// Tests whether a hit on this part of a batter is a high one.
bool IsHighBodyPart(int part);

#endif
