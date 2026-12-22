#include "common/frontend/screens/fecspricelist.h"

#include "common/clamp.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ownerfinances.h"
#include "common/database/owneritems.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"
#include "unk/calendar.h"

#include <stdio.h>

// How many people came to the club's last home games, on average.
extern "C" int fn_800E52F8(int games);

// Takes the ledger and the seats of the user's club.
cFECsPriceList::cFECsPriceList(cOwnerPrices* prices, const char* name, bool visible, bool enabled,
                               int x, int y, int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mGrid(0), mPages(0),
      mPageArrows(0), mInfo(0), mNavBar(0), mPage(PAGE_NEXT_GAME)
{
    mLedger = 0;
    mPrices = prices;
    mLedger = lbl_8061930C->GetOwnerFinances()->GetLedger();
    mSeats = (cSeatingUpgrade*)lbl_8061930C->GetOwnerStadium()->GetUpgrade(1);
    mSeatLevel = lbl_8061930C->GetOwnerStadium()->GetUpgrade(1)->GetLevel();
}

// Finds the parts of the layout.
void cFECsPriceList::Init()
{
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mInfo = Get("INFO", true)->AsGroup();
    mGrid = Get("PRICEGRID", true)->AsGroup()->Get("GRID", true)->AsGridGroup();
    mPages = Get("TOPRIGHT", true)->AsGroup();
    mPageArrows = mPages->Get("SUBSECTION", true)->AsSpinGroup();
    mGrid->SetHighlightsRow(true);
    SetUpGraph();
}

// Starts with the page of the next game.
void cFECsPriceList::OnEnter()
{
    int page = PAGE_NEXT_GAME;
    cFEMenuScreen::OnEnter();
    cFESettings::Get()->mData.SetUnk600(0);
    Get("TITLE", true)->AsText()->SetTextId(mPrices->GetName());
    PlaceTitle(Get("TITLE", true)->AsText(), Get("SH1", true)->AsShape());
    cFEGridGroup* titles = Get("LASTFOUR", true)->AsGroup()->Get("LAST4", true)->AsGridGroup();
    titles->SetCellValue(0, 0, 22414, FEELEMENT_TEXT);
    titles->SetCellValue(0, 1, 22401, FEELEMENT_TEXT);
    titles->SetCellValue(0, 2, 22415, FEELEMENT_TEXT);
    titles->SetCellValue(0, 3, 22413, FEELEMENT_TEXT);
    mPage = page;
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    FillGrid();
    EnableRows();
    UpdateSelected();
    UpdateNavBar();
    ShowNextGame();
}

// Drops the pictures that still load.
void cFECsPriceList::OnExit()
{
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// The price of each kind of goods, what it has brought this year, and how much of it was sold.
void cFECsPriceList::FillGrid()
{
    mGrid->SetRowCount(mPrices->GetCount(), false);
    mGrid->Init();
    mGrid->SetSkipsDisabled(true);
    for (int i = 0; i < mPrices->GetCount(); i++) {
        unsigned short money[52];
        char number[50];
        mGrid->SetCellValue(i, 0, mPrices->GetRange(i)->mName, FEELEMENT_TEXT_BUTTON);
        FormatMoney(money, mPrices->GetPrice(i), GetAccount() == kOwnerRevenueConcessions, 3);
        mGrid->SetCellText(i, 1, money, FEELEMENT_TEXT);
        FormatMoney(money, mLedger->GetRevenue(GetAccount(), i), 0, 3);
        mGrid->SetCellText(i, 4, money, FEELEMENT_TEXT_BUTTON);
        if (mLedger->GetGameCount() > 0) {
            sprintf(number, "%d%%", mLedger->GetAveragePercentSold(GetAccount(), i));
            USTR_frombytes(money, (const unsigned char*)number);
            mGrid->SetCellText(i, 3, money, FEELEMENT_TEXT_BUTTON);
        } else {
            mGrid->SetCellValue(i, 3, 6731, FEELEMENT_TEXT_BUTTON);
        }
    }
}

// One step up, within the limits of the goods.
void cFECsPriceList::RaisePrice(int item)
{
    unsigned short money[52];
    float price = CLAMP(mPrices->GetPrice(item) + mPrices->GetRange(item)->mStep,
                        mPrices->GetRange(item)->mLowest, mPrices->GetRange(item)->mHighest);
    mPrices->SetPrice(item, price);
    FormatMoney(money, mPrices->GetPrice(item), GetAccount() == kOwnerRevenueConcessions, 3);
    mGrid->SetCellText(item, 1, money, FEELEMENT_TEXT);
    mGrid->SetHighlighted(true);
}

// One step down, within the limits of the goods.
void cFECsPriceList::LowerPrice(int item)
{
    unsigned short money[52];
    float price = CLAMP(mPrices->GetPrice(item) - mPrices->GetRange(item)->mStep,
                        mPrices->GetRange(item)->mLowest, mPrices->GetRange(item)->mHighest);
    mPrices->SetPrice(item, price);
    FormatMoney(money, mPrices->GetPrice(item), GetAccount() == kOwnerRevenueConcessions, 3);
    mGrid->SetCellText(item, 1, money, FEELEMENT_TEXT);
    mGrid->SetHighlighted(true);
}

// The only way on is back.
void cFECsPriceList::UpdateNavBar()
{
    mNavBar->AddBack(COMMAND_BACK);
}

// Shows what is in the bank, and the page for the selected goods.
void cFECsPriceList::UpdateSelected()
{
    unsigned short money[512];
    FormatMoney(money, mLedger->GetBalance(), 0, 0);
    mInfo->Get("BANK", true)->AsText()->SetText(money);
    ShowFanHappiness(mInfo);
    ShowPage();
}

// Who comes next, how much the fans want to see it, and how many there is room for.
void cFECsPriceList::ShowNextGame()
{
    cFEGroup* group = mPages->Get("NEXTGAME", true)->AsGroup();
    cFEShapeList* logo = group->Get("OPPLOGO", true)->AsShapeList();
    int game = GetNextGame();
    if (game == kNoGame) {
        logo->SetVisible(false);
        group->Get("TEAM", true)->AsText()->SetTextId(6731);
        group->Get("IMPACT", true)->AsText()->SetTextId(6731);
        group->Get("CAPACITY", true)->AsText()->SetTextId(6731);
    } else {
        char number[12];
        logo->SetVisible(true);
        logo->SetLeague(0, false);
        logo->SelectTeam(GetNextOpponent(), false);
        group->Get("TEAM", true)->AsText()->SetTextId(GetTeamName1Id(GetNextOpponentID()));
        sprintf(number, "%d/10", cSeason::Get()->GetFanInterest(game, GetTeam()));
        group->Get("IMPACT", true)->AsText()->SetText(number);
        sprintf(number, "%d", mSeats->GetCapacity(mSeatLevel));
        group->Get("CAPACITY", true)->AsText()->SetText(number);
    }
}

// The last four home games, or the last four against the next opponent, one in each row.
void cFECsPriceList::ShowSales(int item)
{
    char number[52];
    unsigned short text[52];
    int games[MAX_GAMES];
    int rowCount;
    cFEGroup* group = mPages->Get("LASTFOUR", true)->AsGroup();
    cFEGridGroup* grid = group->Get("LAST4", true)->AsGridGroup();
    if (mPage == PAGE_LAST_GAMES)
        rowCount = GetGames(games, 0, MAX_GAMES, true) + 1;
    else
        rowCount = GetGames(games, GetNextOpponent(), MAX_GAMES, true) + 1;
    group->Get("NODATA", true)->AsGroup()->SetVisible(rowCount <= 1);
    grid->SetRowCount(rowCount, false);
    grid->Init();
    if (mPage == PAGE_LAST_GAMES)
        grid->SetCellValue(0, 0, 22414, FEELEMENT_TEXT);
    if (mPage == PAGE_OPPONENT_GAMES)
        grid->SetCellValue(0, 0, 22412, FEELEMENT_TEXT);
    for (int row = 1; row < rowCount; ++row) {
        if (mPage == PAGE_LAST_GAMES) {
            sprintf(number, "%d", mLedger->GetAttendance(mLedger->GetGame(games[row - 1])));
            grid->SetCellText(row, 0, number, FEELEMENT_TEXT);
        }
        if (mPage == PAGE_OPPONENT_GAMES) {
            PackedCalendarDate date =
                fn_80329FA0(lbl_8061930C->GetPairedRowSortKey(mLedger->GetGame(games[row - 1]), 0));
            FormatDate(&date, text, FEDATE_SHORT);
            grid->SetCellText(row, 0, text, FEELEMENT_TEXT);
        }
        if (mLedger->GetSale(GetAccount(), item, games[row - 1])->mAvailable > 0) {
            FormatMoney(text, mLedger->GetSale(GetAccount(), item, games[row - 1])->mPrice,
                        GetAccount() != kOwnerRevenueTickets, 3);
            grid->SetCellText(row, 1, text, FEELEMENT_TEXT);
            sprintf(number, "%3d%%", GetPercentSold(item, games[row - 1]));
            grid->SetCellText(row, 2, number, FEELEMENT_TEXT);
        } else {
            grid->SetCellValue(row, 1, 6731, FEELEMENT_TEXT);
            grid->SetCellValue(row, 2, 6731, FEELEMENT_TEXT);
        }
        FormatMoney(text,
                    mLedger->GetSale(GetAccount(), item, games[row - 1])->mSold
                        * mLedger->GetSale(GetAccount(), item, games[row - 1])->mPrice,
                    1, 3);
        grid->SetCellText(row, 3, text, FEELEMENT_TEXT);
    }
}

// The averages of the home games in the last thirty days.
void cFECsPriceList::ShowMonth(int item)
{
    cFEGroup* group = mPages->Get("LASTSEVEN", true)->AsGroup();
    int game = mLedger->GetLastGame();
    while (game >= 0
           && lbl_8061930C->GetPairedRowBoundaryKey()
                      - lbl_8061930C->GetPairedRowSortKey(mLedger->GetGame(game), 0)
                  <= 30)
        --game;
    int count = mLedger->GetLastGame() - game;
    if (count <= 0) {
        group->Get("NUMGAMES", true)->AsText()->SetTextId(6731);
        group->Get("AVGATTEND", true)->AsText()->SetTextId(6731);
        group->Get("AVGSOLD", true)->AsText()->SetTextId(6731);
        group->Get("AVGREV", true)->AsText()->SetTextId(6731);
    } else {
        char number[16];
        unsigned short money[52];
        sprintf(number, "%d", count);
        group->Get("NUMGAMES", true)->AsText()->SetText(number);
        sprintf(number, "%d", fn_800E52F8(count));
        group->Get("AVGATTEND", true)->AsText()->SetText(number);
        sprintf(number, "%3d%%", mLedger->GetAveragePercentSold(GetAccount(), item, count));
        group->Get("AVGSOLD", true)->AsText()->SetText(number);
        FormatMoney(money, mLedger->GetAverageRevenue(GetAccount(), item, count), 0, 3);
        group->Get("AVGREV", true)->AsText()->SetText(money);
    }
}

// Two bars for each game, in percent: the goods, and the average of all goods.
void cFECsPriceList::SetUpGraph()
{
    mGraph.Init(mPages->Get("BARGRAPH", true)->AsGroup(),
                cFEGraph::SHOW_AXES | cFEGraph::SHOW_LEGEND | cFEGraph::SHOW_Y_RANGE
                    | cFEGraph::SHOW_BAR_LABELS);
    mGraph.SetFilled(0.5f);
    mGraph.SetBarRange(0.0f, 100.0f);
    mGraph.SetSeriesName("Item", mGraph.AddSeries(MAX_GAMES));
    mGraph.SetSeriesName("Avg.", mGraph.AddSeries(MAX_GAMES));
    unsigned short empty[1];
    USTR_frombytes(empty, (const unsigned char*)"");
    mGraph.SetAxisNames(empty, lbl_8061977C->GetText(22522));
    mGraph.SetBarName(6731, 0);
    mGraph.SetBarName(6731, 1);
    mGraph.SetBarName(6731, 2);
    mGraph.SetBarName(6731, 3);
}

// The part of the goods that was sold at each of the last games, beside the average of all goods.
void cFECsPriceList::ShowSalesGraph(int item)
{
    float sold = 0.0f;
    float average = 0.0f;
    int games[MAX_GAMES];
    unsigned short text[52];
    int count;
    if (mPage == PAGE_OPPONENT_GAMES_GRAPH)
        count = GetGames(games, GetNextOpponent(), MAX_GAMES, false);
    else
        count = GetGames(games, 0, MAX_GAMES, false);
    if (count > 0) {
        mGraph.SetHasData(1);
        mGraph.SetSeriesName(mPrices->GetRange(item)->mName, 0);
        for (int i = 0; i < count; i++) {
            if (mLedger->GetSale(GetAccount(), item, games[i])->mAvailable > 0)
                sold = GetPercentSold(item, games[i]);
            else
                sold = 0.0f;
            int missing = 0;
            int other;
            average = 0.0f;
            for (other = 0; other < mPrices->GetCount(); other++) {
                if (mLedger->GetSale(GetAccount(), other, games[i])->mAvailable != 0)
                    average += GetPercentSold(other, games[i]);
                else
                    missing++;
            }
            if (other - missing > 0)
                average /= other - missing;
            mGraph.SetBar(0, i, sold);
            mGraph.SetBar(1, i, average);
            PackedCalendarDate date =
                fn_80329FA0(lbl_8061930C->GetPairedRowSortKey(mLedger->GetGame(games[i]), 0));
            if (mLedger->GetSale(GetAccount(), item, games[i])->mAvailable > 0) {
                unsigned short money[52];
                unsigned short day[52];
                unsigned short format[16];
                USTR_frombytes(format, (const unsigned char*)"%s\n%s");
                FormatDate(&date, day, FEDATE_SHORT);
                FormatMoney(money, mLedger->GetSale(GetAccount(), item, games[i])->mPrice,
                            GetAccount() != kOwnerRevenueTickets, 3);
                USTR_sprintf(text, format, money, day);
                mGraph.SetBarName(text, i);
            } else {
                unsigned short format[16];
                unsigned short day[52];
                USTR_frombytes(format, (const unsigned char*)"%s\n%s");
                FormatDate(&date, day, FEDATE_SHORT);
                USTR_sprintf(text, format, lbl_8061977C->GetText(6731), day);
                mGraph.SetBarName(text, i);
            }
        }
        for (int i = count; i < MAX_GAMES; i++) {
            mGraph.SetBar(0, i, 0.0f);
            mGraph.SetBar(1, i, 0.0f);
            mGraph.SetBarName(6731, i);
        }
    } else {
        mGraph.SetHasData(0);
    }
    mGraph.Draw();
}

// Goes round at both ends. The pages about the next opponent are left out when there is none.
void cFECsPriceList::ChangePage(bool forward)
{
    if (forward)
        ++mPage;
    else
        --mPage;
    if (mPage >= NUM_PAGES)
        mPage = PAGE_NEXT_GAME;
    else if (mPage < PAGE_NEXT_GAME)
        mPage = PAGE_MONTH;
    if (GetNextOpponent() == 0
        && (mPage == PAGE_OPPONENT_GAMES || mPage == PAGE_OPPONENT_GAMES_GRAPH))
        ChangePage(forward);
    else
        UpdateSelected();
}

// Shows one of the four groups, with the title of the page.
void cFECsPriceList::ShowPage()
{
    unsigned short text[52];
    char team[16];
    mPages->Get("LINEGRAPH", true)->AsGroup()->SetVisible(false);
    cFEText* title = mPages->Get("SECTIONHEADER", true)->AsText();
    switch (mPage) {
    case PAGE_NEXT_GAME:
        mPages->Get("NEXTGAME", true)->AsGroup()->SetVisible(true);
        mPages->Get("LASTFOUR", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTSEVEN", true)->AsGroup()->SetVisible(false);
        mPages->Get("BARGRAPH", true)->AsGroup()->SetVisible(false);
        title->SetTextId(22433);
        break;
    case PAGE_OPPONENT_GAMES:
        mPages->Get("NEXTGAME", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTFOUR", true)->AsGroup()->SetVisible(true);
        mPages->Get("LASTSEVEN", true)->AsGroup()->SetVisible(false);
        mPages->Get("BARGRAPH", true)->AsGroup()->SetVisible(false);
        lbl_8061930C->ReadLookupTextByKey(2, GetNextOpponent(), team);
        USTR_sprintf(text, lbl_8061977C->GetText(22431), team);
        title->SetText(text);
        ShowSales(mGrid->GetRow());
        break;
    case PAGE_LAST_GAMES:
        mPages->Get("NEXTGAME", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTFOUR", true)->AsGroup()->SetVisible(true);
        mPages->Get("LASTSEVEN", true)->AsGroup()->SetVisible(false);
        mPages->Get("BARGRAPH", true)->AsGroup()->SetVisible(false);
        title->SetTextId(22430);
        ShowSales(mGrid->GetRow());
        break;
    case PAGE_MONTH:
        mPages->Get("NEXTGAME", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTFOUR", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTSEVEN", true)->AsGroup()->SetVisible(true);
        mPages->Get("BARGRAPH", true)->AsGroup()->SetVisible(false);
        title->SetTextId(22432);
        ShowMonth(mGrid->GetRow());
        break;
    case PAGE_OPPONENT_GAMES_GRAPH:
        mPages->Get("NEXTGAME", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTFOUR", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTSEVEN", true)->AsGroup()->SetVisible(false);
        mPages->Get("BARGRAPH", true)->AsGroup()->SetVisible(true);
        lbl_8061930C->ReadLookupTextByKey(2, GetNextOpponent(), team);
        USTR_sprintf(text, lbl_8061977C->GetText(22431), team);
        title->SetText(text);
        ShowSalesGraph(mGrid->GetRow());
        break;
    case PAGE_LAST_GAMES_GRAPH:
        mPages->Get("NEXTGAME", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTFOUR", true)->AsGroup()->SetVisible(false);
        mPages->Get("LASTSEVEN", true)->AsGroup()->SetVisible(false);
        mPages->Get("BARGRAPH", true)->AsGroup()->SetVisible(true);
        title->SetTextId(22430);
        ShowSalesGraph(mGrid->GetRow());
        break;
    }
}

// Leaves.
void cFECsPriceList::OnNavBar(int command, int pad)
{
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
}

// Lets go of the arrows of the row that is left.
bool cFECsPriceList::OnDown(int pad)
{
    mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnPreviousReleased();
    mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnNextReleased();
    mGrid->OnDown();
    UpdateSelected();
    return true;
}

// The grid stops.
bool cFECsPriceList::OnDownReleased(int pad)
{
    mGrid->OnDownReleased();
    return true;
}

// Lets go of the arrows of the row that is left.
bool cFECsPriceList::OnUp(int pad)
{
    mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnPreviousReleased();
    mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnNextReleased();
    mGrid->OnUp();
    UpdateSelected();
    return true;
}

// The grid stops.
bool cFECsPriceList::OnUpReleased(int pad)
{
    mGrid->OnUpReleased();
    return true;
}

// The goods get cheaper.
bool cFECsPriceList::OnLeft(int pad)
{
    if (mGrid->mEnabled) {
        LowerPrice(mGrid->GetRow());
        mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnPrevious(true);
    }
    return true;
}

// The arrow goes back.
bool cFECsPriceList::OnLeftReleased(int pad)
{
    mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// The goods get dearer.
bool cFECsPriceList::OnRight(int pad)
{
    if (mGrid->mEnabled) {
        RaisePrice(mGrid->GetRow());
        mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnNext(true);
    }
    return true;
}

// The arrow goes back.
bool cFECsPriceList::OnRightReleased(int pad)
{
    mGrid->GetCell(mGrid->GetRow(), 1)->Get("PRICE", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// The page after.
bool cFECsPriceList::OnNext(int pad)
{
    if (mPageArrows->mEnabled) {
        mPageArrows->OnNext(true);
        ChangePage(true);
    }
    return true;
}

// The arrow goes back.
bool cFECsPriceList::OnNextReleased(int pad)
{
    mPageArrows->OnNextReleased();
    return true;
}

// The page before.
bool cFECsPriceList::OnPrevious(int pad)
{
    if (mPageArrows->mEnabled) {
        mPageArrows->OnPrevious(true);
        ChangePage(false);
    }
    return true;
}

// The arrow goes back.
bool cFECsPriceList::OnPreviousReleased(int pad)
{
    mPageArrows->OnPreviousReleased();
    return true;
}

// Only an owner's season has a next home game. A season of any other kind has none here.
int cFECsPriceList::GetNextGame()
{
    int game = 0;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    if (cFESettings::Get()->IsFranchise() == true)
        game = calendar->FindGame(0, kSearchForward, kGameNotPlayed, 0, GetTeam(), kOpponentAny,
                                  TEAM_HOME, 0, kNoDivision);
    else
        game = kNoGame;
    return game;
}

// The club of the majors that the owner has.
unsigned int cFECsPriceList::GetTeam()
{
    return GetAffiliate(lbl_8061930C->GetLabelRowWord(0), 0);
}

// The other club of the next game.
unsigned int cFECsPriceList::GetNextOpponent()
{
    unsigned int team;
    int game = GetNextGame();
    if (game == kNoGame)
        team = 0;
    else
        team = cSeason::Get()->mCalendar->GetOpponent(cFESettings::Get()->mData.mUnk600, game,
                                                      GetTeam());
    return team;
}

// Number 124 stands for no club.
int cFECsPriceList::GetNextOpponentID()
{
    unsigned int team = GetNextOpponent();
    if (team)
        return cFESettings::FindTeam(team);
    return 124;
}

// Nothing was sold when there was nothing to sell.
int cFECsPriceList::GetPercentSold(int item, int game)
{
    if (mLedger->GetSale(GetAccount(), item, game)->mAvailable > 0)
        return mLedger->GetSale(GetAccount(), item, game)->mSold * 100
               / mLedger->GetSale(GetAccount(), item, game)->mAvailable;
    return 0;
}

// Goes back from the last game. The graphs want the oldest one first.
int cFECsPriceList::GetGames(int* games, unsigned int opponent, int count, bool newestFirst)
{
    int found = 0;
    if (opponent == 0) {
        if (count > mLedger->GetGameCount()) {
            found = mLedger->GetGameCount();
        } else {
            found = count;
            if (found < 0)
                found = 0;
        }
        games[0] = mLedger->GetLastGame();
        for (int i = 1; i < found; i++)
            games[i] = games[i - 1] - 1;
    } else if (mLedger->GetLastGame() >= 0) {
        games[0] = mLedger->FindGameAgainst(opponent, mLedger->GetLastGame(), 0);
        while (found < count && games[found] != -1) {
            games[found + 1] = mLedger->FindGameAgainst(opponent, games[found], 1);
            found++;
        }
    }
    if (!newestFirst) {
        for (int i = 0; i < found / 2; i++) {
            int game = games[i];
            int last = found - 1 - i;
            games[i] = games[last];
            games[last] = game;
        }
    }
    return found;
}
