#include "common/frontend/screens/fefhirestaff.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/season.h"
#include "common/database/staff.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <stdlib.h>

// Starts with the parts of the screen not looked up yet.
cFEFHireStaff::cFEFHireStaff(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mIsFinishing(0),
      mUnsignedGrid(0), mTeamGrid(0), mActiveGrid(0), mPositionSpin(0), mPositionList(0), mPopup(0),
      mNavBar(0), mStaffCount(0), mBank(0), mPitchingInfo(0), mHittingInfo(0), mManagerInfo(0),
      mScoutInfo(0), mTeamLogo(0) {}

// Finds the parts of the screen and works out what it is used for: the staff draft, where the
// organizations hire in turn, or filling one job of the user's organization.
void cFEFHireStaff::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(9);
    mIsFinishing = 0;
    mIsOver = 0;
    mIsDraft = cFESettings::Get()->mStamp == FE_STAMP_FANTASY_DRAFT;
    mTurn = 0;
    mRound = 0;
    mTopBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
    mTopBar->SetVisible(mIsDraft);
    mTopBar->LockLeague(true);
    mUnsignedGrid = Get("UNSIGNED", true)->AsGridGroup();
    mTeamGrid = Get("TEAM", true)->AsGridGroup();
    mActiveGrid = mUnsignedGrid;
    mUnsignedGrid->SetHighlightsRow(true);
    mTeamGrid->SetHighlightsRow(true);
    mPositionSpin = Get("POSITIONSG", true)->AsSpinGroup();
    mPositionList = Get("POSITIONTL", true)->AsTextList();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPitchingInfo = GetPath("STAFFINFOGRP/PITCHING")->AsGroup();
    mHittingInfo = GetPath("STAFFINFOGRP/HITTING")->AsGroup();
    mManagerInfo = GetPath("STAFFINFOGRP/MANAGER")->AsGroup();
    mScoutInfo = GetPath("STAFFINFOGRP/SCOUT")->AsGroup();
    mTrainerInfo = GetPath("STAFFINFOGRP/TRAINER")->AsGroup();
    mStaffCount = Get("NUMSTAFF", true)->AsText();
    mBank = Get("BANK", true)->AsText();
    Get("BANKGRP", true)->AsGroup()->SetVisible(!mIsDraft);
    mTeamLogo = Get("TEAMLOGO", true)->AsShapeList();
    if (mIsDraft) {
        mOrganization = cSeason::Get()->GetDraft()->mStaffTurns[mTurn];
    } else {
        cDatabaseTableManager* tables = lbl_8061930C;
        // The club of the major league has the key of its organization.
        mOrganization = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, tables->GetLabelRowWord(0));
    }
    ShowOrganization(mOrganization);
    FillPositions();
    mNavBar->Attach(this);
    mTopBar->ShowTeam();
    cFEGroup* slide = Get("TITLESLIDE", true)->AsGroup();
    cFEText* title = slide->GetType(FEELEMENT_TEXT, true)->AsText();
    title->SetTextId(mIsDraft ? 23654 : 22717);
    PlaceTitle(title, slide->GetType(FEELEMENT_SHAPE, true)->AsShape());
    mUnsignedGrid->SetTextCapacity(25);
    mUnsignedGrid->SetRowCount(446, false);
    mUnsignedGrid->Init();
    mTeamGrid->SetRowCount(1, false);
    mTeamGrid->Init();
    UpdateUnsigned();
    UpdateTeamStaff();
    UpdateCard();
    mUnsignedGrid->SetHighlighted(false);
    mTeamGrid->SetHighlighted(false);
    SetActiveGrid(mActiveGrid);
    UpdateNavBar();
    mPositionSpin->SetEnabled(true);
    mUnsignedGrid->SetEnabled(true);
    mTeamGrid->SetEnabled(true);
}

// Stops loading pictures.
void cFEFHireStaff::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Runs the command that was picked on the navigation bar, when the staff is that of the user's own
// team.
void cFEFHireStaff::OnNavBar(int command, int pad) {
    if (mOrganization == lbl_8061930C->GetLabelRowWord(0) || !mIsDraft) {
        switch (command) {
        case COMMAND_SIGN:
            GoToContract();
            break;
        case COMMAND_BACK:
            GoBack();
            break;
        case COMMAND_HIRE:
            AskToSign();
            break;
        case COMMAND_RELEASE:
            AskToRelease();
            break;
        case COMMAND_FINISH:
            AskToFinish();
            break;
        }
    }
}

// Moves up in the list that is in use.
bool cFEFHireStaff::OnUp(int pad) {
    mActiveGrid->OnUp();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFHireStaff::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use.
bool cFEFHireStaff::OnDown(int pad) {
    mActiveGrid->OnDown();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFHireStaff::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the people without a job.
bool cFEFHireStaff::OnLeft(int pad) {
    if (mActiveGrid != mUnsignedGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mUnsignedGrid);
    return false;
}

// Leaves the button alone.
bool cFEFHireStaff::OnLeftReleased(int pad) {
    return false;
}

// Goes over to the staff of the team.
bool cFEFHireStaff::OnRight(int pad) {
    if (mActiveGrid != mTeamGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mTeamGrid);
    return false;
}

// Leaves the button alone.
bool cFEFHireStaff::OnRightReleased(int pad) {
    return false;
}

// Turns the position back.
bool cFEFHireStaff::OnPrevious(int pad) {
    mPositionSpin->OnPrevious(true);
    return false;
}

// Stops turning the position back.
bool cFEFHireStaff::OnPreviousReleased(int pad) {
    mPositionSpin->OnPreviousReleased();
    return false;
}

// Turns the position on.
bool cFEFHireStaff::OnNext(int pad) {
    mPositionSpin->OnNext(true);
    return false;
}

// Stops turning the position on.
bool cFEFHireStaff::OnNextReleased(int pad) {
    mPositionSpin->OnNextReleased();
    return false;
}

// The pointer changes between the two lists. It can also press the button that finishes the hiring.
bool cFEFHireStaff::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mUnsignedGrid) {
        SetActiveGrid(mUnsignedGrid);
    } else if (element == mTeamGrid) {
        SetActiveGrid(mTeamGrid);
    } else if (element == Get("AUTOFINISH", true)->AsGridGroup()) {
        OnNavBar(COMMAND_FINISH, -1);
    }
    return false;
}

// Another person was selected: shows the card.
void cFEFHireStaff::OnGridMove(cFEGridGroup* grid) {
    UpdateCard();
}

// Makes the pick for an organization that the computer runs, and for the user's once the computer
// finishes the draft: the manager of the major league team comes first, then any open job,
// and one of the four best people for it is hired.
void cFEFHireStaff::Unk238() {
    cDatabaseTableManager* tables = lbl_8061930C;
    if (mIsDraft && (mOrganization != tables->GetLabelRowWord(0) || mIsFinishing) && !mIsOver) {
        eStaffPosition openPositions[STAFF_POSITION_COUNT];
        int choice = 0;
        bool isRandom = true;
        int numOpen = 0;
        for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT;
             ++position) {
            int field = GetStaffField(position);
            if (!lbl_8061930C->ReadPayloadReferenceByKey(field, mOrganization)) {
                if (position == STAFF_MLB_MANAGER) {
                    isRandom = false;
                    choice = numOpen;
                }
                openPositions[numOpen] = position;
                ++numOpen;
            }
        }
        int index;
        if (isRandom)
            index = numOpen > 0 ? rand() % numOpen : 0;
        else
            index = choice;
        mPositionList->SetIndex(openPositions[index]);
        UpdateUnsigned();
        UpdateTeamStaff();
        unsigned int row =
            MIN(mFreeStaff.GetCount(), 4) != 0 ? rand() % MIN(mFreeStaff.GetCount(), 4) : 0;
        HireStaff(mFreeStaff[row]);
        StartNextTurn();
    }
    UpdateNavBar();
}

// The answer to the question whether to release the person who has the job.
void cFEFHireStaff::OnReleaseAnswer(int choice, cFEMenuScreen* owner) {
    cFEFHireStaff* screen = (cFEFHireStaff*)owner;
    if (choice)
        screen->ReleaseStaff();
}

// The answer to the question whether to hire the person: while the first staff is hired the next
// position follows.
void cFEFHireStaff::OnHireAnswer(int choice, cFEMenuScreen* owner) {
    cFEFHireStaff* screen = (cFEFHireStaff*)owner;
    if (choice) {
        screen->HireStaff(screen->GetSelectedStaff());
        if (screen->mIsDraft)
            screen->StartNextTurn();
    }
}

// The answer to AskToFinish: with yes the computer hires for the positions that are left.
void cFEFHireStaff::OnAutoFinishAnswer(int choice, cFEMenuScreen* owner) {
    cFEFHireStaff* screen = (cFEFHireStaff*)owner;
    if (choice) {
        screen->mIsFinishing = 1;
        screen->SetEnabled(false);
        screen->mNavBar->SetEnabled(false);
        screen->mNavBar->SetVisible(false);
        screen->Get("STAFFINFOGRP", true)->SetVisible(false);
    }
}

// The answer to the question whether to leave although positions are open.
void cFEFHireStaff::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice) {
        StartSeasonDrafts();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}

// Lets the person who has the chosen job go, when it is the user's own team, and brings the lists
// up to date.
void cFEFHireStaff::ReleaseStaff() {
    if (mTeamStaff && lbl_8061930C->GetLabelRowWord(0) == mOrganization) {
        lbl_8061930C->ReleaseStaff(mTeamStaff, lbl_8061930C->GetLabelRowWord(0));
        UpdateUnsigned();
        UpdateTeamStaff();
        UpdateCounts();
    }
}

// The list in use is lit only while the screen has the controller.
void cFEFHireStaff::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mActiveGrid->SetHighlighted(enabled);
}

// The job that the lists are for.
int cFEFHireStaff::GetPosition() {
    return mPositionList->GetIndex();
}

// Lists the people without a job for the chosen position, the best first.
void cFEFHireStaff::UpdateUnsigned() {
    int kind = GetStaffKind(GetPosition());
    ListFreeStaff(&mFreeStaff, kind);
    SortStaffByRating(&mFreeStaff, kind, 1);
    if (!mEnabled) {
        mUnsignedGrid->SetVisible(false);
        return;
    }
    mUnsignedGrid->SetVisible(true);
    mUnsignedGrid->SetRowCount(mFreeStaff.GetCount(), false);
    mUnsignedGrid->SetRow(0);
    for (unsigned int i = 0; i < mFreeStaff.GetCount(); ++i)
        ShowPerson(mUnsignedGrid, i, mFreeStaff[i], kind);
    mUnsignedGrid->SetHighlighted(true);
    if (mActiveGrid != mUnsignedGrid)
        mUnsignedGrid->SetHighlighted(false);
}

// Shows who holds the chosen position in the team.
void cFEFHireStaff::UpdateTeamStaff() {
    int field = GetStaffField(GetPosition());
    int role = GetStaffKind(GetPosition());
    mTeamStaff = lbl_8061930C->ReadPayloadReferenceByKey(field, mOrganization);
    ShowPerson(mTeamGrid, 0, mTeamStaff, role);
    mTeamGrid->SetHighlighted(true);
    if (mActiveGrid != mTeamGrid)
        mTeamGrid->SetHighlighted(false);
}

// Fills the card with the selected person: the name, the job, the salary and the years that are
// asked for or left, and the ratings.
void cFEFHireStaff::ShowSelectedPerson() {
    char number[128];
    unsigned short text[128];
    unsigned short money[64];
    unsigned short label[128];
    cDatabaseTableManager* tables = lbl_8061930C;
    int kind = GetStaffKind(GetPosition());
    int staff = mActiveGrid == mUnsignedGrid ? GetSelectedStaff() : mTeamStaff;
    cFEGroup* group = Get("STAFFINFOGRP", true)->AsGroup();
    group->Get("FACE", true)->SetVisible(staff != 0);
    group->Get("NAME", true)->SetVisible(staff != 0);
    group->Get("POSITION", true)->SetVisible(staff != 0);
    group->Get("ASKING", true)->SetVisible(staff != 0);
    group->Get("STAFFCONTRACT", true)->SetVisible(staff != 0);
    if (!staff)
        return;
    cOnDemandManager::Get()->LoadPersonFaceByKey(group->Get("FACE", true)->AsShape(), kind, staff);
    FormatPersonName(text, kind, staff, FENAME_INITIAL);
    group->Get("NAME", true)->AsText()->SetText(text);
    group->Get("POSITION", true)->AsText()->SetTextId(GetStaffPositionText(GetPosition()));
    group->Get("ASKING", true)->SetVisible(!mIsDraft);
    group->Get("STAFFCONTRACT", true)->SetVisible(!mIsDraft);
    USTR_frombytes(label, (const unsigned char*)"%s:");
    if (mActiveGrid == mUnsignedGrid) {
        USTR_sprintf(text, label, lbl_8061977C->GetText(7253));
        group->Get("ASKING", true)->AsText()->SetText(text);
        cStaffOffer offer;
        cSeason::Get()->GetStaffDemands()->Ask(mOrganization, staff, GetPosition(), &offer.mSalary,
                                               &offer.mYears, 1);
        FormatMillions(money, offer.mSalary);
        USTR_sprintf(label, lbl_8061977C->GetText(14493), offer.mYears, money);
    } else {
        USTR_sprintf(text, label, lbl_8061977C->GetText(14322));
        group->Get("ASKING", true)->AsText()->SetText(text);
        int kind2 = GetStaffKind(GetPosition());
        FormatMillions(money, GetStaffSalary(kind2, staff));
        USTR_sprintf(label, lbl_8061977C->GetText(14493), GetStaffContractYears(kind2, staff),
                     money);
    }
    group->Get("STAFFCONTRACT", true)->AsText()->SetText(label);
    cFEGridGroup* grid;
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        grid = mManagerInfo->GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_PITCHING, staff));
        grid->SetCellText(0, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_HITTING, staff));
        grid->SetCellText(1, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_FIELDING, staff));
        grid->SetCellText(2, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_BASERUNNING, staff));
        grid->SetCellText(3, 1, number, FEELEMENT_TEXT);
        break;
    case STAFF_TABLE_HITTING_COACHES:
        grid = mHittingInfo->GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_POWER, staff));
        grid->SetCellText(0, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_CONTACT, staff));
        grid->SetCellText(1, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_BUNTING, staff));
        grid->SetCellText(2, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_DISCIPLINE, staff));
        grid->SetCellText(3, 1, number, FEELEMENT_TEXT);
        break;
    case STAFF_TABLE_PITCHING_COACHES:
        grid = mPitchingInfo->GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_CONTROL, staff));
        grid->SetCellText(0, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_CONTACT, staff));
        grid->SetCellText(1, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_BUNTING, staff));
        grid->SetCellText(2, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_2, staff));
        grid->SetCellText(3, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_3, staff));
        grid->SetCellText(4, 1, number, FEELEMENT_TEXT);
        break;
    case STAFF_TABLE_SCOUTS:
        grid = mScoutInfo->GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_HITTING, staff));
        grid->SetCellText(0, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_PITCHING, staff));
        grid->SetCellText(1, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_BASERUNNING, staff));
        grid->SetCellText(2, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_FIELDING, staff));
        grid->SetCellText(3, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_POTENTIAL, staff));
        grid->SetCellText(4, 1, number, FEELEMENT_TEXT);
        break;
    case STAFF_TABLE_TRAINERS:
        grid = mTrainerInfo->GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_RECOVERY, staff));
        grid->SetCellText(0, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_DURABILITY, staff));
        grid->SetCellText(1, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_ARMSTRENGTH, staff));
        grid->SetCellText(2, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_LEGSTRENGTH, staff));
        grid->SetCellText(3, 1, number, FEELEMENT_TEXT);
        break;
    }
}

// Offers on the navigation bar what can be done with the selected person, and while the draft goes
// on letting the computer finish it.
void cFEFHireStaff::UpdateNavBar() {
    if (mIsDraft && mIsOver) {
        mNavBar->AddAccept(COMMAND_SIGN);
    } else if (mActiveGrid == mTeamGrid && mTeamStaff && !mIsDraft) {
        mNavBar->Add(0, 14996, COMMAND_RELEASE);
    } else if (mActiveGrid == mUnsignedGrid && !mTeamStaff) {
        if (mIsDraft) {
            if (!mIsFinishing)
                mNavBar->Add(0, 14998, COMMAND_HIRE);
            else
                mNavBar->Remove(0);
        } else {
            mNavBar->Add(0, 7256, COMMAND_SIGN);
        }
    } else {
        mNavBar->Remove(0);
    }
    Get("AUTOFINISH", true)->SetHighlighted(MayFinish());
    Get("AUTOFINISH", true)->SetVisible(MayFinish());
    cFEManager::Get()->SetUnkC0(!MayFinish());
    mNavBar->AddBack(COMMAND_BACK);
}

// Whether nobody holds a job in the user's organization.
static inline bool IsJobOpen(int position) {
    int field = GetStaffField(position);
    if (lbl_8061930C->ReadPayloadReferenceByKey(field, lbl_8061930C->GetLabelRowWord(0)))
        return false;
    return true;
}

// Writes how many jobs of the user's organization are filled, and the money in its bank.
void cFEFHireStaff::UpdateCounts() {
    char number[128];
    int numHired = 0;
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        if (!IsJobOpen(position))
            ++numHired;
    }
    sprintf(number, "%d", numHired);
    mStaffCount->SetText(number);
    ShowMoney(Get("BANKGRP", true)->AsGroup(), lbl_8061930C->GetLabelRowWord(0));
}

// Lights a list, makes it the one in use and shows the person who is selected there.
void cFEFHireStaff::SetActiveGrid(cFEGridGroup* grid) {
    mActiveGrid->SetHighlighted(false);
    mActiveGrid = grid;
    mActiveGrid->SetHighlighted(true);
    UpdateCard();
}

// The person selected in the list of people without a job.
int cFEFHireStaff::GetSelectedStaff() {
    return mFreeStaff[mUnsignedGrid->GetRow()];
}

// Hires a person for the chosen job in the staff draft, for what the person asks.
void cFEFHireStaff::HireStaff(int staff) {
    if (staff && mIsDraft) {
        cStaffOffer offer;
        cSeason::Get()->GetStaffDemands()->Ask(mOrganization, staff, GetPosition(), &offer.mSalary,
                                               &offer.mYears, 1);
        lbl_8061930C->HireStaff(staff, mOrganization, GetPosition(), &offer, &offer, &offer);
        UpdateUnsigned();
        UpdateTeamStaff();
        UpdateCounts();
    }
}

// After the staff draft goes on to the draft of the players or to the season, and otherwise to the
// screen that signs the selected person.
void cFEFHireStaff::GoToContract() {
    cFEScreenName name;
    if (mIsDraft) {
        cSeason::Get()->LeaveOffseason();
        if (cFESettings::Get()->mData.mFantasyDraftMode)
            name = "PLAYER_DRAFT";
        else
            name = "DRAFTOVER";
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else {
        cFEScreenData& data = cFESettings::Get()->mData;
        data.mContractStaff = GetSelectedStaff();
        cFEScreenData& data2 = cFESettings::Get()->mData;
        data2.mContractPosition = GetPosition();
        name = "SIGN";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Another job was chosen: shows who has it, who could be hired for it, and the card.
void cFEFHireStaff::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mPositionSpin) {
        UpdateTeamStaff();
        UpdateUnsigned();
        UpdateCard();
    }
}

// Goes back. Outside the staff draft that is refused while a job is open. In the draft it is
// refused while the computer finishes it, and has to be confirmed otherwise.
void cFEFHireStaff::GoBack() {
    bool isJobOpen = false;
    if (!mIsDraft) {
        for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT;
             ++position) {
            if (IsJobOpen(position)) {
                isJobOpen = true;
                break;
            }
        }
    }
    if ((!mIsDraft && isJobOpen) || (mIsDraft && mIsFinishing && !mIsOver)) {
        mPopup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay, 23956, 1, -1, 1, 9950, 0,
                    0, 0, 0, 0);
        mPopup->Open();
    } else if (mIsDraft) {
        mPopup->Set(this, OnLeaveAnswer, 0, 19868, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        mPopup->Open();
    } else {
        cFESettings::Get()->mData.mContractPosition = 0;
        cFEScreenName name;
        if (cFESettings::Get()->mData.mIsContractFromStaff)
            name = "STAFF_HIRED";
        else
            name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Asks whether to hire the selected person.
void cFEFHireStaff::AskToSign() {
    unsigned short text[1000];
    unsigned short name[200];
    int staff = mFreeStaff[mUnsignedGrid->GetRow()];
    FormatPersonName(name, GetStaffKind(GetPosition()), staff, FENAME_INITIAL);
    USTR_substitute(text, lbl_8061977C->GetText(14545), name);
    mPopup->Set(this, OnHireAnswer, MayNotLeave, text, 2, -1, 1, lbl_8061977C->GetText(1001),
                lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether to release the person who has the job.
void cFEFHireStaff::AskToRelease() {
    unsigned short text[1000];
    unsigned short name[200];
    int staff = mTeamStaff;
    FormatPersonName(name, GetStaffKind(GetPosition()), staff, FENAME_INITIAL);
    USTR_substitute(text, lbl_8061977C->GetText(6727), name);
    mPopup->Set(this, OnReleaseAnswer, MayNotLeave, text, 2, -1, 1, lbl_8061977C->GetText(1001),
                lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether to let the computer hire for the positions that are left.
void cFEFHireStaff::AskToFinish() {
    mPopup->Set(this, OnAutoFinishAnswer, MayNotLeave, 23806, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Shows the staff of the given organization's first team.
void cFEFHireStaff::ShowOrganization(int organization) {
    ShowTeam(lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization));
}

// Shows the logo, the name and the staff of the given team.
void cFEFHireStaff::ShowTeam(int team) {
    mTeamLogo->SelectTeam(team, false);
    mTopBar->SetTeam(team);
    UpdateTeamStaff();
}

// Brings the card, the ratings and the counts up to date.
void cFEFHireStaff::UpdateCard() {
    ShowRatings(GetPosition());
    UpdateCounts();
    ShowSelectedPerson();
}

// Shows the ratings that go with a job, as long as there is somebody to rate.
void cFEFHireStaff::ShowRatings(int position) {
    mPitchingInfo->SetVisible(false);
    mHittingInfo->SetVisible(false);
    mManagerInfo->SetVisible(false);
    mScoutInfo->SetVisible(false);
    mTrainerInfo->SetVisible(false);
    if ((mActiveGrid == mUnsignedGrid && GetSelectedStaff()) || mTeamStaff) {
        switch (position) {
        case STAFF_MLB_MANAGER:
        case STAFF_MINORS_MANAGER:
            mManagerInfo->SetVisible(true);
            break;
        case STAFF_MLB_PITCHINGCOACH:
        case STAFF_MINORS_PITCHINGCOACH:
            mPitchingInfo->SetVisible(true);
            break;
        case STAFF_MLB_HITTINGCOACH:
        case STAFF_MINORS_HITTINGCOACH:
            mHittingInfo->SetVisible(true);
            break;
        case STAFF_MLB_SCOUT:
        case STAFF_MINORS_SCOUT:
        case STAFF_AMATEUR_SCOUT:
            mScoutInfo->SetVisible(true);
            break;
        case STAFF_TRAINER:
            mTrainerInfo->SetVisible(true);
            break;
        }
    }
}

// Lists the ten positions. The screen starts at the one it was opened for, or at the first when the
// whole staff is hired.
void cFEFHireStaff::FillPositions() {
    mPositionList->Clear();
    mPositionList->Add(23200, 0);
    mPositionList->Add(23201, 0);
    mPositionList->Add(23202, 0);
    mPositionList->Add(23203, 0);
    mPositionList->Add(23204, 0);
    mPositionList->Add(23205, 0);
    mPositionList->Add(23206, 0);
    mPositionList->Add(23207, 0);
    mPositionList->Add(23208, 0);
    mPositionList->Add(23209, 0);
    if (!mIsDraft)
        mPositionList->SetIndex(cFESettings::Get()->mData.mContractPosition);
    else
        mPositionList->SetIndex(0);
}

// Writes a person's name and rating in a row, or a dash for nobody.
void cFEFHireStaff::ShowPerson(cFEGridGroup* grid, int row, int staff, int kind) {
    unsigned short name[128];
    char number[128];
    if (staff) {
        FormatPersonName(name, kind, staff, FENAME_INITIAL);
        grid->SetCellText(row, 0, name, FEELEMENT_TEXT);
        grid->SetCellVisible(row, 1, true);
        float rating = CLAMP(lbl_8061930C->GetStaffRating(kind, staff) * 0.01f, 0.0f, 1.0f);
        sprintf(number, "%f", rating);
        grid->SetCellText(row, 1, number, FEELEMENT_TEXT);
    } else {
        grid->SetCellText(row, 0, "--", FEELEMENT_TEXT);
        grid->SetCellVisible(row, 1, false);
    }
}

// Gives the turn to the next organization. After ten rounds the staff draft is over and the screen
// is back with the user's organization. When it is the user's turn the first open job is chosen.
void cFEFHireStaff::StartNextTurn() {
    ++mTurn;
    if (mTurn >= cSeason::Get()->GetDraft()->mStaffTurns.GetCount()) {
        mTurn = 0;
        ++mRound;
        if (mRound >= STAFF_POSITION_COUNT) {
            mIsOver = 1;
            if (mIsFinishing) {
                SetEnabled(true);
                mNavBar->SetEnabled(true);
                mNavBar->SetVisible(true);
                Get("STAFFINFOGRP", true)->SetVisible(true);
            }
            mNavBar->AddAccept(COMMAND_SIGN);
            mOrganization = lbl_8061930C->GetLabelRowWord(0);
        }
    }
    if (!mIsOver)
        mOrganization = cSeason::Get()->GetDraft()->mStaffTurns[mTurn];
    ShowOrganization(mOrganization);
    if (mOrganization == lbl_8061930C->GetLabelRowWord(0) && (!mIsFinishing || mIsOver)) {
        int openPosition = 0;
        for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT;
             ++position) {
            int field = GetStaffField(position);
            if (!lbl_8061930C->ReadPayloadReferenceByKey(field, mOrganization)) {
                openPosition = position;
                break;
            }
        }
        mPositionList->SetIndex(openPosition);
        UpdateUnsigned();
        UpdateTeamStaff();
        ShowSelectedPerson();
    }
}

// Offers to let the game fill the jobs, in the part of the franchise where that is allowed.
bool cFEFHireStaff::OnButton4(int pad) {
    if (mIsDraft && !mIsFinishing && !mIsOver) {
        OnNavBar(COMMAND_FINISH, pad);
        return true;
    }
    return false;
}
