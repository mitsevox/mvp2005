// basepositions.h: distances on the field between a player, a point and the bases. The code is in
// exception_all.cpp. The other base helpers are declared in player.h and chooser.h.
#ifndef GC_EXCEPTION_BASEPOSITIONS_H
#define GC_EXCEPTION_BASEPOSITIONS_H

#include "realcore/realmath.h"

class cPlayer;

// Squared distance on the ground from a player to a base.
float DistanceSquaredToBase(cPlayer* runner, int base);

// The base nearest a point on the field. Its squared distance is written when asked for.
int FindNearestBase(COORD3 position, float* distanceSquared);

#endif
