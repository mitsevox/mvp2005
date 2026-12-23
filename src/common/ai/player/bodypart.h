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

// Tests whether a hit on this part of a batter is a high one.
int IsHighBodyPart(int part);

#endif
