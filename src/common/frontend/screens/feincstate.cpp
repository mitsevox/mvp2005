#include "common/frontend/screens/feincstate.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/concessionprices.h"
#include "common/database/concessionstands.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerpromotions.h"
#include "common/database/ownerstadium.h"
#include "common/database/ownerstaff.h"
#include "common/database/season.h"
#include "common/database/souvenirprices.h"
#include "common/database/souvenirstores.h"
#include "common/database/standings.h"
#include "common/database/teamrecords.h"
#include "common/database/ticketprices.h"
#include "common/database/payrollprices.h"
#include "common/frontend/fecareer.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

// Starts with nothing looked up or chosen.
cFEIncState::cFEIncState(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mNavBar = 0;
}

// Finds what the screen needs. During spring training, in the playoffs once the club is out of them
// or was never in, and when the screen sums up the season, there is only one column of amounts,
// those so far.
void cFEIncState::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mNavBar->Attach(this);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_TEAMGOALSMODE_SEASON_SUMMARY) {
        mNavBar->AddAccept(COMMAND_CONTINUE);
        mShowsOneColumn = 1;
    } else {
        mNavBar->AddBack(COMMAND_BACK);
        mShowsOneColumn = 0;
    }
    if (!mShowsOneColumn) {
        if (cSeason::Get()->IsSpringTraining())
            mShowsOneColumn = 1;
        if (cSeason::Get()->IsPlayoffs() &&
            GetPlayoffStatus(gDatabase->GetLabelRowWord(0), kTeamLevelMajor) == RACE_ELIMINATED)
            mShowsOneColumn = 1;
    }
    mNavBar->Add(3, 22525, COMMAND_SHOW_ITEMS);
    mGrid = Get("GRID", true)->AsGridGroup();
    mGrid->SetHighlightsRow(true);
    if (mShowsOneColumn) {
        Get("YTD", true)->SetVisible(false);
        Get("EXPECTED", true)->AsText()->SetTextId(22705);
    } else {
        Get("YTD", true)->SetVisible(true);
        Get("EXPECTED", true)->AsText()->SetTextId(22706);
    }
    ShowStatement(0);
}

// Lists what came in and what went out, each with a total, and what is left. What is left has the
// same name when it is a loss. The list then stands on the last row of its first page, or on the row
// above the old one if that is further down.
void cFEIncState::ShowStatement(int showsItems) {
    unsigned short text[100];

    int lastRow = MAX(mGrid->GetCellRowCount(), mGrid->GetRow()) - 1;
    mGrid->SetRowCount(200, false);
    mGrid->Init();

    int revenue = 0;
    int expectedRevenue = 0;
    int expenses = 0;
    int expectedExpenses = 0;
    int row = 0;
    mGrid->SetCellValue(row, 0, 22504, FEELEMENT_TEXT_BUTTON);
    mGrid->SetRowSelected(row, true);
    ++row;
    AddRevenue(mGrid, &row, kOwnerRevenueTickets, 22527, 22528, showsItems, &revenue,
               &expectedRevenue);
    AddRevenue(mGrid, &row, kOwnerRevenueSouvenirs, 22529, 22530, showsItems, &revenue,
               &expectedRevenue);
    AddRevenue(mGrid, &row, kOwnerRevenueConcessions, 22531, 22532, showsItems, &revenue,
               &expectedRevenue);
    AddRevenue(mGrid, &row, kOwnerRevenuePayroll, 23661, 23665, showsItems, &revenue,
               &expectedRevenue);
    mGrid->SetCellValue(row - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    if (!mShowsOneColumn)
        mGrid->SetCellValue(row - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
    mGrid->SetCellText(row, 0, gLocale->GetText(22713), FEELEMENT_TEXT_BUTTON);
    FormatMoney(text, revenue, 0, 0);
    if (!mShowsOneColumn) {
        mGrid->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
        FormatMoney(text, expectedRevenue, 0, 0);
        mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    } else {
        mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    }
    mGrid->SetRowSelected(row, true);
    ++row;

    mGrid->SetCellValue(row, 0, 22506, FEELEMENT_TEXT_BUTTON);
    mGrid->SetRowSelected(row, true);
    ++row;
    AddExpense(mGrid, &row, kOwnerExpensePayroll, 22707, 22528, 0, &expenses, &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseMinorsPayroll, 22708, 22528, 0, &expenses,
               &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseScoreboard, 5340, 22528, 0, &expenses, &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseSeats, 5341, 22528, 0, &expenses, &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseCelebration, 5342, 22528, 0, &expenses,
               &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseLighting, 5344, 22528, 0, &expenses, &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseLogo, 5345, 22528, 0, &expenses, &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseRestaurant, 5346, 22528, 0, &expenses,
               &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseStaff, 5325, 22709, showsItems, &expenses,
               &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpensePromotions, 5324, 22710, showsItems, &expenses,
               &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseConcessionStands, 5323, 22711, showsItems, &expenses,
               &expectedExpenses);
    AddExpense(mGrid, &row, kOwnerExpenseSouvenirStores, 22586, 22712, showsItems, &expenses,
               &expectedExpenses);
    mGrid->SetCellValue(row - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    if (!mShowsOneColumn)
        mGrid->SetCellValue(row - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
    mGrid->SetCellText(row, 0, gLocale->GetText(22714), FEELEMENT_TEXT_BUTTON);
    FormatMoney(text, expenses, 0, 0);
    if (!mShowsOneColumn) {
        mGrid->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
        FormatMoney(text, expectedExpenses, 0, 0);
        mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    } else {
        mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    }
    mGrid->SetRowSelected(row, true);
    ++row;
    mGrid->SetCellValue(row - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    if (!mShowsOneColumn)
        mGrid->SetCellValue(row - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);

    int profit = revenue - expenses;
    FormatMoney(text, profit, 0, 0);
    if (profit < 0) {
        mHasLoss = 1;
        mGrid->SetCellText(row, 0, gLocale->GetText(22715), FEELEMENT_TEXT_BUTTON);
    } else {
        mHasLoss = 0;
        mGrid->SetCellText(row, 0, gLocale->GetText(22715), FEELEMENT_TEXT_BUTTON);
    }
    if (!mShowsOneColumn) {
        mGrid->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
        profit = expectedRevenue - expectedExpenses;
        FormatMoney(text, profit, 0, 0);
        if (profit < 0)
            mExpectsLoss = 1;
        else
            mExpectsLoss = 0;
        mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    } else {
        mGrid->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
    }
    mGrid->SetRowSelected(row, true);
    ++row;
    mGrid->SetCellValue(row - 1, 5, 22535, FEELEMENT_TEXT_BUTTON);
    if (!mShowsOneColumn)
        mGrid->SetCellValue(row - 1, 3, 22535, FEELEMENT_TEXT_BUTTON);

    mGrid->SetRow(MIN(row, lastRow));
    mGrid->SetRowCount(row, false);
    mGrid->SetHighlighted(true);
}

// Adds the lines of one kind of revenue: its name, its items when they are shown, and the amounts.
void cFEIncState::AddRevenue(cFEGridGroup* grid, int* row, int account, int nameId,
                             int totalNameId, int showsItems, int* total, int* expectedTotal) {
    unsigned short text[100];
    cOwnerPrices* prices = GetPrices(account);
    DatabaseLocaleResources* locale = gLocale;
    cOwnerLedger* ledger = gDatabase->GetOwnerFinances()->GetLedger();
    int count = prices->GetCount();
    int line = *row;
    int amount = ROUND_MONEY(ledger->GetRevenue(account));
    int expected = ROUND_MONEY(ledger->GetExpectedRevenue(account));

    if (account == kOwnerRevenuePayroll && !showsItems) {
        amount = 0;
        expected = 0;
        for (int item = 0; item < count; ++item) {
            amount += ROUND_MONEY(ledger->GetRevenue(account, item));
            expected += ROUND_MONEY(ledger->GetExpectedRevenue(account, item));
        }
    }

    USTR_decodehex(text, (const unsigned char*)"    ");
    AppendText(text, locale->GetText(nameId));
    grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
    if (!showsItems) {
        FormatMoney(text, amount, 0, 0);
        if (!mShowsOneColumn) {
            grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, expected, 0, 0);
        }
        grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
    } else {
        grid->SetRowSelected(line, true);
    }
    ++line;

    if (showsItems) {
        amount = 0;
        expected = 0;
    }
    for (int item = 0; item < count; ++item) {
        int itemAmount = ROUND_MONEY(ledger->GetRevenue(account, item));
        int itemExpected = ROUND_MONEY(ledger->GetExpectedRevenue(account, item));
        if (showsItems) {
            amount += ROUND_MONEY(itemAmount);
            expected += ROUND_MONEY(itemExpected);
            USTR_decodehex(text, (const unsigned char*)"        ");
            AppendText(text, locale->GetText(prices->GetRange(item)->mName));
            grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, itemAmount, 0, 0);
            if (!mShowsOneColumn) {
                grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
                FormatMoney(text, itemExpected, 0, 0);
            }
            grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
            ++line;
        }
    }
    if (showsItems && count > 0) {
        if (!mShowsOneColumn)
            grid->SetCellValue(line - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
        grid->SetCellValue(line - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    }
    if (showsItems) {
        USTR_decodehex(text, (const unsigned char*)"    ");
        AppendText(text, locale->GetText(totalNameId));
        grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
        FormatMoney(text, amount, 0, 0);
        if (!mShowsOneColumn) {
            grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, expected, 0, 0);
        }
        grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
        grid->SetRowSelected(line, true);
        ++line;
    }
    *total += ROUND_MONEY(amount);
    *expectedTotal += ROUND_MONEY(expected);
    *row = line;
}

// The same for one kind of expense. Most have no items to list.
void cFEIncState::AddExpense(cFEGridGroup* grid, int* row, int account, int nameId,
                             int totalNameId, int showsItems, int* total, int* expectedTotal) {
    unsigned short text[100];
    int count = 0;
    cOwnerItems* items = GetItems(account);
    if (items)
        count = items->GetItemCount();
    DatabaseLocaleResources* locale = gLocale;
    cOwnerLedger* ledger = gDatabase->GetOwnerFinances()->GetLedger();
    int line = *row;
    int amount = ROUND_MONEY(ledger->GetExpense(account));
    int expected = ROUND_MONEY(ledger->GetExpectedExpense(account));

    USTR_decodehex(text, (const unsigned char*)"    ");
    AppendText(text, locale->GetText(nameId));
    grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
    if (!showsItems) {
        FormatMoney(text, amount, 0, 0);
        if (!mShowsOneColumn) {
            grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, expected, 0, 0);
        }
        grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
    } else {
        grid->SetRowSelected(line, true);
    }
    ++line;

    if (!items) {
        *total += ROUND_MONEY(amount);
        *expectedTotal += ROUND_MONEY(expected);
        *row = line;
        return;
    }

    if (showsItems) {
        amount = 0;
        expected = 0;
    }
    for (int item = 0; item < count; ++item) {
        int itemAmount = ROUND_MONEY(ledger->GetExpense(account, item));
        int itemExpected = ROUND_MONEY(ledger->GetExpectedExpense(account, item));
        if (showsItems) {
            amount += ROUND_MONEY(itemAmount);
            expected += ROUND_MONEY(itemExpected);
            USTR_decodehex(text, (const unsigned char*)"        ");
            AppendText(text, locale->GetText(items->GetItem(item)->mName));
            grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, itemAmount, 0, 0);
            if (!mShowsOneColumn) {
                grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
                FormatMoney(text, itemExpected, 0, 0);
            }
            grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
            ++line;
        }
    }
    if (showsItems && count > 0) {
        if (!mShowsOneColumn)
            grid->SetCellValue(line - 1, 3, 22534, FEELEMENT_TEXT_BUTTON);
        grid->SetCellValue(line - 1, 5, 22534, FEELEMENT_TEXT_BUTTON);
    }
    if (showsItems) {
        USTR_decodehex(text, (const unsigned char*)"    ");
        AppendText(text, locale->GetText(totalNameId));
        grid->SetCellText(line, 0, text, FEELEMENT_TEXT_BUTTON);
        FormatMoney(text, amount, 0, 0);
        if (!mShowsOneColumn) {
            grid->SetCellText(line, 2, text, FEELEMENT_TEXT_BUTTON);
            FormatMoney(text, expected, 0, 0);
        }
        grid->SetCellText(line, 4, text, FEELEMENT_TEXT_BUTTON);
        grid->SetRowSelected(line, true);
        ++line;
    }
    *total += ROUND_MONEY(amount);
    *expectedTotal += ROUND_MONEY(expected);
    *row = line;
}

// The goods whose sales are booked in one of the revenue accounts.
cOwnerPrices* cFEIncState::GetPrices(int revenue) {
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

// The things whose costs are booked in one of the expense accounts. The payrolls have none.
cOwnerItems* cFEIncState::GetItems(int expense) {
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

// Leaves, shows or hides the single items, or goes on after the season: what becomes of the owner
// decides where to. Three of the outcomes are told in a popup first.
void cFEIncState::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_SHOW_ITEMS:
        FrontendAudio::Get()->Play(157);
        ShowStatement(1);
        mNavBar->Add(3, 14322, COMMAND_HIDE_ITEMS);
        break;
    case COMMAND_HIDE_ITEMS:
        FrontendAudio::Get()->Play(157);
        ShowStatement(0);
        mNavBar->Add(3, 22525, COMMAND_SHOW_ITEMS);
        break;
    case COMMAND_CONTINUE: {
        cFEScreenName name;
        int outcome = GetOwnerOutcome();
        if (outcome == OWNER_BANKRUPT) {
            name = "RETIRE";
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else if (outcome == OWNER_LOST_FANS) {
            mPopup->Set(this, OnFailedClosed, 0, 23802, 1, -1, 1, 1596, 0, 0, 0, 0, false);
            mPopup->Open();
        } else if (outcome == OWNER_IN_DEBT) {
            mPopup->Set(this, OnAdvanceClosed, 0, 23803, 1, -1, 1, 1596, 0, 0, 0, 0, false);
            mPopup->Open();
        } else if (outcome == OWNER_LAST_SEASON) {
            mPopup->Set(this, OnFailedClosed, 0, 23804, 1, -1, 1, 1596, 0, 0, 0, 0, false);
            mPopup->Open();
        } else {
            name = "ADVANCE";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    }
    }
}

// The message about a franchise that is over was closed: shows the screen that ends it.
void cFEIncState::OnFailedClosed(int unused, cFEMenuScreen* owner) {
    cFEScreenName name;
    name = "FAILED";
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// The message was closed: the franchise goes on.
void cFEIncState::OnAdvanceClosed(int unused, cFEMenuScreen* owner) {
    cFEScreenName name;
    name = "ADVANCE";
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// Moves down in the list of amounts.
bool cFEIncState::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEIncState::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEIncState::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEIncState::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
