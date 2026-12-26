// fitnesschooser.h: cFitnessChooser, the chooser that picks a catch or a tag by trying them all:
// it works out where each animation's glove would be and when, and takes the one whose glove comes
// closest to the ball's path, or to the runner. cFitnessChooser is EA's name (its name string);
// EA's file for it is not known and the other names are ours unless a comment says so.
#ifndef FITNESSCHOOSER_H
#define FITNESSCHOOSER_H

#include "common/animation/chooser.h"
#include "gamelib/animlib/animgraph.h"

// Where a catch animation has its glove when it catches, seen from the player.
struct cFitnessCatch {
    COORD3 mPosition;           // 0x00
    float mTime;                // 0x0C seconds from the animation's start to the catch
    float mEnterTime;           // 0x10 seconds to where a late start may enter, 0 without one
    float mFraction;            // 0x14 the catch's place in the animation, 0 to 1
    signed char mTurn;          // 0x18 degrees the player is turned for this entry: 0, 20 or -20
    signed char mDirection;     // 0x19 cCatchBall's "Direction" and "CatchSpread", halved
    unsigned char mSpread;      // 0x1A
    int mOverShoulder;          // 0x1C cCatchBall's "OverShoulder"
};

// Where a tag animation has its glove at one moment of the tag, seen from the player.
struct cFitnessTag {
    COORD3 mPositions[3];       // 0x00 with the player turned by -mTurn, 0 and mTurn degrees
    float mTime;                // 0x24 seconds from the animation's start
    float mFraction;            // 0x28 the moment's place in the animation, 0 to 1
    float mTurn;                // 0x2C degrees
    signed char mDirection;     // 0x30 cTagRunner's "TagDirection" and "TagSpread", halved
    unsigned char mSpread;      // 0x31
};

// One way to play an animation of the list.
struct cFitnessEntry {
    unsigned int mNameHash;     // 0x00
    cAnimAsset* mAsset;         // 0x04
    union {
        cFitnessCatch mCatch;   // 0x08
        cFitnessTag mTag;       // 0x08
    };
};

// The chooser's "animlist": the animations, each listed once for every way to play it. A catch is
// tried with the player turned three ways, a tag at three moments.
class cFitnessAnimList : public cParsable {
public:
    // The chooser's "LogicType".
    enum {
        kCatch,
        kTag
    };

    cFitnessAnimList();
    virtual void Parse(const char* text, int size);
    virtual ~cFitnessAnimList();

    int GetAnimationCount() const { return mCount; }
    // The number of turns, and of moments, each animation is listed with.
    int GetTurnCount();
    int GetMomentCount();
    // Entry index's animation and glove, mirrored for a player whose animations are. The first call
    // works all entries out and sorts them by time.
    void GetCatch(int index, cChooseContext* context, cAnimAsset** asset, cFitnessCatch* entry);
    void GetTag(int index, cChooseContext* context, cAnimAsset** asset, cFitnessTag* entry);

    int mLogicType;             // 0x04 kCatch or kTag
    int mCount;                 // 0x08 the animations named
    cFitnessEntry* mEntries;    // 0x0C
    int mPrepared;              // 0x10
    float mReachSquared;        // 0x14 how far from the player the glove gets, with a margin
    float mNearestSquared;      // 0x18 how near to the player the glove gets
};

// Selects animations using the catch or tag fitness settings.
class cFitnessChooser : public cChooser {
public:
    cFitnessChooser();
    virtual ~cFitnessChooser();
    virtual void Register();

    // This chooser has no separate answer for the retry query.
    virtual int UpdateChoice(cChoice*, cChooseContext*) { return 0; }
    // This chooser has no selection for the event query.
    virtual int ChooseForEvent(cChoice*, cChooseContext*, int) { return 0; }

    // Look up the tuning record by its class name.
    virtual const char* GetName() { return sName; }
    // Identifies this tuning record to the chooser registry.
    virtual unsigned int GetTypeId() { return 0x293E00F7; }

    virtual cTunables* Create();

    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // The tuning name shares the original animation unit's data.
    static const char* sName;

    // Set while a caller only asks which animation would be chosen (SetAnimationQuery), and the hash of that
    // animation's name.
    static int sIsAsking;
    static unsigned int sAskedAnimation;

private:
    // Fills choice, by the kind of list. FitTag hands on to FindBestTag.
    void Fit(cChooseContext* context, cChoice* choice);
    void FitCatch(cChooseContext* context, cChoice* choice);
    void FitTag(cChooseContext* context, cChoice* choice);
    void FindBestTag(cChooseContext* context, cChoice* choice);
    // Where the runner's nodes will be, kept from call to call as long as the runner's actions stay
    // the same.
    int FindPrediction(cChooseContext* context, int* index);
    void PredictNodes(cChooseContext* context, float time, int count, int* nodes,
                      COORD3* positions);

    cFitnessAnimList mAnimations;   // 0x04 "animlist"
    bool mCatchInAirOnly;           // 0x20 "CatchInAirOnly"
    bool mCatchAtWall;              // 0x24 "CatchAtWall"
    int mSlowestTimeWarp;           // 0x28 "SlowestTimeWarp", percent
    int mFastestTimeWarp;           // 0x2C "FastestTimeWarp", percent
    float mFitnessTestMultiplier;   // 0x30 "FitnessTestMultiplier"
};

#endif
