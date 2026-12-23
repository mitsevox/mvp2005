#ifndef RCMP_RCMPBASE_H
#define RCMP_RCMPBASE_H

struct STREAMCHUNKHDR;
struct SHAPE;

namespace RCMP {

class CODEC;
class DECODER;
class STREAMER;

// A movie frame presents its pixel format and image to the display code.
class FRAME {
public:
    SHAPE* GetShape() const { return mShape; }

protected:
    unsigned int mFormat;
    SHAPE* mShape;
};

// Intrusive links move the same frame between the codec's used and free lists.
class FRAME_LINK {
public:
    // Invalidate the frame's own links as soon as it leaves the list.
    void Remove() {
        FRAME_LINK* next = mNext;
        FRAME_LINK* previous = mPrevious;
        previous->mNext = next;
        next->mPrevious = previous;
        // The detached marker is outside the range of valid frame pointers.
        mNext = (FRAME_LINK*)11;
        mPrevious = (FRAME_LINK*)11;
    }

    FRAME_LINK* mNext;
    FRAME_LINK* mPrevious;
};

// A sentinel lets the same links represent an empty list and its first or last entry.
class FRAME_LIST {
public:
    FRAME_LIST() {
        mHead.mNext = &mHead;
        mHead.mPrevious = &mHead;
    }

    FRAME_LINK* Front() { return mHead.mNext; }
    bool IsEmpty() { return mHead.mNext == &mHead; }

    // Keep release order so the oldest free buffer is reused first.
    void Append(FRAME_LINK* link) {
        FRAME_LINK* previous = mHead.mPrevious;
        previous->mNext = link;
        mHead.mPrevious = link;
        link->mPrevious = previous;
        link->mNext = &mHead;
    }

private:
    FRAME_LINK mHead;
};

// In progress. Holds the allocator hooks installed by the movie host.
class RCMP_SYSTEM {
public:
    RCMP_SYSTEM();
    virtual ~RCMP_SYSTEM();

    void* (*mAlloc)(const char*, int, int, int, int);
    void (*mFree)(void*);
    // The host supplies this last argument on allocation requests.
    int mAllocContext;
};

extern RCMP_SYSTEM rcmp_sys;

// A chunk and its stream metadata. The RCMP maps name the type; the layout is in progress.
class CHUNK {
public:
    CHUNK();

    STREAMCHUNKHDR* mHeader;
    unsigned char* mData;
    unsigned int mLength;
};

// Stream access and mode supplied when a decoder is created.
class CODEC_IDATA {
public:
    typedef void (*GetChunkCallback)(DECODER*, STREAMER*, CHUNK**);
    typedef void (*ReleaseChunkCallback)(DECODER*, STREAMER*, CHUNK*);

    CODEC_IDATA();
    CODEC_IDATA(STREAMER* streamer, GetChunkCallback getChunk, ReleaseChunkCallback releaseChunk, unsigned int mode);

    STREAMER* mStreamer;
    GetChunkCallback mGetChunk;
    ReleaseChunkCallback mReleaseChunk;
    unsigned int mMode;
};

// In progress. The VP6 and MAD virtual tables define the common decoder interface.
class CODEC {
public:
    virtual ~CODEC();
    // Codecs use the movie host's allocator for their own storage.
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }
    virtual int Init(DECODER* decoder, CHUNK* chunk) = 0;
    virtual FRAME* GetFrame(unsigned int frameNumber) = 0;
    virtual unsigned int GetCurrentFrameNumber() = 0;
    virtual float GetFrameRate() = 0;
    virtual void ReleaseFrame(FRAME* frame) = 0;
};

// Holds a pending chunk and delegates frame operations to the selected codec.
class DECODER {
public:
    DECODER(const CODEC_IDATA* input);
    virtual ~DECODER();
    // Return decoder storage to the same host allocator that supplied it.
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }
    int ChooseCodec(CODEC* codec, CHUNK* chunk);
    void FreeChosenCodec();
    unsigned int GetCurrentFrameNumber();
    float GetFrameRate();
    FRAME* GetFrame(unsigned int frameNumber);
    void ReleaseFrame(FRAME* frame);
    CHUNK* GetChunk();
    void ReleaseChunk(CHUNK* chunk);

private:
    CHUNK* mChunk;
    CODEC_IDATA mInput;
    CODEC* mCodec;
};

// Codec recognition uses the four-byte tags at the front of movie stream chunks.
bool VP6_CODEC_is_head_chunk_for_codec(unsigned int chunkType);
bool VP6_CODEC_is_chunk_for_codec(unsigned int chunkType);
bool MAD_CODEC_is_chunk_for_codec(unsigned int chunkType);
CODEC* VP6_CODEC_create();
CODEC* MAD_CODEC_create();

}

#endif
