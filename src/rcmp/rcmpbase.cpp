// Both SN maps place the decoder and system setup in rcmpbase.o.
// The ownership of the preceding functions remains provisional.
#include "rcmpbase.h"

namespace RCMP {

// The shared movie system is created before the host installs its allocator.
RCMP_SYSTEM rcmp_sys;

// The movie host installs its own allocation hooks before creating decoders.
RCMP_SYSTEM::RCMP_SYSTEM()
{
    mAlloc = 0;
    mFree = 0;
}

// Each decoder gets its own copy of the stream access callbacks.
DECODER::DECODER(const CODEC_IDATA* input)
{
    mInput = *input;
    mCodec = 0;
    mChunk = 0;
}

// A decoder owns its selected codec.
DECODER::~DECODER()
{
    FreeChosenCodec();
}

// Make the first chunk available before giving the codec access to this decoder.
int DECODER::ChooseCodec(CODEC* codec, CHUNK* chunk)
{
    mChunk = chunk;
    mCodec = codec;
    return codec->Init(this, chunk);
}

// Drop the codec so later frame requests can select a new one.
void DECODER::FreeChosenCodec()
{
    if (mCodec) {
        delete mCodec;
        mCodec = 0;
    }
}

// Report frame zero until a codec has been selected.
unsigned int DECODER::GetCurrentFrameNumber()
{
    if (!mCodec)
        return 0;
    return mCodec->GetCurrentFrameNumber();
}

// A zero rate means no codec has been selected.
float DECODER::GetFrameRate()
{
    if (!mCodec)
        return 0.0f;
    return mCodec->GetFrameRate();
}

// The stream callback can choose the codec on the first frame request.
FRAME* DECODER::GetFrame(unsigned int frameNumber)
{
    if (!mCodec && !mChunk)
        mInput.mGetChunk(this, mInput.mStreamer, &mChunk);
    if (!mCodec)
        return 0;
    return mCodec->GetFrame(frameNumber);
}

// Return an outstanding frame to its codec's frame pool.
void DECODER::ReleaseFrame(FRAME* frame)
{
    mCodec->ReleaseFrame(frame);
}

// Consume the pending chunk before asking the stream for another.
CHUNK* DECODER::GetChunk()
{
    CHUNK* chunk;
    if (mChunk != 0) {
        chunk = mChunk;
        mChunk = 0;
        return chunk;
    }
    mInput.mGetChunk(this, mInput.mStreamer, &chunk);
    return chunk;
}

// Let the stream reclaim a consumed chunk.
void DECODER::ReleaseChunk(CHUNK* chunk)
{
    mInput.mReleaseChunk(this, mInput.mStreamer, chunk);
}

// Start with an empty stream chunk.
CHUNK::CHUNK()
{
    mData = 0;
    mLength = 0;
    mHeader = 0;
}

// A default input has no stream callbacks.
CODEC_IDATA::CODEC_IDATA()
{
    mStreamer = 0;
    mGetChunk = 0;
    mExtraFrames = 2;
    mReleaseChunk = 0;
}

// Bind the stream callbacks for one track.
CODEC_IDATA::CODEC_IDATA(STREAMER* streamer, GetChunkCallback getChunk, ReleaseChunkCallback releaseChunk,
                         unsigned int extraFrames)
{
    mExtraFrames = extraFrames;
    mStreamer = streamer;
    mGetChunk = getChunk;
    mReleaseChunk = releaseChunk;
}

// The host retains ownership of its allocator.
inline RCMP_SYSTEM::~RCMP_SYSTEM()
{
}

}
