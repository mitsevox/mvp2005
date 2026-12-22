// SingleDrawGouraud.h: the primitive SingleDrawGouraud.cpp draws, which EAGL::DrawGouraud fills in.
// The file name is ours.
#ifndef RENDERMETHODS_SINGLEDRAWGOURAUD_H
#define RENDERMETHODS_SINGLEDRAWGOURAUD_H

#include "eagl/dlopen.h"
#include "eagl/geoprim.h"
#include "eagl/rendermethod.h"
#include "realcore/realmath.h"

extern EAGL::RenderMethod rm_SingleDrawGouraud;

// The primitive this method draws: 5 inputs, matched to a model's data by name.
struct GeoPrim_SingleDrawGouraud : EAGL::GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; EAGL::Colour* data; } Colours;
    struct { int nElem; EAGL::GeoPrimState* data; } State;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_SingleDrawGouraud() {
        bool valid;
        mpRenderMethod = &rm_SingleDrawGouraud;
        mpcode = 0;
        MVMatrix.data = (const MATRIX4*)EAGL::DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
    }

    static const int MaxElem;
    static int gIdentifier;
    static void* gVolatileData[2];
    static void* gLastVolatileSource[2];
    static int gNumVolatiles;
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

#endif
