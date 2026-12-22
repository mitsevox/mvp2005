// rendermethods.h: what the render methods share. The file name is ours. EA kept each method in two
// files, X.cpp and the X0.inl it includes, in the build folder compile/objrms.gcSN (the disc's
// libmatd.a lists both), so a tool probably wrote them. Left out, because the game's build has
// nothing of them: the InternalProfiler local named profile in both functions of a method, and the
// operator new and delete overloads of each primitive.
#ifndef RENDERMETHODS_RENDERMETHODS_H
#define RENDERMETHODS_RENDERMETHODS_H

#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/gcbuffer.h"
#include "eagl/geoprim.h"
#include "eagl/model.h"
#include "eagl/pcode.h"
#include "eagl/rendercontext.h"
#include "eagl/rendermethod.h"
#include "eagl/tar.h"
#include "eagl/tevstage.h"
#include "eagl/transform.h"
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os/OSCache.h>

using namespace EAGL;
using namespace EAGLInternal;

// The packed vertex formats a model's data can come in, fixed-point where the members are short
// or char. SetAttributeFormat's last argument gives the number of fraction bits.
struct COORD3_s16 {
    short x; // 0x0
    short y; // 0x2
    short z; // 0x4
};

struct COORD2_s16 {
    short x; // 0x0
    short y; // 0x2
};

struct COORD2_u8 {
    unsigned char x; // 0x0
    unsigned char y; // 0x1
};

// A colour in 16 bits, 4 for each part.
struct GCColourRGBA4 {
    unsigned short c; // 0x0
};

// Three lights and the ambient light. The last colour is the ambient one.
struct LightBlock {
    COORD4 Position[3]; // 0x00
    COORD4 Colours[4];  // 0x30
};

// Blend each vertex group's bones into the matrices its vertices index, and load them. The first
// makes matrices for positions, the second also ones for normals and for normals used as texture
// coordinates. Both are written in assembly.
extern "C" {
void SkinGeneratePosMatrices(const COORD4* weights, int numweights, const MATRIX4* matrixpalette,
                             const MATRIX4* worldmatrix);
void SkinGeneratePosNormalAndNormTexMapMatrices(const COORD4* weights, int numweights,
                                                const MATRIX4* matrixpalette,
                                                const MATRIX4* worldmatrix);
}

static inline void GXFastCallDisplayList(const void* list, u32 nbytes) {
    GXWGFifo.u8 = GX_CMD_CALL_DL;
    GXWGFifo.u32 = (u32)list;
    GXWGFifo.u32 = nbytes;
}

#endif
