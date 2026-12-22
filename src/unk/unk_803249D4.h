#ifndef MVP2005_UNK_803249D4_H
#define MVP2005_UNK_803249D4_H

// The kind of a record that holds no event: one past the last game event code.
enum { TIMELINE_EVENT_NONE = 199 };

// The flags that a catch or a call of a pitch has in the word of its record.
enum
{
    CATCH_ERROR = 2,
    CATCH_BOBBLED = 4,
    CATCH_BAREHANDED = 8,
    CATCH_TIPPED = 0x200,
    PITCH_NEAR_UPPER_EDGE = 0x1000,
    PITCH_NEAR_LOWER_EDGE = 0x2000,
    PITCH_NEAR_INSIDE_CORNER = 0x4000,
    PITCH_NEAR_OUTSIDE_CORNER = 0x8000
};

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

    // Reports whether the record holds an event.
    bool IsSet() const { return mKind != TIMELINE_EVENT_NONE; }
    // Reports whether a bit of the word is on.
    bool HasFlag(int flag) const { return (mPayload & flag) != 0; }
};

// Whether a fielder dived or slid to catch the ball.
bool IsDivingOrSlidingCatch(const TimelineEvent* event, int side);
// Whether the umpire got the call wrong: its margin is negative.
bool IsBlownCall(const TimelineEvent* event, int side);

// An index entry stores a sample's data, frame, timestamp and byte length.
struct TimelineIndex
{
    unsigned char* mBytes;
    int mFrame;
    float mTime;
    int mLength;
};

// A packed sample chunk starts with a relative link and a payload tag.
struct TimelineChunk
{
    short mNextOffset;
    unsigned short mTag;

    // A zero displacement marks the final header in the packed sample.
    const TimelineChunk* Next() const
    {
        return mNextOffset
            ? reinterpret_cast<const TimelineChunk*>(reinterpret_cast<const unsigned char*>(this) + mNextOffset)
            : 0;
    }

    TimelineChunk* Next()
    {
        return mNextOffset
            ? reinterpret_cast<TimelineChunk*>(reinterpret_cast<unsigned char*>(this) + mNextOffset)
            : 0;
    }

    // Makes this the final header.
    void Terminate()
    {
        mNextOffset = 0;
        mTag = 0;
    }

    static int GetChainSize(const TimelineChunk* first);
    unsigned char* GetData();
    void SetSizeAndTerminate(int size);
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

class cTPScene;
class cPlayer;

// Owns the primary and short-window sample stores. In progress.
class cTimelineSamples
{
public:
    cTimelineSamples(cTPScene* scene);
    virtual ~cTimelineSamples();
    void AllocateBuffers(int byteCapacity);
    void Reset();
    void ResetForNewScene();
    void ResetAfterBufferSwitch();
    TimelineChunk* BeginSample();
    void CaptureSample(const TimelineChunk* sample, int frame, float time);
    int GetFirstFrame(int includeSecondary) const;
    int GetLastFrame(int includeSecondary) const;
    void GetEvents(TimelineEvent** events, int* eventCount) const;
    void Append(int kind, float start, int argument1, int argument2, float end, int payload);
    TimelineEvent FindNextEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindPreviousEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindEarliestEndingEvent(int kind, float time, int exactTime) const;
    int CountNextEvents(int kind, float time, int exactTime) const;
    // Reports whether the recording holds an event of this kind.
    bool HasEvent(int kind, float time = -1.0f) const { return CountNextEvents(kind, time, 1) != 0; }
    void LowerEventEnd(int kind, float start, int argument1, int argument2, float end);
    void ActivateSecondaryBuffer();
    cPlayer* GetCachedPlayer(unsigned int slot) const;
private:
    cTimelineSampleBuffer* mBuffers[2];
    unsigned char mPad08[0x4B0]; // Unrecovered state before the active buffer index.
    int mActiveBufferIndex;
    cTPScene* mScene;
    cPlayer* mPlayerBySlot[13];
};

#endif
