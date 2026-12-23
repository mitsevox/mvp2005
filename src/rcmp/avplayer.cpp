#include "avplayer.h"
#include "audioplayer.h"
#include "streamdata.h"

#include "realcore/realfile/hlafile.h"
#include "realcore/realfile/stream.h"
#include "realcore/realfile/stream_chunk.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/realsystem.h"
#include "realcore/realsystem/synctask.h"
#include "snd/sndo.h"

namespace RCMP {

// The movie's files are read with the first pair of priorities, and a little ahead of other files once
// the movie plays. The urgent one counts while the buffer runs low.
enum {
    LOAD_PRIORITY = 0x98,
    LOAD_URGENT_PRIORITY = 0x34,
    PLAY_PRIORITY = 0x97,
    PLAY_URGENT_PRIORITY = 0x33
};

// Who gets which chunks of a file. A tag is compared from its last letter, so the masks keep the first
// one or two letters: all picture chunks begin with M and all sound chunks with SC.
enum {
    VIDEO_TAGS = 'M',
    SOUND_TAGS = 'CS',
    VIDEO_TAP = 1,
    SOUND_TAP = 2,      // When the pictures and the sound are in one file.
    SOUND_FILE_TAP = 1, // When the sound has its own.
    TAP_IGNORE = -1,    // The stream throws the chunk away for both of these.
    TAP_DISCARD = -2
};

// The clock is moved when it differs from the sound by more than this many milliseconds on average.
enum { MAX_SYNC_ERROR = 33 };

// What a chunk of the movie holds.
enum {
    CHUNK_OTHER = 0,
    CHUNK_MAD = 2,
    CHUNK_VP6_HEADER = 4,
    CHUNK_VP6 = 5
};

// Start a movie whose video and audio share one stream.
AV_PLAYER::AV_PLAYER(const char* movie, int bufferSize, LOAD_ENUM loadMode, SOUND_ENUM soundMode)
    : mStreamer()
{
    Init(movie, 0, bufferSize, 0, 0, 0, 0, 0, loadMode, soundMode);
}

// Opens the streams for a movie and its sound, which is in the same file or in one of its own, and begins
// to read them. Without the sound system the movie is silent.
void AV_PLAYER::Init(const char* movie, int movieDataSize, int movieBufferSize, int movieFileOffset,
                     const char* audio, int audioDataSize, int audioBufferSize, int audioFileOffset,
                     LOAD_ENUM loadMode, SOUND_ENUM soundMode)
{
    if (!Snd::System::IsInited()) {
        soundMode = SOUND_OFF;
    }
    MEM_fill(this, 0, sizeof(*this));
    mLoadMode = loadMode;
    mSoundMode = soundMode;
    mMovieData = 0;
    mAudioData = 0;
    mMovieLoad = 0;
    mAudioLoad = 0;
    mFrameNumber = 0;
    mTimer = 0;
    mVideoDecoder = 0;
    mAudioPlayer = 0;
    mUnk74 = 0;
    mFrame = 0;
    mChunkIndex = 0;
    mMovie = movie;
    mAudio = audio;
    if (!rcmp_sys.IsReady()) {
        DEBUG_break();
        return;
    }

    if (audio) {
        mHasAudioFile = true;
        mVideoBuffer = rcmp_sys.mAlloc("AV::VideoStreamBuffer", movieBufferSize, 0, 0,
                                       rcmp_sys.mAllocContext);
        mAudioBuffer = rcmp_sys.mAlloc("AV::AudioStreamBuffer", audioBufferSize, 0, 0,
                                       rcmp_sys.mAllocContext);
        mStreamHandle = STREAM_create(2, 2, 1, mVideoBuffer, movieBufferSize);
        mAudioStreamHandle = STREAM_create(2, 2, 1, mAudioBuffer, audioBufferSize);
        STREAM_setpriority(mAudioStreamHandle, LOAD_PRIORITY, LOAD_URGENT_PRIORITY);
        STREAM_setpriority(mStreamHandle, LOAD_PRIORITY, LOAD_URGENT_PRIORITY);
        STREAM_setfilter(mStreamHandle, 1, 0xFF, VIDEO_TAGS, VIDEO_TAP);
        STREAM_setfilter(mStreamHandle, 2, 0, 0, TAP_DISCARD);
        if (mSoundMode == SOUND_ON) {
            STREAM_setfilter(mAudioStreamHandle, 1, 0xFFFF, SOUND_TAGS, SOUND_FILE_TAP);
        } else {
            STREAM_setfilter(mAudioStreamHandle, 1, 0xFFFF, SOUND_TAGS, TAP_IGNORE);
        }
        STREAM_setfilter(mAudioStreamHandle, 2, 0, 0, TAP_DISCARD);
        if (mLoadMode == LOAD_FILE_TO_MEMORY) {
            mAudioLoad = ASYNCFILE_load(audio, rcmp_sys.mAllocContext);
            mMovieLoad = ASYNCFILE_load(movie, rcmp_sys.mAllocContext);
        } else if (mLoadMode == LOAD_STREAM) {
            mAudioRequest = STREAM_queuefile(mAudioStreamHandle, audio, audioFileOffset, 0);
            mMovieRequest = STREAM_queuefile(mStreamHandle, movie, movieFileOffset, 0);
        } else if (mLoadMode == LOAD_FROM_MEMORY) {
            mMovieRequest = STREAM_queuemem(mStreamHandle, (void*)mMovie, movieDataSize, 0);
            mAudioRequest = STREAM_queuemem(mAudioStreamHandle, (void*)mAudio, audioDataSize, 0);
        }
    } else {
        mHasAudioFile = false;
        mVideoBuffer = rcmp_sys.mAlloc("AV::VideoStreamBuffer", movieBufferSize, 0, 0,
                                       rcmp_sys.mAllocContext);
        mAudioBuffer = 0;
        mStreamHandle = STREAM_create(2, 3, 2, mVideoBuffer, movieBufferSize);
        mAudioStreamHandle = STREAM_taphandle(mStreamHandle, SOUND_TAP);
        STREAM_setpriority(mAudioStreamHandle, LOAD_PRIORITY, LOAD_URGENT_PRIORITY);
        STREAM_setpriority(mStreamHandle, LOAD_PRIORITY, LOAD_URGENT_PRIORITY);
        STREAM_setfilter(mStreamHandle, 1, 0xFF, VIDEO_TAGS, VIDEO_TAP);
        STREAM_setfilter(mStreamHandle, 3, 0, 0, TAP_DISCARD);
        if (mSoundMode == SOUND_ON) {
            STREAM_setfilter(mStreamHandle, 2, 0xFFFF, SOUND_TAGS, SOUND_TAP);
        } else {
            STREAM_setfilter(mStreamHandle, 2, 0xFFFF, SOUND_TAGS, TAP_IGNORE);
        }
        if (mLoadMode == LOAD_FILE_TO_MEMORY) {
            mMovieLoad = ASYNCFILE_load(movie, rcmp_sys.mAllocContext);
        } else if (mLoadMode == LOAD_STREAM) {
            mMovieRequest = STREAM_queuefile(mStreamHandle, movie, movieFileOffset, 0);
        } else if (mLoadMode == LOAD_FROM_MEMORY) {
            mMovieRequest = STREAM_queuemem(mStreamHandle, (void*)mMovie, movieDataSize, 0);
        }
    }
}

// Gives back a file that ASYNCFILE_load loaded.
static inline void FreeFile(void* data)
{
    FILESYSOPTS options;
    options.size = sizeof(options);
    FILESYS_getopts(&options);
    options.free(data);
}

// Stops the movie and gives back all its memory.
AV_PLAYER::~AV_PLAYER()
{
    if (mVideoDecoder) {
        delete mVideoDecoder;
        mVideoDecoder = 0;
    }
    if (mAudioPlayer) {
        delete mAudioPlayer;
        mAudioPlayer = 0;
    }
    if (mTimer) {
        delete mTimer;
        mTimer = 0;
    }
    STREAM_destroy(mStreamHandle);
    mStreamHandle = 0;
    if (mHasAudioFile) {
        STREAM_destroy(mAudioStreamHandle);
        mAudioStreamHandle = 0;
    }
    if (mMovieData) {
        FreeFile(mMovieData);
        mMovieData = 0;
    }
    if (mAudioData) {
        FreeFile(mAudioData);
        mAudioData = 0;
    }
    if (mVideoBuffer) {
        rcmp_sys.mFree(mVideoBuffer);
        mVideoBuffer = 0;
    }
    if (mAudioBuffer) {
        rcmp_sys.mFree(mAudioBuffer);
        mAudioBuffer = 0;
    }
}

// Hands files that were loaded into memory to their streams, makes the players for the sound and the
// pictures, decodes the first picture and starts the clock.
FRAME* AV_PLAYER::Start(unsigned int extraFrames, int ahead)
{
    STREAM_setpriority(mAudioStreamHandle, PLAY_PRIORITY, PLAY_URGENT_PRIORITY);
    STREAM_setpriority(mStreamHandle, PLAY_PRIORITY, PLAY_URGENT_PRIORITY);
    if (mMovieLoad) {
        int size;
        ASYNCFILE_release(mMovieLoad, &mMovieData, &size);
        mMovieRequest = STREAM_queuemem(mStreamHandle, mMovieData, size, 0);
    }
    if (mAudioLoad) {
        int size;
        ASYNCFILE_release(mAudioLoad, &mAudioData, &size);
        mAudioRequest = STREAM_queuemem(mAudioStreamHandle, mAudioData, size, 0);
    }
    if (!mHasAudioFile) {
        mAudioRequest = mMovieRequest;
    }
    if (mSoundMode == SOUND_ON) {
        mAudioPlayer = new AUDIO_PLAYER(mAudioStreamHandle, mAudioRequest);
        mSyncAudio = mAudioPlayer->GetStreamHandle() >= 0;
    } else {
        mSyncAudio = false;
    }

    mVideoDecoder = 0;
    if (rcmp_sys.IsReady()) {
        mStreamer.mPlayer = this;
        CODEC_IDATA input(&mStreamer, StaticGetRCMPChunk, StaticReleaseRCMPChunk, extraFrames);
        mVideoDecoder = new DECODER(&input);
    }
    mFrame = mVideoDecoder->GetFrame(0);

    mTimer = new AV_MS_TIMER;
    mAudioTimeOffset = mTimer->GetTime();
    mUnk50 = 0;
    mLastAudioTime = 0;
    mSyncError = 0;
    mAhead = ahead;
    if (mAudioPlayer) {
        mAudioPlayer->StartSound();
    }
    SetSpeed(AV_MS_TIMER::NORMAL_SPEED);
    return mFrame;
}

// Ask the video codec for a frame and track the frame it actually returned.
FRAME* AV_PLAYER::GetFrame(float frameNumber)
{
    mRequestedFrame = frameNumber;
    mFrame = mVideoDecoder->GetFrame((unsigned int)frameNumber);
    mFrameNumber = mVideoDecoder->GetCurrentFrameNumber();
    return mFrame;
}

// Works out which picture belongs to this moment, and says whether it comes after the one on the screen.
bool AV_PLAYER::IsTimeForDecode()
{
    int time = SyncedAudioTime();
    float frameRate = mVideoDecoder->GetFrameRate();
    mRequestedFrame = (unsigned int)(time + mAhead) * 0.001f * frameRate;
    return mRequestedFrame > mFrameNumber;
}

// Report whether the optional movie audio stream has finished.
int AV_PLAYER::IsAudioFinished()
{
    if (mAudioPlayer)
        return mAudioPlayer->IsAudioFinished();
    return 1;
}

// Apply the same capped fixed-point speed to the audio stream and movie clock.
int AV_PLAYER::SetSpeed(unsigned int speed)
{
    if (speed > AV_MS_TIMER::MAX_SPEED)
        speed = AV_MS_TIMER::MAX_SPEED;
    if (mAudioPlayer)
        mAudioPlayer->SetSpeed(speed);
    AV_MS_TIMER* timer = mTimer;
    unsigned long long now = OSGetTime();
    if (timer->mSpeed == AV_MS_TIMER::NORMAL_SPEED)
        timer->mElapsedTicks += now - timer->mLastTick;
    else
        timer->mElapsedTicks += (timer->mSpeed * (now - timer->mLastTick)) >> AV_MS_TIMER::SPEED_SHIFT;
    timer->mLastTick = now;
    timer->mSpeed = speed;
    return 0;
}

// Stop the movie clock and the audio stream together.
int AV_PLAYER::Pause()
{
    return SetSpeed(0);
}

// Restore playback to normal speed.
int AV_PLAYER::UnPause()
{
    return SetSpeed(AV_MS_TIMER::NORMAL_SPEED);
}

// Keep the movie clock aligned with the audio tap as its request advances.
int AV_PLAYER::SyncedAudioTime()
{
    int clock = mTimer->GetTime();
    int elapsed = clock - mAudioTimeOffset;
    if (mSyncAudio) {
        SNDREQUESTSTATUS request;
        SNDSTREAMSTATUS stream;
        SNDSYS_entercritical();
        SNDSTRM_status(mAudioPlayer->GetStreamHandle(), &stream);
        SNDSTRM_requeststatus(stream.currentrequest, &request);
        SNDSYS_leavecritical();

        int audioTime = request.currenttime - SNDPROFILE_outputlatency();
        if (audioTime > mLastAudioTime) {
            int error = audioTime - elapsed;
            mLastAudioTime = audioTime;
            mSyncError = mSyncError - mSyncError / 8 + error;
            int magnitude = -mSyncError;
            if (magnitude < mSyncError)
                magnitude = mSyncError;
            if (magnitude > 8 * MAX_SYNC_ERROR) {
                mAudioTimeOffset -= mSyncError / 8;
                mSyncError = 0;
                elapsed = clock - mAudioTimeOffset;
            }
        }
    }
    return elapsed;
}

// Waits for the movie's next picture chunk and skips the others. The first chunk also chooses the codec.
// At the end of the movie there is no chunk.
void AV_PLAYER::GetRCMPChunk(DECODER* decoder, CHUNK** chunk)
{
    int stream = mStreamHandle;
    int type = CHUNK_OTHER;
    *chunk = 0;
    do {
        STREAMCHUNKHDR* header = STREAM_get(stream);
        SYNCTASK_run(0);
        if (header) {
            unsigned int tag = (header->tag[0] << 24) | (header->tag[1] << 16) | (header->tag[2] << 8) |
                               header->tag[3];
            if (MAD_CODEC_is_chunk_for_codec(tag))
                type = CHUNK_MAD;
            if (VP6_CODEC_is_chunk_for_codec(tag))
                type = CHUNK_VP6;
            if (VP6_CODEC_is_head_chunk_for_codec(tag))
                type = CHUNK_VP6_HEADER;
            if (type != CHUNK_OTHER) {
                if (++mChunkIndex > 1)
                    mChunkIndex = 0;
                CHUNK* next = &mChunks[mChunkIndex];
                *chunk = next;
                next->mHeader = header;
                if (type == CHUNK_MAD) {
                    next->SetData((unsigned char*)header, GetLong(header->size));
                } else if (type == CHUNK_VP6_HEADER || type == CHUNK_VP6) {
                    next->SetData((unsigned char*)header, GetLong(header->size));
                } else {
                    // No chunk comes here: the codecs' chunks are all there are.
                    next->SetData((unsigned char*)(header + 1), GetLong(header->size));
                }
                if (!decoder->HasCodec()) {
                    if (type == CHUNK_MAD) {
                        if (decoder->ChooseCodec(MAD_CODEC_create(), next) != CODEC::READY)
                            decoder->FreeChosenCodec();
                    }
                    if (type == CHUNK_VP6_HEADER) {
                        if (decoder->ChooseCodec(VP6_CODEC_create(), next) != CODEC::READY)
                            decoder->FreeChosenCodec();
                    }
                }
                return;
            }
            // The tag as text. Nothing reads it.
            char name[5];
            *(unsigned int*)name = tag;
            name[4] = 0;
            STREAM_release(stream, header);
        }
    } while (!STREAM_isendofstream(stream));
}

// Fetch the next chunk from the player that owns this decoder's stream.
void AV_PLAYER::StaticGetRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK** chunk)
{
    streamer->mPlayer->GetRCMPChunk(decoder, chunk);
}

// Return the chunk's original header to the streaming library.
void AV_PLAYER::ReleaseRCMPChunk(CHUNK* chunk)
{
    STREAM_release(mStreamHandle, chunk->mHeader);
}

// Release the chunk through the player that supplied it.
void AV_PLAYER::StaticReleaseRCMPChunk(DECODER*, STREAMER* streamer, CHUNK* chunk)
{
    streamer->mPlayer->ReleaseRCMPChunk(chunk);
}

// Adds the time since the last look at the clock, at the speed the movie has.
void AV_MS_TIMER::Update()
{
    unsigned long long now = OSGetTime();
    if (mSpeed == NORMAL_SPEED)
        mElapsedTicks += now - mLastTick;
    else
        mElapsedTicks += (mSpeed * (now - mLastTick)) >> SPEED_SHIFT;
    mLastTick = now;
}

}
