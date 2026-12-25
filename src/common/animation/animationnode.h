// animationnode.h: cAnimationNode, which plays a player's animations and blends from one to the
// next, and what it hands to the pose. Every name here is ours (evidence.tsv). The node has a
// header of its own because cPlayer's functions in player.h use it, and chooser.h reads player.h.
#ifndef ANIMATIONNODE_H
#define ANIMATIONNODE_H

#include "common/geomlib/geom.h"
#include "gamelib/corelib/libnode.h"

class cAnimAsset;
class cAnimInfo;
class cAnimation;
class cAnimationConnection;
class cAnimationEvent;
class cAnimationEventList;
class cAnimationState;
class cAnimationWarp;
class cChooseContext;
class cChooser;
class cState;
class cTPScene;
class cTransition;
class cWarpObject;

// How a choice bends its animation so that it fits: moved over by an offset, turned, or played
// faster, each during its own part of the animation (0 to 1).
struct cChoiceFit {
    cChoiceFit() {
        mHasOffset = 0;
        mHasTurn = 0;
        mHasRate = 0;
    }

    int mHasOffset;                 // 0x00
    int mHasTurn;                   // 0x04
    int mHasRate;                   // 0x08
    COORD3 mOffset;                 // 0x0C in inches
    float mOffsetStart;             // 0x18
    float mOffsetEnd;               // 0x1C
    float mTurn;                    // 0x20 in radians
    float mTurnStart;               // 0x24
    float mTurnEnd;                 // 0x28
    float mRate;                    // 0x2C the speed is multiplied by it
    float mRateStart;               // 0x30
    float mRateEnd;                 // 0x34
};

// The result of a choice: the animations to play together and how much of each.
struct cChoice {
    cChoice() : mAssetCount(0) {}

    int mAssetCount : 4;            // 0x00 how many of the animations are used, 0 for none
    cAnimAsset* mAssets[4];         // 0x04
    float mWeights[4];              // 0x14 each animation's share; together they make 1
    cChoiceFit mFit;                // 0x24
};

// One animation being played, as the pose reads it.
struct cWarpPlayback {
    unsigned int mAnimName;         // 0x00 the hash of the animation's name
    cAnimInfo* mInfo;               // 0x04
    int mAbsTrans;                  // 0x08 the state's setting of that name
    int mStarted;                   // 0x0C zero for the first frame
    float mFraction;                // 0x10 how far into the animation, 0 to 1
    float mLastFraction;            // 0x14 the same a frame ago
    float mFrameTime;               // 0x18 the time the frame takes, in seconds
    float mWeight;                  // 0x1C its share of the pose
    float mMoveWeight;              // 0x20 its share of the player's movement
    cAnimationEventList* mEvents;   // 0x24 what happens during the animation
    cChoiceFit mFit;                // 0x28
    float mHeading;                 // 0x60 in radians
    float mPathHeading;             // 0x64 the heading the animation has by itself, or with
                                    //      mAbsTrans what is added to it
};

// The animations that make up a pose.
struct cPlaybackList {
    enum { kCapacity = 8 };

    int mCount;
    cWarpPlayback mEntries[kCapacity];
};

// The change from one animation to the next: a curve with a slope at both ends.
struct cSlotBlend {
    cSlotBlend() { Clear(); }

    void Clear() {
        mFrom = 0.0f;
        mTo = 0.0f;
        mFromSlope = 0.0f;
        mToSlope = 0.0f;
        mDuration = 0.0f;
    }

    float mFrom;                    // 0x00
    float mTo;                      // 0x04
    float mFromSlope;               // 0x08
    float mToSlope;                 // 0x0C
    float mDuration;                // 0x10 in seconds
    float mElapsed;                 // 0x14 in seconds
};

// Plays the animation states of a player: picks an animation for each state, blends from one to
// the next and hands the result to the pose. In progress: its original name is unknown.
class cAnimationNode : public cLibNode {
public:
    cAnimationNode(cWarpObject* pose, int bodyPart, cTPScene* scene, cChooseContext* context);
    virtual ~cAnimationNode() {}
    // Starts the transition that waits for this event of the animation, then tells the context.
    virtual void HandleEvent(int event, void* payload, int value);

    // One of the three animations the node keeps while it blends from one to the next.
    struct Slot {
        enum { kWarpCount = 3 };

        // An empty slot also lets go of the fit of its choice.
        void SetInUse(int inUse);
        int GetInUse() const { return mInUse; }

        unsigned int mKindId;   // 0x00 the kind of the animation
        float mTime;            // 0x04 how far into the animation, 0 to 1
        cChoice mChoice;        // 0x08
        cChooser* mChooser;     // 0x64 what picked the choice
        cAnimationWarp* mWarps[kWarpCount]; // 0x68 the state's warps, 0 for none
        float mPathHeading;     // 0x74 the playback's, kept between frames
        signed char mWarpCount; // 0x78
        int mAbsTrans;          // 0x7C the state's setting of that name
        int mStarted;           // 0x80 zero until the first frame has played
        int mInUse;             // 0x84 zero for an empty slot
    };

    // What StartState puts back when the new state has no animation to play.
    struct SavedState {
        cAnimationConnection* mStateConnection; // 0x00
        cAnimationConnection* mConnection;      // 0x04
        cTransition* mTransition;               // 0x08
        unsigned int mUnk83C;                   // 0x0C
        signed char mSlot;                      // 0x10
        int mActive;                            // 0x14
        int mTransitionDue;                     // 0x18
        int mInUse[3];                          // 0x1C
        int mHasOffset;                         // 0x28 the current choice's fit
        int mHasTurn;                           // 0x2C
        int mHasRate;                           // 0x30
        Slot mNextSlot;                         // 0x34
    };

    // Whether any animation is playing, so that there is a pose to show.
    bool IsPlaying() const { return mSavedPlaybacks.mCount != 0; }
    // What is being played, as the scene's clock has it.
    cPlaybackList* GetSavedPlaybacks() { return &mSavedPlaybacks; }
    // How the current animation is being played.
    cChoice GetPlayback() { return mSlots[mSlot].mChoice; }

    // How many animations can move the player at once, and how many events a frame can reach.
    enum { kMovingCapacity = 4, kFoundCapacity = 10 };

    void Reset();
    void Update(int flags);
    void SetActive(int active);
    // Whether the pose's second set of animations is in use. Turning it off gives them back.
    void SetPosing(int posing);
    // Gives back every animation that the pose holds, in both of its sets.
    void ReleaseAnimations();
    // Advances the blend and gives the share of the previous and the current animation.
    void UpdateBlend(float* weights);
    // Writes a line of text for each animation being played; returns how many.
    int ListPlaybacks(char** lines, int capacity);
    void FinishPose(int flags);
    void ShowSavedPose();
    void SavePlaybacks(unsigned int** stream);
    void LoadPlaybacks(const unsigned int** stream, cPlaybackList* list);
    void BlendPlaybacks(int fromCount, int toCount, const unsigned int** from,
                        const unsigned int** to, float weight);
    void ClearSlots();
    // Works out where a node of the skeleton will be when the current animation has played on for a
    // time in seconds, or has played this long since the start of an event.
    int GetNodeAtTime(int node, unsigned int event, COORD3* position, MATRIX3* rotation, float time,
                      float rate);
    // How long until the playing animations reach an event, in seconds; -1 if one of them has no
    // such event. A change of speed that is to come counts unless ignoreRate is set.
    float GetTimeToEvent(unsigned int event, int ignoreRate);
    // Lists the events that the animations reach between two moments, from 0 to 1. Returns
    // whether one of them needs a place.
    int FindEvents(float from, float to, const float* lengths, const float* weights,
                   cAnimInfo** infos, int count, int* last, int* found, int unk, int* foundCount,
                   int includeEnd);
    int UpdateEvents(cWarpPlayback* playbacks, int count, int* last, int* found, int capacity,
                     int* foundCount);
    // What PlayAhead is asked for.
    enum {
        kOwnSpace = 1,   // places in the player's own space, not the field's
        kMoveState = 2,  // moves *state to where the player ends up
        kEventEnd = 4,   // plays to the end of the event, not to its start
        kElseEnd = 8,    // plays to the end of the animation if the event has passed
        kAdjust = 0x10,  // counts the warps of the animations and the fit of their choices
        kLimitTime = 0x20 // stops when *time, in seconds, is up
    };
    // What PlayAhead answers.
    enum {
        kReached = 0x10000, // the player got there
        kReachedByCut = kReached + 1, // a step had no connection, so the next state just starts
        kReachedTimeUp = kReached + 2, // the time was up first
        kPassed = 1,        // the event had already passed
        kNoEvent = 2,       // the animation has no such event
        kNothingToPlay = 3
    };
    // Works out when and where playing on from *state, in this animation, reaches an event.
    int PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event, float* time,
                  int flags);
    // Also gives where the player then is, how it is turned and the event that was found.
    int PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event, float* time,
                  COORD3* position, COORD3* angles, cAnimationEvent** foundEvent, int flags);
    // The same for count of the skeleton's nodes.
    int PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event, float* time,
                  int count, int* nodes, COORD3* positions, COORD3* angles,
                  cAnimationEvent** foundEvent, int flags);
    // What PlayAhead does for each animation it goes through.
    void MoveAhead(cAnimation* animation, int* first, float from, float to, int count, int* nodes,
                   float* heading, COORD3* position, MATRIX4* placement, COORD3* positions,
                   float* angles);
    // Picks an animation for a state and puts it in a slot; returns whether there was one.
    int LoadSlot(unsigned int state, Slot* slot, cChooseContext* context, int b, int c);
    int LoadNextSlot(unsigned int state);
    void StartSlot(float offset, unsigned int state, int mode, unsigned int fromEvent,
                   unsigned int toEvent);
    void Save(SavedState* saved);
    void Restore(const SavedState* saved);
    // Goes to a state at once, blending over this many frames; 0 stops playing. While locked, only
    // the same state may be asked for again.
    bool StartState(unsigned int state, float frames, int lock);
    void FindSlotConnection();
    // Plays the current state again when its animation ends.
    void RepeatState();
    int GoToState(cAnimationConnection* connection);
    // The connection from a state to another, or 0.
    cAnimationConnection* FindStateConnection(cState* from, unsigned int to);
    // Asks for a state, to follow the current one when its transition comes. Returns whether it
    // can.
    bool SetState(unsigned int state, bool lock, unsigned int connection);
    void StartTransition(cTransition* transition);
    cState* FindState(unsigned int state);
    int GetPlaybackCount();
    // Whether one of the animations moves the player to an absolute place.
    int HasAbsoluteTranslation();
    // Notes how old the slot being worked on is: 0 the current one, 1 the oldest, 2 the previous.
    void SetSlotAge(int slot);

    // Current heading in radians for chooser comparisons.
    float GetHeading();
    void SetHeading(float heading);
    // Records an animation selection code when one was supplied.
    void SetAnimationCode(int code);
    // The previous animation slot's kind, or 0 for an empty slot.
    unsigned int GetPreviousAnimationKind();
    // How far one of the last three animations has played, 0 to 1: entry 0 is the current one,
    // 1 the oldest and 2 the previous. -1 for an empty entry.
    float GetAnimationTime(int entry);

    cWarpObject* mPose;         // 0x00C the player's body
    Slot mSlots[3];             // 0x010 the current animation and the ones it blends from
    cPlaybackList mPlaybacks;   // 0x1A8 what is being played this frame
    cPlaybackList mSavedPlaybacks; // 0x4EC the same read back from a replay
    int mAnimationCode;         // 0x830 code used when there is no chooser target
    cState* mState;             // 0x834 the state being played
    unsigned int mKindId;       // 0x838 its name hash, compared with batter kind IDs
    unsigned int mUnk83C;       // 0x83C the state asked for last
    unsigned int mLockedState;  // 0x840 the only state that may be asked for, or 0
    cAnimationConnection* mStateConnection; // 0x844 from the state to the next one
    cAnimationConnection* mConnection;      // 0x848 the same for its animation
    cTransition* mTransition;   // 0x84C how to blend to the next state
    int mTransitionDue;         // 0x850 whether the next frame starts the transition
    int mActive;                // 0x854 whether a state is being played
    int mPosing;                // 0x858 see SetPosing
    int mUnk85C;                // 0x85C cleared before each update; 0 while there is no pose to ask
    signed char mPlaybackIndex; // 0x860 the current animation's place in mPlaybacks, -1 for none
    signed char mSlot;          // 0x861 the slot of the current animation
    signed char mBodyPart;      // 0x862 what the node poses: cWarpObject::kBody, kFace or kHands
    int mEventIndex;            // 0x864 the last event of the animation that was reached
    cSlotBlend mBlend;          // 0x868
    cTPScene* mScene;           // 0x880
    cChooseContext* mContext;   // 0x884 what the choosers ask about the player
    float mHeading;             // 0x888 heading in radians
    int mSlotAge;               // 0x88C see SetSlotAge, -1 between slots
};

#endif
