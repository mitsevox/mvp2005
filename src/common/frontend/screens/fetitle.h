// fetitle.h: TITLE, one of the menu screens. The factory (0x800BCF98) builds cFETitle for that name.
#ifndef FETITLE_H
#define FETITLE_H

#include "common/frontend/screens/fesavebase.h"

// What comes up when the console is switched on: the question about the progressive scan mode, the
// films of the publisher and of the game, and the legal text.
class cFETitle : public cFESaveBase {
public:
    cFETitle(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);
    virtual ~cFETitle();

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnButton4(int pad);
    virtual bool Unk248(cFEElement* element);

    static int sLegalStart; // the timer when the legal text came up

private:
    // What is on the screen, one after the other.
    enum {
        STEP_NONE,
        STEP_ASK_MODE,    // whether to use progressive scan
        STEP_CHANGE_MODE, // the screen stays black while the television follows
        STEP_READY,
        STEP_SHOW_MODE, // says which mode is on
        STEP_PUBLISHER_FILM,
        STEP_PLAYER_FILM, // one of the films with a player, at random
        STEP_GAME_FILM,
        STEP_LEGAL
    };

    void NextStep();

    static void OnModeAnswer(int choice, cFEMenuScreen* owner);
    static void OnModeShown(int choice, cFEMenuScreen* owner);
    static void OnFilmOver();
    // The two messages have to be answered.
    static bool MayNotLeave() { return false; }

    int mStep;            // 0x1D8
    int mLegalFrame;      // 0x1DC the frame when the legal text came up
    int mIsFilmOver;      // 0x1E0
    int mSkipsFilms;      // 0x1E4 only the legal text is shown; nothing sets it
    int mAskEndFrame;     // 0x1E8 when the question answers itself
    int mChangeEndFrame;  // 0x1EC when the picture comes back
    int mShowEndFrame;    // 0x1F0 when the message closes itself
    char mPad1F4[8];      // nothing reads it
    int mWasAsked;        // 0x1FC the user has picked the mode
    int mHasChangedMode;  // 0x200
};

#endif
