// festart.h: START, one of the menu screens. The factory (0x800BCF98) builds cFEStart for that name.
#ifndef FESTART_H
#define FESTART_H

#include "common/frontend/fedemo.h"
#include "common/frontend/screens/fesavebase.h"

// The screen that waits for the start button. Behind it the menus finish loading, and the options
// that were saved are loaded from the memory card before it goes on. When nobody presses anything
// a demonstration starts.
class cFEStart : public cFESaveBase {
public:
    cFEStart(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);
    virtual ~cFEStart();

    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnButton4(int pad);
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);

private:
    // How far the start of the game has come.
    enum {
        STATE_LEGAL,        // the legal text stays up for a while
        STATE_LEGAL_GONE,   // and has been taken away
        STATE_MENUS_LOADED, // a pause before the button works
        STATE_WAITING,      // for the start button
        STATE_CARD,         // looks for a memory card
        STATE_LOADING,      // the options from the card
        STATE_LOADED,
        STATE_LEAVING,
        STATE_LEFT,
        STATE_LEFT_TOO
    };

    enum { MAX_QUESTION = 512 };

    void UpdateState();
    void UpdateCard();
    void EnterState(int state);
    void StartLoading();

    int mState;                    // 0x1D8
    cFEDemo mDemo;                 // 0x1DC
    int mUnk1F0;                   // 0x1F0 only ever set to 0
    int mIsStopped;                // 0x1F4 nothing moves on; nothing sets it
    int mStateStart;               // 0x1F8 the timer when the state began
    int mHasAsked;                 // 0x1FC a question of the card's driver is up
    unsigned short mQuestion[MAX_QUESTION]; // 0x200 its text
};

#endif
