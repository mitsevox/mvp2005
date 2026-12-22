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
    virtual void Unk230(int value, int value2);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    bool Unk8045D5A8();

    void Unk8045C79C();
    // Fills the card with the selected player and what is known about the injury.
    void ShowSelectedPlayer();
    // Offers the buttons that fit the selected row.
    void UpdateNavBar();
    void DisableRow(int row, int textId);

private:
    int mTeam;
    int mUnk138;
    int mUnk13C;
    int mUnk140;
    char mPad144[0x74]; // Not read yet.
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
    char mPad1F4[0x14]; // Not read yet.
};

#endif
