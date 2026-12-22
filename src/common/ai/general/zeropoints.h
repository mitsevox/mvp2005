// zeropoints.h: a zero point on the screen and one on the field, copied from the game's own zero
// vectors as it starts. Many gameplay objects hold a copy. The debug menu puts the pitch target and a
// hit's spin back to its own. All names are ours.
#ifndef ZEROPOINTS_H
#define ZEROPOINTS_H

#include "common/animation/sceneobject.h"
#include "realcore/realmath.h"

static const COORD2 kZeroPoint2 = gZeroCoord2;
static const COORD3 kZeroPoint3 = gZeroCoord3;

#endif
