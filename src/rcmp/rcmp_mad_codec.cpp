// The UEFA map places the MAD adapter in librcmpdecoderz.a.
#include "rcmp_mad_codec.h"
#include "maddec.h"
#include "streamdata.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/realsystem.h"
#include "realgraph/realshape/shape.h"

// Where the numbers and the coded picture stand in a chunk.
enum {
    CHUNK_FRAME_TIME = 12,
    CHUNK_WIDTH = 16,
    CHUNK_HEIGHT = 18,
    CHUNK_QUANTIZER = 21, // A signed byte.
    CHUNK_PICTURE = 24
};

// A decoder that is further behind than this looks for the next picture that stands on its own.
enum { MAX_FRAMES_BEHIND = 2 };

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
    mRefCount = 0;
    mFormat = FORMAT_MAD;
    unsigned int size = (width * 3 * height) / 2 + sizeof(SHAPE);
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
}

// The first request must read the movie header before allocating picture buffers.
MAD_CODEC_INTERNAL::MAD_CODEC_INTERNAL()
{
    mNeedsHeader = true;
}

// Free every frame, also the ones that the game has not given back.
MAD_CODEC_INTERNAL::~MAD_CODEC_INTERNAL()
{
    while (!mUsedFrames.IsEmpty()) {
        RCMP::FRAME_LINK* link = mUsedFrames.Front();
        link->Remove();
        MAD_FRAME* frame = (MAD_FRAME*)link;
        delete frame;
    }
    while (!mFreeFrames.IsEmpty()) {
        RCMP::FRAME_LINK* link = mFreeFrames.Front();
        link->Remove();
        MAD_FRAME* frame = (MAD_FRAME*)link;
        delete frame;
    }
}

// Associate the stream and clear any held frame before the first request.
int MAD_CODEC_INTERNAL::Init(RCMP::DECODER* decoder, RCMP::CHUNK*)
{
    mFrameNumber = 0;
    mDecoder = decoder;
    mFrame = 0;
    return READY;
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

// Decode one picture, in squares of 16 by 16. A MADk picture stands on its own. MADm and MADe build on the
// last MADk or MADm, and nothing builds on a MADe, so that one can be skipped. The first chunk also gives
// the movie's size and speed.
MAD_FRAME* MAD_CODEC_INTERNAL::DecodeChunk(RCMP::CHUNK* chunk)
{
    int i;
    MAD_FRAME* frame = 0;
    const unsigned char* data = chunk->mData;
    unsigned char* oldY = 0;
    unsigned char* oldU = 0;
    unsigned char* oldV = 0;
    if (mFrame) {
        oldY = (unsigned char*)INLINESHAPE_data(mFrame->GetShape());
        oldU = oldY + mWidth * mHeight;
        oldV = oldY + mWidth * 5 * mHeight / 4;
    }

    if (mNeedsHeader) {
        mFrameTime = GetLong(data + CHUNK_FRAME_TIME);
        // The factor for 16 bits of fraction is 1/65536, so EA's is slightly off.
        mFrameRate = 1000.0f / ((float)mFrameTime * (1.0f / 65535.0f));
        mWidth = GetShort(data + CHUNK_WIDTH);
        mHeight = GetShort(data + CHUNK_HEIGHT);
        int frames = mDecoder->GetExtraFrames() + 1;
        for (i = 0; i < frames; ++i)
            AddFrame(mWidth, mHeight);
        mNeedsHeader = false;
    }

    if (GetChunkType(chunk) == 'MADk') {
        if (mFrame)
            ReleaseFrame(mFrame);
        mFrame = 0;
        frame = CreateIorP();
        MAD_initdecode((const unsigned short*)(data + CHUNK_PICTURE), 0, (char)data[CHUNK_QUANTIZER]);
    } else if (GetChunkType(chunk) == 'MADm') {
        frame = CreateIorP();
        MAD_initdecode((const unsigned short*)(data + CHUNK_PICTURE), 1, (char)data[CHUNK_QUANTIZER]);
    } else if (GetChunkType(chunk) == 'MADe') {
        frame = CreateB();
        MAD_initdecode((const unsigned short*)(data + CHUNK_PICTURE), 1, (char)data[CHUNK_QUANTIZER]);
    }

    unsigned char* newY = (unsigned char*)INLINESHAPE_data(frame->GetShape());
    unsigned char* newU = newY + mWidth * mHeight;
    unsigned char* newV = newY + mWidth * 5 * mHeight / 4;
    for (i = 0; i < mHeight; i += 16) {
        for (int j = 0; j < mWidth; j += 16) {
            int luma = i * mWidth + j;
            int chroma = i * mWidth / 4 + j / 2;
            MAD_decodemacroblock(oldY + luma, oldU + chroma, oldV + chroma, newY + luma, newU + chroma,
                                 newV + chroma, mWidth);
        }
    }

    if (GetChunkType(chunk) == 'MADm') {
        if (mFrame)
            ReleaseFrame(mFrame);
        mFrame = frame;
    } else if (GetChunkType(chunk) == 'MADk') {
        mFrame = frame;
    }
    return frame;
}

// Seek to a keyframe for large gaps. Short gaps can skip MADe chunks.
RCMP::FRAME* MAD_CODEC_INTERNAL::GetFrame(unsigned int frameNumber)
{
    RCMP::CHUNK* chunk;
    GetNextChunk(&chunk);

    if (!mNeedsHeader) {
        int framesToSkip = frameNumber - mFrameNumber;
        if (framesToSkip > MAX_FRAMES_BEHIND) {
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
        MAD_FRAME* frame = (MAD_FRAME*)link;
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
        MAD_FRAME* frame = (MAD_FRAME*)link;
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
    MAD_FRAME* videoFrame = (MAD_FRAME*)frame;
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
