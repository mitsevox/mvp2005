#include "common/frontend/screens/fefmgrdecision.h"

#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/frontend/screens/fesimprogress.h"

#include <string.h>

// Settles whose turn it is when nobody has been chosen yet.
void cFEFMgrDecision::Init() {
    cFEMenuScreen::Init();
    if (!cFESettings::Get()->mData.GetUnk644())
        cFESettings::Get()->mData.SetUnk644ToCurrent();
}

// The bar at the right is left. EA has this function here and not with the rest of its class.
void cFEFRightBar::OnExit() {
    ((cFEFRightBar*)cFEManager::Get()->FindScreen("FRIGHTBAR"))->SetUnk144(1);
}

// Opens the screen that plays the days, for the day that is on.
void cFEFMgrDecision::Unk8046D9E8() {
    mSimulation->Unk80470710(0);
}

// The day changed: writes the new date.
void cFEFMgrDecision::OnDayChanged(int day) {
    UpdateDates();
}

// Has nothing of its own to do each frame.
void cFEFMgrDecision::Update() {
    cFEMenuScreen::Update();
}

// Moves down in the menu.
bool cFEFMgrDecision::OnDown(int pad) {
    mFranchiseGrid->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFMgrDecision::OnDownReleased(int pad) {
    mFranchiseGrid->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFMgrDecision::OnUp(int pad) {
    mFranchiseGrid->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFMgrDecision::OnUpReleased(int pad) {
    mFranchiseGrid->OnUpReleased();
    return true;
}

// Asks before the franchise is left.
bool cFEFMgrDecision::OnBack(int pad) {
    AskToQuit();
    return true;
}

// Says what is wrong with the roster of a club and asks whether the computer is to put it right.
void cFEFMgrDecision::AskFixRoster(int team, int problem) {
    unsigned short text[1000];
    FormatRosterProblem(team, problem, text);
    AppendText(text, lbl_8061977C->GetText(17617));
    mUnk134 = team;
    mPopup->SetOpenSound(1);
    mPopup->Set(this, Unk8046E2A8, 0, text, 2, -1, 1, lbl_8061977C->GetText(1001),
                lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Asks one more question before the day begins. Both answers go on with it; the first also turns an
// option of the saved game off.
void cFEFMgrDecision::AskBeforeDay() {
    mPopup->SetOpenSound(0);
    mPopup->Set(this, Unk8046E354, 0, 19790, 2, -1, 1, 1000, 1001, 0, 0, 0, 0);
    mPopup->Open();
}

// Asks what to do about the rosters before the day begins: leave them to the user, or have the
// computer set them.
void cFEFMgrDecision::AskRosters() {
    mPopup->SetOpenSound(0);
    mPopup->Set(this, Unk8046E39C, 0, 23752, 3, -1, 1, 1000, 1001, 19878, 0, 0, 0);
    mPopup->Open();
}

// Remembers who pressed the button, and runs the selected command.
bool cFEFMgrDecision::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    Unk8046DC84();
    return true;
}

// The pointer runs the command it is on, if that is on offer.
bool cFEFMgrDecision::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element != mFranchiseGrid)
        return false;
    if (mFranchiseGrid->GetCell(column, value)->mEnabled) {
        Unk8046DC84();
        return true;
    }
    return false;
}

// Asks whether to leave the season, in the words of the mode that is played.
void cFEFMgrDecision::AskToQuit() {
    int textId = 8;
    if (cFESettings::Get()->IsDynasty()) {
        textId = 20410;
    } else if (cFESettings::Get()->IsOwner()) {
        textId = 22336;
    }
    mPopup->SetOpenSound(1);
    mPopup->Set(this, Unk8046EC60, MayNotLeave, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether to simulate the playoffs.
void cFEFMgrDecision::AskSimulatePlayoffs() {
    mPopup->SetOpenSound(1);
    mPopup->Set(this, Unk8046EFB8, 0, 14610, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether to go on once the regular season is over.
void cFEFMgrDecision::AskEndSeason() {
    mPopup->SetOpenSound(1);
    mPopup->Set(this, Unk8046ED34, 0, 14802, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// The same once the playoffs are over.
void cFEFMgrDecision::AskEndPlayoffs() {
    mPopup->SetOpenSound(1);
    mPopup->Set(this, Unk8046ED34, 0, 14791, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Simulates the playoffs and shows how they ended.
void cFEFMgrDecision::SimulatePlayoffs() {
    SetNextScreen("PLAYOFFEND");
    mSimulation->PlayToYearEnd(0, 1, -1);
}

// Has the days up to the next game of the user simulated.
void cFEFMgrDecision::Unk8046F048() {
    mSimulation->PlaySchedule(0, 1, 2, -1);
}

// Has one day simulated.
void cFEFMgrDecision::Unk8046F07C() {
    mSimulation->PlayNextGame(0, 1, 1, -1);
}

// Goes on to the off-season of the mode that is played.
void cFEFMgrDecision::StartOffseason() {
    if (cFESettings::Get()->IsDynasty())
        SetNextScreen("OFFSEASON");
    else
        SetNextScreen("OM_OFFSEASON");
    SetUnk130(1);
    mSimulation->PlayOffseason();
}

// Goes on to the playoffs.
void cFEFMgrDecision::StartPlayoffs() {
    SetNextScreen("BEGINPLAYOFFS");
    SetUnk130(1);
    mSimulation->PlayRegularSeason();
}

// Simulates what is left and shows how the players have come on.
void cFEFMgrDecision::ShowPlayerProgress() {
    SetNextScreen("PLAYERPROGRESS");
    SetUnk130(1);
    mSimulation->Unk8049A7E4();
}

// Finds the popup that plays the days and the one that asks.
void cFEFMgrDecision::FindPopups() {
    mSimulation = (cFESimProgress*)cFEManager::Get()->FindScreen("SIMPROGRESS");
    mSimulation->SetEndCallback(OnSimulationDone);
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    mPopup->SetOpenSound(0);
}

// The simulation is over: goes on unless it was started with the value 0, and to the end of the
// season when that was the last day of a dynasty.
void cFEFMgrDecision::OnSimulationDone(int cancelled, int value) {
    cFEFMgrDecision* screen = (cFEFMgrDecision*)cFEManager::Get()->GetScreen("FMGRDECISION");
    if (value) {
        if (cFESettings::Get()->IsDynasty()) {
            cFEScreenName name;
            screen->GetNextScreen(name.mText);
            if (!strcmp(name.mText, "ENDDAY") && cSeason::Get()->IsRegularSeasonOver())
                screen->SetNextScreen("SEASONEND");
        }
        cFEManager::Get()->GoToNextScreen(screen);
    }
}

// Picks the screen to go on to; 0 keeps the one picked before.
void cFEFMgrDecision::SetNextScreen(const char* name) {
    if (name)
        strncpy(mNextScreen, name, sizeof(mNextScreen));
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFMgrDecision::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mFranchiseGrid->SetHighlighted(enabled);
}

// The first command opens the profiles.
void cFEFMgrDecision::OnNavBar(int command, int pad) {
    if (!command) {
        cFEScreenName name;
        name = "PROFILES";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Offers the user profile on the navigation bar.
void cFEFMgrDecision::Unk290() {
    AddProfileButton((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"), 0);
}
