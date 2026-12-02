#ifndef RCMP_MAD_CODEC_H
#define RCMP_MAD_CODEC_H

#include <stddef.h>
#include "rcmpbase.h"

// A MAD frame owns its shape header and the contiguous decoded pixel planes.
class MAD_FRAME : public RCMP::FRAME, public RCMP::FRAME_LINK {
public:
    MAD_FRAME(unsigned int width, unsigned int height);
    ~MAD_FRAME();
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
    void GetNextChunk(RCMP::CHUNK** chunk);
    void ReleaseChunk(RCMP::CHUNK* chunk);
    RCMP::FRAME* DecodeChunk(RCMP::CHUNK* chunk);
    MAD_FRAME* CreateIorP();
    MAD_FRAME* CreateB();

    float mFrameRate;
    // The header timing word at +8 is in progress.
    char mPad08[4];
    int mNeedsHeader;
    // Movie dimensions between the header flag and held frame are in progress.
    char mPad10[8];
    RCMP::FRAME* mFrame;
    unsigned int mFrameNumber;
    RCMP::FRAME_LIST mUsedFrames;
    RCMP::FRAME_LIST mFreeFrames;
    RCMP::DECODER* mDecoder;
};

#endif
