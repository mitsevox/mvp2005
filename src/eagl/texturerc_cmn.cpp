// texturerc_cmn.cpp: libeaglSNz.a(texturerc_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps; the
// file name is theirs. Building and destroying a render-to-texture target. In progress: the
// static initializer (0x803E097C) and the global constructor that calls it (0x803E0AA0) stay in
// asm; the object's .bss is not split.
#include "eagl/rendercontext.h"

using namespace EAGL;
using namespace EAGLInternal;

// A render target that draws into a texture on the given device.
TextureRenderContext::TextureRenderContext(Device* device)
    : RenderContextBase(RCT_TEXTURERENDERCONTEXT, EXTENSION_OBJ, mPrivate), EXTENSION_OBJ(this),
      mPrivate(this), mDevice(device) {
}

TextureRenderContext::~TextureRenderContext() {
}
