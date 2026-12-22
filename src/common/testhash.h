// testhash.h: the hash of the word "test". The scripts and the debug menu each work out a copy as the
// game starts, and neither reads it. The name is ours.
#ifndef TESTHASH_H
#define TESTHASH_H

#include "gamelib/gamelib.h"

static const unsigned int kTestHash = HashString("test", 0);

#endif
