// scriptstatics.h: the values the script code works out as the game starts. All names are ours.
#ifndef SCRIPT_STATICS_H
#define SCRIPT_STATICS_H

#include "common/ai/general/fieldpoints.h"
#include "gamelib/gamelib.h"

// The hash of the word "test". No script code reads it.
static const unsigned int kTestHash = HashString("test", 0);

// Two points at the origin that no script code reads.
static COORD2 gUnk8068B7BC = gZeroCoord2;
static COORD3 gUnk8068B7C4 = gZeroCoord3;

// The type ids of three commands: the hashes of their names, by which a script file asks for them.
static unsigned int gSimToEndOfPlayType = HashString("cSimToEndOfPlay", 0);
static unsigned int gGosubRandomType = HashString("cGosubRandom", 0);
static unsigned int gSpawnProcessType = HashString("cSpawnProcess", 0);

#endif
