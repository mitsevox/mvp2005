#include "eagl/dlopen.h"
#include "eagl/viewport.h"

using namespace EAGLInternal;

namespace EAGL {

// Exposes the live viewport matrices to loaded render methods.
void SymbolInit() {
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpProjectionMatrix", &gGlobalProjectionMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpViewMatrix", &gGlobalViewMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpModelMatrix", &gGlobalModelMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpModelViewMatrix", &gGlobalModelViewMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpViewProjectionMatrix", &gGlobalViewProjectionMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpModelViewProjectionMatrix", &gGlobalModelViewProjectionMatrix);
}

} // namespace EAGL
