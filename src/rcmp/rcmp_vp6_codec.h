#ifndef RCMP_VP6_CODEC_H
#define RCMP_VP6_CODEC_H

#include <Allocator/iallocator.h>
#include "rcmpbase.h"

// In progress. The UEFA and GoldenEye maps name the VP6 adapter.
class VP6_CODEC_INTERNAL : public RCMP::CODEC {
public:
    virtual ~VP6_CODEC_INTERNAL();
    virtual int Init(RCMP::DECODER* decoder, RCMP::CHUNK*);
    virtual RCMP::FRAME* GetFrame(unsigned int frameNumber);
    virtual unsigned int GetCurrentFrameNumber();
    virtual float GetFrameRate();
    virtual void ReleaseFrame(RCMP::FRAME* frame);

private:
    void GetNextChunk(RCMP::CHUNK** chunk);
    void ReleaseChunk(RCMP::CHUNK* chunk);

    // VP6 decoder state before the frame rate is in progress.
    char mPad04[0x14];
    float mFrameRate;
    // Player state between the frame rate and frame counter is in progress.
    char mPad1C[4];
    unsigned int mFrameNumber;
    // The frame-pool lists are in progress.
    char mPad24[0x10];
    RCMP::DECODER* mDecoder;
};

// This VP6 allocator's type comes from the UEFA and GoldenEye maps.
class MyAllocator : public EA::Allocator::IAllocator {
public:
    virtual void* Alloc(size_t size, const EA::TagValuePair& flags);
    virtual void Free(void* block, size_t size);
    virtual int AddRef();
    virtual int Release();

private:
    int mRefCount;
    int mPeakBytes;
    int mAllocatedBytes;
    unsigned int mAllocationCount;
};

#endif
