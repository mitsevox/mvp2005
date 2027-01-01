// feskushapelist.h: the picture on a menu screen that differs with the version of the game
// ("SKUShapeList" in the element type table). The class name is EA's type name with the front end's
// prefix; the rest is ours (evidence.tsv).
#ifndef FESKUSHAPELIST_H
#define FESKUSHAPELIST_H

#include "common/frontend/feshapelist.h"

// A list of pictures that differ with the version of the game that is sold.
class cFESKUShapeList : public cFEShapeList {
public:
    cFESKUShapeList(const char* name, int depth, bool visible, bool enabled, int x, int y,
                    int width, int height, bool wraps, bool flipX, bool flipY, bool absolute,
                    bool keepsX, float alpha, float angle);

    virtual void Init();

    virtual bool Next() { return false; }
    virtual bool Previous() { return false; }
};

#endif
