#ifndef MVP2005_UNK_803249D4_H
#define MVP2005_UNK_803249D4_H

// An event entry records a key, its time range, and a caller-supplied word.
struct TimelineEvent
{
    int mKind;
    float mStart;
    int mArgument1;
    int mArgument2;
    float mEnd;
    int mPayload;

    void Set(int kind, float start, int argument1, int argument2, float end, int payload)
    {
        mKind = kind;
        mStart = start;
        mArgument1 = argument1;
        mArgument2 = argument2;
        mEnd = end;
        mPayload = payload;
    }
    bool SameKey(const TimelineEvent& other) const;
};

// An index entry stores a sample's data, frame, timestamp and byte length.
struct TimelineIndex
{
    unsigned char* mBytes;
    int mFrame;
    float mTime;
    int mLength;
};

// In progress. The allocator and reset establish the arrays and counters; the native vtable has one destructor.
class cTimelineSampleBuffer
{
public:
    cTimelineSampleBuffer(int indexCapacity, int eventCapacity, int byteCapacity);
    virtual ~cTimelineSampleBuffer();
    void Reset();
    void ClearEvents();
    float AdjustLowerSearchTime(float time, int exactTime) const;
    float AdjustUpperSearchTime(float time, int exactTime) const;
    void LowerEventEnd(int kind, float start, int argument1, int argument2, float end);
    void Append(int kind, float start, int argument1, int argument2, float end, int payload);

    TimelineIndex* mIndex;
    TimelineEvent* mEvents;
    int mEventCount;
    unsigned char* mData;
    int mDataCapacity;
    unsigned char* mDataCursor;
    int mLastIndex;
    int mFirstIndex;
    int mNextIndex;
    int mIndexCapacity;
    int mEventCapacity;
};

// In progress. Only the two buffer pointers at the start of the timeline owner are modeled here.
class cTimelineSamples
{
public:
    int GetFirstFrame(int includeSecondary) const;
    int GetLastFrame(int includeSecondary) const;
    void GetEvents(TimelineEvent** events, int* eventCount) const;
    void Append(int kind, float start, int argument1, int argument2, float end, int payload);
private:
    cTimelineSampleBuffer* mPrimaryBuffer;
    cTimelineSampleBuffer* mSecondaryBuffer;
};

#endif
