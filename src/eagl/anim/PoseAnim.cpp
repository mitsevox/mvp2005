#include "eagl/anim/PoseAnim.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/anim/FnPoseAnim.h"

namespace EAGLAnim {

// The same for a palette track. Its player starts only 16 bytes before the map, so the key index
// at the player's end lies on the map's own kind.
void PoseAnim::InitAnimMemoryMap(AnimMemoryMap* map) {
    FnPoseAnim player;
    *(void**)((char*)map - sizeof(FnAnimWithMap)) = *(void**)&player;
}

} // namespace EAGLAnim
