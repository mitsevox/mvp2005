// fefhirestaff.h: FHIRESTAFF, one of the menu screens. The factory (0x800BCF98) builds
// cFEFHireStaff for that name.
#ifndef FEFHIRESTAFF_H
#define FEFHIRESTAFF_H

#include "common/database/picklist.h"
#include "common/frontend/fescreen.h"

class cFEFTopBar;
class cFEGridGroup;
class cFENavBar;
class cFEPopup;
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
    virtual void OnTopBarChange(int value, int value2) {}
    virtual void OnBeginFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    // The commands of the navigation bar.
    enum eCommand {
        COMMAND_SIGN,
        COMMAND_BACK,
        COMMAND_HIRE,
        COMMAND_RELEASE,
        COMMAND_FINISH
    };

    void ReleaseStaff();
    void UpdateNavBar();
    int GetPosition();
    void SetActiveGrid(cFEGridGroup* grid);
    void UpdateCard();

    // Lists the people without a job for the chosen position.
    void UpdateUnsigned();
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
    void AskToFinish();
    // Shows the ratings that go with the given position.
    void ShowRatings(int position);
    static void OnReleaseAnswer(int choice, cFEMenuScreen* owner);
    static void OnHireAnswer(int choice, cFEMenuScreen* owner);
    static void OnAutoFinishAnswer(int choice, cFEMenuScreen* owner);
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    int GetSelectedStaff();
    void HireStaff(int value);
    void ShowOrganization(int organization);
    void ShowTeam(int team);
    void FillPositions();
    void ShowPerson(cFEGridGroup* grid, int row, int staff, int kind);
    void StartNextTurn();
    // The computer can still take over the user's picks in the staff draft.
    bool MayFinish() const { return mIsDraft && !mIsOver && !mIsFinishing; }
    // The questions of the screen have to be answered.
    static bool MayNotLeave() { return false; }

private:
    int mIsFinishing;  // the computer makes the user's picks too
    bool mIsDraft;     // the organizations hire their staff in turn, before the first season
    int mIsOver;       // all the rounds of the draft are done
    unsigned int mTurn; // 0x140 the place of the organization in the draft's list of turns
    unsigned int mOrganization;
    int mRound;        // 0x148
    cFEGridGroup* mUnsignedGrid;
    cFEGridGroup* mTeamGrid;
    cFEGridGroup* mActiveGrid;
    cFESpinGroup* mPositionSpin;
    cFETextList* mPositionList;
    cFEPopup* mPopup;
    cFENavBar* mNavBar;
    cFEFTopBar* mTopBar;
    cFEText* mStaffCount;
    cFEText* mBank;
    cFEGroup* mPitchingInfo;
    cFEGroup* mHittingInfo;
    cFEGroup* mManagerInfo;
    cFEGroup* mScoutInfo;
    cFEGroup* mTrainerInfo;
    cFEShapeList* mTeamLogo;
    int mTeamStaff;
    cPickListOf<int, 446> mFreeStaff; // 0x190 the rows of mUnsignedGrid
};

#endif
