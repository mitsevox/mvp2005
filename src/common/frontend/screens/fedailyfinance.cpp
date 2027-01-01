#include "common/frontend/screens/fedailyfinance.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/concessionprices.h"
#include "common/database/concessionstands.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerpromotions.h"
#include "common/database/ownerstadium.h"
#include "common/database/ownerstaff.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/souvenirprices.h"
#include "common/database/souvenirstores.h"
#include "common/database/ticketprices.h"
#include "common/database/payrollprices.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

// Starts with nothing looked up or chosen.
cFEDailyFinance::cFEDailyFinance(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mNavBar = 0;
}

// Offers the buttons of the screen, finds the list and shows the amounts without the single items.
void cFEDailyFinance::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6668, COMMAND_BACK);
    mNavBar->Add(3, 22525, COMMAND_SHOW_ITEMS);
    mGrid = Get("GRID", true)->AsGridGroup();
    mGrid->SetHighlightsRow(true);
    ShowPage(0);
}

// Lists what one day brought in and cost, with or without the lines for the single items. A day has
// up to two home games, where the All-Star Game counts when the user's ballpark hosts it; without
// one only the payroll revenue comes in. The money spent on promotions is not listed. The list then stands on
// the last row of its first page, or on the row above the old one if that is further down.
void cFEDailyFinance::ShowPage(int showsItems) {
    unsigned short text[100];
    cDatabaseTableManager* database = gDatabase;

    int lastRow = MAX(mGrid->GetCellRowCount(), mGrid->GetRow()) - 1;
    mGrid->SetRowCount(200, false);
    mGrid->Init();

    int revenue = 0;
    int homeCount = 0;
    int row = 0;
    cSeasonCalendar calendar(gDatabase);
    int games[30];
    int day = cSeason::Get()->GetDay();
    int homeGames[2] = {-1, -1};

    unsigned int team = database->ReadPayloadIntByKey(GetLevelTeamField(kTeamLevelMajor),
                                                      gDatabase->GetLabelRowWord(0));
    int count =
        calendar.ListGames(cSeason::Get()->GetDay(), games, calendar.CountGames(day, 0), 0);
    for (int i = 0; i < count; ++i) {
        if (calendar.GetSide(0, games[i], team) == 0)
            homeGames[homeCount++] = games[i];
        int isAllStarGame = cSeason::Get()->mCalendar->IsAllStarGame(games[i], 0);
        unsigned int organization = gDatabase->GetLabelRowWord(0);
        if (isAllStarGame &&
            HostsAllStarGame(cFESettings::FindTeam(
                                 gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, organization)),
                             cSeason::Get()->GetCurrentDay()))
            homeGames[homeCount++] = games[i];
    }

    mGrid->SetCellValue(row, 0, 23706, FEELEMENT_TEXT_BUTTON);
    mGrid->SetRowSelected(row, true);
    ++row;
    if (homeGames[0] != -1)
        revenue += ROUND_MONEY(AddGame(mGrid, &row, &homeGames[0], homeCount - 1, showsItems));
    if (homeGames[1] != -1)
        revenue += ROUND_MONEY(AddGame(mGrid, &row, &homeGames[1], homeCount, showsItems));
    revenue += ROUND_MONEY(
        AddRevenue(mGrid, &row, kOwnerRevenuePayroll, 23661, 23665, showsItems));
    mGrid->SetCellValue(row - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    FormatMoney(text, revenue, 0, 0);
    mGrid->SetCellText(row, 0, gLocale->GetText(23707), FEELEMENT_TEXT_BUTTON);
    mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    mGrid->SetRowSelected(row, true);
    ++row;
    mGrid->SetCellValue(row - 1, 5, 22535, FEELEMENT_TEXT_BUTTON);

    ++row;
    mGrid->SetCellText(row, 0, gLocale->GetText(23708), FEELEMENT_TEXT_BUTTON);
    mGrid->SetRowSelected(row, true);
    ++row;
    int expenses = 0;
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpensePayroll, 22707, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseMinorsPayroll, 22708, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseScoreboard, 5340, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseSeats, 5341, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseCelebration, 5342, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseLighting, 5344, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseLogo, 5345, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseRestaurant, 5346, 22528, 0));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseStaff, 5325, 22709, showsItems));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseConcessionStands, 5323, 22711, showsItems));
    expenses += ROUND_MONEY(
        AddExpense(mGrid, &row, kOwnerExpenseSouvenirStores, 22586, 22712, showsItems));
    mGrid->SetCellValue(row - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    FormatMoney(text, expenses, 0, 0);
    mGrid->SetCellText(row, 0, gLocale->GetText(23709), FEELEMENT_TEXT_BUTTON);
    mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    mGrid->SetRowSelected(row, true);
    ++row;
    mGrid->SetCellValue(row - 1, 5, 22535, FEELEMENT_TEXT_BUTTON);

    ++row;
    FormatMoney(text, revenue - expenses, 0, 0);
    mGrid->SetCellText(row, 0, gLocale->GetText(23710), FEELEMENT_TEXT_BUTTON);
    mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    mGrid->SetRowSelected(row, true);
    ++row;
    mGrid->SetCellValue(row - 1, 5, 22535, FEELEMENT_TEXT_BUTTON);

    mGrid->SetRow(MIN(row, lastRow));
    mGrid->SetRowCount(row, false);
    mGrid->SetHighlighted(true);
}

// Adds the lines of one game: what its tickets, food and souvenirs brought in, each item for
// itself when they are shown. The number tells the games of a doubleheader apart. A game that has
// not been played yet brings nothing. Returns the total.
int cFEDailyFinance::AddGame(cFEGridGroup* grid, int* row, int* game, int number,
                             int showsItems) {
    cSeasonCalendar calendar(gDatabase);
    unsigned short text[100];
    int total = 0;
    DatabaseLocaleResources* locale = gLocale;
    cOwnerLedger* ledger = gDatabase->GetOwnerFinances()->GetLedger();
    unsigned int team = gDatabase->ReadPayloadIntByKey(GetLevelTeamField(kTeamLevelMajor),
                                                      gDatabase->GetLabelRowWord(0));
    int place = ledger->FindGame(*game);
    int line = *row;

    if (!cSeason::Get()->mCalendar->IsAllStarGame(*game, 0)) {
        switch (number) {
        case 0:
            USTR_decodehex(text, (const unsigned char*)"    Game Revenue vs. ");
            break;
        case 1:
            USTR_decodehex(text, (const unsigned char*)"    Game 1 Revenue vs. ");
            break;
        case 2:
            USTR_decodehex(text, (const unsigned char*)"    Game 2 Revenue vs. ");
            break;
        }
        AppendText(
            text, locale->GetText(GetTeamName1IdByKey(calendar.GetOpponent(0, *game, team))));
    } else {
        USTR_decodehex(text, (const unsigned char*)"    Revenue for Hosting All-Star Game");
    }
    mGrid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
    if (showsItems)
        mGrid->SetRowSelected(line, true);

    if (!showsItems || place == -1) {
        int amount = 0;
        if (place != -1)
            amount = ROUND_MONEY(ledger->GetGameRevenue(place));
        FormatMoney(text, amount, 0, 0);
        mGrid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
        ++line;
        total = ROUND_MONEY(amount);
    } else {
        ++line;
        for (int account = kOwnerRevenueTickets; account <= kOwnerRevenueSouvenirs; ++account) {
            cOwnerPrices* prices = GetPrices(account);
            int count = prices->GetCount();
            USTR_decodehex(text, (const unsigned char*)"        ");
            switch (account) {
            case kOwnerRevenueTickets:
                AppendText(text, locale->GetText(22527));
                break;
            case kOwnerRevenueConcessions:
                AppendText(text, locale->GetText(22531));
                break;
            case kOwnerRevenueSouvenirs:
                AppendText(text, locale->GetText(22529));
                break;
            }
            grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
            int subtotal = 0;
            mGrid->SetRowSelected(line, true);
            ++line;
            for (int item = 0; item < count; ++item) {
                cOwnerLedger::Sale sale = *ledger->GetSale(account, item, place);
                int amount = ROUND_MONEY(sale.mPrice * sale.mSold);
                USTR_decodehex(text, (const unsigned char*)"           ");
                AppendText(text, locale->GetText(prices->GetRange(item)->mName));
                grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
                FormatMoney(text, amount, 0, 0);
                grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
                ++line;
                subtotal += ROUND_MONEY(amount);
            }
            if (count > 0)
                grid->SetCellValue(line - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, subtotal, 0, 0);
            grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
            USTR_decodehex(text, (const unsigned char*)"        ");
            switch (account) {
            case kOwnerRevenueTickets:
                AppendText(text, locale->GetText(22528));
                break;
            case kOwnerRevenueConcessions:
                AppendText(text, locale->GetText(22532));
                break;
            case kOwnerRevenueSouvenirs:
                AppendText(text, locale->GetText(22530));
                break;
            }
            grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
            mGrid->SetRowSelected(line, true);
            ++line;
            total += ROUND_MONEY(subtotal);
        }
        switch (number) {
        case 0:
            USTR_decodehex(text, (const unsigned char*)"    Net Game Revenue");
            break;
        case 1:
            USTR_decodehex(text, (const unsigned char*)"    Net Game 1 Revenue");
            break;
        case 2:
            USTR_decodehex(text, (const unsigned char*)"    Net Game 2 Revenue");
            break;
        }
        mGrid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
        FormatMoney(text, total, 0, 0);
        grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
        ++line;
    }
    *row = line;
    return total;
}

// Adds the lines of one kind of revenue that comes in by the day. Returns its amount.
int cFEDailyFinance::AddRevenue(cFEGridGroup* grid, int* row, int account, int nameId,
                                int totalNameId, int showsItems) {
    unsigned short text[100];
    cOwnerPrices* prices = GetPrices(account);
    DatabaseLocaleResources* locale = gLocale;
    cOwnerLedger* ledger = gDatabase->GetOwnerFinances()->GetLedger();
    int count = prices->GetCount();
    int line = *row;

    USTR_decodehex(text, (const unsigned char*)"    ");
    AppendText(text, locale->GetText(nameId));
    grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
    if (showsItems) {
        mGrid->SetRowSelected(line, true);
        ++line;
    }

    int amount = ROUND_MONEY(ledger->GetDailyRevenue(account));
    if (showsItems)
        amount = 0;
    if (account == kOwnerRevenuePayroll && !showsItems) {
        amount = 0;
        for (int item = 0; item < count; ++item)
            amount += ROUND_MONEY(ledger->GetDailyRevenue(account, item));
    }
    for (int item = 0; item < count; ++item) {
        int itemAmount = ROUND_MONEY(ledger->GetDailyRevenue(account, item));
        if (showsItems) {
            amount += ROUND_MONEY(itemAmount);
            USTR_decodehex(text, (const unsigned char*)"        ");
            AppendText(text, locale->GetText(prices->GetRange(item)->mName));
            grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, itemAmount, 0, 0);
            grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
            ++line;
        }
    }
    if (showsItems && count > 0)
        grid->SetCellValue(line - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
    FormatMoney(text, amount, 0, 0);
    grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
    if (showsItems) {
        USTR_decodehex(text, (const unsigned char*)"    ");
        AppendText(text, locale->GetText(totalNameId));
        grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
        mGrid->SetRowSelected(line, true);
    }
    ++line;
    *row = line;
    return amount;
}

// Adds the lines of one kind of expense, a day's share of the year. Most have no items to list.
// Returns its amount.
int cFEDailyFinance::AddExpense(cFEGridGroup* grid, int* row, int account, int nameId,
                                int totalNameId, int showsItems) {
    unsigned short text[100];
    int count = 0;
    cOwnerItems* items = GetItems(account);
    if (items)
        count = items->GetItemCount();
    DatabaseLocaleResources* locale = gLocale;
    cOwnerLedger* ledger = gDatabase->GetOwnerFinances()->GetLedger();
    int line = *row;
    int amount = ROUND_MONEY(ledger->GetDailyExpense(account));

    USTR_decodehex(text, (const unsigned char*)"    ");
    AppendText(text, locale->GetText(nameId));
    grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
    if (showsItems)
        mGrid->SetRowSelected(line, true);
    if (!showsItems) {
        FormatMoney(text, amount, 0, 0);
        grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
    } else {
        grid->SetRowSelected(line, true);
    }
    ++line;

    if (!items) {
        *row = line;
        return amount;
    }

    if (showsItems)
        amount = 0;
    for (int item = 0; item < count; ++item) {
        int itemAmount = ROUND_MONEY(ledger->GetDailyExpense(account, item));
        if (showsItems) {
            amount += ROUND_MONEY(itemAmount);
            USTR_decodehex(text, (const unsigned char*)"        ");
            AppendText(text, locale->GetText(items->GetItem(item)->mName));
            grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, itemAmount, 0, 0);
            grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
            ++line;
        }
    }
    if (showsItems) {
        if (count > 0)
            grid->SetCellValue(line - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
        USTR_decodehex(text, (const unsigned char*)"    ");
        AppendText(text, locale->GetText(totalNameId));
        grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
        mGrid->SetRowSelected(line, true);
        FormatMoney(text, amount, 0, 0);
        grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
        grid->SetRowSelected(line, true);
        ++line;
    }
    *row = line;
    return amount;
}

// The goods whose sales are booked in one of the revenue accounts.
cOwnerPrices* cFEDailyFinance::GetPrices(int revenue) {
    cOwnerFinances* finances = gDatabase->GetOwnerFinances();
    switch (revenue) {
    case kOwnerRevenueTickets:
        return finances->GetTicketPrices();
    case kOwnerRevenueConcessions:
        return finances->GetConcessionPrices();
    case kOwnerRevenueSouvenirs:
        return finances->GetSouvenirPrices();
    case kOwnerRevenuePayroll:
        return finances->GetPayrollPrices();
    }
    return 0;
}

// Leaves, or shows or hides the lines for the single items.
void cFEDailyFinance::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_SHOW_ITEMS:
        FrontendAudio::Get()->Play(157);
        ShowPage(1);
        mNavBar->Add(3, 14322, COMMAND_HIDE_ITEMS);
        break;
    case COMMAND_HIDE_ITEMS:
        FrontendAudio::Get()->Play(157);
        ShowPage(0);
        mNavBar->Add(3, 22525, COMMAND_SHOW_ITEMS);
        break;
    }
}

// The things whose costs are booked in one of the expense accounts. The payrolls have none.
cOwnerItems* cFEDailyFinance::GetItems(int expense) {
    cOwnerFinances* finances = gDatabase->GetOwnerFinances();
    cOwnerStadium* stadium = gDatabase->GetOwnerStadium();
    switch (expense) {
    case kOwnerExpensePayroll:
        return 0;
    case kOwnerExpenseMinorsPayroll:
        return 0;
    case kOwnerExpenseScoreboard:
        return stadium->GetUpgrade(0);
    case kOwnerExpenseSeats:
        return stadium->GetUpgrade(1);
    case kOwnerExpenseCelebration:
        return stadium->GetUpgrade(2);
    case kOwnerExpenseLighting:
        return stadium->GetUpgrade(3);
    case kOwnerExpenseLogo:
        return stadium->GetUpgrade(4);
    case kOwnerExpenseRestaurant:
        return stadium->GetUpgrade(5);
    case kOwnerExpenseStaff:
        return finances->GetStaff();
    case kOwnerExpensePromotions:
        return finances->GetPromotions();
    case kOwnerExpenseConcessionStands:
        return finances->GetStands();
    case kOwnerExpenseSouvenirStores:
        return finances->GetStores();
    }
    return 0;
}

// Moves down in the list of amounts.
bool cFEDailyFinance::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEDailyFinance::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEDailyFinance::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEDailyFinance::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
