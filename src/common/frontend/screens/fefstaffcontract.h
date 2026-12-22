// fefstaffcontract.h: FSTAFFCONTRACT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFStaffContract for that name.
#ifndef FEFSTAFFCONTRACT_H
#define FEFSTAFFCONTRACT_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;
class cFEText;
class cFETextList;

// The offer to one member of the staff: salary and length of the contract, against what is asked
// for. In progress.
class cFEFStaffContract : public cFEMenuScreen {
public:
    cFEFStaffContract(const char* name, bool visible, bool enabled, int x, int y, int width,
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
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void Unk804CA0A8();

    void GoBack();
    // Makes the person the offer.
    void MakeOffer();
    // Asks whether to release the person.
    void AskToRelease();
    // What the selected row of the terms is: salary, term, or one of the buttons.
    int GetSelectedButton();
    // Whether the selection is on the button that signs the person or the one that releases the person.
    bool IsOnButton(cFEElement* element);
    static void Unk804CA12C(int choice, cFEMenuScreen* owner);

private:
    char mPad134[0x4]; // Not read yet.
    int mUnk138;
    int mUnk13C;
    cFEText* mPayroll;
    cFEText* mBank;
    cFETextList* mSalaryList;
    cFETextList* mTermList;
    cFEGridGroup* mCell;
    cFEPopup* mPopup;
    char mPad158[0x4]; // Not read yet.
    cFEText* mAsking1;
    cFEText* mAsking2;
    cFENavBar* mNavBar;
};

#endif
