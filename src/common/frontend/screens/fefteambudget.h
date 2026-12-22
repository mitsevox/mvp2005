// fefteambudget.h: FTEAMBUDGET, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTeamBudget for that name.
#ifndef FEFTEAMBUDGET_H
#define FEFTEAMBUDGET_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFEText;
class cFETextList;

// The budget of a franchise team: what each player costs, the payroll and the money in the bank. In
// progress.
class cFEFTeamBudget : public cFEMenuScreen {
public:
    cFEFTeamBudget(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void UpdateNavBar();
    void ClearPlayers();
    void Unk8049DE70();

private:
    char mPad134[0x4]; // Not read yet.
    cFEGridGroup* mCell;
    cFEText* mBudget;
    cFEText* mPayroll;
    cFEText* mBank;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    char mPad150[0x4]; // Not read yet.
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    char mPad15C[0x8]; // Not read yet.
    int mUnk164[29];
    char mPad1D8[0x15C]; // Not read yet.
    int mUnk334;
    char mPad338[0x4]; // Not read yet.
};

#endif
