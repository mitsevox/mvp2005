// fefviewstaff.h: FVIEWSTAFF, one of the menu screens. The factory (0x800BCF98) builds
// cFEFViewStaff for that name.
#ifndef FEFVIEWSTAFF_H
#define FEFVIEWSTAFF_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEText;

// The jobs of a franchise's staff.
enum eStaffPosition {
    STAFF_MANAGER,
    STAFF_MANAGER_2,
    STAFF_HITTING_COACH,
    STAFF_HITTING_COACH_2,
    STAFF_PITCHING_COACH,
    STAFF_PITCHING_COACH_2,
    STAFF_SCOUT,
    STAFF_SCOUT_2,
    STAFF_SCOUT_3,
    STAFF_TRAINER,
    STAFF_POSITION_COUNT
};

// The next job; stops at STAFF_POSITION_COUNT.
inline eStaffPosition& operator++(eStaffPosition& position) {
    position = position < STAFF_POSITION_COUNT ? (eStaffPosition)(position + 1) : position;
    return position;
}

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
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    eStaffPosition GetSelectedPosition();
    void OnPicked(cFEElement* element);

    // Lists the staff of the team.
    void UpdateList();
    // Fills the card with the selected person.
    void ShowSelectedPerson();
    // Offers the buttons that fit the franchise and the jobs that are filled.
    void UpdateNavBar();
    // Goes back to the screen the user came from.
    void GoBack();
    // Goes to the screen that the layout calls RESIGN, with the selected person.
    void GoToContract();
    // Goes to the screen that the layout calls ORGINFO.
    void GoToOrganization();

private:
    int mUnk134;
    cFEGridGroup* mCell;
    int mUnk13C;
    int mUnk140;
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
