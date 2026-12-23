// fefplayercontract.h: FPLAYERCONTRACT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayerContract for that name.
#ifndef FEFPLAYERCONTRACT_H
#define FEFPLAYERCONTRACT_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;
class cFEText;
class cFETextList;

// The offer to one player: salary, length and level of the contract, against what the player asks
// for.
class cFEFPlayerContract : public cFEMenuScreen {
public:
    cFEFPlayerContract(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    // A contract promises a role: each level has five of them for a pitcher and four for a hitter,
    // and the majors' come first. The lists on the screen run the other way, for the role in its
    // level and for the level.
    static int GetRole(unsigned int player, int status, int level);
    static int GetStatusTextId(int role, int isPitcher);
    static int GetRoleLevel(int role, int isPitcher);
    static int GetRoleStatus(int role, int isPitcher);
    static int GetLevelTextId(int role, int isPitcher);

    // The rows of the terms.
    enum BUTTON {
        BUTTON_SALARY,
        BUTTON_TERM,
        BUTTON_STATUS,
        BUTTON_LEVEL,
        BUTTON_SIGN,
        BUTTON_RELEASE
    };

    void GoBack();
    // Makes the player the offer.
    void MakeOffer();
    // Asks whether to release the player.
    void AskToRelease();
    // What the selected row of the terms is: a BUTTON.
    int GetSelectedButton();
    // Whether the selection is on the button that signs the player or the one that releases the player.
    bool IsOnButton(cFEElement* element);
    void ReleasePlayer();
    // Shows what the player asks for, and starts the offer from that.
    void ShowDemands();
    void ShowMoney();
    void FillStatusList();
    static void OnReleaseAnswer(int choice, cFEMenuScreen* owner);
    static void OnSigned(int choice, cFEMenuScreen* owner);
    static void OnDone(int choice, cFEMenuScreen* owner);
    static void OnReleased(int choice, cFEMenuScreen* owner);

private:
    unsigned int mTeam; // 0x134 the user's club in the majors
    int mPlayer;
    bool mIsFreeAgent;    // 0x13C
    bool mIsRookie;       // 0x140 picked by the user in the draft
    bool mIsContractOver; // 0x144
    cFEText* mBudget;
    cFEText* mPayroll;
    cFEText* mBank;
    cFETextList* mSalaryList;
    cFETextList* mTermList;
    cFETextList* mStatusList;
    cFETextList* mLevelList;
    cFEGridGroup* mCell;
    cFEPopup* mPopup;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEText* mAsking1;
    cFEText* mAsking2;
    cFENavBar* mNavBar;
};

#endif
