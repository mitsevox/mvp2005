// timelinesamples.cpp: the recording of a play. The file name is ours (docs/filemap.md).
#include "common/main/tp.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/render/stadiumrender.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "gamelib/animlib/animgraph.h"
#include "common/debug/debughitpage.h"
#include "common/script/scriptrequest.h"
#include "common/script/scriptflow.h"
#include "common/debug/debugpages.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "gamelib/gamelib.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"
#include "common/clamp.h"
#include "common/replay/timelinesamples.h"

extern const float kNoMargin = 1000000.0f;
extern const float kClosePitchMargin = 0.15f;
extern const float kCloseBaseMargin = 0.15f;
// Nothing outside reads this one: how close a play at a base is exciting.
extern const float kExcitingBaseMargin = 0.25f;
extern const TimelineEvent kNoEvent = { TIMELINE_EVENT_NONE, 0.0f, -1, -1, 1000000.0f, 0 };

extern int gReplayActive;

// Compare the event kind, start time, and arguments used when finding an existing event.
bool TimelineEvent::SameKey(const TimelineEvent& other) const
{
    return mKind == other.mKind && mStart == other.mStart &&
        mSlot == other.mSlot && mBase == other.mBase;
}

bool IsPitcherCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_SUCCESSFUL_CATCH && event->mSlot == kSlotPitcher;
}

bool IsBatterStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_RUNNERADVANCE && event->mSlot == kSlotBatter;
}

bool IsRunnerOnFirstStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_RUNNERADVANCE && event->mSlot == kSlotRunnerFirst;
}

bool IsRunnerOnSecondStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_RUNNERADVANCE && event->mSlot == kSlotRunnerSecond;
}

bool IsRunnerOnThirdStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_RUNNERADVANCE && event->mSlot == kSlotRunnerThird;
}

bool IsRunnerCall(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_RUNNER_REACHED_BASE || event->mKind == UMPIREEVENT_RUNNEROUT;
}

bool IsPlayAtFirst(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return IsRunnerCall(event) && event->mBase == BASE_FIRST;
}

bool IsPlayAtSecond(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return IsRunnerCall(event) && event->mBase == BASE_SECOND;
}

bool IsPlayAtThird(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return IsRunnerCall(event) && event->mBase == BASE_THIRD;
}

bool IsPlayAtHome(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return IsRunnerCall(event) && event->mBase == BASE_HOME;
}

bool IsPlayAtBase(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_RUNNER_REACHED_BASE || event->mKind == UMPIREEVENT_RUNNEROUT;
}

// A close call, or a runner who is safe while a fielder catches or misses a throw at that base
// within half a second of it.
bool IsExcitingPlayAtBase(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    if (!IsPlayAtBase(event))
        return false;
    if (event->mMargin <= kExcitingBaseMargin)
        return true;
    if (event->mKind == PLAYEREVENT_RUNNER_REACHED_BASE) {
        const float window = 0.5f;
        TimelineEvent next = buffer->FindNextEvent(PLAYEREVENT_CATCH_ATTEMPT, event->mStart, 0);
        if (next.mBase == event->mBase && next.mStart - event->mStart < window)
            return true;
        TimelineEvent previous =
            buffer->FindPreviousEvent(PLAYEREVENT_CATCH_ATTEMPT, event->mStart, 0);
        if (previous.mBase == event->mBase && event->mStart - previous.mStart < window)
            return true;
    }
    return false;
}

bool IsNearMiss(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    const float reach = 6.0f * 12.0f;
    return event->mKind == PLAYEREVENT_MISSED_CATCH && event->mMargin <= reach;
}

bool IsDivingOrSlidingCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->HasFlag(CATCH_DIVING_OR_SLIDING);
}

// The fielder dives, slides or climbs the wall.
bool IsSpectacularCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_SUCCESSFUL_CATCH &&
        (IsDivingOrSlidingCatch(event) || event->HasFlag(CATCH_CLIMBING));
}

bool IsBlownCall(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mMargin < 0.0f;
}

bool IsThrowErrorCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->HasFlag(CATCH_ERROR);
}

bool IsCatchAttempt(const TimelineEvent* event, const cTimelineSampleBuffer* buffer)
{
    return event->mKind == PLAYEREVENT_SUCCESSFUL_CATCH || event->mKind == PLAYEREVENT_MISSED_CATCH;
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
    return reinterpret_cast<unsigned int>(last) - reinterpret_cast<unsigned int>(first) +
        sizeof(TimelineChunk);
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
    TimelineChunk* next = reinterpret_cast<TimelineChunk*>(
        reinterpret_cast<unsigned char*>(this) + mNextOffset);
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
void cTimelineSampleBuffer::Append(int kind, float start, int slot, int base, float margin,
                                   int flags)
{
    if (mEventCount < mEventCapacity)
    {
        mEvents[mEventCount].Set(kind, start, slot, base, margin, flags);
        ++mEventCount;
    }
}

// Discard the active event range without releasing its storage.
void cTimelineSampleBuffer::ClearEvents()
{
    mEventCount = 0;
}

extern const int kReplayBufferSize = 850000;
extern const int kSmallReplayBufferSize = 50000;

// Two events this close in time count as one moment.
extern const float kSearchTolerance = 0.001f;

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

TimelineEvent cTimelineSampleBuffer::FindNextEvent(int kind, float time, int exactTime) const
{
    if (IsVirtualEvent(kind)) {
        TimelineEventTest test = GetEventTest(kind);
        if (test) {
            TimelineEvent next = kNoEvent;
            time = AdjustLowerSearchTime(time, exactTime);
            for (int i = 0; i < mEventCount; ++i) {
                if (test(&mEvents[i], this) && mEvents[i].mStart > time &&
                    (!next.IsSet() || mEvents[i].mStart < next.mStart))
                    next = mEvents[i];
            }
            return next;
        }
        return FindNextSpecialEvent(kind, time, exactTime);
    } else {
        TimelineEvent next = kNoEvent;
        time = AdjustLowerSearchTime(time, exactTime);
        for (int i = 0; i < mEventCount; ++i) {
            if (mEvents[i].mKind == kind && mEvents[i].mStart > time &&
                (!next.IsSet() || mEvents[i].mStart < next.mStart))
                next = mEvents[i];
        }
        return next;
    }
}

TimelineEvent cTimelineSampleBuffer::FindPreviousEvent(int kind, float time, int exactTime) const
{
    if (IsVirtualEvent(kind)) {
        TimelineEventTest test = GetEventTest(kind);
        if (test) {
            TimelineEvent previous = kNoEvent;
            time = AdjustUpperSearchTime(time, exactTime);
            for (int i = 0; i < mEventCount; ++i) {
                if (test(&mEvents[i], this) && mEvents[i].mStart < time &&
                    (!previous.IsSet() || mEvents[i].mStart > previous.mStart))
                    previous = mEvents[i];
            }
            return previous;
        }
        return FindPreviousSpecialEvent(kind, time, exactTime);
    } else {
        TimelineEvent previous = kNoEvent;
        time = AdjustUpperSearchTime(time, exactTime);
        for (int i = 0; i < mEventCount; ++i) {
            if (mEvents[i].mKind == kind && mEvents[i].mStart < time &&
                (!previous.IsSet() || mEvents[i].mStart > previous.mStart))
                previous = mEvents[i];
        }
        return previous;
    }
}

// How many events of a kind come after a time. A kind with a search of its own counts once,
// whenever it was.
int cTimelineSampleBuffer::CountEvents(int kind, float time, int exactTime) const
{
    int count = 0;
    if (IsVirtualEvent(kind)) {
        TimelineEventTest test = GetEventTest(kind);
        if (test) {
            time = AdjustLowerSearchTime(time, exactTime);
            for (int i = 0; i < mEventCount; ++i) {
                if (test(&mEvents[i], this) && mEvents[i].mStart > time)
                    ++count;
            }
        } else {
            TimelineEvent event = FindNextEvent(kind, 0.0f, 0);
            if (event.IsSet())
                count = 1;
        }
    } else {
        time = AdjustLowerSearchTime(time, exactTime);
        for (int i = 0; i < mEventCount; ++i) {
            if (mEvents[i].mKind == kind && mEvents[i].mStart > time)
                ++count;
        }
    }
    return count;
}

TimelineEvent cTimelineSampleBuffer::FindClosestEvent(int kind, float time, int exactTime) const
{
    if (IsVirtualEvent(kind)) {
        TimelineEventTest test = GetEventTest(kind);
        TimelineEvent closest = kNoEvent;
        time = AdjustLowerSearchTime(time, exactTime);
        for (int i = 0; i < mEventCount; ++i) {
            if (test(&mEvents[i], this) && mEvents[i].mStart > time &&
                mEvents[i].mMargin < closest.mMargin)
                closest = mEvents[i];
        }
        return closest;
    } else {
        TimelineEvent closest = kNoEvent;
        time = AdjustLowerSearchTime(time, exactTime);
        for (int i = 0; i < mEventCount; ++i) {
            if (mEvents[i].mKind == kind && mEvents[i].mStart > time &&
                mEvents[i].mMargin < closest.mMargin)
                closest = mEvents[i];
        }
        return closest;
    }
}

TimelineEvent cTimelineSampleBuffer::FindClosestPreviousEvent(int kind, float time,
                                                              int exactTime) const
{
    if (IsVirtualEvent(kind)) {
        TimelineEventTest test = GetEventTest(kind);
        TimelineEvent closest = kNoEvent;
        time = AdjustUpperSearchTime(time, exactTime);
        for (int i = 0; i < mEventCount; ++i) {
            if (test(&mEvents[i], this) && mEvents[i].mStart < time &&
                mEvents[i].mMargin < closest.mMargin)
                closest = mEvents[i];
        }
        return closest;
    } else {
        TimelineEvent closest = kNoEvent;
        time = AdjustUpperSearchTime(time, exactTime);
        for (int i = 0; i < mEventCount; ++i) {
            if (mEvents[i].mKind == kind && mEvents[i].mStart < time &&
                mEvents[i].mMargin < closest.mMargin)
                closest = mEvents[i];
        }
        return closest;
    }
}

// The test that an event has to pass to be of a virtual kind, or 0 for a kind with a search of its
// own.
TimelineEventTest cTimelineSampleBuffer::GetEventTest(int kind) const
{
    switch (kind) {
    case PLAYEREVENT_PLAY_AT_BASE:
        return IsPlayAtBase;
    case PLAYEREVENT_EXCITING_PLAY_AT_BASE:
        return IsExcitingPlayAtBase;
    case PLAYEREVENT_BATTER_STARTS_RUNNING:
        return IsBatterStarting;
    case PLAYEREVENT_RUNNER_ON_1ST_STARTS_RUNNING:
        return IsRunnerOnFirstStarting;
    case PLAYEREVENT_RUNNER_ON_2ND_STARTS_RUNNING:
        return IsRunnerOnSecondStarting;
    case PLAYEREVENT_RUNNER_ON_3RD_STARTS_RUNNING:
        return IsRunnerOnThirdStarting;
    case PLAYEREVENT_RUNNER_ARRIVES_AT_1ST:
        return IsPlayAtFirst;
    case PLAYEREVENT_RUNNER_ARRIVES_AT_2ND:
        return IsPlayAtSecond;
    case PLAYEREVENT_RUNNER_ARRIVES_AT_3RD:
        return IsPlayAtThird;
    case PLAYEREVENT_RUNNER_ARRIVES_AT_HOME:
        return IsPlayAtHome;
    case PLAYEREVENT_PITCHER_CATCHES:
        return IsPitcherCatch;
    case PLAYEREVENT_SPECTACULAR_CATCH:
        return IsSpectacularCatch;
    case PLAYEREVENT_THROW_ERROR_CATCH:
        return IsThrowErrorCatch;
    case PLAYEREVENT_CATCH_ATTEMPT:
        return IsCatchAttempt;
    }
    return 0;
}

TimelineEvent cTimelineSampleBuffer::FindNextSpecialEvent(int kind, float time, int exactTime) const
{
    switch (kind) {
    case PLAYEREVENT_STEAL_PLAY_COMPLETE:
        return FindStealPlay();
    case PLAYEREVENT_CLOSEST_MISSED_CATCH:
        return FindClosestEvent(PLAYEREVENT_MISSED_CATCH, time, exactTime);
    case PLAYEREVENT_CLOSEST_PLAY_AT_BASE:
        return FindClosestEvent(PLAYEREVENT_PLAY_AT_BASE, time, exactTime);
    case PLAYEREVENT_HIT_BALL_FIELDED: {
        // The first catch of the play.
        TimelineEvent caught = FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, 0.0f, exactTime);
        if (caught.mStart > time)
            return caught;
        break;
    }
    }
    return kNoEvent;
}

TimelineEvent cTimelineSampleBuffer::FindPreviousSpecialEvent(int kind, float time,
                                                              int exactTime) const
{
    switch (kind) {
    case PLAYEREVENT_STEAL_PLAY_COMPLETE:
        return FindStealPlay();
    case PLAYEREVENT_CLOSEST_MISSED_CATCH:
        return FindClosestPreviousEvent(PLAYEREVENT_MISSED_CATCH, time, exactTime);
    case PLAYEREVENT_CLOSEST_PLAY_AT_BASE:
        return FindClosestPreviousEvent(PLAYEREVENT_PLAY_AT_BASE, time, exactTime);
    case PLAYEREVENT_HIT_BALL_FIELDED: {
        TimelineEvent caught = FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, 0.0f, exactTime);
        if (caught.mStart < time)
            return caught;
        break;
    }
    }
    return kNoEvent;
}

// How the runners' try to steal ended: the runner who was caught, else the one who stole the base
// that was thrown to, else the one who stole the highest base.
TimelineEvent cTimelineSampleBuffer::FindStealPlay() const
{
    int i;
    for (i = 0; i < mEventCount; ++i) {
        if (mEvents[i].mKind == PLAYEREVENT_CAUGHTSTEALING) {
            if (mEvents[i].mSlot == -1 || mEvents[i].mBase == -1)
                return kNoEvent;
            return mEvents[i];
        }
    }
    for (i = 0; i < mEventCount; ++i) {
        if (mEvents[i].mKind == PLAYEREVENT_STEAL_THROW) {
            int base = mEvents[i].mBase;
            if (base == -1)
                return kNoEvent;
            for (int j = 0; j < mEventCount; ++j) {
                if (mEvents[j].mKind == PLAYEREVENT_STOLENBASE && mEvents[j].mBase == base) {
                    if (mEvents[j].mSlot == -1)
                        return kNoEvent;
                    return mEvents[j];
                }
            }
        }
    }
    TimelineEvent stolen = kNoEvent;
    for (i = 0; i < mEventCount; ++i) {
        if (mEvents[i].mKind == PLAYEREVENT_STOLENBASE && mEvents[i].mBase != -1 &&
            mEvents[i].mBase > stolen.mBase && mEvents[i].mSlot != -1)
            stolen = mEvents[i];
    }
    if (stolen.IsSet())
        return stolen;
    return kNoEvent;
}

// Lowers the margin of the first event with these values that has a larger one.
void cTimelineSampleBuffer::LowerEventMargin(int kind, float start, int slot, int base,
                                             float margin)
{
    TimelineEvent key;
    key.Set(kind, start, slot, base, 0.0f, 0);
    for (int i = 0; i < mEventCount; ++i)
    {
        if (!mEvents[i].SameKey(key))
            continue;
        if (mEvents[i].mMargin <= margin)
            continue;

        mEvents[i].mMargin = margin;
        break;
    }
}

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
        mBuffers[0] =
            new ((cMemHeap*)0) cTimelineSampleBuffer(PLAY_FRAMES, PLAY_EVENTS, byteCapacity);
        mBuffers[1] = new ((cMemHeap*)0) cTimelineSampleBuffer(SHORT_FRAMES, 0, SHORT_BYTES);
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
    for (unsigned int i = 0; i < NUM_CACHED_PLAYERS; ++i) {
        mPlayerBySlot[i] = 0;
    }
}

// Starts a scratch sample with an empty header and no continuation chunks.
TimelineChunk* cTimelineSamples::BeginSample()
{
    TimelineChunk* chunk = gFirstGameLoop->GetSampleScratch();
    chunk->mNextOffset = 0;
    chunk->mTag = 0;
    return chunk;
}

// Stores the packed sample in the active byte ring and evicts covered index entries.
void cTimelineSamples::CaptureSample(const TimelineChunk* sample, int frame, float time)
{
    int size = TimelineChunk::GetChainSize(sample);
    cTimelineSampleBuffer* buffer = mBuffers[mActiveBufferIndex];
    unsigned char* begin = buffer->mDataCursor;
    unsigned int used = (begin - buffer->mData) + 1;
    if ((unsigned int)buffer->mDataCapacity - used < MIN_FREE_BYTES) {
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

const cTimelineSampleBuffer* cTimelineSamples::FindBuffer(int frame, float fraction) const
{
    float time = frame + fraction;
    const cTimelineSampleBuffer* buffer = mBuffers[0];
    int first = buffer->mFirstIndex;
    int last = buffer->mLastIndex;
    if (buffer && (first || last)) {
        float begin = buffer->mIndex[first].mFrame + buffer->mIndex[first].mTime;
        float end = buffer->mIndex[last].mFrame + buffer->mIndex[last].mTime;
        if (begin <= time && end >= time)
            return buffer;
    }
    buffer = mBuffers[1];
    first = buffer->mFirstIndex;
    last = buffer->mLastIndex;
    if (buffer && (first || last)) {
        float begin = buffer->mIndex[first].mFrame + buffer->mIndex[first].mTime;
        float end = buffer->mIndex[last].mFrame + buffer->mIndex[last].mTime;
        if (begin <= time && end >= time)
            return buffer;
    }
    return 0;
}

TimelinePosePair* cTimelineSamples::GetPoses(int frame, int* count, float fraction)
{
    // The fraction is of two frames.
    fraction *= 2.0f;
    const cTimelineSampleBuffer* buffer = FindBuffer(frame, fraction);
    *count = 0;
    if (!buffer)
        return 0;
    int index = buffer->mLastIndex;
    int found = -1;
    while (buffer->mIndex[index].mBytes) {
        if (buffer->mIndex[index].mFrame == frame) {
            found = index;
        } else if (found != -1) {
            index = found;
            break;
        }
        if (index == buffer->mFirstIndex) {
            if (found != -1) {
                index = found;
                break;
            }
            *count = 0;
            return 0;
        }
        if (--index < 0)
            index = buffer->mIndexCapacity - 1;
    }
    if (!buffer->mIndex[index].mBytes) {
        *count = 0;
        return 0;
    }
    int sampleFrame = buffer->mIndex[index].mFrame;
    while (sampleFrame == frame || sampleFrame <= frame + 2) {
        float time = buffer->mIndex[index].mFrame - frame + buffer->mIndex[index].mTime;
        if (time <= 2.0f) {
            TimelineChunk* chunk = (TimelineChunk*)buffer->mIndex[index].mBytes;
            int tag;
            while ((tag = chunk->mTag) != 0) {
                int i;
                for (i = 0; i < *count; ++i) {
                    if (mPoses[i][POSE_BEFORE].mTag == tag)
                        break;
                }
                if (i >= *count) {
                    mPoses[i][POSE_BEFORE].mTag = tag;
                    mPoses[i][POSE_BEFORE].mChunk = 0;
                    mPoses[i][POSE_BEFORE].mTime = -1.0f;
                    mPoses[i][POSE_AFTER].mTag = tag;
                    mPoses[i][POSE_AFTER].mChunk = 0;
                    mPoses[i][POSE_AFTER].mTime = 1000.0f;
                    if (i >= *count)
                        ++*count;
                }
                if (time <= fraction) {
                    if (time >= mPoses[i][POSE_BEFORE].mTime) {
                        mPoses[i][POSE_BEFORE].mChunk = chunk;
                        mPoses[i][POSE_BEFORE].mTime = time;
                    }
                } else if (time <= mPoses[i][POSE_AFTER].mTime) {
                    mPoses[i][POSE_AFTER].mChunk = chunk;
                    mPoses[i][POSE_AFTER].mTime = time;
                }
                chunk = chunk->Next();
            }
        }
        if (index == buffer->mLastIndex)
            break;
        if (++index >= buffer->mIndexCapacity)
            index = 0;
        sampleFrame = buffer->mIndex[index].mFrame;
    }
    return mPoses;
}

// Nothing can be shown again in the half-inning intro and between half innings.
bool cTimelineSamples::HasReplay() const
{
    if (mBuffers[0]->mLastIndex == 0)
        return false;
    if (gFastForward)
        return false;
    return mScene->GetCurrentId() != kStateEndOfHalfInning &&
        mScene->GetCurrentId() != kStateStartOfHalfInning &&
        mScene->GetCurrentId() != kStateHalfInningIntro;
}

void cTimelineSamples::ClampFrame(int* frame, int* isBefore, int* isAfter) const
{
    *isBefore = 0;
    *isAfter = 0;
    unsigned int first = 0;
    unsigned int last = 0;
    unsigned int secondFirst = 0;
    unsigned int secondLast = 0;
    if (mBuffers[1]) {
        secondFirst = mBuffers[1]->mIndex[mBuffers[1]->mFirstIndex].mFrame;
        secondLast = mBuffers[1]->mIndex[mBuffers[1]->mLastIndex].mFrame;
    }
    if (mBuffers[0]) {
        if (mBuffers[0]->mIndex[mBuffers[0]->mFirstIndex].mBytes) {
            first = mBuffers[0]->mIndex[mBuffers[0]->mFirstIndex].mFrame;
            last = mBuffers[0]->mIndex[mBuffers[0]->mLastIndex].mFrame;
        } else {
            first = secondFirst;
            last = secondLast;
        }
    }
    int wanted = *frame;
    if ((wanted >= first && wanted < last) || (wanted >= secondFirst && wanted < secondLast))
        return;
    if (wanted < first && wanted < secondFirst) {
        *isBefore = 1;
        *frame = MIN(first, secondFirst);
    } else if (wanted >= last && wanted >= secondLast) {
        *isAfter = 1;
        *frame = MAX(secondLast, last);
    } else {
        // Between the two recordings: the nearer end of the gap.
        int before = MIN(last, secondFirst);
        int after = MAX(secondFirst, last);
        if (wanted - before < after - wanted) {
            *isAfter = 1;
            *frame = before;
        } else {
            *isBefore = 1;
            *frame = after;
        }
    }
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
void cTimelineSamples::Append(int kind, float start, int slot, int base, float margin, int flags)
{
    if (mBuffers[0])
        mBuffers[0]->Append(kind, start, slot, base, margin, flags);
}

bool IsVirtualEvent(int kind)
{
    return kind >= PLAYEREVENT_STEAL_PLAY_COMPLETE && kind < VIRTUALEVENT_MAX;
}

// Look for the next matching start time in the primary buffer.
TimelineEvent cTimelineSamples::FindNextEvent(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return mBuffers[0]->FindNextEvent(kind, time, exactTime);
    return kNoEvent;
}

// Look for the previous matching start time in the primary buffer.
TimelineEvent cTimelineSamples::FindPreviousEvent(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return mBuffers[0]->FindPreviousEvent(kind, time, exactTime);
    return kNoEvent;
}

// Look for the matching event with the smallest margin in the primary buffer.
TimelineEvent cTimelineSamples::FindClosestEvent(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return mBuffers[0]->FindClosestEvent(kind, time, exactTime);
    return kNoEvent;
}

// An absent primary buffer supplies no events to count.
int cTimelineSamples::CountNextEvents(int kind, float time, int exactTime) const
{
    if (mBuffers[0])
        return mBuffers[0]->CountEvents(kind, time, exactTime);
    return 0;
}

// Lowers the margin of an event of the play when a buffer is available.
void cTimelineSamples::LowerEventMargin(int kind, float start, int slot, int base, float margin)
{
    if (mBuffers[0])
        mBuffers[0]->LowerEventMargin(kind, start, slot, base, margin);
}

// Carries the poses of the last two frames over to the buffer now in use.
void cTimelineSamples::CopyLastSamples(int from, int to)
{
    if (from == to)
        return;
    cTimelineSampleBuffer* source = mBuffers[from];
    int index = source->mLastIndex;
    int lastFrame = source->mIndex[index].mFrame;
    int count = 0;
    while (index != source->mFirstIndex) {
        int next = index;
        ++count;
        if (--index < 0)
            index = source->mIndexCapacity - 1;
        if (lastFrame - source->mIndex[index].mFrame > 1) {
            index = next;
            break;
        }
    }
    for (int i = 0; i < count; ++i) {
        CaptureSample((const TimelineChunk*)source->mIndex[index].mBytes,
                      source->mIndex[index].mFrame, source->mIndex[index].mTime);
        index = (index + 1) % source->mIndexCapacity;
    }
}

void cTimelineSamples::ActivatePrimaryBuffer()
{
    CachePlayers();
    int previous = mActiveBufferIndex;
    if (previous != 0) {
        mActiveBufferIndex = 0;
        if (mBuffers[mActiveBufferIndex])
            mBuffers[mActiveBufferIndex]->Reset();
        CopyLastSamples(previous, mActiveBufferIndex);
    }
}

// Switch the active sample store and keep the recent samples needed by the secondary buffer.
void cTimelineSamples::ActivateSecondaryBuffer()
{
    int previous = mActiveBufferIndex;
    if (previous != 1) {
        mActiveBufferIndex = 1;
        if (mBuffers[mActiveBufferIndex])
            mBuffers[mActiveBufferIndex]->Reset();
        CopyLastSamples(previous, mActiveBufferIndex);
    }
}

// Looks up a player in the slot snapshot for the sampled scene.
cPlayer* cTimelineSamples::GetCachedPlayer(unsigned int slot) const
{
    if (slot < NUM_CACHED_PLAYERS) {
        return mPlayerBySlot[slot];
    }
    return 0;
}

void cTimelineSamples::CachePlayers()
{
    for (ePlayerSlot slot = kSlotPitcher; slot <= kSlotRunnerThird; ++slot)
        mPlayerBySlot[slot] = mScene->GetPlayer((int)slot);
}
