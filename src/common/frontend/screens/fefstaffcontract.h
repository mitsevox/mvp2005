// fefstaffcontract.h: FSTAFFCONTRACT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFStaffContract for that name.
#ifndef FEFSTAFFCONTRACT_H
#define FEFSTAFFCONTRACT_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;
class cFEStaffInfoBar;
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
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    // Does nothing: the staff is not promised a role. A player's contract fills its list of roles here.
    void FillStatusList();
    // Shows what the person asks for, and starts the offer from that.
    void ShowDemands();
    void ShowMoney();

    // The rows of the terms. A contract for staff has no status and no level.
    enum BUTTON { BUTTON_SALARY, BUTTON_TERM, BUTTON_SIGN = 4, BUTTON_RELEASE };

    void GoBack();
    // Makes the person the offer.
    void MakeOffer();
    // Asks whether to release the person.
    void AskToRelease();
    // What the selected row of the terms is: a BUTTON.
    int GetSelectedButton();
    // Whether the selection is on the button that signs the person or the one that releases the person.
    bool IsOnButton(cFEElement* element);
    static void OnSigned(int choice, cFEMenuScreen* owner);
    static void OnReleaseAnswer(int choice, cFEMenuScreen* owner);

private:
    unsigned int mTeam; // 0x134 the user's club in the majors
    unsigned int mStaff;
    int mPosition; // 0x13C the job
    cFEText* mPayroll;
    cFEText* mBank;
    cFETextList* mSalaryList;
    cFETextList* mTermList;
    cFEGridGroup* mCell;
    cFEPopup* mPopup;
    cFEStaffInfoBar* mStaffInfoBar;
    cFEText* mAsking1;
    cFEText* mAsking2;
    cFENavBar* mNavBar;
};

#endif
