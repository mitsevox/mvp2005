#include "eagl/anim/PoseAnim.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/anim/FnPoseAnim.h"

namespace EAGLAnim {

// Gives a loaded palette track's player its dispatch table, the one of a player made for the purpose.
// The player starts only 16 bytes before the map, so the key index at its end lies on the map's own
// kind.
void PoseAnim::InitAnimMemoryMap(AnimMemoryMap* map) {
    FnPoseAnim player;
    *(void**)((char*)map - sizeof(FnAnimWithMap)) = *(void**)&player;
}

} // namespace EAGLAnim
