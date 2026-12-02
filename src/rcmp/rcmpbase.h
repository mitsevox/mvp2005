#ifndef RCMP_RCMPBASE_H
#define RCMP_RCMPBASE_H

struct STREAMCHUNKHDR;

namespace RCMP {

class CODEC;
class DECODER;
class FRAME;
class STREAMER;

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

}

#endif
