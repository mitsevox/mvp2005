// feingamectrlrmenu.h: INGAMECTRLRMENU, where the players change sides during a game. The
// factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEINGAMECTRLRMENU_H
#define FEINGAMECTRLRMENU_H

#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/screens/fecontrollermenu.h"

// Each controller is a picture that its stick moves to the left, to the right or back to the
// middle. Changing sides ends a game that counts, so the player is asked first.
class cFEIngameCtrlrMenu : public cFEControllerMenu {
public:
    cFEIngameCtrlrMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void Update();
    virtual void OnNavBar(int command, int pad);
    virtual bool OnRight(int pad);
    virtual bool OnLeft(int pad);

    virtual void SetClosedSide(int side);
    virtual void Show();
    // The base class calls these two when the player has agreed.
    void EndRankedGame();
    void GoToMenu();

private:
    // The side a controller has, -1 for none.
    static int GetSide(int pad) {
        int side = -1;
        if (pad == GetController(TEAM_HOME))
            side = TEAM_HOME;
        else if (pad == GetController(TEAM_AWAY))
            side = TEAM_AWAY;
        return side;
    }

    // Where a controller and its number are.
    struct Place {
        int mX;
        int mY;
        int mNumberX;
        int mNumberY;
    };

    Place mPlaces[4]; // in the middle
    int mRightX;      // a controller on the right plays for the home team
    int mRightY;
    int mLeftX;
    int mLeftY;
    int mRightNumberX;
    int mRightNumberY;
    int mLeftNumberX;
    int mLeftNumberY;
    int mOldHome; // the controllers that had the sides when the screen came up, -1 for none
    int mOldAway;
    int mPad; // the one that asked to go back
};

#endif
