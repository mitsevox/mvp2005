// IrradGouraudOnHemisphere.h: the primitive IrradGouraudOnHemisphere.cpp draws, which
// SphereMapManager fills in. The file name is ours.
#ifndef RENDERMETHODS_IRRADGOURAUDONHEMISPHERE_H
#define RENDERMETHODS_IRRADGOURAUDONHEMISPHERE_H

#include "eagl/base.h"
#include "eagl/dlopen.h"
#include "eagl/geoprim.h"
#include "eagl/rendermethod.h"
#include "realcore/realmath.h"

extern EAGL::RenderMethod rm_IrradGouraudOnHemisphere;

// The primitive this method draws: 6 inputs, matched to a model's data by name.
struct GeoPrim_IrradGouraudOnHemisphere : EAGL::GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } ViewMatrix;
    struct { int nElem; COORD4* data; } IrradBlock;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; COORD4* data; } Normals;
    struct { int nElem; EAGL::GeoPrimState* data; } State;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_IrradGouraudOnHemisphere() {
        bool valid;
        mpRenderMethod = &rm_IrradGouraudOnHemisphere;
        mpcode = 0;
        ViewMatrix.data = (const MATRIX4*)EAGL::DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpViewMatrix", valid);
        ViewMatrix.nElem = 1;
    }

    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* object, unsigned int size) {
        EAGLInternal::EAGLFree(object, size);
    }

    static const int MaxElem;
    static int gIdentifier;
    static void* gVolatileData[1];
    static void* gLastVolatileSource[1];
    static int gNumVolatiles;
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

#endif
