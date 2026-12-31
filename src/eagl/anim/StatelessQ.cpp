#include "eagl/anim/StatelessQ.h"
#include "eagl/anim/FnStatelessF3.h"
#include "eagl/anim/FnStatelessQ.h"

namespace EAGLAnim {

// Gives the player that lies right before a loaded map its dispatch table.
template <class Player>
static inline Player* PlacePlayer(AnimMemoryMap* map) {
    Player* place = (Player*)((char*)map - sizeof(Player));
    Player player;
    *(void**)place = *(void**)&player;
    return place;
}

// A loaded track has room for its player, but the player has no dispatch table yet. It gets the
// one of a player made for the purpose.
void StatelessQ::InitAnimMemoryMap(AnimMemoryMap* map) {
    StatelessQ* channel = (StatelessQ*)map;
    PlacePlayer<FnStatelessQ>(map);
    if (channel->mPositionTrack != 0) {
        AnimMemoryMap* positions = (AnimMemoryMap*)channel->mPositionTrack;
        FnStatelessF3* player = PlacePlayer<FnStatelessF3>(positions);
        player->SetAnimMemoryMap(positions);
        channel->mPositionTrack = player;
    }
}

} // namespace EAGLAnim
