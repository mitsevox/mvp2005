#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/eventnametable.h"
#include "eagl/scratchbuffer.h"
#include "eagl/skeleton.h"

#include <string.h>

extern "C" EAGLAnim::MemoryPoolManager* lbl_80626DD0;

namespace EAGLAnim {

extern "C" ScratchBuffer lbl_806AA8BC[3];
extern "C" MemoryPoolManager* lbl_80626DCC;
extern "C" char* lbl_80627284;

// Returns a bone's still pose with homogeneous scale and translation.
void Skeleton::GetBoneStillPose(int bone, StillPose* output) const {
    const StillPose& pose = mBones[bone].pose;
    output->scale.x = pose.scale.x;
    output->scale.y = pose.scale.y;
    output->scale.z = pose.scale.z;
    output->scale.w = 1.0f;
    output->rotation.x = pose.rotation.x;
    output->rotation.y = pose.rotation.y;
    output->rotation.z = pose.rotation.z;
    output->rotation.w = pose.rotation.w;
    output->translation.x = pose.translation.x;
    output->translation.y = pose.translation.y;
    output->translation.z = pose.translation.z;
    output->translation.w = 1.0f;
}

// Updates the bone's stored skin transform in row-vector order.
void Skeleton::PostMultiplyBoneSkinTransform(int bone, const EAGL::Transform& transform) {
    mBones[bone].skinTransform.PostMult(transform);
}

// Returns the matching index, or writes the insertion index and returns -1 on a miss.
int EventNameTable::Find(const char* name, int* insertionIndex) const {
    *insertionIndex = 0;
    int last = mCount - 1;
    while (*insertionIndex <= last) {
        int middle = (*insertionIndex + last) >> 1;
        int order = strcmp(name, mEntries[middle].name);
        if (order > 0) {
            *insertionIndex = middle + 1;
        } else if (order < 0) {
            last = middle - 1;
        } else {
            return mEntries[middle].index;
        }
    }
    return -1;
}

// Installs the default pool and registers animation banks with the resource loader.
void Initializer::InitInternal(unsigned int poolSize, bool) {
    lbl_80626DCC = new MemoryPoolManager;
    if (lbl_80626DD0 == 0) {
        lbl_80626DD0 = lbl_80626DCC;
    }
    lbl_80626DD0->InitAux(poolSize);
    lbl_80627284 = static_cast<char*>(EAGLInternal::EAGLMalloc(1, 0));
    EAGL::DynamicLoader::gConsPool.AddType(EAGL::DynamicLoader::AnimBankType, AnimBank::Constructor,
                                         AnimBank::Destructor);
}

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

// Removes animation-bank loading and releases the storage owned by the animation library.
void Initializer::CleanupInternal() {
    EAGL::DynamicLoader::gConsPool.RemoveType(EAGL::DynamicLoader::AnimBankType);
    FreeScratchBuffers();
    if (lbl_80627284 != 0) {
        EAGLInternal::EAGLFree(lbl_80627284, 1);
    }
    lbl_80626DD0->CleanupAux();
    delete lbl_80626DCC;
}

} // namespace EAGLAnim
