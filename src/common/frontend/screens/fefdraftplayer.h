// fefdraftplayer.h: FDRAFTPLAYER, one of the menu screens. The factory (0x800BCF98) builds
// cFEFDraftPlayer for that name.
#ifndef FEFDRAFTPLAYER_H
#define FEFDRAFTPLAYER_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPlayerInfoBar;
class cFEPopup;
class cFEShapeList;
class cFEText;
class cFETextList;

// The draft of a franchise: the players nobody has taken yet, the players of a team and what is
// known about the selected one. In progress.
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
    virtual void Unk230(int value, int value2);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    void Unk8045FCAC();
    void HideTeamRatings();
    int GetUnsignedPlayer(int row);

    // Fills the panel with the selected player.
    void ShowSelectedPlayer();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEElement* element);
    // Goes to the screen that the layout calls ADVANCE, with the selected player.
    void GoToPlayer();
    void AskLeave();
    void AskDraft();
    void AskSign();
    // Goes to the screen that the layout calls ADVANCE, with the contract of the selected player.
    void GoToContract();
    void Unk80461BF8();
    // Goes to the screen that the layout calls OPTION2, with the selected player.
    void GoToOption2();
    void Unk80461DB8();
    void Unk80461E5C();
    static void OnSimulateAnswer(int choice, cFEMenuScreen* owner);
    static void OnDraftAnswer(int choice, cFEMenuScreen* owner);
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    void Unk8045FBF8();
    void Unk80460278();
    void Unk80460E70();
    void DraftPlayer(int player);
    void SetLeague(int league);
    static void Unk8045F760(int choice, cFEMenuScreen* owner);
    static void Unk8045F974(int choice, cFEMenuScreen* owner);
    int IsPlayerInfoShown();
    // The questions of the screen have to be answered.
    static bool MayNotLeave() { return false; }

private:
    int mUnk134;
    char mPad138[0x4]; // Not read yet.
    int mUnk13C;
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
    char mPad170[0x4]; // Not read yet.
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEText* mPlayerCount;
    cFEText* mPitcherCount;
    cFEText* mBank;
    char mPad184[0x32e4]; // Not read yet.
    int mUnsignedPlayers[3275];
    cFEText* mNameText;
    cFEText* mBatsThrowsText;
    cFEText* mAgeText;
    cFEGroup* mContractGroup;
    cFEText* mContractText;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamNames;
    char mPad67B8[0x8]; // Not read yet.
};

#endif
