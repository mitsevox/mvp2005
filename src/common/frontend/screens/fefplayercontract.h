// fefplayercontract.h: FPLAYERCONTRACT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayerContract for that name.
#ifndef FEFPLAYERCONTRACT_H
#define FEFPLAYERCONTRACT_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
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
    virtual void Unk228(int value);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    char mPad134[0x14]; // Not read yet.
    cFEText* mBudget;
    cFEText* mPayroll;
    cFEText* mBank;
    cFETextList* mSalaryList;
    cFETextList* mTermList;
    cFETextList* mStatusList;
    cFETextList* mLevelList;
    cFEGridGroup* mCell;
    char mPad168[0x8]; // Not read yet.
    cFEText* mAsking1;
    cFEText* mAsking2;
    char mPad178[0x4]; // Not read yet.
};

#endif
