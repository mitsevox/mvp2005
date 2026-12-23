// tp.h: the header that the game's source files read before any other. It brings in the small
// object pool, the collision shapes and EAGL.
// File: EA's path string "C:/mvp2004/source/common/main/tp.h". 31 of the game's objects start their
// .rodata with the strings of the headers below, in this order, and end the run with that path
// (the player's at 0x805D7E18..0x805D8053). In progress: the strings between EAGL's and the path
// belong to inline functions that nothing uses.
#ifndef TP_H
#define TP_H

#include "gamelib/corelib/heapregistry.h"
#include "common/geomlib/geomray.h"
#include "common/geomlib/geomsphere.h"
#include "common/geomlib/geomspheremesh.h"
#include "common/geomlib/geomskeleton.h"
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/animation/animactor.h"
#include "eagl/gcbuffer.h"
#include "rendermethods/Texture.h"

#endif
