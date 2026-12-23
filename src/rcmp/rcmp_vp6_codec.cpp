// The UEFA map places the VP6 adapter in librcmpdecoderz.a.
#include "rcmp_vp6_codec.h"
#include "streamdata.h"
#include "realcore/realfile/stream_chunk.h"
#include "realcore/realsystem/realsystem.h"
#include "realgraph/realshape/shape.h"
#include "vp6/allocator.h"
#include "vp6/vp6decoder.h"

// Where the numbers stand in the movie's first chunk. The frame rate is a fraction.
enum {
    HEADER_WIDTH = 12,
    HEADER_HEIGHT = 14,
    HEADER_RATE = 24,
    HEADER_RATE_SCALE = 28
};

// A decoder that is further behind than this looks for the next picture that stands on its own.
enum { MAX_FRAMES_BEHIND = 16 };

// Return a keyframe tag when the stream has no next chunk.
static unsigned int GetChunkType(RCMP::CHUNK* chunk)
{
    if (chunk) {
        const unsigned char* data = chunk->mData;
        return ((unsigned int)data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
    }
    return 'MV0K';
}

// The header describes the movie dimensions while the decoder owns the pixels.
VP6_FRAME::VP6_FRAME(unsigned int width, unsigned int height)
{
    mFormat = FORMAT_VP6;
    mRefCount = 0;
    mShape = SHAPE_create(4, 1, 32, 0, 0, RCMP::rcmp_sys.mAllocContext, 0, 0);
    mShape->type = GSH_YUV411;
    mShape->width = width;
    mShape->height = height;
}

// Release the VP6 display header and mark the frame detached.
VP6_FRAME::~VP6_FRAME()
{
    if (mShape) {
        SHAPE_destroy(mShape);
        mShape = 0;
    }
}

// The library keeps one allocator across movie decoder instances.
static MyAllocator myalloc;

// How often the movie fell too far behind, and the frame where it last did. Nothing reads them.
static int sSeekCount;
static int sLastSeekFrame;

// The frames and the decoder itself have to wait for the movie's size, which is in the first chunk.
VP6_CODEC_INTERNAL::VP6_CODEC_INTERNAL()
{
    mNeedsHeader = true;
    mFrameRate = 0.0f;
    mWidth = 0;
    mHeight = 0;
    mLumaSize = 0;
    mChromaSize = 0;
    mPlayback = 0;
    sSeekCount = 0;
    sLastSeekFrame = -1;
    Vp6::SetAllocator(&myalloc);
    VP6_VPInitLibrary();
}

// Free every frame, also the ones that the game has not given back.
VP6_CODEC_INTERNAL::~VP6_CODEC_INTERNAL()
{
    while (!mUsedFrames.IsEmpty()) {
        RCMP::FRAME_LINK* link = mUsedFrames.Front();
        link->Remove();
        VP6_FRAME* frame = (VP6_FRAME*)link;
        delete frame;
    }
    while (!mFreeFrames.IsEmpty()) {
        RCMP::FRAME_LINK* link = mFreeFrames.Front();
        link->Remove();
        VP6_FRAME* frame = (VP6_FRAME*)link;
        delete frame;
    }
    VP6_StopDecoder(&mPlayback);
    VP6_VPDeInitLibrary();
}

// Start frame counting when the stream is handed to the VP6 adapter.
int VP6_CODEC_INTERNAL::Init(RCMP::DECODER* decoder, RCMP::CHUNK*)
{
    mFrameNumber = 0;
    mDecoder = decoder;
    return READY;
}

// Expose the frame position used by the movie player's clock.
unsigned int VP6_CODEC_INTERNAL::GetCurrentFrameNumber()
{
    return mFrameNumber;
}

// Expose the movie's frame rate for playback timing.
float VP6_CODEC_INTERNAL::GetFrameRate()
{
    return mFrameRate;
}

// Decode the next picture. A decoder that is a little behind first decodes one picture that is not shown,
// because the pictures after it are built on it. The first call reads the movie's header.
RCMP::FRAME* VP6_CODEC_INTERNAL::GetFrame(unsigned int frameNumber)
{
    RCMP::CHUNK* chunk;
    GetNextChunk(&chunk);

    if (mNeedsHeader) {
        const unsigned char* data = chunk->mData;
        mWidth = GetShort(data + HEADER_WIDTH);
        mHeight = GetShort(data + HEADER_HEIGHT);
        mFrameRate = (float)GetLong(data + HEADER_RATE) / (float)GetShort(data + HEADER_RATE_SCALE);
        mLumaSize = mWidth * mHeight;
        mChromaSize = mLumaSize >> 2;
        int frames = mDecoder->GetExtraFrames() + 1;
        for (int i = 0; i < frames; ++i)
            AddFrame(mWidth, mHeight);
        mNeedsHeader = false;
        VP6_StartDecoder(&mPlayback, mWidth, mHeight);
        VP6_SetPbParam(mPlayback, PBC_SET_POSTPROCESSING_LEVEL, 0);
        ReleaseChunk(chunk);
        GetNextChunk(&chunk);
    } else {
        int framesToSkip = frameNumber - mFrameNumber;
        if (framesToSkip > MAX_FRAMES_BEHIND) {
            ++sSeekCount;
            sLastSeekFrame = mFrameNumber;
            do {
                ReleaseChunk(chunk);
                GetNextChunk(&chunk);
            } while (GetChunkType(chunk) != 'MV0K');
        } else if (framesToSkip > 0) {
            if (chunk && RCMP::VP6_CODEC_is_chunk_for_codec(GetChunkType(chunk))) {
                VP6_DecodeFrameToYUV(mPlayback, chunk->mData + sizeof(STREAMCHUNKHDR),
                                     chunk->mLength - sizeof(STREAMCHUNKHDR), mWidth, mHeight);
                ReleaseChunk(chunk);
                GetNextChunk(&chunk);
            }
        }
    }

    if (chunk) {
        RCMP::FRAME* frame = DecodeChunk(chunk);
        ReleaseChunk(chunk);
        return frame;
    }
    return 0;
}

// Recycle the display frame when its final outstanding presentation is released.
void VP6_CODEC_INTERNAL::ReleaseFrame(RCMP::FRAME* frame)
{
    VP6_FRAME* videoFrame = (VP6_FRAME*)frame;
    if (--videoFrame->mRefCount <= 0) {
        videoFrame->Remove();
        mFreeFrames.Append(videoFrame);
    }
}

// Publish the VP6-owned picture through the movie display's referenced shape.
VP6_FRAME* VP6_CODEC_INTERNAL::DecodeChunk(RCMP::CHUNK* chunk)
{
    VP6_FRAME* frame = GetFrameFromList();
    SHAPE* shape = frame->mShape;
    if (VP6_DecodeFrameToYUV(mPlayback, chunk->mData + sizeof(STREAMCHUNKHDR),
                             chunk->mLength - sizeof(STREAMCHUNKHDR), mWidth, mHeight) == 0) {
        VP6_YUV_BUFFER picture;
        VP6_GetYUVConfig(mPlayback, &picture);
        *(int*)(shape + 1) = (unsigned long)picture.pictureBuffer - (unsigned long)shape;
        shape->referenced = 1;
        shape->width = mWidth;
        shape->height = mHeight;
    }
    return frame;
}

// Move a frame from the free pool into the set of outstanding pictures.
VP6_FRAME* VP6_CODEC_INTERNAL::GetFrameFromList()
{
    if (!mFreeFrames.IsEmpty()) {
        RCMP::FRAME_LINK* link = mFreeFrames.Front();
        link->Remove();
        VP6_FRAME* frame = (VP6_FRAME*)link;
        mUsedFrames.Append(frame);
        frame->mRefCount = 1;
        return frame;
    }

    REAL_abortmessage("VP6_CODEC_INTERNAL::GetFrameFromList() out of frames did you call CODEC::ReleaseFrame( FRAME *Frame )\n");
    return 0;
}

// Advance the input position for each chunk request, including end of stream.
void VP6_CODEC_INTERNAL::GetNextChunk(RCMP::CHUNK** chunk)
{
    *chunk = mDecoder->GetChunk();
    ++mFrameNumber;
}

// Only outstanding chunks have stream storage to return.
void VP6_CODEC_INTERNAL::ReleaseChunk(RCMP::CHUNK* chunk)
{
    if (chunk)
        mDecoder->ReleaseChunk(chunk);
}

// Create the video codec on the movie host's heap.
RCMP::CODEC* RCMP::VP6_CODEC_create()
{
    return new VP6_CODEC_INTERNAL;
}
