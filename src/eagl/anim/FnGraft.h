#ifndef EAGL_ANIM_FNGRAFT_H
#define EAGL_ANIM_FNGRAFT_H

#include "eagl/anim/FnAnim.h"
#include "eagl/base.h"

namespace EAGLAnim {

// Plays several players into the same values, one after the other.
class FnGraft : public FnAnim {
public:
    FnGraft() { mKind = AnimTypeId::Graft; }
    virtual ~FnGraft() {}
    virtual void Eval(float previousTime, float time, float* values) {
        for (int i = 0; i < mNumPlayers; ++i) {
            mPlayers[i]->Eval(previousTime, time, values);
        }
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    FnAnim** mPlayers;
    int mNumPlayers;
};

} // namespace EAGLAnim

#endif
