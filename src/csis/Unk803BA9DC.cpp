#include "eagl/eaglanim.h"
#include "eagl/scratchbuffer.h"

extern "C" EAGLAnim::MemoryPoolManager* lbl_80626DD0;

namespace EAGLAnim {

extern "C" ScratchBuffer lbl_806AA8BC[3];

// Reports occupied space in the active animation allocator.
unsigned int GetUsedPoolSize() {
    return lbl_80626DD0->GetUsedPoolSizeAux();
}

// Resets the active animation allocator for the next set of channels.
void ResetPool() {
    lbl_80626DD0->ResetPoolAux();
}

// Releases the backing storage when the last player has finished with it.
void ScratchBuffer::FreeBuffer() {
    --mReferences;
    if (mBuffer != 0 && mReferences <= 0) {
        EAGLInternal::EAGLFree(mBuffer, mSize);
        mBuffer = 0;
    }
}

// Selects one of the shared temporary records used during sampling.
ScratchBuffer& GetScratchBuffer(int index) {
    return lbl_806AA8BC[index];
}

// Releases the shared scratch storage when the animation system shuts down.
void FreeScratchBuffers() {
    ScratchBuffer* scratch = lbl_806AA8BC;
    do {
        if (scratch->mBuffer != 0) {
            EAGLInternal::EAGLFree(scratch->mBuffer, scratch->mSize);
        }
        ++scratch;
    } while (scratch <= &lbl_806AA8BC[2]);
}

} // namespace EAGLAnim
