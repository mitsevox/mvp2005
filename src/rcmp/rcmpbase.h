#ifndef RCMP_RCMPBASE_H
#define RCMP_RCMPBASE_H

#include <stddef.h>

struct STREAMCHUNKHDR;
struct SHAPE;

namespace RCMP {

class CODEC;
class DECODER;
class STREAMER;

// A movie frame presents its pixel format and image to the display code.
class FRAME {
public:
    enum {
        FORMAT_MAD = 1,
        FORMAT_VP6 = 3, // Stored upside down, with a border around the picture.
        BORDER = 48     // The width of that border.
    };

    unsigned int GetFormat() const { return mFormat; }
    SHAPE* GetShape() const { return mShape; }

protected:
    unsigned int mFormat;
    SHAPE* mShape;
};

// Intrusive links move the same frame between the codec's used and free lists.
class FRAME_LINK {
public:
    // The small numbers are marks to know a link by in the debugger: 3 is a new link, 7 a dead one and
    // 11 one that is out of its list.
    FRAME_LINK() {
        mNext = (FRAME_LINK*)3;
        mPrevious = (FRAME_LINK*)3;
    }
    ~FRAME_LINK() {
        mNext = (FRAME_LINK*)7;
        mPrevious = (FRAME_LINK*)7;
    }

    // Invalidate the frame's own links as soon as it leaves the list.
    void Remove() {
        FRAME_LINK* next = mNext;
        FRAME_LINK* previous = mPrevious;
        previous->mNext = next;
        next->mPrevious = previous;
        mNext = (FRAME_LINK*)11;
        mPrevious = (FRAME_LINK*)11;
    }

    FRAME_LINK* mNext;
    FRAME_LINK* mPrevious;
};

// A list's own link. It joins the two ends, and an empty list is one that is linked to itself.
class FRAME_LIST_HEAD : public FRAME_LINK {
public:
    void Clear() {
        mNext = this;
        mPrevious = this;
    }

    FRAME_LIST_HEAD() { Clear(); }
};

// A ring of frames.
class FRAME_LIST {
public:
    FRAME_LIST() { mHead.Clear(); }

    // Put a frame at the front, where it is the next one to be used.
    void Prepend(FRAME_LINK* link) {
        FRAME_LINK* next = mHead.mNext;
        mHead.mNext = link;
        next->mPrevious = link;
        link->mNext = next;
        link->mPrevious = &mHead;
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
    FRAME_LIST_HEAD mHead;
};

// In progress. Holds the allocator hooks installed by the movie host.
class RCMP_SYSTEM {
public:
    RCMP_SYSTEM();
    virtual ~RCMP_SYSTEM();

    // Whether the host has given the library its memory functions.
    bool IsReady() const { return mAlloc != 0 && mFree != 0; }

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
    ~CHUNK() {}

    void SetData(unsigned char* data, unsigned int length) {
        mData = data;
        mLength = length;
    }

    STREAMCHUNKHDR* mHeader;
    unsigned char* mData;
    unsigned int mLength;
};

// Stream access and the number of frames, supplied when a decoder is created.
class CODEC_IDATA {
public:
    typedef void (*GetChunkCallback)(DECODER*, STREAMER*, CHUNK**);
    typedef void (*ReleaseChunkCallback)(DECODER*, STREAMER*, CHUNK*);

    CODEC_IDATA();
    CODEC_IDATA(STREAMER* streamer, GetChunkCallback getChunk, ReleaseChunkCallback releaseChunk,
                unsigned int extraFrames);

    STREAMER* mStreamer;
    GetChunkCallback mGetChunk;
    ReleaseChunkCallback mReleaseChunk;
    unsigned int mExtraFrames; // How many frames the codec makes besides the one it works on.
};

// In progress. The VP6 and MAD virtual tables define the common decoder interface.
class CODEC {
public:
    enum { READY = 2 }; // What Init returns when the codec can play the movie.

    // Codecs use the movie host's allocator for their own storage.
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }
    virtual ~CODEC() {}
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
    void* operator new(size_t size) {
        return rcmp_sys.mAlloc("", size, 0, 0, rcmp_sys.mAllocContext);
    }
    // Return decoder storage to the same host allocator that supplied it.
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }
    int GetExtraFrames() const { return mInput.mExtraFrames; }
    bool HasCodec() const { return mCodec != 0; }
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
