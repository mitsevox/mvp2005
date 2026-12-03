#include "unk/unk_803249D4.h"

// Compare the event kind, start time, and arguments used when finding an existing event.
bool TimelineEvent::SameKey(const TimelineEvent& other) const
{
    return mKind == other.mKind && mStart == other.mStart &&
        mArgument1 == other.mArgument1 && mArgument2 == other.mArgument2;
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
