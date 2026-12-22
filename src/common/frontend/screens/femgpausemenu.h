// femgpausemenu.h: MGPAUSEMENU, the pause menu of the minigames.
#ifndef FEMGPAUSEMENU_H
#define FEMGPAUSEMENU_H

#include "common/frontend/fescreen.h"

class cFENavBar;
class cFEPopup;

// The pause menu of the minigames. Once the game is over it is the menu for another game or the
// way out.
class cFEMGPauseMenu : public cFEMenuScreen {
public:
    cFEMGPauseMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEMGPauseMenu() {}

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void SetEnabled(bool enabled);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);

private:
    int GetChoice();
    bool IsPadAllowed(int pad);
    void Leave();
    void Ask(int question);
    static void OnAnswer(int answer, cFEMenuScreen* owner);

    // What the menu offers. The menu at the end of the game has only the last two.
    enum { CHOICE_OPTIONS, CHOICE_CONTROLLER, CHOICE_REMATCH, CHOICE_QUIT };

    cFEPopup* mPopup;
    cFENavBar* mNavBar;
    cFEGridGroup* mMenu;
    bool mIsOver;
    int mAwayController;
    int mHomeController;
};

#endif
