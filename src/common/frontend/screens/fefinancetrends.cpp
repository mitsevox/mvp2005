#include "common/frontend/screens/fefinancetrends.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/owneritems.h"
#include "common/database/ownerledger.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "unk/audio.h"
#include "unk/calendar.h"

// No values yet.
cFEFinanceTrends::cFEFinanceTrends(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mTopRevenue(0.0f),
      mTopCategoryRevenue(0.0f), mUsesTotalScale(0)
{
}

// Nothing of its own to release.
cFEFinanceTrends::~cFEFinanceTrends()
{
}

// Fills the list of categories, finds a scale that all revenue together fits, and shows the owner's
// money and how the fans feel.
void cFEFinanceTrends::OnEnter() {
    unsigned short text[512];

    cFEScreen::OnEnter();
    mLedger = lbl_8061930C->GetOwnerFinances()->GetLedger();
    mNavBar = static_cast<cFENavBar*>(cFEManager::Get()->FindScreen("NAVBAR"));
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    mCategorySpin = Get("CATEGORYSG", true)->AsSpinGroup();
    mCategoryList = mCategorySpin->Get("CATEGORY", true)->AsTextList();
    FillCategories();

    mTopRevenue = 500000.0f;
    for (int game = 0; game < mLedger->GetGameCount(); ++game) {
        float revenue = GetGameRevenue(game, 0);
        while (revenue > mTopRevenue)
            mTopRevenue += 500000.0f;
    }

    cFEGroup* info = Get("INFO", true)->AsGroup();
    FormatMoney(text, mLedger->GetBalance(), 0, 0);
    info->Get("BANK", true)->AsText()->SetText(text);
    ShowFanHappiness(info);
    UpdateGraph();
    UpdateNavBar();
}

// The button offers the other scale for the bars: that of all revenue or that of the category.
void cFEFinanceTrends::UpdateNavBar() {
    if (mGraph.HasData()) {
        if (mUsesTotalScale)
            mNavBar->Add(3, 23751, 1);
        else
            mNavBar->Add(3, 23750, 1);
    }
}

// Lists the four categories the graph can show, with the first one selected.
void cFEFinanceTrends::FillCategories() {
    mCategoryList->Clear();
    mCategoryList->Add(22713, 0);
    mCategoryList->Add(22527, 1);
    mCategoryList->Add(22529, 2);
    mCategoryList->Add(22531, 3);
    mCategoryList->SetIndex(0);
}

// Goes back, or changes what the bars are measured against.
void cFEFinanceTrends::OnNavBar(int command, int pad) {
    cFEScreenName name;

    switch (command) {
    case 0:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name, this);
        break;
    case 1:
        FrontendAudio::Get()->Play(157);
        mUsesTotalScale ^= 1;
        if (mGraph.HasData())
            UpdateGraph();
        break;
    }
}

// Turns the category on.
bool cFEFinanceTrends::OnNext(int pad) {
    mCategorySpin->OnNext(true);
    return true;
}

// Stops turning the category on.
bool cFEFinanceTrends::OnNextReleased(int pad) {
    mCategorySpin->OnNextReleased();
    return true;
}

// Turns the category back.
bool cFEFinanceTrends::OnPrevious(int pad) {
    mCategorySpin->OnPrevious(true);
    return true;
}

// Stops turning the category back.
bool cFEFinanceTrends::OnPreviousReleased(int pad) {
    mCategorySpin->OnPreviousReleased();
    return true;
}

// Another category was chosen: draws its graph.
void cFEFinanceTrends::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mCategorySpin)
        UpdateGraph();
}

// Draws a bar for every home game: the higher it is, the greener it gets, from red for nothing. The
// first game of each month has the name of the month below it, in the playoffs each game the
// visitors.
void cFEFinanceTrends::UpdateGraph() {
    float value = 0.0f;

    mGraph.Init(Get("BARGRAPH", true)->AsGroup(),
                cFEGraph::SHOW_AXES | cFEGraph::SHOW_LEGEND | cFEGraph::SHOW_Y_RANGE |
                    cFEGraph::SHOW_BAR_LABELS);
    mGraph.SetFilled(0.5f);
    mGraph.SetFlags(mGraph.GetFlags() | cFEGraph::SHOW_MONEY);
    if (cSeason::Get()->IsPlayoffs()) {
        mGraph.SetAxisNames("", "");
        mGraph.AddSeries(11);
    } else {
        mGraph.SetAxisNames("Date", "");
        mGraph.AddSeries(84);
    }

    if (mLedger->GetGameCount() <= 0 || cSeason::Get()->IsSpringTraining()) {
        mGraph.SetHasData(0);
        return;
    }
    mGraph.SetHasData(1);
    mTopCategoryRevenue = 10000.0f;
    int month = -1;
    int game;
    for (game = 0; game < mLedger->GetGameCount(); ++game) {
        value = GetGameRevenue(game, mCategoryList->GetValue());
        while (value > mTopCategoryRevenue) {
            if (mTopCategoryRevenue < 100000.0f)
                mTopCategoryRevenue += 10000.0f;
            else if (mTopCategoryRevenue < 500000.0f)
                mTopCategoryRevenue += 100000.0f;
            else
                mTopCategoryRevenue += 500000.0f;
        }
        mGraph.SetBar(0, game, value);

        PackedCalendarDate date =
            fn_80329FA0(lbl_8061930C->GetPairedRowSortKey(mLedger->GetGame(game), 0));
        if (month != date.month && !cSeason::Get()->IsPlayoffs()) {
            mGraph.SetBarName(GetMonthAbbreviationId(date.month - 1), game);
            month = date.month;
        } else if (cSeason::Get()->IsPlayoffs()) {
            mGraph.SetBarName(
                GetTeamName2Id(cFESettings::FindTeam(
                    lbl_8061930C->GetPairedRowTag(mLedger->GetGame(game), 1, 0))),
                game);
        } else {
            mGraph.SetBarName("", game);
        }
    }

    for (game = 0; game < mLedger->GetGameCount(); ++game) {
        value = GetGameRevenue(game, mCategoryList->GetValue()) /
                      (mUsesTotalScale ? mTopRevenue : mTopCategoryRevenue) * 255.0f;
        mGraph.SetBarColor(cFloatColor(static_cast<int>(255.0f - value * value * (1.0f / 255.0f)),
                                       static_cast<int>(255.0f - (value - 255.0f) *
                                                                     (value - 255.0f) *
                                                                     (1.0f / 255.0f)),
                                       0, 255),
                           0, game);
    }
    for (game = mLedger->GetGameCount(); game < mGraph.GetPointCount(0); ++game) {
        mGraph.SetBar(0, game, 0.0f);
        mGraph.SetBarName("", game);
    }
    mGraph.SetBarRange(0.0f, mUsesTotalScale ? mTopRevenue : mTopCategoryRevenue);
    mGraph.Draw();
}

// What the club earned at a home game: everything, or one of the three kinds of goods.
float cFEFinanceTrends::GetGameRevenue(int game, int category) {
    float revenue = 0.0f;
    cOwnerFinances* finances = lbl_8061930C->GetOwnerFinances();
    int count;
    int account;

    switch (category) {
    case 0:
        return mLedger->GetGameRevenue(game);
    case 1:
        account = kOwnerRevenueTickets;
        count = finances->GetTicketPrices()->GetCount();
        break;
    case 2:
        account = kOwnerRevenueSouvenirs;
        count = finances->GetSouvenirPrices()->GetCount();
        break;
    case 3:
        account = kOwnerRevenueConcessions;
        count = finances->GetConcessionPrices()->GetCount();
        break;
    default:
        return 0.0f;
    }
    for (int item = 0; item < count; ++item)
        revenue += mLedger->GetSale(account, item, game)->mSold *
                   mLedger->GetSale(account, item, game)->mPrice;
    return revenue;
}
