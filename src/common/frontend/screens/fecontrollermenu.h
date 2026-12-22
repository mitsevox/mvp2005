// fecontrollermenu.h: What the screens that share out the controllers are built on
// (INGAMECTRLRMENU). It has no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FECONTROLLERMENU_H
#define FECONTROLLERMENU_H

#include "common/frontend/fescreen.h"

class cFENavBar;
class cFEPopup;

// 1 while the controllers are shared out, when their sticks move them and not the players.
extern int lbl_8061EE14;
// Says whether the controllers are being shared out.
inline void SetSharing(int sharing) {
    lbl_8061EE14 = sharing;
}

// Shows who plays whom, and lets every controller take a side. A side can be closed to them.
class cFEControllerMenu : public cFEMenuScreen {
public:
    cFEControllerMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);
    virtual ~cFEControllerMenu() {}

    virtual void OnEnter();
    virtual void OnExit();

    // The side that no controller may take.
    virtual void SetClosedSide(int side);
    // Fills the screen: the clubs, or the two players of a minigame.
    virtual void Show();
    // Leaves no way out that keeps the old sides.
    void HideBackButton();

protected:
    // The player wants to go back to the pause menu, or to the game: asks first, because what was
    // changed is lost.
    static void OnLeaveToGame(int choice, cFEMenuScreen* owner);
    static void OnLeaveToMenu(int choice, cFEMenuScreen* owner);
    void Ask(int toGame);
    void GoToStart();
    // Whether a controller may take a side.
    bool IsSideOpen(int side);
    void ShowButtons(int canAccept);

    int mNeedsPlayer; // at least one controller has to play
    int mHidesBackButton;
    cFEPopup* mPopup;
    int mClosedSide; // 2 when both are open
    cFENavBar* mNavBar;
};

#endif
