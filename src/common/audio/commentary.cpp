#include "common/audio/commentary.h"

#include "common/assetmanager/assetmanager.h"
#include "realcore/realmem.h"
#include "spch/spch.h"
#include "common/audio/audio.h"
#include "common/audio/soundstream.h"
#include "common/audio/speechparms.h"

extern "C" int LoadArchiveBuffer(const char* path, void** bytes, unsigned int* length);
extern "C" int ReleaseArchiveBuffer(void* bytes);
int ReportDiagnostic(const char* format, ...);

Commentary* gCommentary = 0;
// How many banks there is room for, and how many were added.
int gSpeechBankLimit = 0;
int gSpeechBankCount = 0;
bool gStreamEnabled[NUM_STREAMS];

// The highest number that the lists of the speech files may hold.
static const int kMaxListValue = 1000000000;

// The processor's clock in cycles: its time base counts once every 12.
static inline unsigned int GetCycleCount()
{
    unsigned int ticks;
    asm volatile("mftb %0" : "=r"(ticks));
    return ticks * 12;
}

// The commentary is made the first time something asks for it.
Commentary* Commentary::Get()
{
    if (!gCommentary) {
        gCommentary = new ((cMemHeap*)0) Commentary;
        MEM_validateclasses();
    }
    return gCommentary;
}

// Nothing is loaded yet. The first variant of a line is picked at random.
Commentary::Commentary()
    : mSampleDataRate(-1), mBankMemory(0), mBankMemorySize(0), mBanks(0), mEnabled(false), mLibraryStarted(false),
      mState(AUDIO_STATE_NONE), mCycle(0)
{
    gSpeechBankLimit = 0;
    gSpeechBankCount = 0;
    int i;
    for (i = 0; i < NUM_STREAMS; i++) {
        mStreams[i].mUsable = true;
        mStreams[i].mLoaded = false;
        mStreams[i].mBankHeaders = 0;
        mStreams[i].mEvents = 0;
        mStreams[i].mBankCount = -1;
        mStreams[i].mFirstBank = -1;
        gStreamEnabled[i] = true;
    }
    for (i = 0; i < NUM_AUDIO_MODES; i++) {
        mModeStates[i] = AUDIO_STATE_NONE;
    }
    mCycle = rand() & 0x3FFFFFFF;
    if (mCycle < 1000) {
        mCycle += GetCycleCount() % 1000;
    } else {
        mCycle -= GetCycleCount() % 1000;
    }
}

// Destroy takes the parts down first.
Commentary::~Commentary()
{
}

// Loads the events of every stream, and the banks of those that have them.
void Commentary::Start()
{
    if (mEnabled == true) {
        if (!mLibraryStarted) {
            mLibraryStarted = StartLibrary();
        }
        for (int i = 0; i < NUM_STREAMS; i++) {
            if (!mStreams[i].mEvents) {
                LoadEvents(i);
            }
            if (mStreams[i].mUsable == true && !mStreams[i].mLoaded && mStreams[i].mEvents && LoadBanks(i) > 0) {
                mStreams[i].mLoaded = true;
            }
        }
        mCommentator.Start();
    }
}

// Leaves every mode and frees everything, this object included.
void Commentary::Destroy()
{
    if (IsReady() == true) {
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            LeaveMode(i);
        }
    }
    for (int i = 0; i < NUM_STREAMS; i++) {
        FreeBanks(i);
    }
    if (mLibraryStarted == true) {
        StopLibrary();
    }
    mCommentator.Stop();
    if (gCommentary) {
        delete gCommentary;
        gCommentary = 0;
    }
}

// A mode of play with commentary moves on to the next variant of each line.
int Commentary::EnterMode(int mode)
{
    if (!mEnabled) {
        mModeStates[mode] = AUDIO_STATE_OFF;
    } else if (mModeStates[mode] < AUDIO_STATE_PARTIAL) {
        if (!mLibraryStarted) {
            mLibraryStarted = StartLibrary();
        }
        if (mLibraryStarted == true) {
            mModeStates[mode] = ToAudioState(LoadModeStreams(mode));
        }
        // FAKEMATCH: a read for nothing, so that the address of the states is worked out before the store.
        int state = mModeStates[mode];
        mState = AUDIO_STATE_NONE;
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (mModeStates[i] >= AUDIO_STATE_PARTIAL) {
                mState = mModeStates[i];
                break;
            }
        }
        if (mode == AUDIOMODE_BASEBALL || mode == AUDIOMODE_CREATE_BALLPARK) {
            mCommentator.EnterGame();
            SPCH_SetCycle(++mCycle);
        }
    }
    return ToReportedState(mModeStates[mode]);
}

// The speech library calls this when it can't go on. This build ignores it.
void Commentary::Abort()
{
}

// Gives the speech library what it needs from the game, and room for all the banks.
bool Commentary::StartLibrary()
{
    bool started = true;
    SPCHHostCallbacks* host = SPCH_GetExtVecs();
    host->abort = Abort;
    host->print = ReportDiagnostic;
    host->getTick = (int (*)(int))TIMER_gettick;
    SPCH_SetMemCallbacks(AllocCsis, FreeCsis);
    mSampleDataRate = SPCH_GetSampleDataRate(22050, 16, COMPRESSION_TEN_TO_ONE);
    SPCH_Init(RequestSample, mCycle, mSampleDataRate);
    SPCH_InitRuleCallbacks(IsNewParameterValue, SaveParameterValue);
    SPCH_InitEventRuleCallback(ExpireParameterValues);
    SPCH_ClearEventQueue();
    gSpeechBankLimit = CountBanks();
    gPlayerNames = new PlayerNames;
    gSpeechBankLimit = gSpeechBankLimit + gPlayerNames->GetBankCount() + 1;
    mBanks = new ((cMemHeap*)0x400) Bank[gSpeechBankLimit];
    MEM_validateclasses();
    if (mBanks) {
        mBankMemorySize = SPCH_GetBankPtrMemSize(gSpeechBankLimit);
        mBankMemory = new ((cMemHeap*)0x400) char[mBankMemorySize];
        MEM_validateclasses();
        if (mBankMemory) {
            SPCH_InitBankMem(gSpeechBankLimit, mBankMemory);
        } else {
            delete[] mBanks;
            mBanks = 0;
            gSpeechBankLimit = 0;
            gSpeechBankCount = 0;
            started = false;
            StopLibrary();
        }
    } else {
        gSpeechBankLimit = 0;
        gSpeechBankCount = 0;
        StopLibrary();
        started = false;
    }
    return started;
}

// Shuts the speech library down and frees its memory.
void Commentary::StopLibrary()
{
    SPCH_ClearEventQueue();
    SPCH_Deinit();
    for (int i = 0; i < NUM_STREAMS; i++) {
        FreeEvents(i);
    }
    if (mBanks) {
        delete[] mBanks;
        mBanks = 0;
    }
    if (mBankMemory) {
        delete[] mBankMemory;
        mBankMemory = 0;
    }
    gSpeechBankLimit = 0;
    gSpeechBankCount = 0;
    mSampleDataRate = 0;
    mBankMemorySize = 0;
    mLibraryStarted = false;
}

// Nothing is freed until the commentary goes.
void Commentary::LeaveMode(int mode)
{
    if (mEnabled == true && mModeStates[mode] >= AUDIO_STATE_PARTIAL) {
        SPCH_ClearEventQueue();
        mModeStates[mode] = AUDIO_STATE_NONE;
        mState = AUDIO_STATE_NONE;
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (mModeStates[i] >= AUDIO_STATE_PARTIAL) {
                mState = mModeStates[i];
                break;
            }
        }
        if (mode == AUDIOMODE_BASEBALL || mode == AUDIOMODE_CREATE_BALLPARK) {
            mCommentator.LeaveGame();
        }
    }
}

// Plays part of a bank: one of the players' names, or a sample from one of the streams. Returns -1 when
// there is nothing to play.
int Commentary::PlaySample(int bank, int offset, int size, int interrupt)
{
    int index = -1;
    int result = -1;
    bool isName = false;
    if (mEnabled) {
        if (bank >= 0 && bank < gSpeechBankLimit && mBanks[bank].mHandle == bank) {
            index = bank;
        } else {
            for (int i = 0; i < gSpeechBankLimit; i++) {
                if (mBanks[i].mHandle == bank) {
                    index = i;
                    break;
                }
            }
            if (index == -1) {
                int start;
                const char* file;
                int nameStream = gPlayerNames->Find(bank, &start, &file);
                if (nameStream != -1) {
                    isName = true;
                    result = StreamPlayer::Get()->PlayFile(nameStream, file, start + offset);
                }
            }
        }
        if (!isName && index >= 0 && index < gSpeechBankLimit) {
            int stream = FindStream(index);
            if (gStreamEnabled[stream] && mStreams[stream].mLoaded == true) {
                int start = mBanks[index].mOffset + offset;
                if (interrupt > 0) {
                    Stop();
                    StreamPlayer::Get()->FadeOut(gStreamInfo[stream].mChannel, 0);
                }
                result = StreamPlayer::Get()->Play(stream, start);
            }
        }
    }
    return result;
}

// The stream that a bank belongs to, or -1.
int Commentary::FindStream(int bank)
{
    int stream = -1;
    for (int i = 0; i < NUM_STREAMS; i++) {
        if (mStreams[i].mUsable == true && mStreams[i].mLoaded == true && bank >= mStreams[i].mFirstBank
            && bank < mStreams[i].mFirstBank + mStreams[i].mBankCount) {
            stream = i;
            break;
        }
    }
    return stream;
}

// Keeps the streams of the mode going, and then talks about what is due.
void Commentary::Update(int mode)
{
    if (IsReady() == true) {
        for (int i = 0; i < NUM_STREAMS; i++) {
            if (gAudioModeInfo[mode].mStreams[i] == true && mStreams[i].mUsable == true
                && mStreams[i].mLoaded == true && gStreamInfo[i].mChannel != -1) {
                StreamPlayer::Get()->UpdateStream(i);
            }
        }
        mCommentator.Update();
    }
}

// Counts the banks of each stream that a mode uses: a line of its list for each, and one more at the end.
int Commentary::CountBanks()
{
    int total = 0;
    for (int i = 0; i < NUM_STREAMS; i++) {
        bool used = false;
        for (int mode = 0; mode < NUM_AUDIO_MODES; mode++) {
            if (gAudioModeInfo[mode].mStreams[i] == true) {
                used = true;
                break;
            }
        }
        if (used == true) {
            const char* path = gStreamInfo[i].mBankList;
            if (!ResourceFileExists(path, 0)) {
                mStreams[i].mUsable = false;
                mStreams[i].mBankCount = -1;
            } else {
                void* list = 0;
                const char* cursor = 0;
                unsigned int length = 0;
                int value;
                int lines = 0;
                if (LoadArchiveBuffer(path, &list, &length)) {
                    if (length) {
                        cursor = (const char*)list;
                        while (length) {
                            lines++;
                            ReadDelimitedIntInRange(&cursor, &length, &value, 0, kMaxListValue, ',');
                            ReadDelimitedIntInRange(&cursor, &length, &value, 0, kMaxListValue, ',');
                        }
                        ReleaseArchiveBuffer(list);
                    }
                    mStreams[i].mBankCount = lines - 1;
                    mStreams[i].mFirstBank = total;
                    total += mStreams[i].mBankCount;
                }
            }
        }
    }
    return total;
}

// Loads the banks of the streams that the mode uses and that are not loaded yet.
int Commentary::LoadModeStreams(int mode)
{
    bool loaded = false;
    bool failed = false;
    for (int i = 0; i < NUM_STREAMS; i++) {
        if (gAudioModeInfo[mode].mStreams[i] == true) {
            if (mStreams[i].mUsable) {
                if (mStreams[i].mLoaded == true) {
                    loaded = true;
                } else if (mStreams[i].mUsable == true && mStreams[i].mEvents) {
                    int result = LoadBanks(i);
                    if (mStreams[i].mUsable && result > 0) {
                        mStreams[i].mLoaded = true;
                        loaded = true;
                    } else {
                        failed = true;
                    }
                } else {
                    failed = true;
                }
            } else {
                failed = true;
            }
        }
    }
    if (!loaded && failed == true) {
        return AUDIO_STATE_FAILED;
    }
    return failed ? AUDIO_STATE_PARTIAL : AUDIO_STATE_LOADED;
}

// Reads the events that the stream can speak, and hands them to the speech library.
int Commentary::LoadEvents(int stream)
{
    int result = AUDIO_STATE_FAILED;
    int length = 0;
    if (!ResourceFileExists(gStreamInfo[stream].mEvents, 0)) {
        mStreams[stream].mUsable = false;
    } else {
        mStreams[stream].mEvents = (char*)LoadResource(gStreamInfo[stream].mEvents, 0x400, 14, &length);
        if (length <= 0 || !mStreams[stream].mEvents) {
            mStreams[stream].mUsable = false;
            mStreams[stream].mEvents = 0;
        } else if (SPCH_AddEventDB(mStreams[stream].mEvents, gStreamInfo[stream].mSpeechChannel) <= 0) {
            mStreams[stream].mUsable = false;
            MEM_free(mStreams[stream].mEvents);
            mStreams[stream].mEvents = 0;
        } else {
            result = AUDIO_STATE_LOADED;
        }
    }
    return result;
}

// Frees the events of a stream.
void Commentary::FreeEvents(int stream)
{
    if (mStreams[stream].mEvents) {
        MEM_free(mStreams[stream].mEvents);
        mStreams[stream].mEvents = 0;
    }
}

// Adds the banks of a stream to the speech library. Two lists say where each bank's header is in one file
// and where its samples are in the other. A stream that lacks a file is not used any more.
int Commentary::LoadBanks(int stream)
{
    int length = 0;
    int end = 0;
    int i = 0;
    void* samples = 0;
    unsigned int sampleLength = 0;
    void* headers = 0;
    unsigned int headerLength = 0;
    int result = AUDIO_STATE_LOADED;
    if (mStreams[stream].mUsable) {
        if (LoadArchiveBuffer(gStreamInfo[stream].mSampleList, &samples, &sampleLength)) {
            if (!sampleLength) {
                mStreams[stream].mUsable = false;
                result = AUDIO_STATE_FAILED;
                ReleaseArchiveBuffer(samples);
                samples = 0;
            }
        } else {
            mStreams[stream].mUsable = false;
            result = AUDIO_STATE_FAILED;
        }
        if (result == AUDIO_STATE_LOADED) {
            if (!LoadArchiveBuffer(gStreamInfo[stream].mBankList, &headers, &headerLength) || !headerLength) {
                result = AUDIO_STATE_FAILED;
                ReleaseArchiveBuffer(samples);
                mStreams[stream].mUsable = false;
            }
        }
        if (result == AUDIO_STATE_LOADED) {
            if (!ResourceFileExists(gStreamInfo[stream].mBankHeaders, 0)) {
                mStreams[stream].mUsable = false;
                result = AUDIO_STATE_FAILED;
                ReleaseArchiveBuffer(samples);
                ReleaseArchiveBuffer(headers);
            }
        }
        if (result == AUDIO_STATE_LOADED) {
            mStreams[stream].mBankHeaders = (char*)LoadResource(gStreamInfo[stream].mBankHeaders, 0x400, 14, &length);
            if (length <= 0 || !mStreams[stream].mBankHeaders) {
                mStreams[stream].mUsable = false;
                result = AUDIO_STATE_FAILED;
                ReleaseArchiveBuffer(samples);
                ReleaseArchiveBuffer(headers);
                mStreams[stream].mBankHeaders = 0;
            }
        }
        if (result == AUDIO_STATE_LOADED) {
            if (!ResourceFileExists(gStreamInfo[stream].mSamples, 0)
                || GetResourceFileSize(gStreamInfo[stream].mSamples) <= 0) {
                mStreams[stream].mUsable = false;
                result = AUDIO_STATE_FAILED;
                ReleaseArchiveBuffer(samples);
                ReleaseArchiveBuffer(headers);
                MEM_free(mStreams[stream].mBankHeaders);
                mStreams[stream].mBankHeaders = 0;
            }
        }
        if (result == AUDIO_STATE_LOADED && mStreams[stream].mUsable == true) {
            const char* sampleCursor = (const char*)samples;
            const char* headerCursor = (const char*)headers;
            int headerOffset = 0;
            int sampleOffset = 0;
            int size = 0;
            for (i = mStreams[stream].mFirstBank, end = i + mStreams[stream].mBankCount; i < end; i++) {
                ReadDelimitedIntInRange(&headerCursor, &headerLength, &headerOffset, 0, kMaxListValue, ',');
                char* header = mStreams[stream].mBankHeaders + headerOffset;
                ReadDelimitedIntInRange(&headerCursor, &headerLength, &size, 0, kMaxListValue, ',');
                if (gSpeechBankCount < gSpeechBankLimit - 1) {
                    mBanks[i].mHandle = SPCH_AddBank(header);
                    gSpeechBankCount++;
                }
                ReadDelimitedIntInRange(&sampleCursor, &sampleLength, &sampleOffset, 0, kMaxListValue, ',');
                ReadDelimitedIntInRange(&sampleCursor, &sampleLength, &size, 0, kMaxListValue, ',');
                mBanks[i].mOffset = sampleOffset;
            }
            ReleaseArchiveBuffer(samples);
            ReleaseArchiveBuffer(headers);
        }
    } else {
        result = AUDIO_STATE_FAILED;
    }
    return result;
}

// Takes the banks of a stream out of the speech library again.
void Commentary::FreeBanks(int stream)
{
    if (mStreams[stream].mBankHeaders) {
        MEM_free(mStreams[stream].mBankHeaders);
        mStreams[stream].mBankHeaders = 0;
    }
    for (int i = mStreams[stream].mFirstBank; i < mStreams[stream].mFirstBank + mStreams[stream].mBankCount; i++) {
        SPCH_FreeBank(mBanks[i].mHandle);
        gSpeechBankCount--;
        mBanks[i].mHandle = -1;
    }
}

// Something happened in the game that the announcers may talk about at the time given.
void Commentary::Say(int situation, float time, SpeechDetails* details, PlayState* state, cTPScene* scene)
{
    if (IsReady() == true) {
        mCommentator.Say(situation, details, state, scene, time);
    }
}

// Drops what is left to say about a scene. A line that is being spoken goes on.
void Commentary::StopFor(cTPScene* scene)
{
    if (scene && IsReady() == true) {
        mCommentator.StopFor(scene);
    }
    SPCH_ClearEventQueue();
}

// Drops everything that is left to say.
void Commentary::Stop()
{
    if (IsReady() == true) {
        mCommentator.StopAll();
        SPCH_ClearEventQueue();
    }
}

// The volume of a stream also sets that of the channel it plays on.
void Commentary::SetVolume(int stream, int percent)
{
    mStreams[stream].mVolume = percent;
    StreamPlayer::Get()->SetVolume(gStreamInfo[stream].mChannel, percent, 0);
}
