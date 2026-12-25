// screeneffects.h: the objects that draw over the whole screen, whatever the scenes show. Names are
// ours (evidence.tsv).
#ifndef SCREENEFFECTS_H
#define SCREENEFFECTS_H

#include "common/animation/animactor.h"
#include "gc/exception/floatcolor.h"

// The kinds of transition. The names between the first and the last are EA's, from the list that the
// script editor shows.
enum eTransition {
    ttNone,
    ttCrossFade,
    ttFadeToWhite,
    ttFadeToBlack,
    ttFadeFromWhite,
    ttFadeFromBlack,
    ttFadeToWhiteThenFadeBack,
    ttFadeToBlackThenFadeBack,
    ttCount
};

// A fade from one picture to the next: the last picture fades out over the new one, or white or
// black covers the change. In progress.
class cPresentationTransition : public cAnimClient {
public:
    cPresentationTransition();
    virtual ~cPresentationTransition();
    virtual void ClientSlot5();
    virtual void Update();

    static cPresentationTransition* Get();

    // Shows no transition.
    void Stop();
    // Starts a transition that lasts this many frames. One that is running goes on unless it is to
    // be replaced.
    void Start(int kind, int length, int replace);
    // Whether the transition is still covering the old picture.
    bool IsFadingOut();
    // Whether there is one.
    bool IsRunning() const { return mKind != 0; }

private:
    void GetCorners(COORD2* corners);
    void GetPictureTextureCorners(COORD2* corners);
    void GetTextureCorners(COORD2* corners);
    cFloatColor GetWhite(float alpha);
    cFloatColor GetBlack(float alpha);

    int mStartTick; // 0x24
    int mLength;    // 0x28 in frames
    eTransition mKind; // 0x2C which transition is running
    char mPad30[0x60]; // 0x30 layout unknown
};

extern cPresentationTransition* gPresentationTransition;

// Asks the render manager for a copy of the finished picture, for the cross fade. The render
// manager never makes one in this build.
class cPictureCopier : public cAnimClient {
public:
    cPictureCopier();
    virtual ~cPictureCopier();
    virtual void ClientSlot5();
    virtual void Update();

    static cPictureCopier* Get();

    // Asks for a copy of the next picture.
    void Request();

private:
    int mRequested; // 0x24
};

extern cPictureCopier* gPictureCopier;

#endif
