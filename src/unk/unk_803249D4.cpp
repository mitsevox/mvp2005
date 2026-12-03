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

// Reset the index and event counts and rewind the sample data cursor.
void cTimelineSampleBuffer::Reset()
{
    for (int i = 0; i < mIndexCapacity; ++i)
    {
        mIndex[i].mWord00 = 0;
        mIndex[i].mWord0C = 0;
    }
    mDataCursor = mData;
    mReadIndex = 0;
    mWriteIndex = 0;
    mIndexCount = 0;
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
    cTimelineSampleBuffer* buffer = mBuffer;
    if (buffer)
    {
        *events = buffer->mEvents;
        *eventCount = buffer->mEventCount;
    }
}

// Forward an event to the primary buffer when it exists.
void cTimelineSamples::Append(int kind, float start, int argument1, int argument2, float end, int payload)
{
    if (mBuffer)
        mBuffer->Append(kind, start, argument1, argument2, end, payload);
}
