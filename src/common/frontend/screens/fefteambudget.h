// fefteambudget.h: FTEAMBUDGET, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTeamBudget for that name.
#ifndef FEFTEAMBUDGET_H
#define FEFTEAMBUDGET_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFESpinGroup;
class cFETbPlayerInfo;
class cFEText;
class cFETextList;

// The budget of a franchise team: what each player costs, the payroll and the money in the bank.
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
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    // Which players the screen lists.
    enum LIST {
        LIST_EXPIRED, // those who have to be signed again
        LIST_ROOKIES, // the drafted ones who have not been signed yet
        LIST_ALL
    };

    void UpdateNavBar();
    void ClearPlayers();
    void ShowPlayers();
    void ShowMoney();
    void ShowPlayer();

private:
    // The most players of one level, and of the four that a club has.
    enum { MAX_LEVEL_PLAYERS = 29, MAX_PLAYERS = 4 * MAX_LEVEL_PLAYERS };

    char mPad134[0x4]; // Not read yet.
    cFEGridGroup* mCell;
    cFEText* mBudget;
    cFEText* mPayroll;
    cFEText* mBank;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    cFETbPlayerInfo* mTbPlayerInfo;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    int mSortColumn;
    bool mSortDescending;
    int mPlayers[MAX_PLAYERS]; // The players of the list. Only the first level's worth is cleared.
    int mList;                 // LIST
    int mHasExpired;           // Whether one of the listed players has no contract left.
};

#endif
