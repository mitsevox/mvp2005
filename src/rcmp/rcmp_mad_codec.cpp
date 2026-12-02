// The UEFA map places the MAD adapter in librcmpdecoderz.a.
#include "rcmp_mad_codec.h"

// Return the keyframe tag at end of stream so the forward search can stop.
static unsigned int GetChunkType(RCMP::CHUNK* chunk)
{
    if (chunk) {
        const unsigned char* data = chunk->mData;
        return ((unsigned int)data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
    }
    return 'MADk';
}

// Associate the stream and clear any held frame before the first request.
int MAD_CODEC_INTERNAL::Init(RCMP::DECODER* decoder, RCMP::CHUNK*)
{
    mFrameNumber = 0;
    mDecoder = decoder;
    mFrame = 0;
    return 2;
}

// Expose the frame position used by the movie player's clock.
unsigned int MAD_CODEC_INTERNAL::GetCurrentFrameNumber()
{
    return mFrameNumber;
}

// Expose the movie's frame rate for playback timing.
float MAD_CODEC_INTERNAL::GetFrameRate()
{
    return mFrameRate;
}

// Advance the input position for each chunk request, including end of stream.
void MAD_CODEC_INTERNAL::GetNextChunk(RCMP::CHUNK** chunk)
{
    *chunk = mDecoder->GetChunk();
    ++mFrameNumber;
}

// Only outstanding chunks have stream storage to return.
void MAD_CODEC_INTERNAL::ReleaseChunk(RCMP::CHUNK* chunk)
{
    if (chunk)
        mDecoder->ReleaseChunk(chunk);
}

// Seek to a keyframe for large gaps. Short gaps can skip MADe chunks.
RCMP::FRAME* MAD_CODEC_INTERNAL::GetFrame(unsigned int frameNumber)
{
    RCMP::CHUNK* chunk;
    GetNextChunk(&chunk);

    if (mNeedsHeader == 0) {
        int framesToSkip = frameNumber - mFrameNumber;
        if (framesToSkip > 2) {
            do {
                ReleaseChunk(chunk);
                GetNextChunk(&chunk);
            } while (GetChunkType(chunk) != 'MADk');
        } else if (framesToSkip > 0) {
            for (int i = 0; i < framesToSkip; ++i) {
                if (GetChunkType(chunk) == 'MADe') {
                    ReleaseChunk(chunk);
                    GetNextChunk(&chunk);
                }
            }
        }
    }

    if (chunk) {
        RCMP::FRAME* frame = DecodeChunk(chunk);
        ReleaseChunk(chunk);
        return frame;
    }
    if (mFrame) {
        ReleaseFrame(mFrame);
        mFrame = 0;
    }
    return 0;
}
