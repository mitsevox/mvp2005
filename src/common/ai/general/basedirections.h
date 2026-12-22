// basedirections.h: the bases and the mound on the field, in inches, and the directions between them. Every
// object that includes this holds its own copy and works the directions out as the game starts. All names
// are ours.
#ifndef BASEDIRECTIONS_H
#define BASEDIRECTIONS_H

#include "realcore/realmath.h"

// First, second and third base, then home plate.
static const COORD3 kBasePositions[4] = {
    { 7.5f, 0.0f, 1072.5f },
    { 1080.0f, 0.0f, 1080.0f },
    { 1072.5f, 0.0f, 7.5f },
    { 7.5f, 0.0f, 7.5f },
};

// The pitcher's spot on the mound.
static const COORD3 kMoundPosition = { 513.3595f, 0.0f, 513.3595f };

// The unit direction from one of these points to another.
static const COORD3 kHomeToMound = Normalize(Subtract(kMoundPosition, kBasePositions[3]));
static const COORD3 kMoundToHome = Normalize(Subtract(kBasePositions[3], kMoundPosition));
static const COORD3 kSecondToThird = Normalize(Subtract(kBasePositions[2], kBasePositions[1]));
static const COORD3 kThirdToSecond = Normalize(Subtract(kBasePositions[1], kBasePositions[2]));
static const COORD3 kFirstToSecond = Normalize(Subtract(kBasePositions[1], kBasePositions[0]));
static const COORD3 kSecondToFirst = Normalize(Subtract(kBasePositions[0], kBasePositions[1]));
static const COORD3 kHomeToThird = Normalize(Subtract(kBasePositions[2], kBasePositions[3]));
static const COORD3 kThirdToHome = Normalize(Subtract(kBasePositions[3], kBasePositions[2]));
static const COORD3 kSecondToHome = Normalize(Subtract(kBasePositions[3], kBasePositions[1]));
static const COORD3 kHomeToFirst = Normalize(Subtract(kBasePositions[0], kBasePositions[3]));
static const COORD3 kFirstToHome = Normalize(Subtract(kBasePositions[3], kBasePositions[0]));
static const COORD3 kFirstToThird = Normalize(Subtract(kBasePositions[2], kBasePositions[0]));
static const COORD3 kThirdToFirst = Normalize(Subtract(kBasePositions[0], kBasePositions[2]));

#endif
