#ifndef RCMP_VP6_CODEC_H
#define RCMP_VP6_CODEC_H

#include <Allocator/iallocator.h>
#include "rcmpbase.h"

// A VP6 frame holds a shape header for the decoder's pixel planes.
class VP6_FRAME : public RCMP::FRAME, public RCMP::FRAME_LINK {
public:
    VP6_FRAME(unsigned int width, unsigned int height);
    ~VP6_FRAME();
    void operator delete(void* pointer) { RCMP::rcmp_sys.mFree(pointer); }

    friend class VP6_CODEC_INTERNAL;

    int mRefCount;
};

// In progress. The UEFA and GoldenEye maps name the VP6 adapter.
class VP6_CODEC_INTERNAL : public RCMP::CODEC {
public:
    VP6_CODEC_INTERNAL();
    void* operator new(size_t size) {
        return RCMP::rcmp_sys.mAlloc("", size, 0, 0, RCMP::rcmp_sys.mAllocContext);
    }
    virtual ~VP6_CODEC_INTERNAL();
    virtual int Init(RCMP::DECODER* decoder, RCMP::CHUNK*);
    virtual RCMP::FRAME* GetFrame(unsigned int frameNumber);
    virtual unsigned int GetCurrentFrameNumber();
    virtual float GetFrameRate();
    virtual void ReleaseFrame(RCMP::FRAME* frame);

private:
    void GetNextChunk(RCMP::CHUNK** chunk);
    void ReleaseChunk(RCMP::CHUNK* chunk);
    VP6_FRAME* GetFrameFromList();
    VP6_FRAME* DecodeChunk(RCMP::CHUNK* chunk);

    struct PB_INSTANCE* mPlayback;
    unsigned int mWidth;
    unsigned int mHeight;
    // State between the frame dimensions and frame rate is in progress.
    char mPad10[8];
    float mFrameRate;
    // Player state between the frame rate and frame counter is in progress.
    char mPad1C[4];
    unsigned int mFrameNumber;
    RCMP::FRAME_LIST mUsedFrames;
    RCMP::FRAME_LIST mFreeFrames;
    RCMP::DECODER* mDecoder;
};

// This VP6 allocator's type comes from the UEFA and GoldenEye maps.
class MyAllocator : public EA::Allocator::IAllocator {
public:
    // Begin with one owner and no charged decoder allocations.
    MyAllocator() : mRefCount(1), mPeakBytes(0), mAllocatedBytes(0), mAllocationCount(0) {}
    virtual ~MyAllocator();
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
