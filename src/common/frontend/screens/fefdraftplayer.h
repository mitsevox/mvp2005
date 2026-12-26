// fefdraftplayer.h: FDRAFTPLAYER, one of the menu screens. The factory (0x800BCF98) builds
// cFEFDraftPlayer for that name.
#ifndef FEFDRAFTPLAYER_H
#define FEFDRAFTPLAYER_H

#include "common/database/picklist.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFEPopup;
class cFEShapeList;
class cFEText;
class cFETextList;

// The draft of a franchise: the players nobody has taken yet, the players of a team and what is
// known about the selected one.
class cFEFDraftPlayer : public cFEMenuScreen {
public:
    cFEFDraftPlayer(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnBack(int pad);
    virtual bool OnButton4(int pad);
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
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void OnTopBarChange(int value, int value2);
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);
    virtual void GetNextScreen(char* name);

    // What the screen is used for.
    enum eMode {
        MODE_ROOKIE_DRAFT,  // the user's turn in the yearly draft
        MODE_FANTASY_DRAFT, // the draft of the whole league
        MODE_SEASON,        // signing and releasing players in a franchise
        MODE_FREE_AGENTS,   // the same in the off-season's days for free agents
        MODE_NO_FRANCHISE   // changing the roster of any team outside a franchise
    };
    // The commands of the navigation bar.
    enum eCommand {
        COMMAND_ADVANCE,
        COMMAND_LEAVE,
        COMMAND_DRAFT,
        COMMAND_SIGN,
        COMMAND_OFFER_CONTRACT,
        COMMAND_RELEASE,
        COMMAND_OPTION2,
        COMMAND_FINISH,
        COMMAND_SHOW_INFO
    };

    void ReleaseSelected();
    int GetPosition();
    void ShowUnsignedPlayers();
    void ShowTeamPlayers();
    void HideTeamRatings();
    void ShowSelectedPlayer();
    void UpdateNavBar();
    void ShowRequirements();
    int GetUnsignedPlayer(int row);
    void DraftPlayer(int player);
    int IsActivePlayerShown();
    bool IsPlayerInfoShown();
    void SetActiveGrid(cFEElement* element);
    bool IsSigning();
    // Whether the season is at the user's pick in the draft or at the days for free agents.
    bool IsInOffseason() const { return mMode == MODE_ROOKIE_DRAFT || mMode == MODE_FREE_AGENTS; }
    void SetLeague(int league);
    void SelectTeam(unsigned int team);
    void TogglePlayerInfo();

    void GoToPlayer();
    void GoToContract();
    void GoToOption2();
    void AskLeave();
    void AskDraft();
    void AskSign();
    void AskRelease();
    void AskFinish();
    static void OnReleaseAnswer(int choice, cFEMenuScreen* owner);
    static void OnSignAnswer(int choice, cFEMenuScreen* owner);
    static void OnFinishAnswer(int choice, cFEMenuScreen* owner);
    static void OnDraftAnswer(int choice, cFEMenuScreen* owner);
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    static void OnInfoChanged();
    // The message has been read.
    static void IgnoreAnswer(int choice, cFEMenuScreen* owner) {}
    // The questions of the screen have to be answered.
    static bool MayNotLeave() { return false; }

private:
    int mMode;        // an eMode
    int mIsDraftOver;
    int mIsFinishing; // the computer finishes the draft
    int mTeam;
    cFEGridGroup* mUnsignedGrid;
    cFEGridGroup* mTeamGrid;
    cFEGridGroup* mActiveGrid;
    cFESpinGroup* mPositionSpin;
    cFETextList* mPositionList;
    cFESpinGroup* mTeamSpin;
    cFEPopup* mPopup;
    cFEGroup* mTeamRatings;
    cFEGroup* mRookiePotential;
    cFEGridGroup* mPitcherPotential;
    cFEGridGroup* mBatterPotential;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEText* mPlayerCount;
    cFEText* mPitcherCount;
    cFEText* mBank;
    cPickList<int>* mPlayers; // 0x184 who can be had: mFreeAgents or the list of the draft
    cPlayerList<3250> mFreeAgents;      // 0x188
    unsigned int mUnsignedPlayers[3250]; // 0x3468 the rows of mUnsignedGrid
    unsigned int mTeamPlayers[25];      // 0x6730 the rows of mTeamGrid
    cFEText* mNameText;
    cFEText* mBatsThrowsText;
    cFEText* mAgeText;
    cFEGroup* mContractGroup;
    cFEText* mContractText;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamNames;
    bool mAreGridsSized; // the grids have room for all their rows
    bool mIsFranchise;   // 0x67BC
};

#endif
