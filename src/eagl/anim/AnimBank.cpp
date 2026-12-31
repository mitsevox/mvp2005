#include "eagl/anim/AnimBank.h"
#include "eagl/anim/MemoryPoolManager.h"

#include <string.h>

namespace EAGLAnim {

// Gives each map its channel-specific initialization during bank load.
void AnimBank::Constructor(void* data, EAGL::DynamicLoader*, const char*) {
    AnimBank* bank = (AnimBank*)data;
    for (int i = bank->mNumAnims - 1; i >= 0; --i) {
        gMemoryPoolManager->InitAnimMemoryMapAux(bank->mAnims[i]);
    }
}

// Loaded banks need no separate destructor work.
void AnimBank::Destructor(void*) {
}

// Looks up an animation by name and returns -1 when the bank has no entry.
int AnimBank::GetAnimIndex(const char* name) {
    int low = 0;
    int high = mNumAnims - 1;
    while (low <= high) {
        int middle = (low + high) >> 1;
        int comparison = strcmp(name, mAnimNames[middle]);
        if (comparison > 0) {
            low = middle + 1;
        } else if (comparison < 0) {
            high = middle - 1;
        } else {
            return middle;
        }
    }
    return -1;
}

} // namespace EAGLAnim
