// fescreenanim.h: the animations of a menu screen, such as "ENTER". The names are ours
// (evidence.tsv).
#ifndef FESCREENANIM_H
#define FESCREENANIM_H

#include <string.h>

// One step of an animation: the screen goes from one of its arrangements to another within a time.
class cFEAnimKey {
public:
    cFEAnimKey(int smooth, int from, int to, float startTime, float endTime)
    {
        mSmooth = smooth;
        mFrom = from;
        mTo = to;
        mStartTime = startTime;
        mEndTime = endTime;
        mDone = 0;
        mNext = 0;
    }

    bool IsActive(float time) const;
    float GetEndTime() const { return mEndTime; }

    int mSmooth; // eases in and out
    int mFrom;
    int mTo;
    float mStartTime;
    float mEndTime;
    int mDone;
    cFEAnimKey* mNext;
};

class cFEScreenAnim {
public:
    cFEScreenAnim(const char* name, bool loops)
    {
        mPlaying = 0;
        mLoops = loops;
        mStartTime = -1.0f;
        mLength = -1.0f;
        mFirstKey = 0;
        mNext = 0;
        mKey = 0;
        strcpy(mName, name);
    }
    virtual ~cFEScreenAnim();

    void Start();
    void AddKey(cFEAnimKey* key);
    // Goes to the next step that is under way at a time. False when there is none; the animation is
    // over once its time is up.
    bool NextKey(float time);
    // What the step does at that time: the two arrangements, and how far it is from one to the other.
    void GetKey(float time, int* from, int* to, float* amount);
    // Goes to the end at once.
    void Finish();

    int mPlaying;
    char mName[16];
    int mLoops;
    float mStartTime;
    float mLength;
    cFEAnimKey* mFirstKey;
    cFEScreenAnim* mNext;
    cFEAnimKey* mKey;
    int mUnk2C;
};

#endif
