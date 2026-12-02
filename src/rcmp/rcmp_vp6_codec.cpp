// The UEFA map places the VP6 adapter in librcmpdecoderz.a.
#include "rcmp_vp6_codec.h"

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
