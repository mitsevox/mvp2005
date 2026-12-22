#include "gamelib/gamelib.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"
#include "unk/unk_803249D4.h"

// Compare the event kind, start time, and arguments used when finding an existing event.
bool TimelineEvent::SameKey(const TimelineEvent& other) const
{
    return mKind == other.mKind && mStart == other.mStart &&
        mArgument1 == other.mArgument1 && mArgument2 == other.mArgument2;
}

// The copied span includes the final chunk header.
int TimelineChunk::GetChainSize(const TimelineChunk* first)
{
    const TimelineChunk* chunk = first;
    const TimelineChunk* last = first;
    if (chunk) {
        do {
            chunk = chunk->Next();
            if (!chunk)
                break;
            last = chunk;
        } while (true);
    }
    return reinterpret_cast<unsigned int>(last) - reinterpret_cast<unsigned int>(first) + sizeof(TimelineChunk);
}

// The bytes after this header are available to the caller's sample codec.
unsigned char* TimelineChunk::GetData()
{
    return reinterpret_cast<unsigned char*>(this + 1);
}

// Set the next relative link and mark its header as empty.
void TimelineChunk::SetSizeAndTerminate(int size)
{
    mNextOffset = size + sizeof(TimelineChunk);
    TimelineChunk* next = reinterpret_cast<TimelineChunk*>(reinterpret_cast<unsigned char*>(this) + mNextOffset);
    next->mNextOffset = 0;
    next->mTag = 0;
}

// Allocate the index, events and byte storage at the requested capacities.
cTimelineSampleBuffer::cTimelineSampleBuffer(int indexCapacity, int eventCapacity, int byteCapacity)
    : mIndexCapacity(indexCapacity), mEventCapacity(eventCapacity)
{
    mIndex = new ((cMemHeap*)0) TimelineIndex[indexCapacity];
    mEvents = new ((cMemHeap*)0) TimelineEvent[eventCapacity];
    mData = new ((cMemHeap*)0) unsigned char[byteCapacity];
    mDataCapacity = byteCapacity;
    Reset();
}

// Release the three buffers owned by this sample store.
cTimelineSampleBuffer::~cTimelineSampleBuffer()
{
    delete[] mIndex;
    mIndex = 0;
    delete[] mEvents;
    mEvents = 0;
    delete[] mData;
    mData = 0;
}

// Clear the index and event ranges and rewind the sample data cursor.
void cTimelineSampleBuffer::Reset()
{
    for (int i = 0; i < mIndexCapacity; ++i)
    {
        mIndex[i].mBytes = 0;
        mIndex[i].mLength = 0;
    }
    mDataCursor = mData;
    mLastIndex = 0;
    mFirstIndex = 0;
    mNextIndex = 0;
    ClearEvents();
}

// Store the event only when there is room in the configured event array.
void cTimelineSampleBuffer::Append(int kind, float start, int argument1, int argument2, float end, int payload)
{
    if (mEventCount < mEventCapacity)
    {
        mEvents[mEventCount].Set(kind, start, argument1, argument2, end, payload);
        ++mEventCount;
    }
}

// Discard the active event range without releasing its storage.
void cTimelineSampleBuffer::ClearEvents()
{
    mEventCount = 0;
}

static const float kSearchTolerance = 0.001f;

// Widen a forward search enough to include events just below the requested time.
float cTimelineSampleBuffer::AdjustLowerSearchTime(float time, int exactTime) const
{
    if (!exactTime)
        time -= kSearchTolerance;
    return time;
}

// Widen a backward search enough to include events just above the requested time.
float cTimelineSampleBuffer::AdjustUpperSearchTime(float time, int exactTime) const
{
    if (!exactTime)
        time += kSearchTolerance;
    return time;
}

// Shorten the first matching event that extends past the requested end.
void cTimelineSampleBuffer::LowerEventEnd(int kind, float start, int argument1, int argument2, float end)
{
    TimelineEvent key;
    key.Set(kind, start, argument1, argument2, 0.0f, 0);
    for (int i = 0; i < mEventCount; ++i)
    {
        if (!mEvents[i].SameKey(key))
            continue;
        if (mEvents[i].mEnd <= end)
            continue;

        mEvents[i].mEnd = end;
        break;
    }
}

// Return the current array and its count when a primary buffer exists.
void cTimelineSamples::GetEvents(TimelineEvent** events, int* eventCount) const
{
    cTimelineSampleBuffer* buffer = mBuffers[0];
    if (buffer)
    {
        *events = buffer->mEvents;
        *eventCount = buffer->mEventCount;
    }
}

// Forward an event to the primary buffer when it exists.
void cTimelineSamples::Append(int kind, float start, int argument1, int argument2, float end, int payload)
{
    if (mBuffers[0])
        mBuffers[0]->Append(kind, start, argument1, argument2, end, payload);
}

// Read the earliest retained frame and use the secondary buffer when needed.
int cTimelineSamples::GetFirstFrame(int includeSecondary) const
{
    const cTimelineSampleBuffer* buffer = mBuffers[0];
    int frame = -1;
    if (buffer->mFirstIndex != buffer->mNextIndex)
        frame = buffer->mIndex[buffer->mFirstIndex].mFrame;
    else
        includeSecondary = 1;

    if (includeSecondary)
    {
        buffer = mBuffers[1];
        int secondaryFrame = buffer->mIndex[buffer->mFirstIndex].mFrame;
        if (secondaryFrame < frame || frame < 0)
            frame = secondaryFrame;
    }

    return frame < 0 ? 0 : frame;
}

// Read the latest retained frame and use the secondary buffer when needed.
int cTimelineSamples::GetLastFrame(int includeSecondary) const
{
    const cTimelineSampleBuffer* buffer = mBuffers[0];
    int frame = -1;
    if (buffer->mFirstIndex != buffer->mNextIndex)
        frame = buffer->mIndex[buffer->mLastIndex].mFrame;
    else
        includeSecondary = 1;

    if (includeSecondary)
    {
        buffer = mBuffers[1];
        int secondaryFrame = buffer->mIndex[buffer->mLastIndex].mFrame;
        if (secondaryFrame > frame || frame < 0)
            frame = secondaryFrame;
    }

    return frame;
}

extern const TimelineEvent lbl_805EBA10;
extern "C" TimelineEvent fn_80325158(const cTimelineSampleBuffer* buffer, int kind, float time, int exactTime);
extern "C" TimelineEvent fn_80325410(const cTimelineSampleBuffer* buffer, int kind, float time, int exactTime);
extern "C" TimelineEvent fn_80325848(const cTimelineSampleBuffer* buffer, int kind, float time, int exactTime);
extern "C" int fn_803256C8(const cTimelineSampleBuffer* buffer, int kind, float time, int exactTime);
extern "C" void fn_8032713C(cTimelineSamples* samples, int sourceIndex, int destinationIndex);

// Look for the next matching start time in the primary buffer.
TimelineEvent cTimelineSamples::FindNextEvent(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return fn_80325158(mBuffers[0], kind, time, exactTime);
    return lbl_805EBA10;
}

// Look for the previous matching start time in the primary buffer.
TimelineEvent cTimelineSamples::FindPreviousEvent(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return fn_80325410(mBuffers[0], kind, time, exactTime);
    return lbl_805EBA10;
}

// Among matching events after the requested start bound, favor the earliest end time.
TimelineEvent cTimelineSamples::FindEarliestEndingEvent(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return fn_80325848(mBuffers[0], kind, time, exactTime);
    return lbl_805EBA10;
}

// An absent primary buffer supplies no events to count.
int cTimelineSamples::CountNextEvents(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return fn_803256C8(mBuffers[0], kind, time, exactTime);
    return 0;
}

// Shorten the matching primary event when a buffer is available.
void cTimelineSamples::LowerEventEnd(int kind, float start, int argument1, int argument2, float end)
{
    if (mBuffers[0])
        mBuffers[0]->LowerEventEnd(kind, start, argument1, argument2, end);
}

// Switch the active sample store and keep the recent samples needed by the secondary buffer.
void cTimelineSamples::ActivateSecondaryBuffer()
{
    int previous = mActiveBufferIndex;
    if (previous != 1) {
        cTimelineSampleBuffer* next = mBuffers[1];
        mActiveBufferIndex = 1;
        if (next)
            next->Reset();
        fn_8032713C(this, previous, mActiveBufferIndex);
    }
}

extern int gReplayActive;

// A new owner binds the scene before it acquires sample storage.
cTimelineSamples::cTimelineSamples(cTPScene* scene)
    : mScene(scene)
{
    mBuffers[0] = 0;
    mBuffers[1] = 0;
    Reset();
}

// Releases both independently allocated sample stores.
cTimelineSamples::~cTimelineSamples()
{
    delete mBuffers[0];
    mBuffers[0] = 0;
    delete mBuffers[1];
    mBuffers[1] = 0;
}

// The secondary store retains only the short sample window needed during handoff.
void cTimelineSamples::AllocateBuffers(int byteCapacity)
{
    if (!mBuffers[0]) {
        mBuffers[0] = new ((cMemHeap*)0) cTimelineSampleBuffer(1200, 50, byteCapacity);
        mBuffers[1] = new ((cMemHeap*)0) cTimelineSampleBuffer(40, 0, 20000);
        Reset();
    }
}

// Starts a new scene with empty sample stores.
void cTimelineSamples::ResetForNewScene()
{
    Reset();
}

// Drops samples from before the buffer switch.
void cTimelineSamples::ResetAfterBufferSwitch()
{
    Reset();
}

// Clears both stores and drops the cached scene player pointers.
void cTimelineSamples::Reset()
{
    if (mBuffers[0]) {
        mBuffers[0]->Reset();
        mBuffers[1]->Reset();
    }
    mActiveBufferIndex = 1;
    ActivateSecondaryBuffer();
    gReplayActive = 0;
    for (unsigned int i = 0; i < 13; ++i) {
        mPlayerBySlot[i] = 0;
    }
}

// Stores the packed sample in the active byte ring and evicts covered index entries.
void cTimelineSamples::CaptureSample(const TimelineChunk* sample, int frame, float time)
{
    int size = TimelineChunk::GetChainSize(sample);
    cTimelineSampleBuffer* buffer = mBuffers[mActiveBufferIndex];
    unsigned char* begin = buffer->mDataCursor;
    unsigned int used = (begin - buffer->mData) + 1;
    if ((unsigned int)buffer->mDataCapacity - used < 5000) {
        begin = buffer->mData;
    }
    unsigned char* end = begin + size;
    unsigned char* last = end - 1;
    bool evicted;
    do {
        evicted = false;
        unsigned char* first = buffer->mIndex[buffer->mFirstIndex].mBytes;
        if (first && first >= begin && first <= last) {
            buffer->mIndex[buffer->mFirstIndex].mBytes = 0;
            buffer->mIndex[buffer->mFirstIndex].mLength = 0;
            evicted = true;
            buffer->mFirstIndex = (buffer->mFirstIndex + 1) % buffer->mIndexCapacity;
        }
    } while (evicted);
    MEM_copy(begin, sample, size);
    buffer->mIndex[buffer->mNextIndex].mBytes = begin;
    buffer->mIndex[buffer->mNextIndex].mLength = size;
    buffer->mIndex[buffer->mNextIndex].mFrame = frame;
    buffer->mIndex[buffer->mNextIndex].mTime = time;
    buffer->mDataCursor = end;
    buffer->mLastIndex = buffer->mNextIndex;
    buffer->mNextIndex = (buffer->mNextIndex + 1) % buffer->mIndexCapacity;
    if (buffer->mNextIndex == buffer->mFirstIndex) {
        buffer->mIndex[buffer->mFirstIndex].mBytes = 0;
        buffer->mIndex[buffer->mFirstIndex].mLength = 0;
        buffer->mFirstIndex = (buffer->mFirstIndex + 1) % buffer->mIndexCapacity;
    }
}

// Looks up a player in the slot snapshot for the sampled scene.
cPlayer* cTimelineSamples::GetCachedPlayer(unsigned int slot) const
{
    if (slot <= 12) {
        return mPlayerBySlot[slot];
    }
    return 0;
}

// Starts a scratch sample with an empty header and no continuation chunks.
TimelineChunk* cTimelineSamples::BeginSample()
{
    TimelineChunk* chunk = gFirstGameLoop->GetSampleScratch();
    chunk->mNextOffset = 0;
    chunk->mTag = 0;
    return chunk;
}
