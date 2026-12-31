#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/anim/AnimMemoryMap.h"

namespace EAGLAnim {

// A mapped player starts unbound with its playback word cleared.
FnAnimWithMap::FnAnimWithMap() {
    mMap = 0;
}

// The mapped player borrows its animation map.
FnAnimWithMap::~FnAnimWithMap() {
}

// Connects the player to the loaded animation data.
void FnAnimWithMap::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// Lets channel tools access the animation data attached to the player.
AnimMemoryMap* FnAnimWithMap::GetAnimMemoryMap() {
    return mMap;
}

// A read-only player exposes the same attached animation data.
const AnimMemoryMap* FnAnimWithMap::GetAnimMemoryMap() const {
    return mMap;
}

// Returns the number of components in a sample.
int FnAnimWithMap::GetDimension() const {
    return mMap->mDimension;
}

} // namespace EAGLAnim
