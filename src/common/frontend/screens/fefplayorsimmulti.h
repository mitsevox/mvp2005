// fefplayorsimmulti.h: FPLAYORSIMMULTI, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayOrSimMulti for that name.
#ifndef FEFPLAYORSIMMULTI_H
#define FEFPLAYORSIMMULTI_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFENotifiedSimProg;
class cFEPopup;

// One game of the day.
struct cGameChoice {
    int mUnk0;
    int mUnk4;
    int mState; // 1 once it can be played, 2 when it is over, -1 when nothing is left to do
};

// The games of the day when a franchise has several users: each game gets its own choice between
// playing and simulating. In progress.
class cFEFPlayOrSimMulti : public cFEMenuScreen {
public:
    cFEFPlayOrSimMulti(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void Unk238();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void ShowNoGame(int row);
    void SetUnk1AC(int value);

    void Unk8047B15C();
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    static void OnPopupClosed(cFEFPlayOrSimMulti* screen, int unused);
    void UpdateNavBar();
    bool AreAllGamesDone();
    int FindGameToPlay();
    static void OnSimulationDone(int finished, int unused);
    void Unk8047A46C();
    void ClearGames();
    void ShowGames();
    void Unk8047ABBC(cFEGroup* cell, int value, int value2);
    void ShowTeam(cFEGroup* group, int team, int game, int side);

private:
    int mGameCount;
    int mUnk138;
    int mUnk13C;
    char mPad140[0x4]; // Not read yet.
    int mUnk144;
    int mUnk148;
    cGameChoice mGames[8];
    int mUnk1AC;
    int mUnk1B0;
    int mUnk1B4;
    int mUnk1B8;
    int mUnk1BC;
    cFEGridGroup* mGameGrid;
    cFENotifiedSimProg* mSimProg;
    cFENavBar* mNavBar;
    cFEPopup* mPopup;
    int mUnk1D0;
};

#endif
