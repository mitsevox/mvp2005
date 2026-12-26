#include "common/frontend/screens/fefviewstaff.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/picklist.h"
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
#include "common/frontend/screens/fesimprogress.h"
#include "realcore/realstd/ustr.h"

#include <string.h>
#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEFViewStaff::cFEFViewStaff(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeam = 0;
    mCell = 0;
    mPopup = 0;
    mNavBar = 0;
    mPayroll = 0;
    mBank = 0;
    mPitching = 0;
    mHitting = 0;
    mManager = 0;
    mScout = 0;
    mTrainer = 0;
    mStaff = 0;
    mName = 0;
    mPosition = 0;
    mStaffContract = 0;
    mBlackBar = 0;
    mUnk174 = 0;
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position)
        mStaffIds[position] = 0;
}

// Lists the staff of the user's club and shows the first one.
void cFEFViewStaff::OnEnter() {
    unsigned short text[512];
    cFESettings::Get()->mData.mIsContractFromStaff = 0;
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(9);
    mCell = Get("CELL", true)->AsGridGroup();
    mCell->SetHighlightsRow(true);
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    mStaff = Get("STAFF", true)->AsGroup();
    mPitching = mStaff->GetPath("PITCHING")->AsGroup();
    mHitting = mStaff->GetPath("HITTING")->AsGroup();
    mManager = mStaff->GetPath("MANAGER")->AsGroup();
    mScout = mStaff->GetPath("SCOUT")->AsGroup();
    mTrainer = mStaff->GetPath("TRAINER")->AsGroup();
    mName = mStaff->GetPath("NAME")->AsText();
    mPosition = mStaff->GetPath("POSITION")->AsText();
    mStaffContract = mStaff->GetPath("STAFFCONTRACT")->AsText();
    mStaff->SetEnabled(true);
    mPitching->SetEnabled(true);
    mHitting->SetEnabled(true);
    mManager->SetEnabled(true);
    mScout->SetEnabled(true);
    mTrainer->SetEnabled(true);
    mBlackBar = Get("BLACKBAR", true)->AsGroup();
    mPayroll = Get("PAYROLL", true)->AsText();
    mBank = Get("BANK", true)->AsText();
    FormatMoney(text, gDatabase->GetOwnerFinances()->GetLedger()->GetBalance(), 0, 3);
    mBank->SetText(text);
    cDatabaseTableManager* tables = gDatabase;
    mTeam = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, tables->GetLabelRowWord(0));
    mCell->SetRowCount(STAFF_POSITION_COUNT, false);
    mCell->Init();
    UpdateList();
    OnPicked();
    ShowMoney();
    UpdateNavBar();
}

// Has nothing of its own to do each frame.
void cFEFViewStaff::Update() {
    cFEMenuScreen::Update();
}

// Stops loading pictures.
void cFEFViewStaff::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Runs the command that was picked on the navigation bar.
void cFEFViewStaff::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoBack();
        break;
    case 1:
        GoToContract();
        break;
    case 2:
        GoToOrganization();
        break;
    }
}

// Moves up in the list of staff.
bool cFEFViewStaff::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of staff stops scrolling.
bool cFEFViewStaff::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of staff.
bool cFEFViewStaff::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of staff stops scrolling.
bool cFEFViewStaff::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Leaves the button alone.
bool cFEFViewStaff::OnPrevious(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFViewStaff::OnPreviousReleased(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFViewStaff::OnNext(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFViewStaff::OnNextReleased(int pad) {
    return false;
}

// A pick with the pointer shows the person there.
bool cFEFViewStaff::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell)
        OnPicked();
    return false;
}

// The pointer selects a person.
bool cFEFViewStaff::OnRightClick(cFEElement* element, int cell, int row, int column) {
    if (element == mCell)
        mCell->SetRow(row);
    return false;
}

// Shows the person who is now selected.
void cFEFViewStaff::OnGridMove(cFEGridGroup* grid) {
    OnPicked();
}

// Follows what the navigation bar should offer.
void cFEFViewStaff::OnEndFrame() {
    UpdateNavBar();
}

// Leaves the name alone: the layout decides.
void cFEFViewStaff::GetNextScreen(char* name) {}

// The selection in the list of staff is lit only while the screen has the controller.
void cFEFViewStaff::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// The job of the staff member who is selected in the list.
eStaffPosition cFEFViewStaff::GetSelectedPosition() {
    switch (mCell->GetRow()) {
    case 0:
        return STAFF_MLB_MANAGER;
    case 1:
        return STAFF_MINORS_MANAGER;
    case 2:
        return STAFF_MLB_HITTINGCOACH;
    case 3:
        return STAFF_MINORS_HITTINGCOACH;
    case 4:
        return STAFF_MLB_PITCHINGCOACH;
    case 5:
        return STAFF_MINORS_PITCHINGCOACH;
    case 6:
        return STAFF_MLB_SCOUT;
    case 7:
        return STAFF_MINORS_SCOUT;
    case 8:
        return STAFF_AMATEUR_SCOUT;
    case 9:
        return STAFF_TRAINER;
    }
    return STAFF_TRAINER;
}

// Lists the user's staff, one row for each job, with what each earns. A contract that is over is
// marked, and so is an open job.
void cFEFViewStaff::UpdateList() {
    unsigned short name[400];
    cDatabaseTableManager* tables = gDatabase;
    cPickListOf<int, STAFF_POSITION_COUNT> staffList;
    unsigned int organization = tables->GetLabelRowWord(0);
    mCell->SetRowCount(STAFF_POSITION_COUNT, false);
    mCell->SetRow(0);
    unsigned short money[64];
    unsigned short text[128];
    char mark[100];
    float salary = 0.0f;
    int row = 0; // nothing reads it
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        int field = GetStaffField(position);
        int kind = GetStaffKind(position);
        int staff = tables->ReadPayloadReferenceByKey(field, organization);
        mStaffIds[position] = staff;
        if (staff) {
            int years = GetStaffContractYears(kind, staff);
            sprintf(mark, "%s", years == 0 ? "!" : " ");
            mCell->SetCellText(position, 0, mark, FEELEMENT_TEXT);
            FormatPersonName(name, kind, staff, FENAME_INITIAL);
            mCell->SetCellText(position, 1, name, FEELEMENT_TEXT);
            mCell->SetCellText(position, 2, gLocale->GetText(GetStaffPositionText(position)),
                               FEELEMENT_TEXT);
            salary = GetStaffSalary(kind, staff);
            FormatMillions(money, salary);
            USTR_sprintf(text, gLocale->GetText(14493), years, money);
            mCell->SetCellText(position, 3, text, FEELEMENT_TEXT);
        } else {
            strcpy(mark, "!");
            mCell->SetCellText(position, 0, mark, FEELEMENT_TEXT);
            USTR_decodehex(name, (const unsigned char*)"--");
            mCell->SetCellText(position, 1, name, FEELEMENT_TEXT);
            mCell->SetCellText(position, 2, gLocale->GetText(GetStaffPositionText(position)),
                               FEELEMENT_TEXT);
            USTR_decodehex(text, (const unsigned char*)"-");
            mCell->SetCellText(position, 3, text, FEELEMENT_TEXT);
        }
        row++;
    }
    mCell->SetHighlighted(true);
    mCell->SetEnabled(true);
    mCell->SetVisible(true);
}

// Whether the contract of one of the user's staff is over. An open job does not count.
bool cFEFViewStaff::HasExpiredContract() {
    cDatabaseTableManager* tables = gDatabase;
    unsigned int organization = tables->GetLabelRowWord(0);
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        int field = GetStaffField(position);
        int kind = GetStaffKind(position);
        unsigned int staff = tables->ReadPayloadReferenceByKey(field, organization);
        if (staff && GetStaffContractYears(kind, staff) == 0)
            return true;
    }
    return false;
}

// Fills the card with the selected person: the face, the name, the job, the contract and the
// ratings. For an open job the card stays as it was.
void cFEFViewStaff::ShowSelectedPerson() {
    unsigned short label[128];
    unsigned short text[400];
    int position = GetSelectedPosition();
    int kind = GetStaffKind(position);
    int staff = mStaffIds[position];
    mStaff->SetVisible(true);
    if (staff) {
        cOnDemandManager::Get()->LoadPersonFaceByKey(mStaff->Get("FACE", true)->AsShape(), kind,
                                                     staff);
        FormatPersonName(text, kind, staff, FENAME_INITIAL);
        mName->SetText(text);
        mPosition->SetText(gLocale->GetText(GetStaffKindText(kind)));
        int years = GetStaffContractYears(kind, staff);
        float salary = GetStaffSalary(kind, staff);
        FormatMillions(text, salary);
        USTR_sprintf(label, gLocale->GetText(14493), years, text);
        mStaffContract->SetText(label);
        ShowRatings(position);
    }
}

// The screen cannot be left while somebody's contract is over. The button for the staff depends on where the
// screen was opened from.
void cFEFViewStaff::UpdateNavBar() {
    if (HasExpiredContract())
        mNavBar->Remove(1);
    else
        mNavBar->AddBack(0);
    if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO)
        mNavBar->Add(2, 19874, 2);
    else
        mNavBar->Add(0, 23302, 1);
}

// Shows the club's payroll and the money in the owner's bank.
void cFEFViewStaff::ShowMoney() {
    unsigned short text[128];
    cDatabaseTableManager* tables = gDatabase;
    float payroll = tables->GetPayroll(tables->GetLabelRowWord(0));
    FormatMoney(text, payroll, 0, 3);
    mPayroll->SetText(text);
    float balance = tables->GetOwnerFinances()->GetLedger()->GetBalance();
    FormatMoney(text, balance, 0, 3);
    mBank->SetText(text);
    mBlackBar->SetVisible(true);
}

// Another team was chosen: lists its staff and shows the selected person.
void cFEFViewStaff::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mStaff) {
        UpdateList();
        ShowSelectedPerson();
    }
}

// Leaves the staff for the screen it was opened from. In the off-season that needs an answer first.
void cFEFViewStaff::GoBack() {
    cFEScreenName name;
    if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO) {
        name = "BACK_ORGINFO";
        cFESettings::Get()->mData.mIsContractFromStaff = 0;
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else {
        if (cSeason::Get()->IsOffseason()) {
            AskContinue();
        } else {
            name = "BACK";
            cFESettings::Get()->mData.mIsContractFromStaff = 0;
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
}

// Asks before going on, in other words when somebody's contract is over.
void cFEFViewStaff::AskContinue() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnContinueAnswer, 0, HasExpiredContract() ? 23721 : 23941, 2, -1, 1, 1001,
               1000, 0, 0, 0, 0);
    popup->Open();
}

// The question was answered: goes on with the off-season, unless the user wants to stay.
void cFEFViewStaff::OnContinueAnswer(int choice, cFEMenuScreen* owner) {
    cFEFViewStaff* screen = (cFEFViewStaff*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        cSeason::Get()->Resume(1);
        cSeason::Get()->UpdateFrame();
        cFESettings::Get()->mData.mIsContractFromStaff = 0;
        screen->WaitForNextStage();
        break;
    }
}

// Waits for the part of the off-season that comes next.
void cFEFViewStaff::WaitForNextStage() {
    FrontendAudio::Get()->Play(157);
    cFESimProgress* simProgress = (cFESimProgress*)cFEManager::Get()->GetScreen("SIMPROGRESS");
    simProgress->SetEndCallback(OnSimulationDone);
    simProgress->WaitForNextStage();
}

// The days are over: goes back to the off-season.
void cFEFViewStaff::OnSimulationDone(int cancelled, int value) {
    cFEFViewStaff* screen = (cFEFViewStaff*)cFEManager::Get()->GetScreen("FVIEWSTAFF");
    cFEScreenName name;
    name = "OS_BACK";
    cFEManager::Get()->GoToScreen(name.mText, screen);
}

// Goes to the screen that makes a new contract with the selected person, or hires someone for an
// open job.
void cFEFViewStaff::GoToContract() {
    unsigned int organization = gDatabase->GetLabelRowWord(0);
    int field = GetStaffField(mCell->GetRow());
    unsigned int staff = gDatabase->ReadPayloadReferenceByKey(field, organization);
    cFESettings::Get()->mData.mContractStaff = staff;
    cFEScreenData& data = cFESettings::Get()->mData;
    data.mContractPosition = mCell->GetRow();
    cFESettings::Get()->mData.mIsContractFromStaff = 1;
    cFEScreenName name;
    name = "RESIGN";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Opens the screen about the organization.
void cFEFViewStaff::GoToOrganization() {
    cFEScreenName name;
    name = "ORGINFO";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Shows the ratings of the person who has a job. Each kind of job has its own.
void cFEFViewStaff::ShowRatings(int position) {
    char number[16];
    mPitching->SetVisible(false);
    mHitting->SetVisible(false);
    mManager->SetVisible(false);
    mScout->SetVisible(false);
    mTrainer->SetVisible(false);
    cDatabaseTableManager* tables = gDatabase;
    unsigned int organization = tables->GetLabelRowWord(0);
    int staff = tables->ReadPayloadReferenceByKey(GetStaffField(position), organization);
    switch (position) {
    case STAFF_MLB_MANAGER:
    case STAFF_MINORS_MANAGER:
        mManager->SetVisible(true);
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_PITCHING, staff));
        mManager->GetPath("CELL1/X1Y0/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_HITTING, staff));
        mManager->GetPath("CELL1/X1Y1/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_FIELDING, staff));
        mManager->GetPath("CELL1/X1Y2/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable0IntByKey(MANAGER_BASERUNNING, staff));
        mManager->GetPath("CELL1/X1Y3/TX1")->AsText()->SetText(number);
        break;
    case STAFF_MLB_PITCHINGCOACH:
    case STAFF_MINORS_PITCHINGCOACH:
        mPitching->SetVisible(true);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_CONTROL, staff));
        mPitching->GetPath("CELL1/X1Y0/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_CONTACT, staff));
        mPitching->GetPath("CELL1/X1Y1/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_BUNTING, staff));
        mPitching->GetPath("CELL1/X1Y2/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_2, staff));
        mPitching->GetPath("CELL1/X1Y3/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_3, staff));
        mPitching->GetPath("CELL1/X1Y4/TX1")->AsText()->SetText(number);
        break;
    case STAFF_MLB_HITTINGCOACH:
    case STAFF_MINORS_HITTINGCOACH:
        mHitting->SetVisible(true);
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_POWER, staff));
        mHitting->GetPath("CELL1/X1Y0/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_CONTACT, staff));
        mHitting->GetPath("CELL1/X1Y1/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_BUNTING, staff));
        mHitting->GetPath("CELL1/X1Y2/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable1IntByKey(HITTINGCOACH_DISCIPLINE, staff));
        mHitting->GetPath("CELL1/X1Y3/TX1")->AsText()->SetText(number);
        break;
    case STAFF_MLB_SCOUT:
    case STAFF_MINORS_SCOUT:
    case STAFF_AMATEUR_SCOUT:
        mScout->SetVisible(true);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_HITTING, staff));
        mScout->GetPath("CELL1/X1Y0/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_PITCHING, staff));
        mScout->GetPath("CELL1/X1Y1/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_BASERUNNING, staff));
        mScout->GetPath("CELL1/X1Y2/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_FIELDING, staff));
        mScout->GetPath("CELL1/X1Y3/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable3IntByKey(SCOUT_POTENTIAL, staff));
        mScout->GetPath("CELL1/X1Y4/TX1")->AsText()->SetText(number);
        break;
    case STAFF_TRAINER:
        mTrainer->SetVisible(true);
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_RECOVERY, staff));
        mTrainer->GetPath("CELL1/X1Y0/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_DURABILITY, staff));
        mTrainer->GetPath("CELL1/X1Y1/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_ARMSTRENGTH, staff));
        mTrainer->GetPath("CELL1/X1Y2/TX1")->AsText()->SetText(number);
        sprintf(number, "%d", tables->ReadTable4IntByKey(TRAINER_LEGSTRENGTH, staff));
        mTrainer->GetPath("CELL1/X1Y3/TX1")->AsText()->SetText(number);
        break;
    }
}

// Shows the person who was picked.
void cFEFViewStaff::OnPicked() {
    ShowSelectedPerson();
}
