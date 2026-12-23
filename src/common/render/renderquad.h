// renderquad.h: a textured quad that waits to be drawn. The shared client (sharedrenderclient.h) and
// the pool that draws the front end (cRenderClientPool) keep lists of them. Names are ours
// (evidence.tsv).
#ifndef RENDERQUAD_H
#define RENDERQUAD_H

#include "eagl/singledraw.h"
#include "realcore/realmath.h"

struct cRenderQuad {
    enum {
        CORNERS = 4
    };

    EAGL::TAR* mTexture;            // 0x00
    EAGL::Colour mColour;           // 0x04
    COORD4 mPoints[CORNERS];        // 0x08
    COORD4 mTexturePoints[CORNERS]; // 0x48
    int mUnk88;                     // 0x88 only the pool uses it
    int mUnk8C;                     // 0x8C the same
    int mGroup;                     // 0x90 what is drawn or removed together; the pool's layer
    int mUnk94;                     // 0x94 only the pool uses it
};

#endif
