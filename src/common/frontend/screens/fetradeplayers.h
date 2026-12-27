// fetradeplayers.h: TRADEPLAYERS, one of the menu screens. The factory (0x800BCF98) builds
// cFETradePlayers for that name.
#ifndef FETRADEPLAYERS_H
#define FETRADEPLAYERS_H

#include "common/frontend/fescreen.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
struct DatabaseLinkRow;

// One side of a trade: a team with its players, whom it offers and its money.
struct cTradeSide {
    enum { MAX_PLAYERS = 29, MAX_PICKS = 3 };

    // Shows another team on this side.
    void SelectTeam(unsigned int team) {
        mTeamLogo->SelectTeam(team, false);
        mTeamName->SelectTeam(team, false);
    }

    unsigned int GetTeam() { return mTeamName->GetTeam(); }

    int mUnk0; // 0 for the user's side and 1 for the other; nothing reads it
    unsigned int mPlayers[MAX_PLAYERS]; // 0x04 the players of the team, row by row
    unsigned int mPicks[MAX_PICKS];     // 0x78 the players who are offered
    int mPlayerCount;                   // 0x84
    int mPickCount;                     // 0x88
    cFEGroup* mRosterGroup;             // 0x8C
    cFEGroup* mOfferGroup;              // 0x90
    cFEGridGroup* mRosterGrid;          // 0x94
    cFEGridGroup* mOfferGrid;           // 0x98
    cFEText* mTotalSalary;              // 0x9C what the offered players earn together
    cFESpinGroup* mTeamSpin;            // 0xA0
    cFEShapeList* mTeamLogo;            // 0xA4
    cFETextList* mTeamName;             // 0xA8
    cFESpinGroup* mLeagueSpin;          // 0xAC
    cFETextList* mLeagueList;           // 0xB0
    cFEText* mBank;                     // 0xB4 what the club has left to spend
};

// A trade between the user's team and another one: the two rosters, the two offers and the money.
class cFETradePlayers : public cFEMenuScreen {
public:
    // The lists the user can be in, from left to right.
    enum eSide { SIDE_OPPONENT, SIDE_USER };
    enum { MAX_PICKS = cTradeSide::MAX_PICKS };

    cFETradePlayers(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    // The parts of the screen belong to the layout: nothing to free.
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
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);
    virtual void GetNextScreen(char* name);

    void ClearPicks(cTradeSide* side);
    void UpdateControls();
    void SelectSide(int side);
    void ShowBothTeams();
    void ListPlayers(cTradeSide* side);
    void ShowPlayers(cTradeSide* side);
    void ShowPicks(cTradeSide* side);
    void AddLeagues(cTradeSide* side);
    void ApplyLeague(cTradeSide* side);
    void ShowSide(cTradeSide* side);
    bool IsPicked(cTradeSide* side, unsigned int player);
    void TogglePick(cTradeSide* side, unsigned int player);
    void PickPlayer(unsigned int player);
    unsigned int GetSelectedPlayer();
    static void OnPlayerInfoClosed();
    static void OnRefusalClosed(int choice, cFEMenuScreen* owner);
    static void OnTradeAnswer(int choice, cFEMenuScreen* owner);
    bool HasSamePicks(const DatabaseLinkRow* trade, int section, cTradeSide* side);
    void MakeOffer();
    static void OnTradeDone(int choice, cFEMenuScreen* owner);
    void MarkPicks(cTradeSide* side);
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    bool HasInfoOfOpponent();
    bool HasInfoOfUser();
    bool HasPlayerInfo();
    bool HasInfoOfSide();
    int FindRow(cTradeSide* side, int pick);
    static void WriteTrade(cTradeSide* first, cTradeSide* second, DatabaseLinkRow* trade);
    static void ReadTrade(const DatabaseLinkRow* trade, cTradeSide* first, cTradeSide* second);
    void SortTrade(DatabaseLinkRow* trade);
    void UpdateNavBar();
    void SayRowDisabled();
    // The questions of the screen have to be answered.
    static bool MayNotLeave() { return false; }
    // The message has only one answer: nothing is left to do.
    static void OnMessageClosed(int choice, cFEMenuScreen* owner) {}

private:
    cTradeSide mUser;                 // 0x134
    cTradeSide mOpp;                  // 0x1EC
    bool mIsCpuOffer;                 // 0x2A4 another club made the offer
    cTradeSide* mSide;                // 0x2A8 the side in use
    int mSelectedSide;                // 0x2AC the same as an eSide
    bool mUsesBudget;                 // 0x2B0 a franchise whose clubs have a budget
    bool mShowsMoney;                 // 0x2B4 and a dynasty: each side shows what it has left
    cFENavBar* mNavBar;               // 0x2B8
    cFEPlayerInfoBar* mPlayerInfoBar; // 0x2BC
    int mLeaves;                      // 0x2C0 the user agreed to leave
    bool mCanTurnUser;                // 0x2C4 the user's side may show any team
};

#endif
