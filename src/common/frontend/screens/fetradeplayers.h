// fetradeplayers.h: TRADEPLAYERS, one of the menu screens. The factory (0x800BCF98) builds
// cFETradePlayers for that name.
#ifndef FETRADEPLAYERS_H
#define FETRADEPLAYERS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFEText;
class cFETextList;

// One side of a trade: a team with its roster, what it offers and its money. In progress.
struct cTradeSide {
    char mPad0[0x8c]; // The lists of players, not read yet.
    cFEGroup* mRosterGroup;
    cFEGroup* mOfferGroup;
    cFEGridGroup* mRosterGrid; // 0x94
    cFEGridGroup* mOfferGrid;
    cFEText* mUnk9C;
    cFESpinGroup* mTeamSpin; // 0xA0
    cFEShapeList* mTeamLogo;
    cFETextList* mTeamName;
    cFESpinGroup* mLeagueSpin; // 0xAC
    cFETextList* mLeagueList;
    cFEText* mBank;
};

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

    void Unk805140D8();
    void SetMode(int mode);
    void ShowBothTeams();
    void Unk80514DB0(cTradeSide* side);
    static void OnPlayerInfoClosed(int unused1, int unused2);
    void Unk8051667C();
    static void OnRefusalClosed(int choice, cFEMenuScreen* owner);
    static void OnTradeAnswer(int choice, cFETradePlayers* screen);
    static void Unk805169BC(int choice, cFEMenuScreen* owner);
    bool Unk80516A3C();
    bool Unk80516A84();
    bool HasPicks();
    // The questions of the screen have to be answered.
    static bool MayNotLeave() { return false; }

private:
    cTradeSide mUser;
    cTradeSide mOpp;
    int mUnk2A4;
    cTradeSide* mSide; // The side in use.
    int mUnk2AC;
    char mPad2B0[0x4]; // Not read yet.
    int mUnk2B4;
    char mPad2B8[0x8]; // Not read yet.
    int mUnk2C0;
    char mPad2C4[0x4]; // Not read yet.
};

#endif
