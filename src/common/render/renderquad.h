// renderquad.h: a textured quad that waits to be drawn. The shared client (sharedrenderclient.h) and
// the pool that draws the front end (cRenderClientPool) keep lists of them. Names are ours
// (evidence.tsv).
#ifndef RENDERQUAD_H
#define RENDERQUAD_H

#include "eagl/singledraw.h"
#include "realcore/realmath.h"

class cTPScene;

struct cRenderQuad {
    enum {
        CORNERS = 4
    };

    EAGL::TAR* mTexture;            // 0x00
    EAGL::Colour mColour;           // 0x04
    COORD4 mPoints[CORNERS];        // 0x08
    COORD4 mTexturePoints[CORNERS]; // 0x48
    int mLayer;                     // 0x88 the lowest is drawn first; only the pool uses it
    int mOrder;                     // 0x8C when it was added, among those of one layer; the same
    int mGroup;                     // 0x90 what is drawn or removed together
    cTPScene* mScene;               // 0x94 is drawn in its place if it is set; only the pool uses it
};

#endif
