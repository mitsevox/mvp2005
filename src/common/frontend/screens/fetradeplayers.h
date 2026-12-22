// fetradeplayers.h: TRADEPLAYERS, one of the menu screens. The factory (0x800BCF98) builds
// cFETradePlayers for that name.
#ifndef FETRADEPLAYERS_H
#define FETRADEPLAYERS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFEText;
class cFETextList;

// A trade between the user's team and another one: the two rosters, the two offers and the money.
// In progress.
class cFETradePlayers : public cFEMenuScreen {
public:
    cFETradePlayers(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFETradePlayers() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
    virtual bool OnButton3(int pad);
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
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    char mPad134[0x8c]; // Not read yet.
    cFEGroup* mUserRosterGroup;
    cFEGroup* mUserOfferGroup;
    cFEGridGroup* mUserRosterGrid;
    cFEGridGroup* mUserOfferGrid;
    cFEText* mE1;
    cFESpinGroup* mUserTeamSpin;
    cFEShapeList* mUserTeamLogo;
    cFETextList* mUserTeamName;
    cFESpinGroup* mUserLeagueSpin;
    cFETextList* mUserLeagueList;
    cFEText* mUserBank;
    char mPad1EC[0x8c]; // Not read yet.
    cFEGroup* mOppRosterGroup;
    cFEGroup* mOppOfferGroup;
    cFEGridGroup* mOppRosterGrid;
    cFEGridGroup* mOppOfferGrid;
    cFEText* mE9999;
    cFESpinGroup* mOppTeamSpin;
    cFEShapeList* mOppTeamLogo;
    cFETextList* mOppTeamName;
    cFESpinGroup* mOppLeagueSpin;
    cFETextList* mOppLeagueList;
    cFEText* mOppBank;
    char mPad2A4[0x4]; // Not read yet.
    int mUnk2A8;
    int mUnk2AC;
    char mPad2B0[0x4]; // Not read yet.
    int mUnk2B4;
    char mPad2B8[0x10]; // Not read yet.
};

#endif
