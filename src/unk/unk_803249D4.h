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

// In progress. The index entry layout is anchored by the 16-byte allocation and frame reads.
struct TimelineIndex
{
    int mWord00; // The role of this reset word is unresolved.
    int mFrame;
    unsigned char mUnknown08[4]; // This field is unresolved.
    int mWord0C; // The role of this reset word is unresolved.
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
    int mReadIndex;
    int mWriteIndex;
    int mIndexCount;
    int mIndexCapacity;
    int mEventCapacity;
};

// In progress. Only the primary buffer at the start of the timeline owner is modeled here.
class cTimelineSamples
{
public:
    void GetEvents(TimelineEvent** events, int* eventCount) const;
    void Append(int kind, float start, int argument1, int argument2, float end, int payload);
private:
    cTimelineSampleBuffer* mBuffer;
};

#endif
