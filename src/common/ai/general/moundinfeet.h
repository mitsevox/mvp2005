// moundinfeet.h: the pitcher's spot in feet. The commentary measures hits from it; the start-up file
// has a copy that no code reads. The name is ours.
#ifndef MOUNDINFEET_H
#define MOUNDINFEET_H

#include "common/ai/general/basedirections.h"

static const COORD3 kMoundPositionInFeet = Scale(kMoundPosition, 1.0f / 12.0f);

#endif
