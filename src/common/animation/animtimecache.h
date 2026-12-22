// animtimecache.h: cAnimationTimeCache, a few kept answers to "how long until this happens
// in that animation". The names are ours (evidence.tsv).
#ifndef ANIMTIMECACHE_H
#define ANIMTIMECACHE_H

#include "realcore/realmath.h"

class cPlayer;

// Works out when an event of an animation comes, and where the player is by then, when the
// animation starts from another one. Up to three answers are kept, because the goals ask
// again every frame while they weigh up the same few animations.
class cAnimationTimeCache {
public:
    void Init(cPlayer* player);

    // The numbers a chooser would read, so that an answer is only used again for the same ones.
    void ClearParameters();
    void AddParameter(float value, float high, float low);
    void AddParameter(int value);

    // What the questions that follow are about.
    void SetAnimation(unsigned int from, unsigned int animation, unsigned int event,
                      unsigned int through);

    // Seconds from the start of the animation to the event. event replaces the one asked for unless
    // it is 0.
    float GetTime(unsigned int event);
    COORD3 GetPosition(unsigned int event);

private:
    enum {
        kParameterCount = 12,
        kAnswerCount = 3
    };

    struct Parameters {
        unsigned char mValues[kParameterCount];
    };

    struct Answer {
        unsigned int mFrom;         // 0x00
        unsigned int mThrough;      // 0x04
        unsigned int mAnimation;    // 0x08
        unsigned int mEvent;        // 0x0C
        Parameters mParameters;     // 0x10
        unsigned int mTime : 16;    // 0x1C in 65536ths of 5 seconds
        signed int mX : 16;         // 0x1E a position, in 32768ths of 360 inches
        signed int mY : 16;         // 0x20
        signed int mZ : 16;         // 0x22
        unsigned int mHasTime : 1;  // 0x24
        unsigned int mHasPosition : 1;
        unsigned int : 30;
    };

    int Find(int* parametersChanged);
    void Fill(int* index, int wantPosition, int options);

    cPlayer* mPlayer;           // 0x00
    unsigned int mFrom;         // 0x04 the animation the player is in first, 0 for their own
    unsigned int mThrough;      // 0x08 one that plays in between, or 0
    unsigned int mAnimation;    // 0x0C
    unsigned int mEvent;        // 0x10 the event's type
    Parameters mParameters;     // 0x14
    Answer mAnswers[kAnswerCount]; // 0x20
    int mAnswerCount;           // 0x98
    int mNextAnswer;            // 0x9C where the next answer goes
    int mParameterCount;        // 0xA0
    int mCurrent;               // 0xA4 the answer to the present question, or -1
};

#endif
