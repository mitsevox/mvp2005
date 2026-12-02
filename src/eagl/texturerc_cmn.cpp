// texturerc_cmn.cpp: libeaglSNz.a(texturerc_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps; the
// file name is theirs. Building and destroying a render-to-texture target.
#include "eagl/rendercontext.h"

using namespace EAGL;
using namespace EAGLInternal;

// Starts the texture target's diagnostic level.
VerbosityControl TextureRenderContext::sVerbosityControl(4);

// A render target that draws into a texture on the given device.
TextureRenderContext::TextureRenderContext(Device* device)
    : RenderContextBase(RCT_TEXTURERENDERCONTEXT, EXTENSION_OBJ, mPrivate), EXTENSION_OBJ(this),
      mPrivate(this), mDevice(device) {
}

TextureRenderContext::~TextureRenderContext() {
}
