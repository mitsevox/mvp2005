#ifndef EAGL_GEOPRIM_H
#define EAGL_GEOPRIM_H

namespace EAGL {

class RenderMethod;

// Render method and command data for a primitive. Layout from the disc's libmatd.a DWARF.
// In progress: the recorded inline drawing and allocation methods are still unrecovered.
struct GeoPrim {
    RenderMethod* mpRenderMethod;
    unsigned char* mpcode;

    static int* gLastIdentifier;
    static int gLastCompBlockIdx;

    bool Optimize(int index);
};

} // namespace EAGL

#endif
