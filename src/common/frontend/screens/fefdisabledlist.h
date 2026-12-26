// fefdisabledlist.h: FDISABLEDLIST, one of the menu screens. The factory (0x800BCF98) builds
// cFEFDisabledList for that name.
#ifndef FEFDISABLEDLIST_H
#define FEFDISABLEDLIST_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShape;
class cFEText;

// The franchise's disabled list: the injured players, with a card for the selected one. In
// progress.
class cFEFDisabledList : public cFEMenuScreen {
public:
    cFEFDisabledList(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnTopBarChange(int value, int value2);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    // Where a player can go.
    enum MOVE { MOVE_TO_TEAM, MOVE_TO_15_DAYS, MOVE_TO_60_DAYS, MOVE_NOWHERE };

    static bool MayLeave();
    static void OnMoveAnswer(int choice, cFEMenuScreen* owner);

    void ShowList();
    int FillList();
    int FillRows(int row, const int* players, int count);
    unsigned int GetPlayer(int row);
    void MoveToTeam(unsigned int player);
    void MoveToList(unsigned int player, int list);
    // Fills the card with the selected player and what is known about the injury.
    void ShowSelectedPlayer();
    // Offers the buttons that fit the selected row.
    void UpdateNavBar();
    void DisableRow(int row, int textId);

private:
    int mTeam;
    int mInjuredCount; // How many players are in each part.
    int m15DayCount;
    int m60DayCount;
    int mInjured[25]; // The players of each part of the list.
    int m15DayList[2];
    int m60DayList[2];
    cFEGridGroup* mCell;
    cFEGroup* mPortrait;
    cFEGroup* mPlayerInfo;
    cFEShape* mFace;
    cFEText* mPlayerName;
    cFEText* mPosition;
    cFEText* mAverage;
    cFEText* mRunsBattedIn;
    cFEText* mHomeRuns;
    cFEText* mInjury;
    cFEText* mInjuryTime;
    cFEText* mListTime;
    cFEText* mListTimeLeft;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    int mMoves[4];     // What each line of the question does, MOVE.
    char mPad204[0x4]; // Not read yet.
};

#endif
