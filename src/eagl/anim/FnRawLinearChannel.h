#ifndef EAGL_ANIM_FNRAWLINEARCHANNEL_H
#define EAGL_ANIM_FNRAWLINEARCHANNEL_H

#include "eagl/anim/AnimMemoryMap.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

// A track of plain numbers, one for each channel in every frame.
class RawLinearChannel : public AnimMemoryMap {
public:
    // The samples follow the channel list, from the next 4-byte boundary on.
    const float* GetFrames() const {
        const unsigned short* channels = mChannels;
        return (const float*)&channels[(mNumChannels + 1) / 2 * 2];
    }

    // The values at a time, between two of the frames when it falls there and that is asked for.
    void Eval(float time, float* values, bool interpolate) const {
        int frame = (int)time;
        if (frame < 0) {
            const unsigned short* channels = mChannels;
            const float* samples = GetFrames();
            for (int i = 0; i < mNumChannels; i++) {
                values[channels[i]] = samples[i];
            }
        } else if (frame >= mNumFrames - 1) {
            const unsigned short* channels = mChannels;
            const float* samples = GetFrames() + (mNumFrames - 1) * mNumChannels;
            for (int i = 0; i < mNumChannels; i++) {
                values[channels[i]] = samples[i];
            }
        } else {
            float weight = time - frame;
            if (weight != 0.0f && interpolate) {
                const unsigned short* channels = mChannels;
                int nextFrame = frame + 1;
                const float* samples = GetFrames() + frame * mNumChannels;
                const float* nextSamples = GetFrames() + nextFrame * mNumChannels;
                for (int i = 0; i < mNumChannels; i++) {
                    values[channels[i]] = weight * (nextSamples[i] - samples[i]) + samples[i];
                }
            } else {
                const unsigned short* channels = mChannels;
                const float* samples = GetFrames() + frame * mNumChannels;
                for (int i = 0; i < mNumChannels; i++) {
                    values[channels[i]] = samples[i];
                }
            }
        }
    }

    unsigned short mNumChannels;
    unsigned short mNumFrames;
    unsigned short mChannels[1]; // Where each channel goes in the values.
};

// Plays a track of plain numbers.
class FnRawLinearChannel : public FnAnimWithMap {
public:
    FnRawLinearChannel() : mInterpolate(true) { mKind = AnimTypeId::RawLinear; }
    virtual ~FnRawLinearChannel() {}
    virtual void Eval(float previousTime, float time, float* values) {
        ((const RawLinearChannel*)mMap)->Eval(time, values, mInterpolate);
    }
    virtual bool GetLength(float& length) const {
        int frames = ((const RawLinearChannel*)mMap)->mNumFrames;
        length = frames;
        return true;
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    bool mInterpolate;
};

} // namespace EAGLAnim

#endif
