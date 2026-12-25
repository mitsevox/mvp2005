// timelinesamples.h: the recording of a play. A scene keeps the poses of everything that moves,
// 60 times a second, and a list of what happened and when. The replays, the scripts between
// pitches, the commentary and the umpires' arguments all look a play up here. The names are ours.
#ifndef TIMELINESAMPLES_H
#define TIMELINESAMPLES_H

// The kind of a record that holds no event: one past the last game event code.
enum { TIMELINE_EVENT_NONE = 199 };

// The flags of an event, by what it is: a catch, a throw, a call of a pitch, a swing or a slide.
enum
{
    CATCH_REFLEX = 1,
    CATCH_ERROR = 2,
    CATCH_BOBBLED = 4,
    CATCH_BAREHANDED = 8,
    CATCH_DIVING_OR_SLIDING = 0x10,
    CATCH_RUNNING = 0x20,
    CATCH_JUMPING = 0x40,
    CATCH_CLIMBING = 0x80,
    CATCH_FOR_OUT = 0x100,
    CATCH_TIPPED = 0x200,
    THROW_TRACKED = 0x400,
    THROW_LOW = 0x800,
    PITCH_NEAR_UPPER_EDGE = 0x1000,
    PITCH_NEAR_LOWER_EDGE = 0x2000,
    PITCH_NEAR_INSIDE_CORNER = 0x4000,
    PITCH_NEAR_OUTSIDE_CORNER = 0x8000,
    SWING_PULLED = 0x10000,
    SLIDE_AFTER_THROW = 0x20000
};

// Something that happened in the play.
struct TimelineEvent
{
    int mKind;      // 0x00 what happened (eGameEvent)
    float mStart;   // 0x04 when, in seconds of the game's clock
    int mSlot;      // 0x08 the field slot of the player it is about, or -1
    int mBase;      // 0x0C the base it is about, or -1
    float mMargin;  // 0x10 how close it was: seconds for a runner at a base, inches for a missed
                    //      ball; negative for a wrong call
    int mFlags;     // 0x14

    void Set(int kind, float start, int slot, int base, float margin, int flags)
    {
        mKind = kind;
        mStart = start;
        mSlot = slot;
        mBase = base;
        mMargin = margin;
        mFlags = flags;
    }
    bool SameKey(const TimelineEvent& other) const;

    // Reports whether the record holds an event.
    bool IsSet() const { return mKind != TIMELINE_EVENT_NONE; }
    // Reports whether a flag is on.
    bool HasFlag(int flag) const { return (mFlags & flag) != 0; }
};

// An event that never happened.
extern const TimelineEvent kNoEvent;
// The margin of an event that nothing was measured for.
extern const float kNoMargin;
// The margins under which a call can be argued: a pitch's, and a runner's in seconds.
extern const float kClosePitchMargin;
extern const float kCloseBaseMargin;
// How many bytes of poses a scene keeps: a game's, and those of the modes without replays.
extern const int kReplayBufferSize;
extern const int kSmallReplayBufferSize;

class cTimelineSampleBuffer;

// Questions about an event. The buffer is the recording it is from, for those that look around.
// The pitcher holds on to the ball.
bool IsPitcherCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
// The batter, or the runner on a base, sets off.
bool IsBatterStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsRunnerOnFirstStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsRunnerOnSecondStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsRunnerOnThirdStarting(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
// A runner reaches a base, or is put out.
bool IsRunnerCall(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsPlayAtFirst(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsPlayAtSecond(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsPlayAtThird(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsPlayAtHome(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsPlayAtBase(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsExcitingPlayAtBase(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
// A fielder misses the ball by six feet at most.
bool IsNearMiss(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsDivingOrSlidingCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsSpectacularCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
// The umpire got the call wrong.
bool IsBlownCall(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsThrowErrorCatch(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);
bool IsCatchAttempt(const TimelineEvent* event, const cTimelineSampleBuffer* buffer = 0);

// Whether a kind is one that the recording works out for itself.
bool IsVirtualEvent(int kind);

// A test of an event.
typedef bool (*TimelineEventTest)(const TimelineEvent* event, const cTimelineSampleBuffer* buffer);

// Where the poses of one moment are kept.
struct TimelineIndex
{
    unsigned char* mBytes;
    int mFrame;     // at 60 Hz
    float mTime;    // the part of a frame after it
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
            ? reinterpret_cast<const TimelineChunk*>(
                  reinterpret_cast<const unsigned char*>(this) + mNextOffset)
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

// The pose of one object at one moment, found in the recording.
struct TimelinePose
{
    int mTag;
    TimelineChunk* mChunk;
    float mTime;    // in frames from the frame that was asked for
};

// One object's last pose before a moment and its first one after it.
enum { POSE_BEFORE, POSE_AFTER };
typedef TimelinePose TimelinePosePair[2];

// A ring of recorded poses and the events of the same play.
class cTimelineSampleBuffer
{
public:
    cTimelineSampleBuffer(int indexCapacity, int eventCapacity, int byteCapacity);
    virtual ~cTimelineSampleBuffer();
    void Reset();
    void ClearEvents();
    float AdjustLowerSearchTime(float time, int exactTime) const;
    float AdjustUpperSearchTime(float time, int exactTime) const;
    // The first event of a kind after a time, or the last one before it.
    TimelineEvent FindNextEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindPreviousEvent(int kind, float time, int exactTime) const;
    int CountEvents(int kind, float time, int exactTime) const;
    // The event with the smallest margin after a time, or before it.
    TimelineEvent FindClosestEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindClosestPreviousEvent(int kind, float time, int exactTime) const;
    void LowerEventMargin(int kind, float start, int slot, int base, float margin);
    void Append(int kind, float start, int slot, int base, float margin, int flags);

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

private:
    // The virtual events are not recorded. They are worked out from the recorded ones, most by a
    // test of each event and the others by a search of their own.
    TimelineEventTest GetEventTest(int kind) const;
    TimelineEvent FindNextSpecialEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindPreviousSpecialEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindStealPlay() const;
};

class cTPScene;
class cPlayer;

// The recording of a scene: the play itself, and a short one that goes on between plays.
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
    // Finds the poses of a frame and the two after it, on either side of a moment that far into
    // them. Gives one pair for each object, and how many there are.
    TimelinePosePair* GetPoses(int frame, int* count, float fraction);
    // Whether there is a play to show again.
    bool HasReplay() const;
    // Moves a frame to the nearest one recorded, and tells which end it was past.
    void ClampFrame(int* frame, int* isBefore, int* isAfter) const;
    void Append(int kind, float start, int slot, int base, float margin, int flags);
    TimelineEvent FindNextEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindPreviousEvent(int kind, float time, int exactTime) const;
    TimelineEvent FindClosestEvent(int kind, float time, int exactTime) const;
    int CountNextEvents(int kind, float time, int exactTime) const;
    // Reports whether the recording holds an event of this kind.
    bool HasEvent(int kind, float time = -1.0f) const {
        return CountNextEvents(kind, time, 1) != 0;
    }
    void LowerEventMargin(int kind, float start, int slot, int base, float margin);
    // Starts the recording of the next play.
    void ActivatePrimaryBuffer();
    void ActivateSecondaryBuffer();
    // The player who was in a field slot when the play started.
    cPlayer* GetCachedPlayer(unsigned int slot) const;
private:
    const cTimelineSampleBuffer* FindBuffer(int frame, float fraction) const;
    void CopyLastSamples(int from, int to);
    void CachePlayers();

    // How many frames, events and bytes the recording of a play keeps, and the short one. The bytes
    // of the first are the caller's.
    enum { PLAY_FRAMES = 1200, PLAY_EVENTS = 50, SHORT_FRAMES = 40, SHORT_BYTES = 20000 };
    // The cached players are those in the slots of the pitcher to the runner on third.
    enum { MAX_OBJECTS = 50, NUM_CACHED_PLAYERS = 13 };
    // With fewer bytes left than this the ring starts over.
    enum { MIN_FREE_BYTES = 5000 };

    cTimelineSampleBuffer* mBuffers[2];
    TimelinePosePair mPoses[MAX_OBJECTS]; // 0x008 what GetPoses found
    int mActiveBufferIndex;         // 0x4B8
    cTPScene* mScene;
    cPlayer* mPlayerBySlot[NUM_CACHED_PLAYERS];
};

#endif
