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
// for. In progress.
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
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    static int Unk80476178(int value, bool byFive);
    static int Unk80476220(int value, bool byFive);

    void GoBack();
    // Makes the player the offer.
    void MakeOffer();
    // Asks whether to release the player.
    void AskToRelease();
    static int Unk80476134(int value, bool byFive);
    // What the selected row of the terms is: salary, term, level, status, or one of the buttons.
    int GetSelectedButton();
    // Whether the selection is on the button that signs the player or the one that releases the player.
    bool IsOnButton(cFEElement* element);
    void ReleasePlayer();
    void Unk80476258();
    void Unk80476584();
    void Unk804766FC();
    static void OnReleaseAnswer(int choice, cFEMenuScreen* owner);
    static void Unk80476C24(int choice, cFEMenuScreen* owner);

private:
    char mPad134[0x4]; // Not read yet.
    int mUnk138;
    char mPad13C[0xc]; // Not read yet.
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
