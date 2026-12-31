#include "eagl/anim/StatelessF3.h"
#include "eagl/anim/FnStatelessF3.h"

namespace EAGLAnim {

// A loaded track of three-part values has room for its player, which gets its dispatch table here.
void StatelessF3::InitAnimMemoryMap(AnimMemoryMap* map) {
    PlacePlayer<FnStatelessF3>(map);
}

} // namespace EAGLAnim
