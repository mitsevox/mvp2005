#include "common/frontend/screens/feffreeagentsign.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/freeagents.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feautocomplete.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/frontend/screens/fesimprogress.h"
#include "realcore/realstd/ustr.h"
#include "common/audio/audio.h"

// Starts with nothing looked up or chosen.
cFEFFreeAgentSign::cFEFFreeAgentSign(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
    mStatus = 0;
    mRound = 1;
    mOffers = 0;
}

// Starts with the first round, or goes on with the round that the settings remember.
void cFEFFreeAgentSign::OnEnter() {
    cFEMenuScreen::OnEnter();
    mOffers = cSeason::Get()->mData.mOffers;
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAccept();
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
    topBar->Get("LEAGUESG", true)->SetVisible(false);
    topBar->Get("LEAGUESG", true)->SetEnabled(false);
    cFESettings::Get()->mData.SetUnk600(0);
    mCell = Get("CELL", true)->AsGridGroup();
    mStatus = Get("STATUS", true)->AsText();
    cFEScreenData& data = cFESettings::Get()->mData;
    if (cFESettings::Get()->mStamp == FE_STAMP_FREEAGENTSIGN_FIRST_TIME_IN)
        data.mFreeAgentRound = mRound;
    else
        mRound = data.mFreeAgentRound;
    UpdateMenu();
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    ShowRosterRequirements(organization, Get("REQUIREMENTS", true)->AsGroup());
}

// While a round is played, one step of it is done in every fifth frame.
void cFEFFreeAgentSign::Update() {
    cFEMenuScreen::Update();
    if (mOffers->IsPlaying() && cFEManager::sFrameCount % 5 == 0)
        mOffers->Update();
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFFreeAgentSign::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mCell->SetHighlighted(true);
    else
        mCell->SetHighlighted(false);
}

// Runs the command of a row: the next round, one of the screens, or the end of the signings.
void cFEFFreeAgentSign::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 5:
        AskContinue();
        break;
    case 6:
        AskEndSigning();
        break;
    case 0:
        PlayNextRound();
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    default:
        name = Get("CELL", true)
                   ->AsGridGroup()
                   ->GetSelectedCell()
                   ->GetType(FEELEMENT_TEXT_BUTTON, true)
                   ->mName;
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
}

// Shows which round it is. After the last one row 0, which plays the next, row 2 and row 5 are
// turned off. Row 1, the offers, is on only while there are some.
void cFEFFreeAgentSign::UpdateMenu() {
    if (mRound < cFreeAgentOffers::kLastRound) {
        unsigned short text[50];
        USTR_sprintf(text, lbl_8061977C->GetText(16798), mRound, cFreeAgentOffers::kLastRound - 1);
        mStatus->SetText(text);
        mCell->SetRowEnabled(0, true);
        mCell->SetRowEnabled(2, true);
        mCell->SetRowEnabled(5, true);
    } else {
        mStatus->SetTextId(16727);
        mCell->SetRowEnabled(0, false);
        mCell->SetRowEnabled(2, false);
        mCell->SetRowEnabled(5, false);
    }
    mCell->SetRowEnabled(1, mOffers->GetCount() != 0);
}

// Plays the round to its end. When players have answered, a message says so and what the roster
// still needs is counted again.
void cFEFFreeAgentSign::CheckRequirements() {
    UpdateMenu();
    while (mOffers->GetStage() != cFreeAgentOffers::STAGE_DONE)
        mOffers->Update();
    if (mOffers->HasAnswers()) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        popup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay, 18304, 1, -1, 1, 9950, 0,
                   0, 0, 0, false);
        popup->Open();
        unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
        ShowRosterRequirements(organization, Get("REQUIREMENTS", true)->AsGroup());
    }
}

// Asks whether to go on with the signings.
void cFEFFreeAgentSign::AskContinue() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnContinueAnswer, 0, 18098, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to AskContinue. When the season waits for the free agents, the clubs sign the rest of
// them first.
void cFEFFreeAgentSign::OnContinueAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        if (cSeason::Get()->mStop == SEASON_STOP_FREE_AGENTS) {
            AskToFinish(owner);
        } else {
            cFEScreenName name;
            name = "DONE";
            cFEManager::Get()->GoToScreen(name.mText, owner);
            cSeason::Get()->mData.mOffers->Clear();
        }
        break;
    }
}

// Asks whether to end the signings; the days until then are simulated.
void cFEFFreeAgentSign::AskEndSigning() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnEndSigningAnswer, 0, 18502, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to AskEndSigning. The free agents are passed on to the clubs, or the off-season goes on;
// an owner does that later.
void cFEFFreeAgentSign::OnEndSigningAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        if (cSeason::Get()->mStop == SEASON_STOP_FREE_AGENTS) {
            cSeason::Get()->PassOnFreeAgents();
            AskToFinish(owner);
        } else {
            if (!cFESettings::Get()->IsOwner()) {
                ((cFEFFreeAgentSign*)owner)->WaitForNextStage();
            } else {
                cFEScreenName name;
                name = "DONE";
                cFEManager::Get()->GoToScreen(name.mText, owner);
            }
            cSeason::Get()->mData.mOffers->Clear();
        }
        break;
    }
}

// Asks, with the AUTOCOMPLETE screen, to let the game sign the free agents.
void cFEFFreeAgentSign::AskToFinish(cFEMenuScreen* screen) {
    ((cFEAutoComplete*)cFEManager::Get()->GetScreen("AUTOCOMPLETE"))
        ->Start(SEASON_STOP_FREE_AGENTS, screen, OnFinished);
}

// Leaves the free agents and clears the offers the clubs have made.
void cFEFFreeAgentSign::OnFinished(cFEMenuScreen* screen) {
    cFEScreenName name;
    name = "DONE";
    cFEManager::Get()->GoToScreen(name.mText, screen);
    cSeason::Get()->mData.mOffers->Clear();
}

// Has the clubs make their offers of the next round.
void cFEFFreeAgentSign::PlayNextRound() {
    FrontendAudio::Get()->Play(157);
    ++mRound;
    cFESettings::Get()->mData.mFreeAgentRound = mRound;
    mOffers->StartRound(mRound);
    cFESimProgress* simProgress = (cFESimProgress*)cFEManager::Get()->GetScreen("SIMPROGRESS");
    simProgress->SetEndCallback(OnFreeAgentsDone);
    simProgress->WaitForFreeAgents();
}

// The clubs have made their offers: checks the teams again.
void cFEFFreeAgentSign::OnFreeAgentsDone(int cancelled, int value) {
    ((cFEFFreeAgentSign*)cFEManager::Get()->GetScreen("FFREEAGENTSIGN"))->CheckRequirements();
}

// Waits for the part of the off-season that comes next.
void cFEFFreeAgentSign::WaitForNextStage() {
    FrontendAudio::Get()->Play(157);
    cFESimProgress* simProgress = (cFESimProgress*)cFEManager::Get()->GetScreen("SIMPROGRESS");
    simProgress->SetEndCallback(OnSimulationDone);
    simProgress->WaitForNextStage();
}

// The days are over: goes on to the screen that the layout calls DONE.
void cFEFFreeAgentSign::OnSimulationDone(int cancelled, int value) {
    cFEFFreeAgentSign* screen = (cFEFFreeAgentSign*)cFEManager::Get()->GetScreen("FFREEAGENTSIGN");
    cFEScreenName name;
    name = "DONE";
    cFEManager::Get()->GoToScreen(name.mText, screen);
}

// Moves up in the menu.
bool cFEFFreeAgentSign::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFFreeAgentSign::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFFreeAgentSign::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFFreeAgentSign::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick in the menu runs the command with the number of its row.
bool cFEFFreeAgentSign::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell) {
        OnNavBar(row, 0);
        return true;
    }
    return false;
}

// Runs the command of the selected row.
bool cFEFFreeAgentSign::OnAccept(int pad) {
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}
