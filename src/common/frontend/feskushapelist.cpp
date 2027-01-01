// feskushapelist.cpp: a list of pictures that goes with the version of the game. See feshape.h.
#include "common/frontend/feshapelist.h"
#include "common/frontend/feskushapelist.h"

// A list of pictures that the player cannot step through.
cFESKUShapeList::cFESKUShapeList(const char* name, int depth, bool visible, bool enabled, int x,
                                 int y, int width, int height, bool wraps, bool flipX, bool flipY,
                                 bool absolute, bool keepsX, float alpha, float angle)
    : cFEShapeList(name, depth, visible, enabled, x, y, width, height, wraps, flipX, flipY,
                   absolute, keepsX, alpha, angle)
{
    mType = FEELEMENT_SKU_SHAPE_LIST;
}

// Nothing to set up.
void cFESKUShapeList::Init() {}
