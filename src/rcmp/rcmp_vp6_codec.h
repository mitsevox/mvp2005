#ifndef RCMP_VP6_CODEC_H
#define RCMP_VP6_CODEC_H

#include <Allocator/iallocator.h>
#include "rcmpbase.h"

// A VP6 frame holds a shape header for the decoder's pixel planes.
class VP6_FRAME : public RCMP::FRAME, public RCMP::FRAME_LINK {
public:
    VP6_FRAME(unsigned int width, unsigned int height);
    ~VP6_FRAME();
    // Frames live in the memory of whoever plays the movie.
    void* operator new(size_t size) {
        return RCMP::rcmp_sys.mAlloc("", size, 0, 0, RCMP::rcmp_sys.mAllocContext);
    }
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
    // Makes one more frame for the decoder to work with.
    void AddFrame(int width, int height) {
        mFreeFrames.Prepend(new VP6_FRAME(width, height));
    }

    void GetNextChunk(RCMP::CHUNK** chunk);
    void ReleaseChunk(RCMP::CHUNK* chunk);
    VP6_FRAME* GetFrameFromList();
    VP6_FRAME* DecodeChunk(RCMP::CHUNK* chunk);

    struct PB_INSTANCE* mPlayback;
    int mWidth;
    int mHeight;
    int mLumaSize;   // The size of the brightness plane, in bytes.
    int mChromaSize; // The size of each of the two colour planes.
    float mFrameRate;
    bool mNeedsHeader; // Until the first chunk has been read.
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

    // Prefix each block with its size so it can be accounted for when freed.
    virtual void* Alloc(size_t size, const EA::TagValuePair&) {
        mAllocatedBytes += size;
        if (mAllocatedBytes > mPeakBytes)
            mPeakBytes = mAllocatedBytes;
        ++mAllocationCount;

        size_t* block = (size_t*)RCMP::rcmp_sys.mAlloc("MyAllocator::Alloc", size + sizeof(size_t), 0, 4,
                                                   RCMP::rcmp_sys.mAllocContext);
        *block = size;
        return block + 1;
    }

    // Use the block's own size prefix to update the current allocation total.
    virtual void Free(void* block, size_t) {
        size_t* allocation = (size_t*)block - 1;
        mAllocatedBytes -= *allocation;
        RCMP::rcmp_sys.mFree(allocation);
    }

    // A decoder holds a reference while it can submit allocation requests.
    virtual int AddRef() { return ++mRefCount; }

    // Release this allocator when its final reference is dropped.
    virtual int Release() {
        if (--mRefCount == 0)
            delete this;
        return mRefCount;
    }

    virtual ~MyAllocator() {}

private:
    int mRefCount;
    int mPeakBytes;
    int mAllocatedBytes;
    unsigned int mAllocationCount;
};

#endif
