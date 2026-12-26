// fefviewstaff.h: FVIEWSTAFF, one of the menu screens. The factory (0x800BCF98) builds
// cFEFViewStaff for that name.
#ifndef FEFVIEWSTAFF_H
#define FEFVIEWSTAFF_H

#include "common/database/staff.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;
class cFEText;

// The staff of the franchise, with a card for the selected coach, manager, scout or trainer. In
// progress.
class cFEFViewStaff : public cFEMenuScreen {
public:
    cFEFViewStaff(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void OnTopBarChange(int value, int value2) {}
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);
    virtual void GetNextScreen(char* name);

    eStaffPosition GetSelectedPosition();
    void OnPicked();

    // Lists the staff of the team.
    void UpdateList();
    // Fills the card with the selected person.
    void ShowSelectedPerson();
    void ShowMoney();
    void ShowRatings(int position);
    void UpdateNavBar();
    // Goes back to the screen the user came from.
    void GoBack();
    // Goes to the screen that the layout calls RESIGN, with the selected person.
    void GoToContract();
    void GoToOrganization();
    bool HasExpiredContract();
    void AskContinue();
    static void OnContinueAnswer(int choice, cFEMenuScreen* owner);
    static void OnSimulationDone(int cancelled, int value);
    void WaitForNextStage();

private:
    int mTeam;
    cFEGridGroup* mCell;
    cFEPopup* mPopup;
    cFENavBar* mNavBar;
    cFEText* mPayroll;
    cFEText* mBank;
    cFEGroup* mPitching;
    cFEGroup* mHitting;
    cFEGroup* mManager;
    cFEGroup* mScout;
    cFEGroup* mTrainer;
    cFEGroup* mStaff;
    cFEText* mName;
    cFEText* mPosition;
    cFEText* mStaffContract;
    cFEGroup* mBlackBar;
    int mUnk174;
    int mStaffIds[STAFF_POSITION_COUNT];
};

#endif
