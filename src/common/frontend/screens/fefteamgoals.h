// fefteamgoals.h: FTEAMGOALS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTeamGoals for that name.
#ifndef FEFTEAMGOALS_H
#define FEFTEAMGOALS_H

#include "common/frontend/fescreen.h"

class cFEShapeList;

// The goals that a franchise sets for its team and the farm teams under it: rivals, budget, a bar
// for the season and one for the month. In progress.
class cFEFTeamGoals : public cFEMenuScreen {
public:
    cFEFTeamGoals(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk230(int value, int value2);
    virtual bool Unk248(int value);
    virtual void GetNextScreen(char* name);

    void HideLeftBar();
    void SelectTeamShapes(int team);
    void HideBars();
    static void OnGoalsAccepted(int choice, cFEMenuScreen* screen);

    // Shows the goals of the chosen team.
    void ShowTeam();

private:
    char mPad134[0x8]; // Not read yet.
    int mUnk13C;
    char mPad140[0x8]; // Not read yet.
    int mUnk148;
    bool mCanChangeTeam;
    char mPad150[0x1c]; // Not read yet.
    int mUnk16C;
    char mPad170[0x8]; // Not read yet.
    int mTeam;
    int mUnk17C;
    cFEGroup* mLeftBarMlb;
    char mPad184[0x8]; // Not read yet.
    cFEGroup* mLeftBarMlbGroup;
    char mPad190[0x24]; // Not read yet.
    cFEGroup* mLeftBarAaa;
    char mPad1B8[0x24]; // Not read yet.
    cFEGroup* mLeftBarAa;
    char mPad1E0[0x24]; // Not read yet.
    cFEGroup* mLeftBarA;
    char mPad208[0x1c]; // Not read yet.
    cFEShapeList* mTeamShapes1;
    cFEShapeList* mTeamShapes2;
    cFEShapeList* mTeamShapes3;
    char mPad230[0x1180]; // Not read yet.
};

#endif
