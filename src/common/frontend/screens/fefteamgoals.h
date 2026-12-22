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
    void Unk8049E830(int value);
    void ShowNextButton(const unsigned short* text);
    void ShowForChoice();
    void Unk8049F2E4();
    void ShowForNewSeason();
    void ShowForMonth();
    void ShowForNewJob();
    void Unk8049FC58(int value);
    int FindTeamAtLevel(int level, int organization);
    void StartChoice(int unused1, int unused2);
    static void OnRefuseAnswer(int choice, cFEMenuScreen* owner);
    static void OnWaitOver(int unused1, int unused2);

private:
    int mUnk134;
    int mUnk138;
    int mUnk13C;
    int mUnk140;
    int mUnk144;
    int mUnk148;
    bool mCanChangeTeam;
    int mUnk150;
    int mUnk154;
    int mUnk158;
    int mUnk15C;
    int mUnk160;
    int mUnk164;
    char mPad168[0x4]; // Not read yet.
    int mUnk16C;
    int mUnk170;
    int mUnk174;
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
