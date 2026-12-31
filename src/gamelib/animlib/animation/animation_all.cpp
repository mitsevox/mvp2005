// The animation library: events, the animation graph and the body it poses, one object in the original
// (docs/filemap.md).
#include "gamelib/gamelibhooks.h"
#include "gamelib/corelib/animationstate.h"
#include "gamelib/animlib/nodesource.h"
#include "gamelib/corelib/geometry.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/corelib/heapregistry.h"
#include "gamelib/corelib/libnode.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/animlib/animationprovider.h"
#include "common/animation/angle.h"
#include "common/animation/animationevent.h"
#include "gamelib/animlib/animationeventlist.h"
#include "common/animation/animationwarp.h"
#include "common/animation/choosecontext.h"
#include "common/animation/framestep.h"
#include "common/animation/sceneobject.h"
#include "gamelib/animlib/choosecache.h"
#include "gamelib/animlib/posemath.h"
#include "gamelib/animlib/tuningtable.h"
#include "common/clamp.h"
#include "eagl/eaglanim.h"
#include "eagl/skeleton.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realmem.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

extern "C" {
float floorf(float x);
}

extern EAGL::Transform EAGLAnimationBuffer[90];
float QuaternionRoll(const cQuat& rotation);
COORD3 QuaternionToAngles(const cQuat& rotation);

#include "gamelib/animlib/animation/animationevent.cpp"
#include "gamelib/animlib/animation/animinfo.cpp"
#include "gamelib/animlib/animation/animationnode.cpp"
#include "gamelib/animlib/animation/chooser.cpp"
#include "gamelib/animlib/animation/connection.cpp"
#include "gamelib/animlib/animation/conduit.cpp"
#include "gamelib/animlib/animation/transition.cpp"
#include "gamelib/animlib/animation/animation.cpp"
#include "gamelib/animlib/animation/state.cpp"
#include "gamelib/animlib/animation/pathlist.cpp"
#include "gamelib/animlib/animation/subcontainer.cpp"
#include "gamelib/animlib/animation/playahead.cpp"
#include "gamelib/animlib/animation/warpobject.cpp"
