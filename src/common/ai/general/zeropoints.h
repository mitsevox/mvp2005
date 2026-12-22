// zeropoints.h: a zero point on the screen and one on the field, copied from the game's own zero
// vectors as it starts. Many gameplay objects hold a copy; no code reads this one. All names are ours.
#ifndef ZEROPOINTS_H
#define ZEROPOINTS_H

#include "common/animation/sceneobject.h"
#include "realcore/realmath.h"

static const COORD2 kZeroPoint2 = gZeroCoord2;
static const COORD3 kZeroPoint3 = gZeroCoord3;

#endif
