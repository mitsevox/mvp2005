#ifndef RCMP_MAD_CODEC_H
#define RCMP_MAD_CODEC_H

#include <stddef.h>
#include "rcmpbase.h"

// A MAD frame owns its shape header and the contiguous decoded pixel planes.
class MAD_FRAME : public RCMP::FRAME, public RCMP::FRAME_LINK {
public:
    MAD_FRAME(unsigned int width, unsigned int height);
    ~MAD_FRAME();
    // Frames live in the memory of whoever plays the movie.
    void* operator new(size_t size) {
        return RCMP::rcmp_sys.mAlloc("", size, 0, 0, RCMP::rcmp_sys.mAllocContext);
    }
    void operator delete(void* pointer) { RCMP::rcmp_sys.mFree(pointer); }

    int mRefCount;
};

// In progress. The UEFA and GoldenEye maps name the MAD adapter.
class MAD_CODEC_INTERNAL : public RCMP::CODEC {
public:
    MAD_CODEC_INTERNAL();
    void* operator new(size_t size) {
        return RCMP::rcmp_sys.mAlloc("", size, 0, 0, RCMP::rcmp_sys.mAllocContext);
    }
    virtual ~MAD_CODEC_INTERNAL();
    virtual int Init(RCMP::DECODER* decoder, RCMP::CHUNK*);
    virtual RCMP::FRAME* GetFrame(unsigned int frameNumber);
    virtual unsigned int GetCurrentFrameNumber();
    virtual float GetFrameRate();
    virtual void ReleaseFrame(RCMP::FRAME* frame);

private:
    // Makes one more frame for the decoder to work with.
    void AddFrame(int width, int height) {
        mFreeFrames.Prepend(new MAD_FRAME(width, height));
    }

    void GetNextChunk(RCMP::CHUNK** chunk);
    void ReleaseChunk(RCMP::CHUNK* chunk);
    MAD_FRAME* DecodeChunk(RCMP::CHUNK* chunk);
    MAD_FRAME* CreateIorP();
    MAD_FRAME* CreateB();

    float mFrameRate;
    int mFrameTime; // How long a picture stays, in milliseconds with 16 bits of fraction.
    bool mNeedsHeader; // Until the first chunk has been read.
    int mWidth;
    int mHeight;
    MAD_FRAME* mFrame; // The picture that the next one is worked out from.
    unsigned int mFrameNumber;
    RCMP::FRAME_LIST mUsedFrames;
    RCMP::FRAME_LIST mFreeFrames;
    RCMP::DECODER* mDecoder;
};

#endif
