#include "eagl/anim/FnRawPoseChannel.h"
#include "eagl/anim/BoneMask.h"
#include "eagl/anim/RawPoseChannel.h"

namespace EAGLAnim {

// Ends raw pose playback; deleting the player releases its own storage.
FnRawPoseChannel::~FnRawPoseChannel() {
}

// Releases raw pose player memory through the current EAGL allocator.
void FnRawPoseChannel::operator delete(void* pointer, unsigned int size) {
    EAGLInternal::EAGLFree(pointer, size);
}

// Reports the raw pose track's length in frames.
bool FnRawPoseChannel::GetLength(float& length) const {
    length = ((const RawPoseChannel*)mMap)->mNumFrames;
    return true;
}

// Samples the full pose at the interval's final time.
void FnRawPoseChannel::Eval(float, float time, float* values) {
    ((RawPoseChannel*)mMap)->Eval(time, values, mInterpolate, 0);
}

// Produces the SQT pose with the caller's bone selection.
bool FnRawPoseChannel::EvalSQT(float time, float* pose, const BoneMask* mask) {
    ((RawPoseChannel*)mMap)->Eval(time, pose, mInterpolate, mask);
    return true;
}

} // namespace EAGLAnim
