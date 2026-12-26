// testhash.h: the hash of the word "test". The scripts, the database, the debug menu and other parts of
// the game each work out a copy as the game starts. Only the sound code and the disc drive's read one:
// the sound mixer's record has that name. The name is ours.
#ifndef TESTHASH_H
#define TESTHASH_H

#include "gamelib/gamelib.h"

static const unsigned int kTestHash = HashString("test", 0);

#endif
