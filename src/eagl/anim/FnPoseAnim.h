#ifndef EAGL_ANIM_FNPOSEANIM_H
#define EAGL_ANIM_FNPOSEANIM_H

#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

// Plays a track of poses taken from a palette.
class FnPoseAnim : public FnAnimWithMap {
public:
    FnPoseAnim();
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual int GetDimension() const;
    virtual bool EvalPose(float time, const PosePaletteBank* palette, float* pose);
    virtual bool GetLength(float& length) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    unsigned short mKeyIndex;
};

} // namespace EAGLAnim

#endif
