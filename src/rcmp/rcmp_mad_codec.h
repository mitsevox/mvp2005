#ifndef RCMP_MAD_CODEC_H
#define RCMP_MAD_CODEC_H

#include "rcmpbase.h"

// In progress. The UEFA and GoldenEye maps name the MAD adapter.
class MAD_CODEC_INTERNAL : public RCMP::CODEC {
public:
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

    float mFrameRate;
    // The header timing word at +8 is in progress.
    char mPad08[4];
    int mNeedsHeader;
    // Movie dimensions between the header flag and held frame are in progress.
    char mPad10[8];
    RCMP::FRAME* mFrame;
    unsigned int mFrameNumber;
    // The frame-pool lists are in progress.
    char mPad20[0x10];
    RCMP::DECODER* mDecoder;
};

#endif
