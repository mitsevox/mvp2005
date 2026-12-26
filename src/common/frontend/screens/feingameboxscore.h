// feingameboxscore.h: INGAMEBOXSCORE, the box score of the game that is played. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEINGAMEBOXSCORE_H
#define FEINGAMEBOXSCORE_H

#include "common/frontend/fescreen.h"

class cFENavBar;

// Shows the score by innings and what every player of both clubs has done. It is opened from the
// pause menu or once the game is over, when any controller may use it.
class cFEIngameBoxScore : public cFEMenuScreen {
public:
    cFEIngameBoxScore(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnButton4(int pad);
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual void GetNextScreen(char* name);
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);

private:
    cFENavBar* mNavBar;
    int mGameOver;
    int mRow; // the first row and column that were seen when the pointer took hold of the table
    int mColumn;
};

#endif
