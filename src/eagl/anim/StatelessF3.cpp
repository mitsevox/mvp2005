#include "eagl/anim/StatelessF3.h"
#include "eagl/anim/FnStatelessF3.h"

namespace EAGLAnim {

// Gives the player that lies right before a loaded map its dispatch table.
template <class Player>
static inline Player* PlacePlayer(AnimMemoryMap* map) {
    Player* place = (Player*)((char*)map - sizeof(Player));
    Player player;
    *(void**)place = *(void**)&player;
    return place;
}

// The same for a three-component track.
void StatelessF3::InitAnimMemoryMap(AnimMemoryMap* map) {
    PlacePlayer<FnStatelessF3>(map);
}

} // namespace EAGLAnim
