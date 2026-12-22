// screeneffects.h: the objects that draw over the whole screen, whatever the scenes show. Names are
// ours (evidence.tsv).
#ifndef SCREENEFFECTS_H
#define SCREENEFFECTS_H

#include "common/animation/animactor.h"

// A wipe or a fade from one picture to the next. In progress.
class cPresentationTransition : public cAnimClient {
public:
    cPresentationTransition();
    virtual ~cPresentationTransition();
    virtual void ClientSlot5();
    virtual void Update();

    // Shows no transition.
    void Stop();

private:
    int mStartTick; // 0x24
    int mLength;    // 0x28 in frames
    int mKind;      // 0x2C which transition is running, 0 for none
    char mPad30[0x60];
};

extern cPresentationTransition* lbl_8062013C;

extern "C" cPresentationTransition* fn_8031C6A8();

// In progress: what it draws is unknown.
class Unk8031CD88 : public cAnimClient {
public:
    Unk8031CD88();
    virtual ~Unk8031CD88();
    virtual void ClientSlot5();
    virtual void Update();

private:
    int mUnk24; // 0x24
};

extern Unk8031CD88* lbl_80620140;

#endif
