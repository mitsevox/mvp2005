// SingleDrawTexture.h: the primitive SingleDrawTexture.cpp draws, which EAGL::DrawTextured fills
// in. The file name is ours.
#ifndef EAGL_SINGLEDRAWTEXTURE_H
#define EAGL_SINGLEDRAWTEXTURE_H

#include "eagl/dlopen.h"
#include "eagl/geoprim.h"
#include "eagl/rendermethod.h"
#include "realcore/realmath.h"

namespace EAGL {
class TAR;
} // namespace EAGL

extern EAGL::RenderMethod rm_SingleDrawTexture;

// The primitive this method draws: 7 inputs, matched to a model's data by name.
struct GeoPrim_SingleDrawTexture : EAGL::GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; EAGL::Colour* data; } Colours;
    struct { int nElem; COORD2* data; } UV;
    struct { int nElem; EAGL::TAR* data; } Texture;
    struct { int nElem; EAGL::GeoPrimState* data; } State;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_SingleDrawTexture() {
        bool valid;
        mpRenderMethod = &rm_SingleDrawTexture;
        mpcode = 0;
        MVMatrix.data = (const MATRIX4*)EAGL::DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
    }

    static const int MaxElem;
    static int gIdentifier;
    static void* gVolatileData[3];
    static void* gLastVolatileSource[3];
    static int gNumVolatiles;
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

#endif
