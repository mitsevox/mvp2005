// fefpromotedemote.h: FPROMOTEDEMOTE, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPromoteDemote for that name.
#ifndef FEFPROMOTEDEMOTE_H
#define FEFPROMOTEDEMOTE_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// Moves players up and down between two teams of the franchise's organization.
class cFEFPromoteDemote : public cFEMenuScreen {
public:
    // The two levels of the organization that are compared, the lower one on the left.
    enum eLevels {
        AAA_AND_MAJORS,
        AA_AND_MAJORS,
        A_AND_MAJORS,
        AA_AND_AAA,
        A_AND_AAA,
        A_AND_AA
    };

    cFEFPromoteDemote(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    static void OnLeftNoticeClosed(int choice, cFEMenuScreen* owner);
    static void OnRightNoticeClosed(int choice, cFEMenuScreen* owner);

    // Fills the panel with the selected player.
    void ShowSelectedPlayer();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    void ShowTeams();
    void UpdateLists();
    void PickFromLeft(int row);
    void PickFromRight(int row);
    void SwapPlayers(int leftRow, int rightRow);
    void AskSwap();
    static void OnMoveAnswer(int choice, cFEMenuScreen* owner);
    void AskMoveRight();
    void AskMoveLeft();
    void TellSwapRight();
    void TellSwapLeft();
    void UpdateNavBar();
    bool IsActivePlayerShown();
    bool IsPlayerInfoShown();
    static void OnMoveRightAnswer(int choice, cFEMenuScreen* owner);
    static void OnMoveLeftAnswer(int choice, cFEMenuScreen* owner);

    // No popup of this screen can be left without an answer.
    static bool MayNotLeave() { return false; }

private:
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mLeftGrid;
    cFEGridGroup* mRightGrid;
    cFEGroup* mLeftInfo;
    cFEGroup* mRightInfo;
    cFESpinGroup* mPromotionSpin;
    cFEGridGroup* mActiveGrid;
    int mLeftPick;
    int mRightPick;
    unsigned int mLeftShown;
    unsigned int mRightShown;
    unsigned int mLeftPlayers[25];
    unsigned int mRightPlayers[25];
    cFEShapeList* mLeftLogos;
    cFEShapeList* mLeftLogos2;
    cFEShapeList* mRightLogos;
    cFEShapeList* mRightLogos2;
    cFETextList* mLeftNames;
    cFETextList* mRightNames;
    cFESpinGroup* mOrganizationSpin;
    cFETextList* mTeamNames;
    cFEShapeList* mTeamLogos;
    int mLevels; // 0x250 one of eLevels
    unsigned int mOrganization;
    unsigned int mLeftTeam;
    unsigned int mRightTeam;
    bool mIsFranchise;
};

#endif
