// feautocomplete.h: AUTOCOMPLETE, one of the menu screens. The factory (0x800BCF98) builds
// cFEAutoComplete for that name.
#ifndef FEAUTOCOMPLETE_H
#define FEAUTOCOMPLETE_H

#include "common/frontend/fepopup.h"

class cSeason;

typedef void (*cFEAutoCompleteCallback)(cFEMenuScreen* screen);

// The popup that lets the game do the jobs of the off-season by itself, such as the draft or the
// signing of free agents. It shows each one for a second.
class cFEAutoComplete : public cFEOverlay {
public:
    cFEAutoComplete(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                    int layer);
    virtual ~cFEAutoComplete() {}

    virtual void Init();
    virtual void Update();

    // Goes on with the season for a screen until it has left this stop (eSeasonStop) behind, and
    // calls back then.
    void Start(int stop, cFEMenuScreen* screen, cFEAutoCompleteCallback finished);

private:
    void Finish();
    int GetStopText();
    void WriteCaption(unsigned short* text);
    void ShowStop();
    void UpdateMeter();

    int mPickCount;  // 0x2DC the picks of the draft so far
    int mMeterWidth; // 0x2E0 when it is full
    int mStartFrame;
    int mEndFrame;
    int mFrames;     // 0x2EC how long a job shows, but nothing reads it
    float mFilled;   // 0x2F0 how much of the meter, from 0 to 1
    int mTargetStop; // 0x2F4 an eSeasonStop
    int mIsReached;  // 0x2F8 the season has come to that stop, or was past it already
    int mIsRunning;
    cSeason* mSeason;       // 0x300
    cFEElement* mMeterBar;  // 0x304
    cFEAutoCompleteCallback mFinished;
    cFEMenuScreen* mScreen; // 0x30C the one to call back for
};

#endif
