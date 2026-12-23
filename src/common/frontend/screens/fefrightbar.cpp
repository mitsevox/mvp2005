#include "common/frontend/screens/fefrightbar.h"

#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/happiness.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/standings.h"
#include "common/database/teamrecords.h"
#include "common/frontend/febeastmomentumlogic.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

extern "C" char* strlwr(char* text);

// The text for how much the fans of a club care, which rates its owner.
int GetFanInterestText(unsigned int team);

// Finds the parts of the panel that depend on the kind of franchise.
void cFEFRightBar::Init() {
    cFEMenuScreen::Init();
    FindTop();
    FindArt();
}

// Opens the panel on the page that was on show last. In spring training its sign is turned on, but
// the whole panel stays hidden, as on the screens that have no room for it.
void cFEFRightBar::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings* settings = cFESettings::Get();
    mLevel = cFESettings::Get()->mData.mUnk600;
    if (cFESettings::Get()->IsOwner()) {
        Get("MGRRATING", true)->SetVisible(false);
        Get("FANSTATUS", true)->SetVisible(true);
    } else if (cFESettings::Get()->IsDynasty()) {
        Get("MGRRATING", true)->SetVisible(true);
        Get("FANSTATUS", true)->SetVisible(false);
    }
    GetArt()->SetVisible(true);
    GetTop()->SetVisible(true);
    GetOtherArt()->SetVisible(false);
    GetOtherTop()->SetVisible(false);
    cFEElement* springTraining = Find("SPRINGTRAIN", true);
    if (springTraining) {
        bool isSpring = cSeason::Get()->IsSpringTraining();
        springTraining->SetVisible(isSpring);
        Get("INFOMODE", true)->SetEnabled(!isSpring);
    }
    if (cSeason::Get()->IsSpringTraining()) {
        GetTop()->SetVisible(false);
        Get("RIGHTBARBOTTOM", true)->SetVisible(false);
        mUnk144 = 0;
        SetVisible(false);
    } else if (cFESettings::Get()->IsFranchise() &&
               !(settings->mStampFlags & FE_STAMP_FLAG_DISABLE_RIGHTBAR)) {
        ReadMeterWidth();
        mPage = cFESettings::Get()->mData.mUnk010;
        if (mPage == PAGE_STANDINGS && !IsRegularSeason())
            mPage = PAGE_TODAYS_GAME;
        if (mPage == PAGE_TEAM_INFO && !UsesBudget())
            mPage = PAGE_TODAYS_GAME;
        Get("INFOMODE", true)
            ->AsSpinGroup()
            ->GetType(FEELEMENT_TEXT_LIST, true)
            ->AsTextList()
            ->SetIndex(mPage);
        ShowPage();
        ShowTeam();
        MarkEntered();
        SetVisible(true);
    } else {
        SetEnabled(false);
        SetVisible(false);
    }
}

// Remembers the page for the next time the bar opens.
void cFEFRightBar::OnExited() {
    cFESettings::Get()->mData.mUnk010 = mPage;
}

// Remembers which page of the panel is on show.
void cFEFRightBar::Unk238() {
    if (mVisible)
        mUnk138 = Get("INFOMODE", true)
                      ->AsSpinGroup()
                      ->GetType(FEELEMENT_TEXT_LIST, true)
                      ->AsTextList()
                      ->GetIndex();
}

// Turns to the page before, around from the first to the last.
bool cFEFRightBar::OnPrevious(int pad) {
    cFETextList* list =
        Get("INFOMODE", true)->AsSpinGroup()->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    int page = mPage;
    if (!Get("INFOMODE", true)->mEnabled)
        return false;
    Get("INFOMODE", true)->AsSpinGroup()->OnPrevious(true);
    do {
        if (--page < PAGE_TODAYS_GAME)
            page = PAGE_LAST;
    } while ((!IsRegularSeason() && page == PAGE_STANDINGS) ||
             (!UsesBudget() && page == PAGE_TEAM_INFO) ||
             (!IsOwner() && (page == PAGE_OWNER_MONEY || page == PAGE_OWNER_RATING)));
    list->SetIndex(page);
    mPage = page;
    ShowPage();
    return true;
}

// Stops turning the pages back.
bool cFEFRightBar::OnPreviousReleased(int pad) {
    Get("INFOMODE", true)->AsSpinGroup()->OnPreviousReleased();
    return false;
}

// Turns to the page after, around from the last to the first.
bool cFEFRightBar::OnNext(int pad) {
    cFETextList* list =
        Get("INFOMODE", true)->AsSpinGroup()->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    int page = mPage;
    if (!Get("INFOMODE", true)->mEnabled)
        return false;
    Get("INFOMODE", true)->AsSpinGroup()->OnNext(true);
    do {
        if (page++ == PAGE_LAST)
            page = PAGE_TODAYS_GAME;
    } while ((!IsRegularSeason() && page == PAGE_STANDINGS) ||
             (!UsesBudget() && page == PAGE_TEAM_INFO) ||
             (!IsOwner() && (page == PAGE_OWNER_MONEY || page == PAGE_OWNER_RATING)));
    list->SetIndex(page);
    mPage = page;
    ShowPage();
    return true;
}

// Stops turning the pages on.
bool cFEFRightBar::OnNextReleased(int pad) {
    Get("INFOMODE", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// The user turned to another level of the organization: shows its club.
void cFEFRightBar::Unk230(int value, int value2) {
    mLevel = value;
    ShowPage();
}

// Remembers how wide the full momentum meter is drawn.
void cFEFRightBar::ReadMeterWidth() {
    mMeterWidth = GetTop()
                      ->Get("MOMENTUM", true)
                      ->AsGroup()
                      ->Get("METER", true)
                      ->AsGroup()
                      ->Get("METERBAR", true)
                      ->mWidth;
}

// Shows the chosen page and hides the other ones.
void cFEFRightBar::ShowPage() {
    if (mVisible) {
        ShowTeam();
        switch (mPage) {
        case PAGE_TODAYS_GAME:
            Get("TODAYSGAME", true)->SetVisible(true);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            ShowTodaysGame();
            break;
        case PAGE_UPCOMING_GAMES:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(true);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            ShowUpcomingGames();
            break;
        case PAGE_TEAM_INFO:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(true);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            ShowTeamInfo();
            break;
        case PAGE_OWNER_MONEY:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(true);
            Get("OWNERRATING", true)->SetVisible(false);
            ShowOwnerMoney();
            break;
        case PAGE_STANDINGS:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(true);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            ShowStandings();
            break;
        case PAGE_OWNER_RATING:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(true);
            if (IsOwner())
                ShowOwnerRating();
            break;
        }
    }
}

// Shows the club in its colors: its momentum and ratings, and the manager's rating or, for an owner,
// how happy the fans are and what is in the bank.
void cFEFRightBar::ShowTeam() {
    unsigned short text[128];
    bool isDynasty = cFESettings::Get()->IsDynasty();
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    unsigned int club = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    GetArt()->Get("COLORBAR", true)->AsShapeList()->SelectValue(club);
    GetArt()->Get("GRADIENT", true)->AsShapeList()->SelectValue(club);
    unsigned int team = cFESettings::Get()->mData.GetUnk600Payload();
    GetTop()->Get("MOMENTUM", true)->SetVisible(true);
    float strength = cSeason::Get()->GetTeamStrength(team);
    SetMeterValue(GetTop()->Get("MOMENTUM", true)->AsGroup()->Get("METER", true)->AsGroup(),
                  strength);
    if (isDynasty) {
        int rating = GetManagerRatingText();
        GetTop()->Get("MGRRATINGVAL", true)->AsText()->SetTextId(rating);
        GetTop()->Get("MGRRATINGVAL1", true)->AsText()->SetTextId(rating);
    } else {
        ShowFanHappiness(GetTop()->Get("FANSTATUS", true)->AsGroup());
        FormatMoney(text, lbl_8061930C->GetOwnerFinances()->GetLedger()->GetBalance(), 0, 3);
        GetTop()->Get("BANKBALANCE", true)->AsText()->SetText(text);
    }
    DatabaseTeamRatings ratings;
    ratings.Load(lbl_8061930C->GetTeamLevel(team));
    ShowTeamRatings(GetTop(), &ratings, team, 0);
}

// Shows today's game: the opponent, how strong it is and how much the fans care. On a day without
// one, says so and shows the next game. A club that waits for its opponent in the playoffs has a
// line of its own.
void cFEFRightBar::ShowTodaysGame() {
    char text[400];
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int day = cFESettings::Get()->mData.GetDay();
    unsigned int team = cFESettings::Get()->mData.GetUnk600Payload();
    int game = calendar->FindGame(day, team);
    int level = lbl_8061930C->GetTeamLevel(team);
    bool hasGame = game != kNoGame;
    bool isWaiting = false;
    cFEGroup* today = Get("GAMETODAY", true)->AsGroup();
    cFEGroup* noGame = Get("NOGAMETODAY", true)->AsGroup();
    cFEGroup* bye = Get("BYETHISROUND", true)->AsGroup();
    if (cSeason::Get()->IsPlayoffs()) {
        int round = GetPlayoffRound(level);
        if (round == PLAYOFF_ROUND_OVER) {
            hasGame = false;
        } else {
            cPlayoffSeries series[kMaxPlayoffSeries];
            int count = ListPlayoffSeries(round, series, kMaxPlayoffSeries, level);
            for (int i = 0; i < count; ++i) {
                if (series[i].GetHomeTeam() == team && series[i].GetAwayTeam() == team)
                    isWaiting = true;
            }
        }
    }
    if (isWaiting) {
        unsigned short line[100];
        today->SetVisible(false);
        noGame->SetVisible(false);
        bye->SetVisible(true);
        cFEText* message = bye->Get("TX1", true)->AsText();
        DatabaseLocaleResources* locale = lbl_8061977C;
        const unsigned short* format = locale->GetText(9612);
        USTR_sprintf(line, format, locale->GetText(GetTeamName1IdByKey(team)));
        message->SetText(line);
    } else if (hasGame) {
        unsigned int opponent = calendar->GetOpponent(level, game, team);
        cFEGroup* group = Get("TODAYSGAME", true)->AsGroup();
        today->SetVisible(true);
        noGame->SetVisible(false);
        bye->SetVisible(false);
        group->Get("OVERALL", true)->SetVisible(true);
        group->Get("GAMEIMPACT", true)->SetVisible(true);
        group->Get("OPPLOGO", true)
            ->AsShapeList()
            ->SetLeague(lbl_8061930C->GetTeamLevel(opponent), false);
        group->Get("OPPLOGO", true)->AsShapeList()->SelectValue(opponent);
        lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, opponent, text);
        GetPath("RIGHTBARBOTTOM/TODAYSGAME/GAMETODAY/TEAM")->AsText()->SetText(text);
        GetPath("RIGHTBARBOTTOM/TODAYSGAME/GAMETODAY/TEAM1")->AsText()->SetText(text);
        float momentum = cFEBEASTMomentumLogic::Get()->GetMomentum(opponent);
        SetMeterValue(group->Get("OVERALL", true)->AsGroup()->Get("METER", true)->AsGroup(),
                      momentum);
        sprintf(text, "%d", cSeason::Get()->GetFanInterest(game, team));
        group->Get("GAMEIMPACTVAL", true)->AsText()->SetText(text);
        DatabaseTeamRatings ratings;
        ratings.Load(lbl_8061930C->GetTeamLevel(opponent));
        ShowTeamRatings(group, &ratings, opponent, 0);
    } else {
        unsigned short line[100];
        cFEGroup* next = noGame->Get("NEXTGAME", true)->AsGroup();
        cFEGroup* noNext = noGame->Get("NONEXTGAME", true)->AsGroup();
        today->SetVisible(false);
        noGame->SetVisible(true);
        bye->SetVisible(false);
        cFEText* message = noGame->Get("TX1", true)->AsText();
        DatabaseLocaleResources* locale = lbl_8061977C;
        const unsigned short* format = locale->GetText(9611);
        USTR_sprintf(line, format, locale->GetText(GetTeamName1IdByKey(team)));
        message->SetText(line);
        game = calendar->FindGame(game + 1, kSearchForward, kGameNotPlayed, mLevel,
                                  cFESettings::Get()->mData.GetUnk600Payload(), kOpponentAny,
                                  NUM_TEAM_SIDES, 0, kNoDivision);
        if (game == kNoGame) {
            next->SetVisible(false);
            noNext->SetVisible(true);
        } else {
            unsigned short date[100];
            cFEShapeList* logo = next->Get("OPPLOGO", true)->AsShapeList();
            cFEText* dateText = next->Get("DATE", true)->AsText();
            next->SetVisible(true);
            noNext->SetVisible(false);
            unsigned int opponent =
                calendar->GetOpponent(level, game, cFESettings::Get()->mData.GetUnk600Payload());
            int index = cFESettings::FindTeam(opponent);
            logo->SetLeague(mLevel, false);
            logo->SelectTeam(cFESettings::GetTeamKey(index), false);
            lbl_8061930C->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION, opponent, line);
            next->Get("TEAM", true)->AsText()->SetText(line);
            next->Get("TEAM1", true)->AsText()->SetText(line);
            PackedCalendarDate gameDate = GetDayDate(lbl_8061930C->GetGameDay(game, mLevel));
            FormatDate(&gameDate, date, FEDATE_NUMBERS);
            dateText->SetText(date);
        }
    }
}

// Shows the next three games of the club, the opponent and how much the fans care.
void cFEFRightBar::ShowUpcomingGames() {
    unsigned short text[32];
    unsigned short format[32];
    char name[16];
    int game = 0;
    cFEGroup* games = Get("UPCOMINGGAMES", true)->AsGroup();
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    unsigned int team = cFESettings::Get()->mData.GetUnk600Payload();
    int level = lbl_8061930C->GetTeamLevel(team);
    if (cSeason::Get()->IsPlayoffs()) {
        int round = GetPlayoffRound(level);
        if (round == PLAYOFF_ROUND_OVER) {
            game = kNoGame;
        } else {
            cPlayoffSeries series[kMaxPlayoffSeries];
            int count = ListPlayoffSeries(round, series, kMaxPlayoffSeries, level);
            for (int i = 0; i < count; ++i) {
                if (series[i].GetHomeTeam() == team && series[i].GetAwayTeam() == team)
                    game = kNoGame;
            }
        }
    }
    for (int i = 1; i <= 3; ++i) {
        if (game != kNoGame)
            game = calendar->FindGame(game, kSearchForward, kGameNotPlayed, mLevel, team,
                                      kOpponentAny, NUM_TEAM_SIDES, 0, kNoDivision);
        sprintf(name, "GAME%d", i);
        cFEGroup* group = games->Get(name, true)->AsGroup();
        cFEShapeList* logo = group->Get("OPPLOGO", true)->AsShapeList();
        cFEText* impact = group->Get("IMPACT", true)->AsText();
        if (game == kNoGame) {
            for (int j = i; j <= 3; ++j) {
                sprintf(name, "GAME%d", j);
                group = games->Get(name, true)->AsGroup();
                logo = group->Get("OPPLOGO", true)->AsShapeList();
                impact = group->Get("IMPACT", true)->AsText();
                logo->SetVisible(false);
                impact->SetVisible(false);
            }
            break;
        }
        logo->SetVisible(true);
        impact->SetVisible(true);
        unsigned int opponent = calendar->GetOpponent(mLevel, game, team);
        logo->SetLeague(mLevel, false);
        logo->SelectTeam(opponent, false);
        IsRegularSeason();
        int interest = cSeason::Get()->GetFanInterest(game, team);
        ++game;
        USTR_decodehex(format, (const unsigned char*)"%s %d");
        USTR_sprintf(text, format, lbl_8061977C->GetText(6066), interest);
        impact->SetText(text);
    }
}

// Shows the club's budget, payroll, the penalty for spending too much and the money that is left.
void cFEFRightBar::ShowTeamInfo() {
    unsigned short text[16];
    cFEGroup* info = Get("TEAMINFO", true)->AsGroup();
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    int team = cFESettings::FindTeam(organization);
    int hasBudget = 0;
    if (lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1)
        hasBudget = 1;
    info->Get("USERTEAMLOGO", true)->AsShapeList()->SetIndex(team);
    if (hasBudget) {
        float budget = lbl_8061930C->GetBudget(organization);
        FormatMoney(text, budget, 0, 3);
        info->Get("BUDGETVAL", true)->AsText()->SetText(text);
    } else {
        info->Get("BUDGETVAL", true)->AsText()->SetTextId(6731);
    }
    float payroll = lbl_8061930C->GetPayroll(organization);
    FormatMoney(text, payroll, 0, 3);
    info->Get("PAYROLLVAL", true)->AsText()->SetText(text);
    if (hasBudget) {
        float penalty = lbl_8061930C->GetPenalty(organization, 0);
        FormatMoney(text, penalty, 0, 3);
        info->Get("PENALTYVAL", true)->AsText()->SetText(text);
    } else {
        info->Get("PENALTYVAL", true)->AsText()->SetTextId(6731);
    }
    USTR_strcpy(text, info->Get("PENALTYVAL", true)->AsText()->GetText());
    AppendText(text, lbl_8061977C->GetText(19819));
    info->Get("PENALTYVAL", true)->AsText()->SetText(text);
    if (hasBudget) {
        float money = lbl_8061930C->GetMoneyLeft(organization);
        FormatMoney(text, money, 0, 3);
        info->Get("BANKVAL", true)->AsText()->SetText(text);
    } else {
        info->Get("BANKVAL", true)->AsText()->SetTextId(6731);
    }
}

// Shows the standings of the club's division, with the club's own row marked.
void cFEFRightBar::ShowStandings() {
    char text[100];
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int team = GetAffiliate(tables->GetLabelRowWord(0), mLevel);
    int division = tables->ReadLookupIntByKey(TEAM_DIVISION, team);
    cDivisionStandings& standings = GetDivisionStandings(division, 0);
    unsigned int count = standings.GetCount();
    cFEGroup* group = Get("STANDINGS", true)->AsGroup();
    cFEGridGroup* grid = group->Get("CELL", true)->AsGridGroup();
    grid->SetRowCount(count + 1, false);
    group->Get("DIVISIONVAL", true)
        ->AsText()
        ->SetText(lbl_8061977C->GetText(GetDivisionText(division)));
    for (unsigned int i = 0; i < count; ++i) {
        cDivisionStanding standing = standings[i];
        tables->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, standing.mTeam, text);
        strlwr(text);
        grid->SetCellText(i + 1, 0, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", standing.mWins);
        grid->SetCellText(i + 1, 1, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", standing.mLosses);
        grid->SetCellText(i + 1, 2, text, FEELEMENT_TEXT_BUTTON);
        float percentage = standing.mWins + standing.mLosses > 0
                               ? (float)standing.mWins / (standing.mWins + standing.mLosses)
                               : 0.0f;
        sprintf(text, "%.3f", percentage);
        grid->SetCellText(i + 1, 3, DropLeadingZero(text), FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%.1f", standing.mGamesBehind);
        grid->SetCellText(i + 1, 4, text, FEELEMENT_TEXT_BUTTON);
        if (team == standing.mTeam)
            grid->SetRowSelected(i + 1, true);
        else
            grid->SetRowSelected(i + 1, false);
    }
}

// Shows an owner this year's revenue and expenses, what is left of them and the bank balance. The
// last two are green, or red below zero.
void cFEFRightBar::ShowOwnerMoney() {
    unsigned short text[50];
    cFEGridGroup* grid = Get("OWNERMODE", true)->AsGroup()->Get("OWNERCELL", true)->AsGridGroup();
    float expenses = 0.0f;
    float revenue = 0.0f;
    float profit = 0.0f;
    cOwnerLedger* ledger = lbl_8061930C->GetOwnerFinances()->GetLedger();
    int row = 0;
    for (int i = 0; i < kNumOwnerRevenues; ++i)
        revenue += ledger->GetRevenue(i);
    for (int j = 0; j < kNumOwnerExpenses; ++j)
        expenses += ledger->GetExpense(j);
    FormatMoney(text, revenue, 0, 3);
    grid->SetCellText(row++, 1, text, FEELEMENT_TEXT);
    FormatMoney(text, expenses, 0, 3);
    grid->SetCellText(row++, 1, text, FEELEMENT_TEXT);
    profit = revenue - expenses;
    FormatMoney(text, profit, 0, 3);
    grid->SetCellText(row, 1, text, FEELEMENT_TEXT);
    if (profit < 0.0f) {
        cFloatColor red(173, 44, 20, 255);
        grid->GetCell(row++, 1)->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextColor(red);
    } else {
        cFloatColor green(77, 192, 20, 255);
        grid->GetCell(row++, 1)->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextColor(green);
    }
    float balance = lbl_8061930C->GetOwnerFinances()->GetLedger()->GetBalance();
    FormatMoney(text, balance, 0, 3);
    grid->SetCellText(row, 1, text, FEELEMENT_TEXT);
    if (balance < 0.0f) {
        cFloatColor red(173, 44, 20, 255);
        grid->GetCell(row, 1)->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextColor(red);
    } else {
        cFloatColor green(77, 192, 20, 255);
        grid->GetCell(row, 1)->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextColor(green);
    }
}

// Shows the rating of the user as an owner in words.
void cFEFRightBar::ShowOwnerRating() {
    unsigned int team = lbl_8061930C->GetLabelRowWord(0);
    int textId = GetFanInterestText(lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, team));
    Get("OWNERRATINGVAL", true)->AsText()->SetTextId(textId);
}

// Whether the playoffs of the major league have not begun.
bool cFEFRightBar::IsRegularSeason() {
    return GetPlayoffRound(kTeamLevelMajor) == PLAYOFF_ROUND_NONE;
}

// Whether the clubs have to keep to a budget. Never for an owner.
bool cFEFRightBar::UsesBudget() {
    return lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1 && !IsOwner();
}

// Whether the franchise is in owner mode.
bool cFEFRightBar::IsOwner() {
    return cFESettings::Get()->IsOwner();
}

// Turns to the page before or after with the arrows.
void cFEFRightBar::OnSpin(cFESpinGroup* spin, bool next) {
    cFETextList* list =
        Get("INFOMODE", true)->AsSpinGroup()->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    int page = mPage;
    if (!Get("INFOMODE", true)->mEnabled)
        return;
    switch (next) {
    case false:
        do {
            if (--page < PAGE_TODAYS_GAME)
                page = PAGE_LAST;
        } while ((!IsRegularSeason() && page == PAGE_STANDINGS) ||
                 (!UsesBudget() && page == PAGE_TEAM_INFO) ||
                 (!IsOwner() && (page == PAGE_OWNER_MONEY || page == PAGE_OWNER_RATING)));
        break;
    case true:
        do {
            if (page++ == PAGE_LAST)
                page = PAGE_TODAYS_GAME;
        } while ((!IsRegularSeason() && page == PAGE_STANDINGS) ||
                 (!UsesBudget() && page == PAGE_TEAM_INFO) ||
                 (!IsOwner() && (page == PAGE_OWNER_MONEY || page == PAGE_OWNER_RATING)));
        break;
    }
    list->SetIndex(page);
    mPage = page;
    ShowPage();
}

// Finds the pictures of an owner and of a manager. The one that fits the franchise comes first.
void cFEFRightBar::FindArt() {
    if (cFESettings::Get()->IsOwner()) {
        mArt = Get("OWNERART", true)->AsGroup();
        mOtherArt = Get("DYNASTYART", true)->AsGroup();
    } else {
        mArt = Get("DYNASTYART", true)->AsGroup();
        mOtherArt = Get("OWNERART", true)->AsGroup();
    }
}

// The picture for this kind of franchise.
cFEGroup* cFEFRightBar::GetArt() {
    if (!mArt)
        FindArt();
    return mArt;
}

// The picture for the other kind of franchise.
cFEGroup* cFEFRightBar::GetOtherArt() {
    if (!mOtherArt)
        FindArt();
    return mOtherArt;
}

// The same with the top of the panel.
void cFEFRightBar::FindTop() {
    if (cFESettings::Get()->IsOwner()) {
        mTop = Get("OWNERTOP", true)->AsGroup();
        mOtherTop = Get("DYNASTYTOP", true)->AsGroup();
    } else {
        mTop = Get("DYNASTYTOP", true)->AsGroup();
        mOtherTop = Get("OWNERTOP", true)->AsGroup();
    }
}

// The top for this kind of franchise.
cFEGroup* cFEFRightBar::GetTop() {
    if (!mTop)
        FindTop();
    return mTop;
}

// The top for the other kind of franchise.
cFEGroup* cFEFRightBar::GetOtherTop() {
    if (!mOtherTop)
        FindTop();
    return mOtherTop;
}
