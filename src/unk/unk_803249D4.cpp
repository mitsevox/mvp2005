#include "gamelib/gamelib.h"
#include "unk/unk_803249D4.h"

// Compare the event kind, start time, and arguments used when finding an existing event.
bool TimelineEvent::SameKey(const TimelineEvent& other) const
{
    return mKind == other.mKind && mStart == other.mStart &&
        mArgument1 == other.mArgument1 && mArgument2 == other.mArgument2;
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
    cTimelineSampleBuffer* buffer = mPrimaryBuffer;
    if (buffer)
    {
        *events = buffer->mEvents;
        *eventCount = buffer->mEventCount;
    }
}

// Forward an event to the primary buffer when it exists.
void cTimelineSamples::Append(int kind, float start, int argument1, int argument2, float end, int payload)
{
    if (mPrimaryBuffer)
        mPrimaryBuffer->Append(kind, start, argument1, argument2, end, payload);
}

// Read the earliest retained frame and use the secondary buffer when needed.
int cTimelineSamples::GetFirstFrame(int includeSecondary) const
{
    const cTimelineSampleBuffer* buffer = mPrimaryBuffer;
    int frame = -1;
    if (buffer->mFirstIndex != buffer->mNextIndex)
        frame = buffer->mIndex[buffer->mFirstIndex].mFrame;
    else
        includeSecondary = 1;

    if (includeSecondary)
    {
        buffer = mSecondaryBuffer;
        int secondaryFrame = buffer->mIndex[buffer->mFirstIndex].mFrame;
        if (secondaryFrame < frame || frame < 0)
            frame = secondaryFrame;
    }

    return frame < 0 ? 0 : frame;
}

// Read the latest retained frame and use the secondary buffer when needed.
int cTimelineSamples::GetLastFrame(int includeSecondary) const
{
    const cTimelineSampleBuffer* buffer = mPrimaryBuffer;
    int frame = -1;
    if (buffer->mFirstIndex != buffer->mNextIndex)
        frame = buffer->mIndex[buffer->mLastIndex].mFrame;
    else
        includeSecondary = 1;

    if (includeSecondary)
    {
        buffer = mSecondaryBuffer;
        int secondaryFrame = buffer->mIndex[buffer->mLastIndex].mFrame;
        if (secondaryFrame > frame || frame < 0)
            frame = secondaryFrame;
    }

    return frame;
}
