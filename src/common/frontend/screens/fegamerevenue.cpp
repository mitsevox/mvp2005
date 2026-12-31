#include "common/frontend/screens/fegamerevenue.h"

#include "common/clamp.h"
#include "common/database/concessionprices.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/souvenirprices.h"
#include "common/database/ticketprices.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feutil.h"
#include "common/audio/audio.h"
#include "realcore/realstd/ustr.h"

// Starts with nothing looked up or chosen.
cFEGameRevenue::cFEGameRevenue(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mNavBar = 0;
}

// Offers the buttons of the screen, finds the list and shows its first page.
void cFEGameRevenue::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6668, COMMAND_BACK);
    mNavBar->Add(0, 22525, COMMAND_SHOW_ITEMS);
    mNavBar->Add(2, 23705, COMMAND_DAILY_FINANCE);
    mGrid = Get("GRID", true)->AsGridGroup();
    mGrid->SetHighlightsRow(true);
    ShowPage(0);
}

// Lists the tickets, the souvenirs and the concessions of the last home game, and what they brought
// in together. The tickets always show every item.
void cFEGameRevenue::ShowPage(int showsItems) {
    int lastRow = MAX(mGrid->GetCellRowCount(), mGrid->GetRow()) - 1;
    mGrid->SetRowCount(200, false);
    mGrid->Init();
    float total = 0.0f;
    unsigned short text[100];
    int row = 0;
    total += ShowSales(mGrid, &row, kOwnerRevenueTickets, 22527, 22528, 1);
    total += ShowSales(mGrid, &row, kOwnerRevenueSouvenirs, 22529, 22530, showsItems);
    total += ShowSales(mGrid, &row, kOwnerRevenueConcessions, 22531, 22532, showsItems);
    mGrid->SetCellValue(row - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    FormatMoney(text, total, 0, 0);
    mGrid->SetCellText(row, 0, gLocale->GetText(22533), FEELEMENT_TEXT_BUTTON);
    mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    ++row;
    mGrid->SetCellValue(row - 1, 5, 22535, FEELEMENT_TEXT_BUTTON);
    mGrid->SetRow(MIN(row, lastRow));
    mGrid->SetRowCount(row, false);
    mGrid->SetHighlighted(true);
}

// Writes a row for each item with its price and what it brought in when showsItems is set, and one
// with the sum.
float cFEGameRevenue::ShowSales(cFEGridGroup* grid, int* row, int account, int titleId, int totalId,
                                int showsItems) {
    unsigned short text[100];
    cOwnerPrices* prices = GetPrices(account);
    int count = prices->GetCount();
    cOwnerLedger* ledger = gDatabase->GetOwnerFinances()->GetLedger();
    int game = ledger->GetLastGame();
    DatabaseLocaleResources* locale = gLocale;
    int line = *row;
    if (showsItems) {
        grid->SetCellText(line, 0, locale->GetText(titleId), FEELEMENT_TEXT_BUTTON);
        ++line;
    }
    float total = 0.0f;
    for (int i = 0; i < count; ++i) {
        cOwnerLedger::Sale* sale = ledger->GetSale(account, i, game);
        float revenue = sale->mSold * sale->mPrice;
        total += revenue;
        if (showsItems) {
            USTR_decodehex(text, (const unsigned char*)"    ");
            AppendText(text, locale->GetText(prices->GetRange(i)->mName));
            grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, sale->mPrice, 1, 0);
            grid->SetCellText(line, 1, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, revenue, 0, 0);
            grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
            ++line;
        }
    }
    if (showsItems && count > 0)
        grid->SetCellValue(line - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
    FormatMoney(text, total, 0, 0);
    grid->SetCellText(line, 0, locale->GetText(totalId), FEELEMENT_TEXT_BUTTON);
    grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
    ++line;
    *row = line;
    return total;
}

// The price list of the tickets, the concessions or the souvenirs.
cOwnerPrices* cFEGameRevenue::GetPrices(int account) {
    cOwnerFinances* finances = gDatabase->GetOwnerFinances();
    switch (account) {
    case kOwnerRevenueTickets:
        return finances->GetTicketPrices();
    case kOwnerRevenueConcessions:
        return finances->GetConcessionPrices();
    case kOwnerRevenueSouvenirs:
        return finances->GetSouvenirPrices();
    }
    return 0;
}

// Leaves, changes between the two pages, or opens the books of the day.
void cFEGameRevenue::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_SHOW_ITEMS:
        ShowPage(1);
        FrontendAudio::Get()->Play(157);
        mNavBar->Add(0, 14322, COMMAND_SHOW_SUMS);
        break;
    case COMMAND_SHOW_SUMS:
        ShowPage(0);
        FrontendAudio::Get()->Play(157);
        mNavBar->Add(0, 22525, COMMAND_SHOW_ITEMS);
        break;
    case COMMAND_DAILY_FINANCE: {
        cFEScreenName name;
        name = "DAILY_FINANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Moves down in the list of amounts.
bool cFEGameRevenue::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEGameRevenue::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEGameRevenue::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEGameRevenue::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
