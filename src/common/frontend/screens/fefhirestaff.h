// fefhirestaff.h: FHIRESTAFF, one of the menu screens. The factory (0x800BCF98) builds
// cFEFHireStaff for that name.
#ifndef FEFHIRESTAFF_H
#define FEFHIRESTAFF_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFEText;
class cFETextList;

// Hires staff for the franchise: the people without a job, next to the staff of the team. In
// progress.
class cFEFHireStaff : public cFEMenuScreen {
public:
    cFEFHireStaff(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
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
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk228(int value);
    virtual void Unk238();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    char mPad134[0x18]; // Not read yet.
    cFEGridGroup* mUnsignedGrid;
    cFEGridGroup* mTeamGrid;
    char mPad154[0x4]; // Not read yet.
    cFESpinGroup* mPositionSpin;
    cFETextList* mPositionList;
    char mPad160[0xc]; // Not read yet.
    cFEText* mStaffCount;
    cFEText* mBank;
    cFEGroup* mPitchingInfo;
    cFEGroup* mHittingInfo;
    cFEGroup* mManagerInfo;
    cFEGroup* mScoutInfo;
    cFEGroup* mTrainerInfo;
    cFEShapeList* mTeamLogo;
    char mPad18C[0x714]; // Not read yet.
};

#endif
