#include "eagl/dlopen.h"
#include "eagl/viewport.h"

namespace EAGL {

// Exposes the live viewport matrices to loaded render methods.
void SymbolInit() {
    DynamicLoader::AddSymbol("EAGL::ViewPort::gpProjectionMatrix", &gProjectionMatrix);
    DynamicLoader::AddSymbol("EAGL::ViewPort::gpViewMatrix", &gViewMatrix);
    DynamicLoader::AddSymbol("EAGL::ViewPort::gpModelMatrix", &gModelMatrix);
    DynamicLoader::AddSymbol("EAGL::ViewPort::gpModelViewMatrix", &gModelViewMatrix);
    DynamicLoader::AddSymbol("EAGL::ViewPort::gpViewProjectionMatrix", &gViewProjectionMatrix);
    DynamicLoader::AddSymbol("EAGL::ViewPort::gpModelViewProjectionMatrix", &gModelViewProjectionMatrix);
}

} // namespace EAGL
