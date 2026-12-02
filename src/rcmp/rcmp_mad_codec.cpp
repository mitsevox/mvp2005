// The UEFA map places the MAD adapter in librcmpdecoderz.a.
#include "rcmp_mad_codec.h"
#include "realcore/realmem.h"
#include "realgraph/realshape/shape.h"

extern "C" void REAL_abortmessage(const char* format, ...);

// Return the keyframe tag at end of stream so the forward search can stop.
static unsigned int GetChunkType(RCMP::CHUNK* chunk)
{
    if (chunk) {
        const unsigned char* data = chunk->mData;
        return ((unsigned int)data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
    }
    return 'MADk';
}

// Allocate the shape header together with a frame's decoded MAD pixel planes.
MAD_FRAME::MAD_FRAME(unsigned int width, unsigned int height)
{
    mFormat = 1;
    mPrevious = reinterpret_cast<RCMP::FRAME_LINK*>(3);
    mNext = reinterpret_cast<RCMP::FRAME_LINK*>(3);
    mRefCount = 0;
    unsigned int size = (height * 3 * width) / 2 + sizeof(SHAPE);
    mShape = (SHAPE*)RCMP::rcmp_sys.mAlloc("MAD_FRAME::m_Shape", size, 0, 16,
                                           RCMP::rcmp_sys.mAllocContext);
    MEM_fill(mShape, 0, sizeof(SHAPE));
    mShape->type = XSH_YUV411;
    mShape->width = width;
    mShape->height = height;
}

// Return the frame image to the host allocator and mark the frame detached.
MAD_FRAME::~MAD_FRAME()
{
    if (mShape) {
        RCMP::rcmp_sys.mFree(mShape);
        mShape = 0;
    }
    mNext = reinterpret_cast<RCMP::FRAME_LINK*>(7);
    mPrevious = reinterpret_cast<RCMP::FRAME_LINK*>(7);
}

// The first request must read the movie header before allocating picture buffers.
MAD_CODEC_INTERNAL::MAD_CODEC_INTERNAL()
{
    mNeedsHeader = 1;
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

// Keep a reconstructed picture for both prediction and presentation.
MAD_FRAME* MAD_CODEC_INTERNAL::CreateIorP()
{
    if (!mFreeFrames.IsEmpty()) {
        RCMP::FRAME_LINK* link = mFreeFrames.Front();
        link->Remove();
        MAD_FRAME* frame = static_cast<MAD_FRAME*>(link);
        mUsedFrames.Append(frame);
        frame->mRefCount = 2;
        return frame;
    }

    REAL_abortmessage("MAD_CODEC_INTERNAL::CreateIorP() out of frames did you call CODEC::ReleaseFrame( FRAME *Frame )\n");
    return 0;
}

// Reserve a frame that the caller owns for presentation.
MAD_FRAME* MAD_CODEC_INTERNAL::CreateB()
{
    if (!mFreeFrames.IsEmpty()) {
        RCMP::FRAME_LINK* link = mFreeFrames.Front();
        link->Remove();
        MAD_FRAME* frame = static_cast<MAD_FRAME*>(link);
        mUsedFrames.Append(frame);
        frame->mRefCount = 1;
        return frame;
    }

    REAL_abortmessage("MAD_CODEC_INTERNAL::CreateB() out of frames did you call CODEC::ReleaseFrame( FRAME *Frame )\n");
    return 0;
}

// Recycle a MAD frame when both the codec and game are finished with it.
void MAD_CODEC_INTERNAL::ReleaseFrame(RCMP::FRAME* frame)
{
    MAD_FRAME* videoFrame = static_cast<MAD_FRAME*>(frame);
    if (--videoFrame->mRefCount <= 0) {
        videoFrame->Remove();
        mFreeFrames.Append(videoFrame);
    }
}

// Create the video codec on the movie host's heap.
RCMP::CODEC* RCMP::MAD_CODEC_create()
{
    return new MAD_CODEC_INTERNAL;
}
