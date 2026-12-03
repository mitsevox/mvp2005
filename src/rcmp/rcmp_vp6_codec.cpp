// The UEFA map places the VP6 adapter in librcmpdecoderz.a.
#include "rcmp_vp6_codec.h"
#include "realcore/realsystem/realsystem.h"
#include "realgraph/realshape/shape.h"
#include "vp6/vp6decoder.h"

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
    mFormat = 3;
    mRefCount = 0;
    mNext = (RCMP::FRAME_LINK*)3;
    mPrevious = (RCMP::FRAME_LINK*)3;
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
    mNext = (RCMP::FRAME_LINK*)7;
    mPrevious = (RCMP::FRAME_LINK*)7;
}

// The library keeps one allocator across movie decoder instances.
static MyAllocator myalloc;

// Start frame counting when the stream is handed to the VP6 adapter.
int VP6_CODEC_INTERNAL::Init(RCMP::DECODER* decoder, RCMP::CHUNK*)
{
    mFrameNumber = 0;
    mDecoder = decoder;
    return 2;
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
    if (VP6_DecodeFrameToYUV(mPlayback, chunk->mData + 8, chunk->mLength - 8, mWidth, mHeight) == 0) {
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

// The concrete codecs own their frame pools and decoder state.
RCMP::CODEC::~CODEC()
{
}

// Prefix each block with its size so it can be accounted for when freed.
void* MyAllocator::Alloc(size_t size, const EA::TagValuePair&)
{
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
void MyAllocator::Free(void* block, size_t)
{
    size_t* allocation = (size_t*)block - 1;
    mAllocatedBytes -= *allocation;
    RCMP::rcmp_sys.mFree(allocation);
}

// A decoder holds a reference while it can submit allocation requests.
int MyAllocator::AddRef()
{
    return ++mRefCount;
}

// Release this allocator when its final reference is dropped.
int MyAllocator::Release()
{
    if (--mRefCount == 0)
        delete this;
    return mRefCount;
}

// The last decoder reference owns the allocator's lifetime.
MyAllocator::~MyAllocator()
{
}
