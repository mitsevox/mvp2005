// player_all.cpp: the player object as EA built it, one translation unit that includes each of
// its source files in turn (player, playerattributes, playerinjuries, playerpitcher; their
// __FILE__ paths, docs/filemap.md), and one more whose name is not known (playerskill). The name
// is ours. Two functions are not exact yet, so the unit stays unlinked.
// Extent: .text 0x8023BD88, after the static-init function that ends the pitcher object
// (0x8023BD5C), to 0x80256F9C, the end of this object's own static-init function (0x80256F70).
#include "common/ai/player/player.cpp"
#include "common/ai/player/playerattributes.cpp"
#include "common/ai/player/playerinjuries.cpp"
#include "common/ai/player/playerpitcher.cpp"
#include "common/ai/player/playerskill.cpp"
