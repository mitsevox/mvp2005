// fepausemenu.h: PAUSEMENU, the pause menu of a game of baseball.
#ifndef FEPAUSEMENU_H
#define FEPAUSEMENU_H

#include "common/frontend/fescreen.h"

class cFENavBar;
class cFEPopup;

// What the user can do while the game waits: go back to it, watch the last play again, change
// the sides, the lineup or the options, start over or leave.
class cFEPauseMenu : public cFEMenuScreen {
public:
    cFEPauseMenu(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);

    // The side of the controller that paused the game.
    static int GetPausedSide();

private:
    static void FindController();
    void AskToQuit();
    static bool CanQuit();
    void Ask(int text, int kind);
    static void OnAnswer(int answer, cFEMenuScreen* owner);
    static void OnMessageRead(int answer, cFEMenuScreen* owner);
    static void OnCannotQuitRead(int answer, cFEMenuScreen* owner);
    void OnDeclined();
    bool Leave();
    bool IsPadAllowed(int pad);

    enum {
        CHOICE_REPLAY = 0,
        CHOICE_QUICK_REPLAY = 1,
        CHOICE_MANAGER = 2,
        CHOICE_UNK3 = 3,
        CHOICE_UNK4 = 4,
        CHOICE_CONTROLLERS = 5,
        CHOICE_RESTART = 6,
        CHOICE_QUIT = 7
    };

    const char* GetRowName();
    // The back button does nothing on a question.
    static bool IgnoreBack() { return false; }

    // What the box asks or tells. No code puts up the plain message.
    enum { BOX_QUESTION = 0, BOX_MESSAGE = 1, BOX_CANNOT_QUIT = 2 };

    cFENavBar* mNavBar;
    cFEPopup* mPopup;
    int mUnk13C; // not read by the code matched so far
    cFEGridGroup* mMenu;
    bool mIsFranchise;
    bool mCanRestart;
};

#endif
