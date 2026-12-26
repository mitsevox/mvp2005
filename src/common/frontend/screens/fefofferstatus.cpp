#include "common/frontend/screens/fefofferstatus.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/freeagents.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/audio/audio.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/frontend/screens/fetbplayerinfo.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// The texts for what became of an offer.
namespace {
const int sOfferStatusTexts[OFFER_ACCEPTED + 1] = {18300, 18301, 18302};
}  // namespace

// Starts with nothing looked up or chosen.
cFEFOfferStatus::cFEFOfferStatus(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTbPlayerInfo = 0;
    mPlayerInfoBar = 0;
    mNavBar = 0;
    mCell = 0;
}

// Lists the user's offers under the roster's requirements, and shows the payroll and what is left of
// the budget when the franchise is played with one.
void cFEFOfferStatus::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mTbPlayerInfo = (cFETbPlayerInfo*)cFEManager::Get()->GetScreen("TBPLAYERINFO");
    UpdateNavBar();
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
    topBar->Get("LEAGUESG", true)->SetVisible(false);
    topBar->Get("LEAGUESG", true)->SetEnabled(false);
    mCell = Get("CELL", true)->AsGridGroup();
    ShowOffers();

    unsigned short text[128];
    cDatabaseTableManager* tables = gDatabase;
    unsigned int organization = tables->GetLabelRowWord(0);
    if (tables->GetSavedGameOptions()->mUsesBudget == 1) {
        float payroll = tables->GetPayroll(organization);
        FormatMoney(text, payroll, 0, 3);
        Get("PAYROLL", true)->AsText()->SetText(text);
        float money = tables->GetMoneyLeft(organization);
        FormatMoney(text, money, 0, 3);
        Get("BLACKBAR", true)->AsGroup()->Get("BANK", true)->AsText()->SetText(text);
        float budget = payroll + money;
        FormatMoney(text, budget, 0, 3);
        Get("BUDGET", true)->AsText()->SetText(text);
    } else {
        Get("BLACKBAR", true)->SetVisible(false);
    }
    ShowRosterRequirements(organization, Get("REQUIREMENTS", true)->AsGroup());
}

// Fills the list: each player's position, name, overall rating, what became of the offer, and the
// offer itself. An empty list is hidden.
void cFEFOfferStatus::ShowOffers() {
    cDatabaseTableManager* tables = gDatabase;
    cFreeAgentOffers* offers = cSeason::Get()->mData.mOffers;
    unsigned short ratingFormat[32];
    USTR_frombytes(ratingFormat, (const unsigned char*)"%f");
    int count = offers->GetCount();
    mCell->SetRowCount(count, false);
    mCell->Init();
    if (count) {
        for (int i = 0; i < count; ++i) {
            unsigned int player = offers->GetPlayer(i);
            mCell->SetCellText(i, 0, " ", FEELEMENT_TEXT);
            mCell->SetCellText(i, 1,
                               GetPositionName(tables->ReadAuxiliaryIntByKey(
                                   PLAYERATTRIB_PRIMARY_POSITION, player)),
                               FEELEMENT_TEXT);
            unsigned short text[128];
            FormatPlayerName(text, player, FENAME_INITIAL);
            mCell->SetCellText(i, 2, text, FEELEMENT_TEXT);
            char ratingText[100];
            float rating = GetOverallRating(GetPlayerOverall(player, 0));
            sprintf(ratingText, "%f", rating);
            mCell->SetCellText(i, 3, ratingText, FEELEMENT_TEXT);
            int status = offers->GetStatus(i);
            cContract contract = offers->GetUserContract(i);
            const unsigned short* statusText = gLocale->GetText(sOfferStatusTexts[status]);
            mCell->SetCellText(i, 4, statusText, FEELEMENT_TEXT);
            unsigned short format[32];
            USTR_frombytes(format, (const unsigned char*)"%d");
            unsigned short years[32];
            USTR_sprintf(years, format, contract.mYears);
            unsigned short money[32];
            FormatMoney(money, contract.mSalary, 0, 3);
            USTR_substitute2(text, gLocale->GetText(18303), years, money);
            mCell->SetCellText(i, 5, text, FEELEMENT_TEXT);
        }
        mCell->SetHighlighted(true);
        mCell->SetEnabled(true);
        mCell->SetVisible(true);
    } else {
        mCell->SetHighlighted(false);
        mCell->SetEnabled(false);
        mCell->SetVisible(false);
    }
    mCell->SetColumn(3);
    ShowPlayer();
}

// Shows the selected player at the top of the screen.
void cFEFOfferStatus::ShowPlayer() {
    int row = mCell->GetRow();
    if (row >= 0) {
        unsigned int player = cSeason::Get()->mData.mOffers->GetPlayer(row);
        mTbPlayerInfo->ShowPlayer(player, true, ALL_STAT_SPLITS, true, false, 1, false);
    }
}

// Offers what can be done with the selected offer: look at the player, or stop looking, and make
// another offer or withdraw this one while the player is still thinking about it.
void cFEFOfferStatus::UpdateNavBar() {
    cFreeAgentOffers* offers = cSeason::Get()->mData.mOffers;
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    if (offers->GetCount() && mPlayerInfoBar) {
        if (!mPlayerInfoBar->GetPlayer1())
            mNavBar->Add(3, 6703, COMMAND_SHOW_PLAYER);
        else
            mNavBar->Add(3, 14242, COMMAND_HIDE_PLAYER);
    } else {
        mNavBar->Remove(3);
    }
    if (mCell && mCell->GetRowCount() > 0 && offers->GetStatus(mCell->GetRow()) == OFFER_OPEN) {
        mNavBar->Add(0, 7256, COMMAND_OFFER);
        mNavBar->Add(2, 16749, COMMAND_WITHDRAW);
    } else {
        mNavBar->Remove(2);
        mNavBar->Remove(0);
    }
}

// Runs the command that was picked on the navigation bar.
void cFEFOfferStatus::OnNavBar(int command, int pad) {
    cFEScreenName name;
    cFreeAgentOffers* offers = cSeason::Get()->mData.mOffers;
    int row = mCell->GetRow();
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_OFFER: {
        cFEScreenData& data = cFESettings::Get()->mData;
        data.mContractPlayer = offers->GetPlayer(row);
        name = "OFFER";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_WITHDRAW: {
        FrontendAudio::Get()->Play(157);
        cContract contract;
        contract.mSalary = 0.0f;
        contract.mYears = 0;
        offers->WithdrawOffer(offers->GetPlayer(row), gDatabase->GetLabelRowWord(0));
        ShowOffers();
        ShowPlayer();
        break;
    }
    case COMMAND_SHOW_PLAYER: {
        int selected = mCell->GetRow();
        if (selected >= 0) {
            cFreeAgentOffers* list = cSeason::Get()->mData.mOffers;
            mCell->SetHighlighted(true);
            mPlayerInfoBar->ShowPlayers(list->GetPlayer(selected), 0, false, STATS_LAST_YEAR, 0, 0,
                                        true, true, true, false);
            mPlayerInfoBar->SelectSide(0, false);
            mPlayerInfoBar->ShowArrows(0, mCell->GetRowCount() > 1);
            mNavBar->Add(3, 14242, COMMAND_HIDE_PLAYER);
            FrontendAudio::Get()->Play(163);
        }
        break;
    }
    case COMMAND_HIDE_PLAYER:
        mPlayerInfoBar->SetPlayer1(0);
        mNavBar->Add(3, 6703, COMMAND_SHOW_PLAYER);
        FrontendAudio::Get()->Play(163);
        break;
    }
}

// Moves up in the list of offers.
bool cFEFOfferStatus::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of offers stops scrolling.
bool cFEFOfferStatus::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of offers.
bool cFEFOfferStatus::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of offers stops scrolling.
bool cFEFOfferStatus::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The pointer picks an offer and opens it.
bool cFEFOfferStatus::OnRightClick(cFEElement* element, int cell, int row, int column) {
    if (element == mCell) {
        mCell->SetRow(row);
        OnNavBar(COMMAND_SHOW_PLAYER, 0);
    }
    return false;
}

// The selection moved: shows the player there, in the information bar too when it is open.
void cFEFOfferStatus::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        ShowPlayer();
        int row = mCell->GetRow();
        if (mPlayerInfoBar->GetPlayer1() && row >= 0)
            mPlayerInfoBar->SetPlayer1(cSeason::Get()->mData.mOffers->GetPlayer(row));
        UpdateNavBar();
    }
}
