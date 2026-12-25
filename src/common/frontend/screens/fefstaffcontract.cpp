#include "common/frontend/screens/fefstaffcontract.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/season.h"
#include "common/database/staff.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/festaffinfobar.h"
#include "realcore/realstd/ustr.h"

// Has no state of its own.
cFEFStaffContract::cFEFStaffContract(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Takes the person and the job from the settings and sets the range of the offer. Only somebody
// who already has the job can be released.
void cFEFStaffContract::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFEMoviePlayer::Get()->Pause(1, 1);
    cDatabaseTableManager* tables = lbl_8061930C;
    mPayroll = Get("PAYROLL", true)->AsText();
    mBank = Get("BANK", true)->AsText();
    mSalaryList = Get("SALARY", true)->AsTextList();
    mTermList = Get("TERM", true)->AsTextList();
    mCell = Get("CELL", true)->AsGridGroup();
    mAsking1 = Get("ASKING1", true)->AsText();
    mAsking2 = Get("ASKING2", true)->AsText();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mTeam = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, tables->GetLabelRowWord(0));
    mStaff = cFESettings::Get()->mData.mContractStaff;
    mPosition = cFESettings::Get()->mData.mContractPosition;
    int field = GetStaffField(mPosition);
    bool canRelease =
        lbl_8061930C->ReadPayloadReferenceByKey(field, tables->GetLabelRowWord(0)) == mStaff;
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    mCell->SetCellEnabled(3, 0, canRelease);
    mCell->SetCellVisible(3, 0, canRelease);
    float base = tables->GetStaffSalaryBase();
    float step = tables->GetStaffSalaryStep();
    float highest = base + step * 127.0f;
    float lowest = base;
    float limit = highest;
    limit = tables->GetStaffSalary(tables->GetStaffSalarySteps(limit));
    mSalaryList->SetRange(lowest, limit, step, "$");
    mTermList->SetRange(1.0f, 7.0f, 1.0f, "%.0f Y");
    mStaffInfoBar = (cFEStaffInfoBar*)cFEManager::Get()->FindScreen("STAFFINFOBAR");
    mStaffInfoBar->ShowStaff(0, mPosition, mStaff, mPosition, 0, 1, 0, 0, 0, 0, 0);
    mStaffInfoBar->SelectSide(1);
    FillStatusList();
    ShowDemands();
    ShowMoney();
}

// Runs the command that was picked on the navigation bar. The accept button signs or releases the
// person, depending on which of the two it stands on.
void cFEFStaffContract::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoBack();
        break;
    case 1:
        MakeOffer();
        break;
    case 2:
        AskToRelease();
        break;
    case 3:
        int button = GetSelectedButton();
        if (button == BUTTON_SIGN) {
            OnNavBar(1, pad);
        } else if (button == BUTTON_RELEASE) {
            OnNavBar(2, pad);
        }
        break;
    }
}

// Moves up in the list of terms.
bool cFEFStaffContract::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of terms.
bool cFEFStaffContract::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of terms.
bool cFEFStaffContract::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of terms.
bool cFEFStaffContract::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// The selection in the list of terms is lit only while the screen has the controller.
void cFEFStaffContract::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Leaves the screen.
void cFEFStaffContract::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Makes the offer: hires the person, or gives one who already has the job a new contract. The
// answer comes at once.
void cFEFStaffContract::MakeOffer() {
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int organization = tables->GetLabelRowWord(0);
    cStaffDemands* demands = cSeason::Get()->GetStaffDemands();
    float salary = mSalaryList->GetNumber();
    unsigned int years = mTermList->GetNumber();
    unsigned int holder = tables->ReadPayloadReferenceByKey(GetStaffField(mPosition), organization);
    cStaffOffer offer;
    offer.mSalary = salary;
    offer.mYears = years;
    unsigned short text[256];
    if (demands->IsAcceptable(organization, mStaff, mPosition, salary, years, 0.0f)) {
        int result;
        if (!holder)
            result = tables->HireStaff(mStaff, organization, mPosition, &offer, &offer, &offer);
        else
            result = tables->ExtendStaffContract(mStaff, mPosition, &offer, &offer, &offer,
                                                 organization);
        if (result == HIRING_DONE) {
            USTR_strcpy(text, lbl_8061977C->GetText(7258));
            mPopup->Set(this, OnSigned, cFEPopup::MayAlwaysStay, text, 1, -1, 1,
                        lbl_8061977C->GetText(9950), 0, 0, 0, 0, false);
            mPopup->Open();
        }
    } else {
        USTR_strcpy(text, lbl_8061977C->GetText(7259));
        mPopup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay, text, 1, -1, 1,
                    lbl_8061977C->GetText(9950), 0, 0, 0, 0, false);
        mPopup->Open();
    }
}

// Asks whether to let the member of the staff go.
void cFEFStaffContract::AskToRelease() {
    unsigned short text[256];
    unsigned short name[64];
    FormatPersonName(name, GetStaffKind(mPosition), mStaff, FENAME_INITIAL);
    USTR_substitute(text, lbl_8061977C->GetText(6727), name);
    mPopup->Set(this, OnReleaseAnswer, cFEPopup::MayAlwaysStay, text, 2, -1, 1,
                lbl_8061977C->GetText(1001), lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Shows what the person asks for, and starts the offer from that.
void cFEFStaffContract::ShowDemands() {
    float salary;
    unsigned int years;
    unsigned short text[100];
    unsigned short format[16];
    cStaffDemands* demands = cSeason::Get()->GetStaffDemands();
    demands->Ask(lbl_8061930C->GetLabelRowWord(0), mStaff, mPosition, &salary, &years, 0);
    FormatMillions(text, salary);
    mAsking1->SetText(text);
    USTR_decodehex(format, (const unsigned char*)"%d Years");
    USTR_sprintf(text, format, years);
    mAsking2->SetText(text);
    mSalaryList->SetNumber(mSalaryList->GetLastNumber() < salary ? mSalaryList->GetLastNumber()
                                                                 : salary);
    mTermList->SetNumber(years);
}

// Shows how much money the club has and its payroll.
void cFEFStaffContract::ShowMoney() {
    unsigned short text[64];
    float balance = lbl_8061930C->GetOwnerFinances()->GetLedger()->GetBalance();
    FormatMoney(text, balance, 0, 3);
    mBank->SetText(text);
    cDatabaseTableManager* tables = lbl_8061930C;
    float payroll = tables->GetPayroll(tables->GetLabelRowWord(0));
    FormatMoney(text, payroll, 0, 3);
    mPayroll->SetText(text);
}

// Does nothing.
void cFEFStaffContract::FillStatusList() {}

// The message about the new contract was closed: shows the person with it and goes back.
void cFEFStaffContract::OnSigned(int choice, cFEMenuScreen* owner) {
    cFEFStaffContract* screen = (cFEFStaffContract*)owner;
    if (screen) {
        int position = cFESettings::Get()->mData.mContractPosition;
        unsigned int staff = cFESettings::Get()->mData.mContractStaff;
        screen->mStaffInfoBar->ShowStaff(
            0, position, staff, cFESettings::Get()->mData.mContractPosition, 0, 1, 0, 0, 0, 0, 0);
        screen->GoBack();
    }
}

// The answer to the question about the release.
void cFEFStaffContract::OnReleaseAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1: {
        cDatabaseTableManager* tables = lbl_8061930C;
        tables->ReleaseStaff(cFESettings::Get()->mData.mContractStaff, tables->GetLabelRowWord(0));
        cFEScreenName name;
        name = "STAFF_RELEASE";
        cFEManager::Get()->GoToScreen(name.mText, 0);
        break;
    }
    }
}

// Which cell is selected: the salary, the term or one of the two buttons. The numbers are the ones
// of the players' contracts.
int cFEFStaffContract::GetSelectedButton() {
    cFEGroup* group = mCell->GetSelectedCell();
    if (group->Find("SALARY", true))
        return BUTTON_SALARY;
    if (group->Find("TERM", true))
        return BUTTON_TERM;
    if (group->Find("RESIGNPLAYERST", true))
        return BUTTON_SIGN;
    // The last button is what is left, whether or not it is found.
    if (group->Find("RELEASEPLAYERST", true))
        return BUTTON_RELEASE;
    return BUTTON_RELEASE;
}

// Whether one of the two buttons is selected and not a part of the offer.
bool cFEFStaffContract::IsOnButton(cFEElement* element) {
    switch (GetSelectedButton()) {
    case BUTTON_SIGN:
    case BUTTON_RELEASE:
        return true;
    default:
        return false;
    }
}

// The accept button is offered only on a row with a button.
void cFEFStaffContract::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        if (IsOnButton(grid))
            mNavBar->Add(0, 16, 3);
        else
            mNavBar->Remove(0);
    }
}

// A pick with the pointer: signs or releases the person when it is on one of those two buttons.
bool cFEFStaffContract::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell && IsOnButton(element)) {
        OnNavBar(3, 0);
        return true;
    }
    return false;
}
