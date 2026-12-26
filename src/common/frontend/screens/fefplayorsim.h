// fefplayorsim.h: FPLAYORSIM, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayOrSim for that name.
#ifndef FEFPLAYORSIM_H
#define FEFPLAYORSIM_H

#include "common/frontend/fescreen.h"

class cFEGroup;
class cInGameTeam;

// The choice between playing the user's next game and simulating it.
class cFEFPlayOrSim : public cFEMenuScreen {
public:
    cFEFPlayOrSim(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnAutoAdvance(int pad);
    virtual bool OnClick(cFEElement* element);

    void ReadMeterWidth();
    void ShowTeams();
    void ShowAwayTeam();
    void ShowHomeTeam();
    // Shows a team on its side of the screen, "AWAY" or "HOME".
    void ShowTeam(cInGameTeam* team, const char* side);
    void ShowRatings(cInGameTeam* team, cFEGroup* group);

private:
    int mMeterWidth;
    int mGame;          // its place in the season's schedule
    unsigned int mTeam; // the user's club, or the all-star team of its league
    int mLevel;
    int mController;    // that chose, or -1
    char mPad148[0x8]; // Not read yet.
};

#endif
