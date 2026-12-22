// fefhirestaff.h: FHIRESTAFF, one of the menu screens. The factory (0x800BCF98) builds
// cFEFHireStaff for that name.
#ifndef FEFHIRESTAFF_H
#define FEFHIRESTAFF_H

#include "common/database/picklist.h"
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
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void Unk238();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void ReleaseStaff();
    int GetPosition();
    void SetActiveGrid(cFEGridGroup* grid);
    void UpdateCard();

    // Lists the people without a job for the chosen position.
    void UpdateUnsigned();
    // Shows who has the chosen job on the team.
    void UpdateTeamStaff();
    // Fills the card with the selected person.
    void ShowSelectedPerson();
    // Writes how many of the jobs are filled and the money in the bank.
    void UpdateCounts();
    // Goes to the screen that signs the selected person, or on with the franchise after the draft.
    void GoToContract();
    // Goes back, or on when all the jobs are filled.
    void GoBack();
    // Asks whether to sign the selected person.
    void AskToSign();
    // Asks whether to release the person who has the job.
    void AskToRelease();
    // Asks whether to let the game fill the jobs.
    void AskToFinish();
    // Shows the ratings that go with the given position.
    void ShowRatings(int position);

private:
    int mUnk134;
    int mUnk138;
    int mUnk13C;
    char mPad140[0x4]; // Not read yet.
    int mTeamKey;
    char mPad148[0x4]; // Not read yet.
    cFEGridGroup* mUnsignedGrid;
    cFEGridGroup* mTeamGrid;
    cFEGridGroup* mActiveGrid;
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
    int mTeamStaff;
    cPickListOf<int, 446> mUnk190; // 0x190 a list of its own
};

#endif
