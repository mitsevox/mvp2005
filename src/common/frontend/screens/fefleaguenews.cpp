#include "common/frontend/screens/fefleaguenews.h"

#include "common/assetmanager/assetmanager.h"
#include "common/database/awards.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/playerposition.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

static int ListTeamInjuries(cFEGridGroup* grid, unsigned int team);
static int ListTeamSuspensions(cFEGridGroup* grid, unsigned int team);

// Starts with nothing looked up or chosen.
cFEFLeagueNews::cFEFLeagueNews(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mActiveScroll = 0;
    mTopic = LEAGUE_NEWS_TEAM_TRANSACTIONS;
    mShowsAllStars = false;
    mStatSet = STATS_THIS_YEAR;
}

// Has nothing of its own to find in the layout.
void cFEFLeagueNews::Init() {
    cFEMenuScreen::Init();
}

// Finds the parts of the layout and shows the first topic, or the one that an email opened the
// screen for. The all-star teams are picked once theirs has played a game or this is the day of it;
// team 30 is the American League's. From the playoffs on the voting is shown again, by the numbers
// of the regular season, which count as last year's then.
void cFEFLeagueNews::OnEnter() {
    cFEScreen::OnEnter();
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    mTopBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
    mTopBar->HideTeam();
    mTopBar->ShowTeam();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(1, 6667);
    mUserTeam = gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, gDatabase->GetLabelRowWord(0));
    mUserLeague = gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, mUserTeam);
    mPage = Get("PAGE", true)->AsGroup();
    mReports = Get("REPORTS", true)->AsGroup();
    mAllStarVoting = Get("ALLSTARVOTING", true)->AsGroup();
    mRaces = Get("RACES", true)->AsGroup();
    mMvpRaceGrid = Get("MVPRACECELL", true)->AsGridGroup();
    mAwardsGrid = Get("AWARDSCELL", true)->AsGridGroup();
    mTransactionsGrid = Get("TRANSACTIONSCEL", true)->AsGridGroup();
    mVScroll = mAwardsGrid->Get("VSCROLL", true)->AsGroup();
    mAllStarTitles = mAwardsGrid->Get("TITLESALLSTAR", true)->AsGroup();
    mAwardRowLights[0] = mAwardsGrid->Get("Y0HILITE", true);
    mAwardRowLights[1] = mAwardsGrid->Get("Y1HILITE", true);
    mAwardRowLights[2] = mAwardsGrid->Get("Y2HILITE", true);
    mAwardRowLights[3] = mAwardsGrid->Get("Y3HILITE", true);
    mAwardRowLights[4] = mAwardsGrid->Get("Y4HILITE", true);
    mTransactionRowLights[0] = mTransactionsGrid->Get("Y0HILITE", true);
    mTransactionRowLights[1] = mTransactionsGrid->Get("Y1HILITE", true);
    mTransactionRowLights[2] = mTransactionsGrid->Get("Y2HILITE", true);
    mTransactionRowLights[3] = mTransactionsGrid->Get("Y3HILITE", true);
    mTransactionRowLights[4] = mTransactionsGrid->Get("Y4HILITE", true);
    mTransactionRowLights[5] = mTransactionsGrid->Get("Y5HILITE", true);
    mTransactionRowLights[6] = mTransactionsGrid->Get("Y6HILITE", true);
    mTransactionRowLights[7] = mTransactionsGrid->Get("Y7HILITE", true);
    mTransactionRowLights[8] = mTransactionsGrid->Get("Y8HILITE", true);
    mTransactionRowLights[9] = mTransactionsGrid->Get("Y9HILITE", true);
    mTransactionRowLights[10] = mTransactionsGrid->Get("Y10HILITE", true);
    mTransactionRowLights[11] = mTransactionsGrid->Get("Y11HILITE", true);
    mTransactionRowLights[12] = mTransactionsGrid->Get("Y12HILITE", true);
    memset(mUserRows, 0, sizeof(mUserRows));
    mStatement = Get("STATEMENT", true)->AsText();
    if (GetPlayoffRound(kTeamLevelMajor) == PLAYOFF_ROUND_NONE) {
        mStatSet = STATS_THIS_YEAR;
        int games = (int)gDatabase->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES,
                                                             cFESettings::GetTeamKey(30), 1);
        if (games > 0)
            mShowsAllStars = true;
        else if (calendar->HasAllStarGame(cSeason::Get()->GetCurrentDay(), kTeamLevelMajor) == 1)
            mShowsAllStars = true;
        else
            mShowsAllStars = false;
    } else {
        mStatSet = STATS_LAST_YEAR;
        mShowsAllStars = false;
    }
    mTeamLogos = mReports->Get("CROPPEDLOGOS", true)->AsShapeList();
    mTeamList = mReports->Get("TEAM", true)->AsTextList();
    mLevelSpin = mReports->Get("LEAGUESG", true)->AsSpinGroup();
    mLevelList = mLevelSpin->Get("LEAGUE", true)->AsTextList();
    mTeamLogos->SetExtraTeams(false);
    mTeamList->SetExtraTeams(false);
    mTeamLogos->SetFollowsOrganization(1);
    mTeamList->SetFollowsOrganization(1);
    mLevelList->Clear();
    mLevelList->Add(16311, kTeamLevelMajor);
    mLevelList->Add(16312, kTeamLevelAAA);
    mLevelList->Add(16313, kTeamLevelAA);
    mLevelList->Add(22901, kTeamLevelA);
    mVoteLeagueList = Get("ALLSTARVOTING", true)
                          ->AsGroup()
                          ->Get("SG1", true)
                          ->AsSpinGroup()
                          ->Get("LEAGUE", true)
                          ->AsTextList();
    mVoteLeagueList->Clear();
    mVoteLeagueList->Add(8231, LEAGUE_AMERICAN);
    mVoteLeagueList->Add(8232, LEAGUE_NATIONAL);
    mLeagueSpin = Get("RACES", true)->AsGroup()->GetType(FEELEMENT_SPIN_GROUP, true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    if (cFESettings::Get()->GetStamp() == FE_STAMP_EMAIL) {
        int topic;
        int team;
        cFESettings::Get()->mData.GetLeagueNews(&topic, &team);
        mTeamLogos->SelectTeam(team, false);
        mTeamList->SelectTeam(team, false);
        mLevelList->SelectValue(gDatabase->GetTeamLevel(team));
        mPage->GetType(FEELEMENT_SPIN_GROUP, true)->AsSpinGroup()->SetIndex(topic);
        SetTopic(topic);
        if (topic == LEAGUE_NEWS_SUSPENSIONS) {
            mLeagueList->SelectValue(gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, team));
            ShowSuspensions();
        }
    } else {
        SetTopic(LEAGUE_NEWS_TEAM_TRANSACTIONS);
    }
    ShowLevel();
}

// Shows one topic of the league news: hides everything, then brings up the page and the table that
// the topic needs and fills them.
void cFEFLeagueNews::SetTopic(int topic) {
    mReports->SetVisible(false);
    mReports->SetEnabled(false);
    mAllStarVoting->SetVisible(false);
    mAllStarVoting->SetEnabled(false);
    mRaces->SetVisible(false);
    mRaces->SetEnabled(false);
    mMvpRaceGrid->SetVisible(false);
    mMvpRaceGrid->SetEnabled(false);
    mAwardsGrid->SetVisible(false);
    mAwardsGrid->SetEnabled(false);
    mTransactionsGrid->SetVisible(false);
    mTransactionsGrid->SetEnabled(false);
    mAllStarTitles->SetVisible(false);
    mAllStarTitles->SetEnabled(false);
    mStatement->SetVisible(false);
    mVScroll->SetVisible(false);
    mVScroll->SetEnabled(false);
    mActiveScroll = 0;
    mTopic = topic;
    switch (topic) {
    case LEAGUE_NEWS_TEAM_TRANSACTIONS:
        mActivePage = mReports;
        mActiveGrid = mTransactionsGrid;
        mReports->SetVisible(true);
        mReports->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        ShowTeamTransactions();
        break;
    case LEAGUE_NEWS_TEAM_INJURIES:
        mActivePage = mReports;
        mActiveGrid = mTransactionsGrid;
        mReports->SetVisible(true);
        mReports->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        ShowTeamInjuries();
        break;
    case LEAGUE_NEWS_TEAM_SUSPENSIONS:
        mActivePage = mReports;
        mActiveGrid = mTransactionsGrid;
        mReports->SetVisible(true);
        mReports->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        ShowTeamSuspensions();
        break;
    case LEAGUE_NEWS_TRANSACTIONS:
        FillLeagues(true);
        mActivePage = mRaces;
        mActiveGrid = mTransactionsGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        ShowTransactions();
        break;
    case LEAGUE_NEWS_INJURIES:
        FillLeagues(true);
        mActivePage = mRaces;
        mActiveGrid = mTransactionsGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        ShowInjuries();
        break;
    case LEAGUE_NEWS_SUSPENSIONS:
        FillLeagues(true);
        mActivePage = mRaces;
        mActiveGrid = mTransactionsGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        ShowSuspensions();
        break;
    case LEAGUE_NEWS_ALL_STARS:
        FillLeagues(false);
        if (!mShowsAllStars) {
            mActivePage = mAllStarVoting;
            mActiveGrid = mAwardsGrid;
            mAllStarVoting->SetVisible(true);
            mAllStarVoting->SetEnabled(true);
            mAwardRowLights[0]->SetVisible(false);
            mAwardRowLights[1]->SetVisible(false);
            mAwardRowLights[2]->SetVisible(false);
            mAwardRowLights[3]->SetVisible(false);
            mAwardRowLights[4]->SetVisible(false);
        } else {
            mActivePage = mRaces;
            mActiveGrid = mAwardsGrid;
            mRaces->SetVisible(true);
            mRaces->SetEnabled(true);
            mVScroll->SetVisible(true);
            mVScroll->SetEnabled(true);
            mAwardRowLights[0]->SetVisible(true);
            mAwardRowLights[1]->SetVisible(true);
            mAwardRowLights[2]->SetVisible(true);
            mAwardRowLights[3]->SetVisible(true);
            mAwardRowLights[4]->SetVisible(true);
            mActiveScroll = mVScroll->Get("VS1", true)->AsVScroll();
        }
        mAwardsGrid->SetVisible(true);
        mAwardsGrid->SetEnabled(true);
        mAllStarTitles->SetVisible(true);
        mAllStarTitles->SetEnabled(true);
        ShowAllStars();
        break;
    case LEAGUE_NEWS_CY_YOUNG:
    case LEAGUE_NEWS_MVP:
        FillLeagues(false);
        mActivePage = mRaces;
        mActiveGrid = mMvpRaceGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mMvpRaceGrid->SetVisible(true);
        mMvpRaceGrid->SetEnabled(true);
        ShowAwardRace(mTopic);
        break;
    }
}

// Lists the two leagues of the majors, and with the minors the other eight. The place in the list
// stays when the new one is long enough.
void cFEFLeagueNews::FillLeagues(bool withMinors) {
    int index = mLeagueList->GetIndex();
    mLeagueList->Clear();
    mLeagueList->Add(16461, LEAGUE_AMERICAN);
    mLeagueList->Add(16462, LEAGUE_NATIONAL);
    if (withMinors) {
        mLeagueList->Add(16463, LEAGUE_INTERNATIONAL);
        mLeagueList->Add(16464, LEAGUE_PACIFIC_COAST);
        mLeagueList->Add(16465, LEAGUE_EASTERN);
        mLeagueList->Add(16466, LEAGUE_SOUTHERN);
        mLeagueList->Add(16467, LEAGUE_TEXAS);
        mLeagueList->Add(22902, LEAGUE_CALIFORNIA);
        mLeagueList->Add(22903, LEAGUE_CAROLINA);
        mLeagueList->Add(22904, LEAGUE_A_3);
    }
    if (index < mLeagueList->GetCount())
        mLeagueList->SetIndex(index);
    else
        mLeagueList->SetIndex(0);
}

// Shows the teams of the chosen level of play and the report on the one that comes up.
void cFEFLeagueNews::ShowLevel() {
    int level = mLevelList->GetValue();
    mTeamLogos->SetLeague(level, false);
    mTeamList->SetLeague(level, false);
    OnSpin(mReports->Get("SG1", true)->AsSpinGroup(), true);
}

// Whether a team is one of the two in a move. For a club of the majors any team of its organization
// counts.
static bool IsTeamInvolved(unsigned int team, unsigned int first, unsigned int second) {
    cDatabaseTableManager* database = gDatabase;
    if (database->GetTeamLevel(team) == kTeamLevelMajor) {
        if ((first && database->GetOrganization(team) == database->GetOrganization(first)) ||
            (second && database->GetOrganization(team) == database->GetOrganization(second)))
            return true;
        return false;
    }
    if (first == team || second == team)
        return true;
    return false;
}

// Lists the trades, signings and releases of the chosen team, the latest first. There is room for
// 90, and nothing checks that there are no more. A signing or a release counts as one of the chosen
// team, also when a farm team of its organization made it.
void cFEFLeagueNews::ShowTeamTransactions() {
    cDatabaseTableManager* database = gDatabase;
    int count = 0;
    cTransaction* transactions = new ((cMemHeap*)0x500) cTransaction[kMaxTransactions];
    memset(transactions, 0, sizeof(cTransaction) * kMaxTransactions);
    int team = mTeamLogos->GetTeamKey();
    for (unsigned int row = 0; row < database->CountLinkRows(); ++row) {
        unsigned int first = 0;
        unsigned int second = 0;
        unsigned short day = 0;
        database->CopyLinkRowHeader(row, &first, &second, &day);
        if (IsTeamInvolved(team, first, second)) {
            int place;
            for (place = 0; place < count; ++place) {
                if (day > transactions[place].mDay) {
                    for (int i = count; i > place; --i)
                        transactions[i] = transactions[i - 1];
                    break;
                }
            }
            transactions[place].mKind = cTransaction::TRADE;
            transactions[place].mDay = day;
            transactions[place].mRow = row;
            ++count;
        }
    }
    for (unsigned int row = 0; row < database->CountFirstLinkListRows(); ++row) {
        if (IsTeamInvolved(team, database->GetFirstLinkListRowSecondWord(row), 0)) {
            int day = database->GetFirstLinkListRowTag(row);
            int place;
            for (place = 0; place < count; ++place) {
                if (day > transactions[place].mDay) {
                    for (int i = count; i > place; --i)
                        transactions[i] = transactions[i - 1];
                    break;
                }
            }
            transactions[place].mKind = cTransaction::SIGNING;
            transactions[place].mDay = day;
            transactions[place].mTeam = team;
            transactions[place].mRow = row;
            ++count;
        }
    }
    for (unsigned int row = 0; row < database->CountSecondLinkListRows(); ++row) {
        if (IsTeamInvolved(team, database->GetSecondLinkListRowSecondWord(row), 0)) {
            int day = database->GetSecondLinkListRowTag(row);
            int place;
            for (place = 0; place < count; ++place) {
                if (day > transactions[place].mDay) {
                    for (int i = count; i > place; --i)
                        transactions[i] = transactions[i - 1];
                    break;
                }
            }
            transactions[place].mKind = cTransaction::RELEASE;
            transactions[place].mDay = day;
            transactions[place].mTeam = team;
            transactions[place].mRow = row;
            ++count;
        }
    }
    ListTransactions(transactions, count, team);
    delete[] transactions;
}

// Whether a team of a league is one of the two in a move. For the two leagues of the majors any
// team of the organization counts.
static bool IsLeagueInvolved(unsigned int league, unsigned int first, unsigned int second) {
    cDatabaseTableManager* database = gDatabase;
    if (league <= LEAGUE_NATIONAL) {
        if (first && database->ReadLookupIntByKey(
                         TEAM_LEAGUE,
                         database->ReadPayloadIntByKey(ORG_TEAM_MLB,
                                                       database->GetOrganization(first))) == league)
            return true;
        if (second &&
            database->ReadLookupIntByKey(
                TEAM_LEAGUE, database->ReadPayloadIntByKey(
                                 ORG_TEAM_MLB, database->GetOrganization(second))) == league)
            return true;
        return false;
    }
    if (first && database->ReadLookupIntByKey(TEAM_LEAGUE, first) == league)
        return true;
    if (second && database->ReadLookupIntByKey(TEAM_LEAGUE, second) == league)
        return true;
    return false;
}

// Lists the trades, signings and releases of the chosen league, the latest first. The room for 90
// isn't checked here either.
void cFEFLeagueNews::ShowTransactions() {
    cDatabaseTableManager* database = gDatabase;
    int count = 0;
    int league = mLeagueList->GetValue();
    cTransaction* transactions = new ((cMemHeap*)0x500) cTransaction[kMaxTransactions];
    memset(transactions, 0, sizeof(cTransaction) * kMaxTransactions);
    for (unsigned int row = 0; row < database->CountLinkRows(); ++row) {
        unsigned int first = 0;
        unsigned int second = 0;
        unsigned short day = 0;
        database->CopyLinkRowHeader(row, &first, &second, &day);
        if (IsLeagueInvolved(league, first, second)) {
            int place;
            for (place = 0; place < count; ++place) {
                if (day > transactions[place].mDay) {
                    for (int i = count; i > place; --i)
                        transactions[i] = transactions[i - 1];
                    break;
                }
            }
            transactions[place].mKind = cTransaction::TRADE;
            transactions[place].mDay = day;
            transactions[place].mRow = row;
            ++count;
        }
    }
    for (unsigned int row = 0; row < database->CountFirstLinkListRows(); ++row) {
        if (IsLeagueInvolved(league, database->GetFirstLinkListRowSecondWord(row), 0)) {
            int day = database->GetFirstLinkListRowTag(row);
            int place;
            for (place = 0; place < count; ++place) {
                if (day > transactions[place].mDay) {
                    for (int i = count; i > place; --i)
                        transactions[i] = transactions[i - 1];
                    break;
                }
            }
            transactions[place].mKind = cTransaction::SIGNING;
            transactions[place].mDay = day;
            transactions[place].mTeam = database->GetFirstLinkListRowSecondWord(row);
            transactions[place].mRow = row;
            ++count;
        }
    }
    for (unsigned int row = 0; row < database->CountSecondLinkListRows(); ++row) {
        if (IsLeagueInvolved(league, database->GetSecondLinkListRowSecondWord(row), 0)) {
            int day = database->GetSecondLinkListRowTag(row);
            int place;
            for (place = 0; place < count; ++place) {
                if (day > transactions[place].mDay) {
                    for (int i = count; i > place; --i)
                        transactions[i] = transactions[i - 1];
                    break;
                }
            }
            transactions[place].mKind = cTransaction::RELEASE;
            transactions[place].mDay = day;
            transactions[place].mTeam = database->GetSecondLinkListRowSecondWord(row);
            transactions[place].mRow = row;
            ++count;
        }
    }
    ListTransactions(transactions, count, 0);
    delete[] transactions;
}

// Writes a line of text for each move into the table, broken over as many rows as it takes: who
// gets which players from whom for whom, or who signs or releases whom. Without a team it names the
// clubs, with one only the other side of a trade. A move on the same day as the one before should
// get no date, but the test looks at the entry behind the last one each time and never at the move,
// so all of them have one.
void cFEFLeagueNews::ListTransactions(const cTransaction* transactions, int count,
                                      unsigned int team) {
    cDatabaseTableManager* database = gDatabase;
    memset(mUserRows, 0, sizeof(mUserRows));
    if (count > 0) {
        char text[400];
        unsigned short message[400];
        unsigned short format[400];
        unsigned short position[400];
        unsigned short name[400];
        unsigned short line[400];
        unsigned short space[2];
        unsigned short tilde[2];
        int row = 0;
        mTransactionsGrid->SetRowCount(count * 4, false);
        mTransactionsGrid->Init();
        USTR_frombytes(space, (const unsigned char*)" ");
        USTR_frombytes(tilde, (const unsigned char*)"~");
        float width = mTransactionsGrid->Get("X1Y0", true)->AsGroup()->Get("TEXT", true)->mWidth;
        cAssetManager* assetManager = gAssetManager;
        FONT* font = assetManager->GetFont(mTransactionsGrid->Get("X1Y0", true)
                                               ->AsGroup()
                                               ->Get("TEXT", true)
                                               ->AsTextButton()
                                               ->GetFont());
        int lastDay = transactions[count].mDay + 1;
        for (int i = 0; i < count; ++i) {
            bool isUser = false;
            if (i > 0) {
                mTransactionsGrid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
                mTransactionsGrid->SetCellText(row, 1, "", FEELEMENT_TEXT_BUTTON);
                mTransactionsGrid->SetCellEnabled(row, 0, false);
                mTransactionsGrid->SetCellEnabled(row, 1, false);
                ++row;
            }
            if (lastDay > transactions[count].mDay) {
                PackedCalendarDate date = GetDayDate(transactions[i].mDay);
                sprintf(text, "%d/%d/%02d", date.month, date.day, date.year - 2000);
                mTransactionsGrid->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
            } else {
                mTransactionsGrid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
            }
            switch (transactions[i].mKind) {
            case cTransaction::TRADE: {
                unsigned int first = 0;
                unsigned int second = 0;
                unsigned short day = 0;
                database->CopyLinkRowHeader(transactions[i].mRow, &first, &second, &day);
                int side = 0;
                bool isAcquired = true;
                if (!team) {
                    if (first == mUserTeam || second == mUserTeam)
                        isUser = true;
                    database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION,
                                                  database->GetOrganization(first), text);
                    USTR_frombytes(message, (const unsigned char*)text);
                    USTR_strcpy(message + USTR_strlen(message), space);
                    USTR_strcpy(format, gLocale->GetText(13147));
                } else {
                    if (first == mUserTeam || second == mUserTeam)
                        isUser = true;
                    if (database->GetOrganization(first) == database->GetOrganization(team)) {
                        USTR_frombytes(message, (const unsigned char*)"");
                        isAcquired = true;
                        USTR_strcpy(format, gLocale->GetText(13139));
                    } else {
                        isAcquired = false;
                        database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION,
                                                      database->GetOrganization(first), text);
                        USTR_frombytes(message, (const unsigned char*)text);
                        USTR_strcpy(message + USTR_strlen(message), space);
                        USTR_strcpy(format, gLocale->GetText(13147));
                    }
                }
                for (int j = 0; j < 2; ++j) {
                    int players = database->CountLinkRowSectionValues(transactions[i].mRow, side);
                    for (int k = 0; k < players; ++k) {
                        unsigned int player =
                            database->GetLinkRowSectionValue(transactions[i].mRow, side, k);
                        USTR_frombytes(position, (const unsigned char*)GetPositionName(
                                                     database->ReadAuxiliaryIntByKey(
                                                         PLAYERATTRIB_PRIMARY_POSITION, player)));
                        database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, player, text);
                        strcat(text, " ");
                        database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player,
                                                         text + strlen(text));
                        USTR_frombytes(name, (const unsigned char*)text);
                        if (k > 0) {
                            if (k + 1 < players) {
                                USTR_strcpy(format, space);
                                USTR_strcpy(format + USTR_strlen(format), gLocale->GetText(13142));
                            } else {
                                USTR_strcpy(format, space);
                                USTR_strcpy(format + USTR_strlen(format), gLocale->GetText(13143));
                            }
                        }
                        USTR_substitute2(message + USTR_strlen(message), format, position, name);
                    }
                    if (j == 0) {
                        if (isAcquired) {
                            USTR_strcpy(format, space);
                            USTR_strcpy(format + USTR_strlen(format), gLocale->GetText(13144));
                            int other;
                            if (!team ||
                                database->GetOrganization(first) == database->GetOrganization(team))
                                other = database->GetOrganization(second);
                            else
                                other = database->GetOrganization(first);
                            database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, other, text);
                            USTR_frombytes(position, (const unsigned char*)text);
                            USTR_strcpy(message + USTR_strlen(message), space);
                            USTR_substitute(message + USTR_strlen(message), gLocale->GetText(13145),
                                            position);
                        } else {
                            USTR_strcpy(format, space);
                            USTR_strcpy(format + USTR_strlen(format), gLocale->GetText(13144));
                        }
                    }
                    side = 1;
                }
                break;
            }
            case cTransaction::SIGNING: {
                isUser = transactions[i].mTeam == mUserTeam;
                if (!team) {
                    database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION,
                                                  database->GetOrganization(transactions[i].mTeam),
                                                  text);
                    USTR_frombytes(format, (const unsigned char*)text);
                    USTR_strcpy(format + USTR_strlen(format), space);
                } else {
                    USTR_frombytes(format, (const unsigned char*)"");
                }
                USTR_strcpy(format + USTR_strlen(format), gLocale->GetText(!team ? 14950 : 13140));
                unsigned int player = database->GetFirstLinkListRowFirstWord(transactions[i].mRow);
                strcpy(text, GetPositionName(database->ReadAuxiliaryIntByKey(
                                 PLAYERATTRIB_PRIMARY_POSITION, player)));
                USTR_frombytes(position, (const unsigned char*)text);
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, player, text);
                strcat(text, " ");
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player, text + strlen(text));
                USTR_frombytes(name, (const unsigned char*)text);
                USTR_substitute2(message, format, position, name);
                break;
            }
            case cTransaction::RELEASE: {
                isUser = transactions[i].mTeam == mUserTeam;
                if (!team) {
                    database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION,
                                                  database->GetOrganization(transactions[i].mTeam),
                                                  text);
                    USTR_frombytes(format, (const unsigned char*)text);
                    USTR_strcpy(format + USTR_strlen(format), space);
                } else {
                    USTR_frombytes(format, (const unsigned char*)"");
                }
                USTR_strcpy(format + USTR_strlen(format), gLocale->GetText(!team ? 14951 : 13141));
                unsigned int player = database->GetSecondLinkListRowFirstWord(transactions[i].mRow);
                strcpy(text, GetPositionName(database->ReadAuxiliaryIntByKey(
                                 PLAYERATTRIB_PRIMARY_POSITION, player)));
                USTR_frombytes(position, (const unsigned char*)text);
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, player, text);
                strcat(text, " ");
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player, text + strlen(text));
                USTR_frombytes(name, (const unsigned char*)text);
                USTR_substitute2(message, format, position, name);
                break;
            }
            }
            int length = USTR_strlen(message);
            for (int start = 0; start < length;) {
                int letters = MeasureLine(message + start, width, font, space[0], tilde[0], false);
                USTR_strncpy(line, message + start, letters);
                mTransactionsGrid->SetCellText(row, 1, line, FEELEMENT_TEXT_BUTTON);
                if (isUser)
                    mUserRows[row / 32] |= 1 << (row % 32);
                start += letters;
                ++row;
            }
        }
        mTransactionsGrid->SetRowCount(row, false);
        mTransactionsGrid->SetRow(0);
        mTransactionsGrid->SetHighlighted(true);
        mStatement->SetVisible(false);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        LightUserRows(1);
    } else {
        mStatement->SetVisible(true);
        mStatement->SetText(gLocale->GetText(13138));
        mTransactionsGrid->SetVisible(false);
        mTransactionsGrid->SetEnabled(false);
    }
}

// Lists the injured players of the chosen team, or says that there are none. When it is the user's
// club all rows count as the user's and are lit.
void cFEFLeagueNews::ShowTeamInjuries() {
    cFEGridGroup* grid = mTransactionsGrid->AsGridGroup();
    int team = mTeamLogos->GetTeamKey();
    int count = ListTeamInjuries(grid, team);
    memset(mUserRows, 0, sizeof(mUserRows));
    if (team == mUserTeam) {
        memset(mUserRows, 0xFF, sizeof(mUserRows));
        LightUserRows(1);
    }
    if (!count) {
        mStatement->SetVisible(true);
        mStatement->SetText(gLocale->GetText(13133));
        grid->SetVisible(false);
        grid->SetEnabled(false);
    } else {
        mStatement->SetVisible(false);
        grid->SetVisible(true);
        grid->SetEnabled(true);
    }
}

// Lists the suspended players of the chosen team, or says that there are none. When it is the
// user's club all rows count as the user's and are lit.
void cFEFLeagueNews::ShowTeamSuspensions() {
    cFEGridGroup* grid = mTransactionsGrid->AsGridGroup();
    int team = mTeamLogos->GetTeamKey();
    int count = ListTeamSuspensions(grid, team);
    memset(mUserRows, 0, sizeof(mUserRows));
    if (team == mUserTeam) {
        memset(mUserRows, 0xFF, sizeof(mUserRows));
        LightUserRows(1);
    }
    if (!count) {
        mStatement->SetVisible(true);
        mStatement->SetText(gLocale->GetText(19750));
        grid->SetVisible(false);
        grid->SetEnabled(false);
    } else {
        mStatement->SetVisible(false);
        grid->SetVisible(true);
        grid->SetEnabled(true);
    }
}

// Writes the injuries of a team into the table, with the days that are left, and returns how many
// players are hurt.
static int ListTeamInjuries(cFEGridGroup* grid, unsigned int team) {
    cDatabaseTableManager* database = gDatabase;
    cPlayerList<40> players;
    ListInjuredPlayers(&players, team);
    unsigned int count = players.GetCount();
    players.Rewind();
    if (count) {
        unsigned short line[400];
        unsigned short space[2];
        unsigned short tilde[2];
        int row = 0;
        grid->SetRowCount(count * 3, false);
        grid->Init();
        USTR_frombytes(space, (const unsigned char*)" ");
        USTR_frombytes(tilde, (const unsigned char*)"~");
        float width = grid->Get("X0Y0", true)->AsGroup()->Get("TEXT", true)->mWidth;
        cAssetManager* assetManager = gAssetManager;
        FONT* font = assetManager->GetFont(
            grid->Get("X0Y0", true)->AsGroup()->Get("TEXT", true)->AsTextButton()->GetFont());
        const unsigned short* format = gLocale->GetText(13132);
        players.Rewind();
        for (unsigned int i = 0; i < count; ++i, players.Step()) {
            int days = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, players.Get());
            if (days > 0) {
                char text[400];
                unsigned short name[400];
                char number[400];
                unsigned short wideNumber[400];
                unsigned short message[400];
                sprintf(text, "(%s) ",
                        GetPositionName(database->ReadAuxiliaryIntByKey(
                            PLAYERATTRIB_PRIMARY_POSITION, players.Get())));
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, players.Get(),
                                                 text + strlen(text));
                strcat(text, " ");
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, players.Get(),
                                                 text + strlen(text));
                USTR_frombytes(name, (const unsigned char*)text);
                USTR_strcpy(name + USTR_strlen(name), format);
                sprintf(number, "%d", days);
                USTR_frombytes(wideNumber, (const unsigned char*)number);
                int injury =
                    database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, players.Get());
                USTR_substitute2(message, name, wideNumber,
                                 gLocale->GetText(GetInjuryTextId(injury)));
                if (i != 0) {
                    grid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
                    grid->SetCellText(row, 1, "", FEELEMENT_TEXT_BUTTON);
                    grid->SetCellEnabled(row, 0, false);
                    grid->SetCellEnabled(row, 1, false);
                    ++row;
                }
                int length = USTR_strlen(message);
                for (int start = 0; start < length;) {
                    int letters =
                        MeasureLine(message + start, width, font, space[0], tilde[0], false);
                    USTR_strncpy(line, message + start, letters);
                    grid->SetCellText(row, 0, line, FEELEMENT_TEXT_BUTTON);
                    grid->SetCellText(row, 1, "", FEELEMENT_TEXT_BUTTON);
                    start += letters;
                    ++row;
                }
            }
        }
        grid->SetRowCount(row, false);
        grid->SetRow(0);
        grid->SetHighlighted(true);
    }
    return count;
}

// Writes the suspensions of a team into the table, with the days that are left, and returns how
// many players are out. Unlike the injuries they start with an empty row.
static int ListTeamSuspensions(cFEGridGroup* grid, unsigned int team) {
    cDatabaseTableManager* database = gDatabase;
    cPlayerList<40> players;
    ListSuspendedPlayers(&players, team);
    unsigned int count = players.GetCount();
    players.Rewind();
    if (count) {
        unsigned short line[400];
        unsigned short space[2];
        unsigned short tilde[2];
        int row = 0;
        grid->SetRowCount(count * 3, false);
        grid->Init();
        USTR_frombytes(space, (const unsigned char*)" ");
        USTR_frombytes(tilde, (const unsigned char*)"~");
        float width = grid->Get("X0Y0", true)->AsGroup()->Get("TEXT", true)->mWidth;
        cAssetManager* assetManager = gAssetManager;
        FONT* font = assetManager->GetFont(
            grid->Get("X0Y0", true)->AsGroup()->Get("TEXT", true)->AsTextButton()->GetFont());
        const unsigned short* format = gLocale->GetText(19749);
        players.Rewind();
        for (unsigned int i = 0; i < count; ++i, players.Step()) {
            int days = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, players.Get());
            if (days > 0) {
                char text[400];
                unsigned short name[400];
                char number[400];
                unsigned short wideNumber[400];
                unsigned short message[100];
                sprintf(text, "(%s) ",
                        GetPositionName(database->ReadAuxiliaryIntByKey(
                            PLAYERATTRIB_PRIMARY_POSITION, players.Get())));
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, players.Get(),
                                                 text + strlen(text));
                strcat(text, " ");
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, players.Get(),
                                                 text + strlen(text));
                USTR_frombytes(name, (const unsigned char*)text);
                sprintf(number, "%d", days);
                USTR_frombytes(wideNumber, (const unsigned char*)number);
                USTR_substitute2(message, format, name, wideNumber);
                grid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
                grid->SetCellText(row, 1, "", FEELEMENT_TEXT_BUTTON);
                grid->SetCellEnabled(row, 0, false);
                grid->SetCellEnabled(row, 1, false);
                ++row;
                int length = USTR_strlen(message);
                for (int start = 0; start < length;) {
                    int letters =
                        MeasureLine(message + start, width, font, space[0], tilde[0], false);
                    USTR_strncpy(line, message + start, letters);
                    grid->SetCellText(row, 0, line, FEELEMENT_TEXT_BUTTON);
                    grid->SetCellText(row, 1, "", FEELEMENT_TEXT_BUTTON);
                    start += letters;
                    ++row;
                }
            }
        }
        grid->SetRowCount(row, false);
        grid->SetRow(0);
        grid->SetHighlighted(true);
    }
    return count;
}

// Lists the injured players of the chosen league by team, or says that there are none. A player who
// is in the list already is left out, but the loop then stays on that player, so the ones who come
// after on the same team are left out too.
void cFEFLeagueNews::ShowInjuries() {
    cDatabaseTableManager* database = gDatabase;
    cFEGridGroup* grid = mTransactionsGrid->AsGridGroup();
    memset(mUserRows, 0, sizeof(mUserRows));
    cTeamList<130> teams;
    ListTeams(&teams, GetLeagueTeams(mLeagueList->GetValue()));
    teams.Rewind();
    int count = 0;
    for (unsigned int i = 0; i < teams.GetCount(); ++i, teams.Step()) {
        int team = teams.Get();
        cPlayerList<40> players;
        ListInjuredPlayers(&players, team);
        players.Rewind();
        count += players.GetCount();
    }
    if (count) {
        unsigned short line[400];
        unsigned short space[2];
        unsigned short tilde[2];
        int row = 0;
        grid->SetRowCount(count * 3, false);
        grid->Init();
        USTR_frombytes(space, (const unsigned char*)" ");
        USTR_frombytes(tilde, (const unsigned char*)"~");
        float width = grid->Get("X1Y0", true)->AsGroup()->Get("TEXT", true)->mWidth;
        cAssetManager* assetManager = gAssetManager;
        FONT* font = assetManager->GetFont(
            grid->Get("X1Y0", true)->AsGroup()->Get("TEXT", true)->AsTextButton()->GetFont());
        const unsigned short* format = gLocale->GetText(13132);
        int* shownPlayers = new int[count];
        cPickListBase<int> shown(shownPlayers, count);
        teams.Rewind();
        for (unsigned int i = 0; i < teams.GetCount(); ++i, teams.Step()) {
            char text[400];
            unsigned short name[400];
            char number[400];
            unsigned short wideNumber[400];
            int team = teams.Get();
            cPlayerList<40> players;
            ListInjuredPlayers(&players, team);
            players.Rewind();
            for (unsigned int j = 0; j < players.GetCount(); ++j) {
                int days =
                    database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, players.Get());
                if (days > 0) {
                    bool isShown = false;
                    shown.Rewind();
                    for (unsigned int k = 0; k < shown.GetCount(); ++k, shown.Step()) {
                        bool isSame = shown.Get() == players.Get();
                        if (isSame) {
                            isShown = true;
                            break;
                        }
                    }
                    if (isShown)
                        continue;
                    shown.Append(players.Get());
                    unsigned short message[400];
                    sprintf(text, "(%s) ",
                            GetPositionName(database->ReadAuxiliaryIntByKey(
                                PLAYERATTRIB_PRIMARY_POSITION, players.Get())));
                    database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, players.Get(),
                                                     text + strlen(text));
                    strcat(text, " ");
                    database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, players.Get(),
                                                     text + strlen(text));
                    USTR_frombytes(name, (const unsigned char*)text);
                    USTR_strcpy(name + USTR_strlen(name), format);
                    sprintf(number, "%d", days);
                    USTR_frombytes(wideNumber, (const unsigned char*)number);
                    int injury =
                        database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, players.Get());
                    USTR_substitute2(message, name, wideNumber,
                                     gLocale->GetText(GetInjuryTextId(injury)));
                    if (row > 0) {
                        grid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
                        grid->SetCellText(row, 1, "", FEELEMENT_TEXT_BUTTON);
                        grid->SetCellEnabled(row, 0, false);
                        grid->SetCellEnabled(row, 1, false);
                        ++row;
                    }
                    if (j == 0) {
                        database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, teams.Get(), text);
                        grid->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
                    } else {
                        grid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
                    }
                    int length = USTR_strlen(message);
                    for (int start = 0; start < length;) {
                        int letters =
                            MeasureLine(message + start, width, font, space[0], tilde[0], false);
                        USTR_strncpy(line, message + start, letters);
                        start += letters;
                        grid->SetCellText(row, 1, line, FEELEMENT_TEXT_BUTTON);
                        if (teams.Get() == mUserTeam)
                            mUserRows[row / 32] |= 1 << (row % 32);
                        ++row;
                    }
                }
                players.Step();
            }
        }
        delete[] shownPlayers;
        grid->SetRowCount(row, false);
        grid->SetRow(0);
        grid->SetHighlighted(true);
    }
    if (!count) {
        mStatement->SetVisible(true);
        mStatement->SetText(gLocale->GetText(13133));
        grid->SetVisible(false);
        grid->SetEnabled(false);
    } else {
        mStatement->SetVisible(false);
        grid->SetVisible(true);
        grid->SetEnabled(true);
        LightUserRows(1);
    }
}

// Lists the suspended players of the chosen league by team, or says that there are none.
void cFEFLeagueNews::ShowSuspensions() {
    cDatabaseTableManager* database = gDatabase;
    cFEGridGroup* grid = mTransactionsGrid->AsGridGroup();
    memset(mUserRows, 0, sizeof(mUserRows));
    cTeamList<130> teams;
    ListTeams(&teams, GetLeagueTeams(mLeagueList->GetValue()));
    teams.Rewind();
    int count = 0;
    for (unsigned int i = 0; i < teams.GetCount(); ++i, teams.Step()) {
        int team = teams.Get();
        cPlayerList<40> players;
        ListSuspendedPlayers(&players, team);
        players.Rewind();
        count += players.GetCount();
    }
    if (count) {
        unsigned short line[400];
        unsigned short space[2];
        unsigned short tilde[2];
        int row = 0;
        grid->SetRowCount(count * 3, false);
        grid->Init();
        USTR_frombytes(space, (const unsigned char*)" ");
        USTR_frombytes(tilde, (const unsigned char*)"~");
        float width = grid->Get("X1Y0", true)->AsGroup()->Get("TEXT", true)->mWidth;
        cAssetManager* assetManager = gAssetManager;
        FONT* font = assetManager->GetFont(
            grid->Get("X1Y0", true)->AsGroup()->Get("TEXT", true)->AsTextButton()->GetFont());
        const unsigned short* format = gLocale->GetText(19749);
        teams.Rewind();
        for (unsigned int i = 0; i < teams.GetCount(); ++i, teams.Step()) {
            int team = teams.Get();
            cPlayerList<40> players;
            ListSuspendedPlayers(&players, team);
            players.Rewind();
            for (unsigned int j = 0; j < players.GetCount(); ++j, players.Step()) {
                int days =
                    database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, players.Get());
                if (days > 0) {
                    char text[400];
                    unsigned short name[400];
                    char number[400];
                    unsigned short wideNumber[400];
                    unsigned short message[100];
                    sprintf(text, "(%s) ",
                            GetPositionName(database->ReadAuxiliaryIntByKey(
                                PLAYERATTRIB_PRIMARY_POSITION, players.Get())));
                    database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, players.Get(),
                                                     text + strlen(text));
                    strcat(text, " ");
                    database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, players.Get(),
                                                     text + strlen(text));
                    USTR_frombytes(name, (const unsigned char*)text);
                    sprintf(number, "%d", days);
                    USTR_frombytes(wideNumber, (const unsigned char*)number);
                    USTR_substitute2(message, format, name, wideNumber);
                    if (row > 0) {
                        grid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
                        grid->SetCellText(row, 1, "", FEELEMENT_TEXT_BUTTON);
                        grid->SetCellEnabled(row, 0, false);
                        grid->SetCellEnabled(row, 1, false);
                        ++row;
                    }
                    if (j == 0) {
                        database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, teams.Get(), text);
                        grid->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
                    } else {
                        grid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
                    }
                    int length = USTR_strlen(message);
                    for (int start = 0; start < length;) {
                        int letters =
                            MeasureLine(message + start, width, font, space[0], tilde[0], false);
                        USTR_strncpy(line, message + start, letters);
                        start += letters;
                        grid->SetCellText(row, 1, line, FEELEMENT_TEXT_BUTTON);
                        if (teams.Get() == mUserTeam)
                            mUserRows[row / 32] |= 1 << (row % 32);
                        ++row;
                    }
                }
            }
        }
        grid->SetRowCount(row, false);
        grid->SetRow(0);
        grid->SetHighlighted(true);
    }
    if (!count) {
        mStatement->SetVisible(true);
        mStatement->SetText(gLocale->GetText(19750));
        grid->SetVisible(false);
        grid->SetEnabled(false);
    } else {
        mStatement->SetVisible(false);
        grid->SetVisible(true);
        grid->SetEnabled(true);
        LightUserRows(1);
    }
}

// Shows the all-star voting. Until the teams are picked these are the five players of the chosen
// league who lead at the chosen position; the voting opens on the first Sunday from May 15 on, and
// before it the screen says when. After that it is the team of the league. The outfielders are one
// position: the left, center and right fielders and those who play all three are ranked into one
// list. Players with the same score get the same place, with a T before it.
void cFEFLeagueNews::ShowAllStars() {
    memset(mUserRows, 0, sizeof(mUserRows));
    cDatabaseTableManager* database = gDatabase;
    cFEGridGroup* grid = mAwardsGrid->AsGridGroup();
    if (!mShowsAllStars) {
        PackedCalendarDate today = GetDayDate(cSeason::Get()->GetCurrentDay());
        bool isOpen = false;
        PackedCalendarDate start;
        start.day = 15;
        start.month = 5;
        start.year = today.year;
        while (GregorianWeekday(4, start.day, start.year) != 0)
            ++start.day;
        if (today.month > 5 || (today.month == 5 && today.day >= start.day))
            isOpen = true;
        if (!isOpen) {
            unsigned short text[400];
            mStatement->SetVisible(true);
            grid->SetVisible(false);
            grid->SetEnabled(false);
            USTR_sprintf(text, gLocale->GetText(13146), start.month, start.day, start.year - 2000);
            mStatement->SetText(text);
            return;
        }
        cSeasonAwards* awards = cSeason::Get()->GetAwards();
        cAwardCandidate candidates[kAllStarCandidates];
        int count = 0;
        memset(candidates, 0, sizeof(candidates));
        cDatabaseTableManager* database = gDatabase;
        cFEGridGroup* grid = mAwardsGrid->AsGridGroup();
        grid->SetRowCount(kAllStarCandidates, false);
        grid->Init();
        grid->Get("TITLESALLSTAR", true)->AsGroup()->Get("VOTES", true)->SetVisible(false);
        int league = mVoteLeagueList->GetValue();
        cTeamList<130> teams;
        ListTeams(&teams, GetLeagueTeams(league));
        teams.Rewind();
        switch (mAllStarVoting->Get("POSITIONS", true)->AsTextList()->GetIndex()) {
        case 0:
            count = awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_CATCHER,
                                           kAllStarCandidates, candidates, 1.0f, 0);
            break;
        case 1:
            count =
                awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_FIRST_BASE,
                                       kAllStarCandidates, candidates, 1.0f, 0);
            break;
        case 2:
            count =
                awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_SECOND_BASE,
                                       kAllStarCandidates, candidates, 1.0f, 0);
            break;
        case 3:
            count =
                awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_THIRD_BASE,
                                       kAllStarCandidates, candidates, 1.0f, 0);
            break;
        case 4:
            count =
                awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_SHORTSTOP,
                                       kAllStarCandidates, candidates, 1.0f, 0);
            break;
        case 5:
            awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_LEFT_FIELD,
                                   kAllStarCandidates, candidates, 1.0f, 0);
            awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_CENTER_FIELD,
                                   kAllStarCandidates, candidates, 1.0f, 0);
            awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_RIGHT_FIELD,
                                   kAllStarCandidates, candidates, 1.0f, 0);
            count = awards->RankAtPosition(AWARD_ALL_STAR_TEAM, &teams, mStatSet, POSITION_OUTFIELD,
                                           kAllStarCandidates, candidates, 1.0f, 0);
            break;
        }
        int row = 0;
        if (!count) {
            mStatement->SetVisible(true);
            grid->SetVisible(false);
            grid->SetEnabled(false);
            mStatement->SetText(gLocale->GetText(13135));
        } else {
            char text[400];
            unsigned short wideText[400];
            int place = 1;
            mStatement->SetVisible(false);
            grid->SetVisible(true);
            grid->SetEnabled(true);
            for (; row < count; ++row) {
                if (candidates[row].mTeam == mUserTeam)
                    mUserRows[row / 32] |= 1 << (row % 32);
                if (row == 0 || candidates[row].mValue < candidates[row - 1].mValue) {
                    place = row + 1;
                    if (row == count - 1 || candidates[row].mValue > candidates[row + 1].mValue)
                        sprintf(text, "%d", place);
                    else
                        sprintf(text, "T%d", place);
                } else {
                    sprintf(text, "T%d", place);
                }
                USTR_frombytes(wideText, (const unsigned char*)text);
                grid->SetCellText(row, 0, wideText, FEELEMENT_TEXT_BUTTON);
                USTR_frombytes(
                    wideText, (const unsigned char*)GetPositionName(database->ReadAuxiliaryIntByKey(
                                  PLAYERATTRIB_PRIMARY_POSITION, candidates[row].mPlayer)));
                grid->SetCellText(row, 1, wideText, FEELEMENT_TEXT_BUTTON);
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, candidates[row].mPlayer,
                                                 text);
                strcat(text, " ");
                database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, candidates[row].mPlayer,
                                                 text + strlen(text));
                USTR_frombytes(wideText, (const unsigned char*)text);
                grid->SetCellText(row, 2, wideText, FEELEMENT_TEXT_BUTTON);
                database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, candidates[row].mTeam, text);
                USTR_frombytes(wideText, (const unsigned char*)text);
                grid->SetCellText(row, 3, wideText, FEELEMENT_TEXT_BUTTON);
                USTR_frombytes(wideText, (const unsigned char*)"");
                grid->SetCellText(row, 4, wideText, FEELEMENT_TEXT_BUTTON);
            }
            USTR_frombytes(wideText, (const unsigned char*)"");
            for (; row < kAllStarCandidates; ++row) {
                grid->SetCellText(row, 0, wideText, FEELEMENT_TEXT_BUTTON);
                grid->SetCellText(row, 1, wideText, FEELEMENT_TEXT_BUTTON);
                grid->SetCellText(row, 2, wideText, FEELEMENT_TEXT_BUTTON);
                grid->SetCellText(row, 3, wideText, FEELEMENT_TEXT_BUTTON);
                grid->SetCellText(row, 4, wideText, FEELEMENT_TEXT_BUTTON);
            }
        }
        grid->SetRow(0);
        grid->SetHighlighted(true);
    } else {
        mStatement->SetVisible(false);
        grid->SetVisible(true);
        grid->SetEnabled(true);
        grid->SetRowCount(25, false);
        grid->Init();
        cTeamList<40> teams;
        char text[400];
        unsigned short wideText[400];
        grid->Get("TITLESALLSTAR", true)->AsGroup()->Get("VOTES", true)->SetVisible(false);
        cPlayerList<40> players;
        unsigned int set = GetLeagueTeams(mLeagueList->GetValue());
        if (set & TEAMS_AMERICAN_LEAGUE)
            ListTeamPlayers(&players, GetAllStarTeam(LEAGUE_AMERICAN));
        else if (set & TEAMS_NATIONAL_LEAGUE)
            ListTeamPlayers(&players, GetAllStarTeam(LEAGUE_NATIONAL));
        players.Rewind();
        for (unsigned int row = 0; row < players.GetCount(); ++row, players.Step()) {
            USTR_frombytes(wideText, (const unsigned char*)"");
            grid->SetCellText(row, 0, wideText, FEELEMENT_TEXT_BUTTON);
            USTR_frombytes(wideText,
                           (const unsigned char*)GetPositionName(database->ReadAuxiliaryIntByKey(
                               PLAYERATTRIB_PRIMARY_POSITION, players.Get())));
            grid->SetCellText(row, 1, wideText, FEELEMENT_TEXT_BUTTON);
            database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, players.Get(), text);
            strcat(text, " ");
            database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, players.Get(),
                                             text + strlen(text));
            USTR_frombytes(wideText, (const unsigned char*)text);
            grid->SetCellText(row, 2, wideText, FEELEMENT_TEXT_BUTTON);
            int team = database->GetPlayerTeam(players.Get());
            if (!team) {
                USTR_frombytes(wideText, (const unsigned char*)"---");
            } else {
                if (team == mUserTeam)
                    mUserRows[row / 32] |= 1 << (row % 32);
                database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, team, text);
                USTR_frombytes(wideText, (const unsigned char*)text);
            }
            grid->SetCellText(row, 3, wideText, FEELEMENT_TEXT_BUTTON);
        }
        grid->SetRowCount(players.GetCount(), false);
        grid->SetRow(0);
        grid->SetHighlighted(true);
    }
    LightUserRows(1);
}

// Lists the ten players of the chosen league who lead the race for the Cy Young or the MVP award.
// Until the all-star teams are picked, and from the playoffs on, a line of text stands there
// instead. A player who ties with the one before gets a dash in place of a number.
void cFEFLeagueNews::ShowAwardRace(int topic) {
    cDatabaseTableManager* database = gDatabase;
    cFEGridGroup* grid = mMvpRaceGrid->AsGridGroup();
    memset(mUserRows, 0, sizeof(mUserRows));
    if (!mShowsAllStars) {
        mStatement->SetVisible(true);
        grid->SetVisible(false);
        grid->SetEnabled(false);
        mStatement->SetText(gLocale->GetText(13136));
        return;
    }
    unsigned int levels = GetLeagueTeams(mLeagueList->GetValue()) | TEAMS_WITHOUT_ALL_STARS;
    cTeamList<130> teams;
    ListTeams(&teams, levels);
    teams.Rewind();
    cAwardCandidate candidates[kRaceCandidates];
    memset(candidates, 0, sizeof(candidates));
    int count = 0;
    if (topic == LEAGUE_NEWS_MVP)
        count = cSeason::Get()->GetAwards()->RankMVP(&teams, mStatSet, 1.0f, kRaceCandidates,
                                                     candidates);
    else if (topic == LEAGUE_NEWS_CY_YOUNG)
        count = cSeason::Get()->GetAwards()->RankCyYoung(&teams, mStatSet, 1.0f, kRaceCandidates,
                                                         candidates);
    int row = 0;
    if (!count) {
        mStatement->SetVisible(true);
        grid->SetVisible(false);
        grid->SetEnabled(false);
        mStatement->SetText(gLocale->GetText(13135));
    } else {
        char text[400];
        unsigned short line[400];
        int place = 0;
        mStatement->SetVisible(false);
        grid->SetVisible(true);
        grid->SetEnabled(true);
        for (; row < count; ++row) {
            if (candidates[row].mTeam == mUserTeam)
                mUserRows[row / 32] |= 1 << (row % 32);
            ++place;
            if (row == 0 || candidates[row].mValue < candidates[row - 1].mValue)
                sprintf(text, "%d", place);
            else
                strcpy(text, "-");
            USTR_frombytes(line, (const unsigned char*)text);
            grid->SetCellText(row, 0, line, FEELEMENT_TEXT_BUTTON);
            USTR_frombytes(line,
                           (const unsigned char*)GetPositionName(database->ReadAuxiliaryIntByKey(
                               PLAYERATTRIB_PRIMARY_POSITION, candidates[row].mPlayer)));
            grid->SetCellText(row, 1, line, FEELEMENT_TEXT_BUTTON);
            database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, candidates[row].mPlayer, text);
            strcat(text, " ");
            database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, candidates[row].mPlayer,
                                             text + strlen(text));
            USTR_frombytes(line, (const unsigned char*)text);
            grid->SetCellText(row, 2, line, FEELEMENT_TEXT_BUTTON);
            database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, candidates[row].mTeam, text);
            USTR_frombytes(line, (const unsigned char*)text);
            grid->SetCellText(row, 3, line, FEELEMENT_TEXT_BUTTON);
        }
        USTR_frombytes(line, (const unsigned char*)"");
        for (; row < kRaceCandidates; ++row) {
            grid->SetCellText(row, 0, line, FEELEMENT_TEXT_BUTTON);
            grid->SetCellText(row, 1, line, FEELEMENT_TEXT_BUTTON);
            grid->SetCellText(row, 2, line, FEELEMENT_TEXT_BUTTON);
            grid->SetCellText(row, 3, line, FEELEMENT_TEXT_BUTTON);
        }
    }
    LightUserRows(1);
}

// A choice was turned: brings up another topic, or fills the table again for the new team, league
// or position.
void cFEFLeagueNews::OnSpin(cFESpinGroup* spin, bool next) {
    int topic = mPage->GetType(FEELEMENT_SPIN_GROUP, true)
                    ->AsSpinGroup()
                    ->GetType(FEELEMENT_TEXT_LIST, true)
                    ->AsTextList()
                    ->GetIndex();
    if (topic != mTopic) {
        SetTopic(topic);
    } else {
        switch (topic) {
        case LEAGUE_NEWS_TEAM_TRANSACTIONS:
            if (spin == mReports->Get("SG1", true)->AsSpinGroup())
                ShowTeamTransactions();
            else if (spin == mLevelSpin)
                ShowLevel();
            break;
        case LEAGUE_NEWS_TEAM_INJURIES:
            if (spin == mReports->Get("SG1", true)->AsSpinGroup())
                ShowTeamInjuries();
            else if (spin == mLevelSpin)
                ShowLevel();
            break;
        case LEAGUE_NEWS_TEAM_SUSPENSIONS:
            if (spin == mReports->Get("SG1", true)->AsSpinGroup())
                ShowTeamSuspensions();
            else if (spin == mLevelSpin)
                ShowLevel();
            break;
        case LEAGUE_NEWS_TRANSACTIONS:
            if (spin == mLeagueSpin)
                ShowTransactions();
            break;
        case LEAGUE_NEWS_INJURIES:
            if (spin == mLeagueSpin)
                ShowInjuries();
            break;
        case LEAGUE_NEWS_SUSPENSIONS:
            if (spin == mLeagueSpin)
                ShowSuspensions();
            break;
        case LEAGUE_NEWS_ALL_STARS:
            ShowAllStars();
            break;
        case LEAGUE_NEWS_CY_YOUNG:
        case LEAGUE_NEWS_MVP:
            if (spin == mLeagueSpin)
                ShowAwardRace(topic);
            break;
        }
    }
}

// Lights the rows that are about the user's club, if the league or team that is shown is the
// user's. For the injuries and suspensions of a league that asks the list of levels in place of the
// one of leagues, so they are lit by the level that the team pages were left at: majors for a club
// of the American League, AAA for one of the National League. Once the all-star teams are picked it
// still asks the list of the voting. The callers pass 1 after a new list and 0 after a move in it;
// nothing reads that.
void cFEFLeagueNews::LightUserRows(int unk) {
    bool isLit = false;
    switch (mTopic) {
    case LEAGUE_NEWS_TEAM_TRANSACTIONS:
    case LEAGUE_NEWS_TRANSACTIONS:
        isLit = true;
        break;
    case LEAGUE_NEWS_TEAM_INJURIES:
    case LEAGUE_NEWS_TEAM_SUSPENSIONS:
        mTeamLogos->GetTeamKey();
        isLit = mTeamLogos->GetTeamKey() == mUserTeam;
        break;
    case LEAGUE_NEWS_INJURIES:
    case LEAGUE_NEWS_SUSPENSIONS:
        isLit = mLevelList->GetValue() == mUserLeague;
        break;
    case LEAGUE_NEWS_ALL_STARS:
        isLit = mVoteLeagueList->GetValue() == mUserLeague;
        break;
    case LEAGUE_NEWS_CY_YOUNG:
    case LEAGUE_NEWS_MVP:
        isLit = mLeagueList->GetValue() == mUserLeague;
        break;
    }
    if (isLit) {
        int count = mActiveGrid->GetRowCount();
        for (int i = 0; i < count; ++i) {
            if ((mUserRows[i / 32] >> (i % 32)) & 1)
                mActiveGrid->SetRowSelected(i, true);
            else
                mActiveGrid->SetRowSelected(i, false);
        }
    } else {
        int count = mActiveGrid->GetRowCount();
        for (int i = 0; i < count; ++i)
            mActiveGrid->SetRowSelected(i, false);
    }
}

// Moves down in the list in use, where that is possible.
bool cFEFLeagueNews::OnDown(int pad) {
    if (CanScroll())
        mActiveGrid->OnDown();
    LightUserRows(0);
    return true;
}

// Down was let go: the list in use stops scrolling.
bool cFEFLeagueNews::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    LightUserRows(0);
    return true;
}

// Moves up in the list in use, where that is possible.
bool cFEFLeagueNews::OnUp(int pad) {
    if (CanScroll())
        mActiveGrid->OnUp();
    LightUserRows(0);
    return true;
}

// Up was let go: the list in use stops scrolling.
bool cFEFLeagueNews::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    LightUserRows(0);
    return true;
}

// Left goes to the topic before.
bool cFEFLeagueNews::OnLeft(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
    return true;
}

// Left was let go: stops going back.
bool cFEFLeagueNews::OnLeftReleased(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Right goes to the next topic.
bool cFEFLeagueNews::OnRight(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnNext(true);
    return true;
}

// Right was let go: stops going on.
bool cFEFLeagueNews::OnRightReleased(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Goes on to the next screen.
bool cFEFLeagueNews::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the button alone.
bool cFEFLeagueNews::OnAccept(int pad) {
    return false;
}

// Turns the choice of the page on: the team, or the league.
bool cFEFLeagueNews::OnNext(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnNext(true);
    return false;
}

// Stops turning the team or the league on.
bool cFEFLeagueNews::OnNextReleased(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// Turns the team or the league back.
bool cFEFLeagueNews::OnPrevious(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
    LightUserRows(1);
    return false;
}

// Stops turning the team or the league back.
bool cFEFLeagueNews::OnPreviousReleased(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    LightUserRows(1);
    return false;
}

// Turns the second choice on: the position of the all-star voting, or the level of play of the
// topics about one team. The other topics have none.
bool cFEFLeagueNews::OnNext2(int pad) {
    if (!mShowsAllStars && mTopic == LEAGUE_NEWS_ALL_STARS) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnNext(true);
    } else if (mTopic >= LEAGUE_NEWS_TEAM_TRANSACTIONS && mTopic <= LEAGUE_NEWS_TEAM_SUSPENSIONS) {
        mLevelSpin->OnNext(true);
    }
    return false;
}

// Stops turning the position or the level on.
bool cFEFLeagueNews::OnNext2Released(int pad) {
    if (!mShowsAllStars && mTopic == LEAGUE_NEWS_ALL_STARS) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnNextReleased();
    } else if (mTopic >= LEAGUE_NEWS_TEAM_TRANSACTIONS && mTopic <= LEAGUE_NEWS_TEAM_SUSPENSIONS) {
        mLevelSpin->OnNextReleased();
    }
    return false;
}

// Turns the position or the level back.
bool cFEFLeagueNews::OnPrevious2(int pad) {
    if (!mShowsAllStars && mTopic == LEAGUE_NEWS_ALL_STARS) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnPrevious(true);
    } else if (mTopic >= LEAGUE_NEWS_TEAM_TRANSACTIONS && mTopic <= LEAGUE_NEWS_TEAM_SUSPENSIONS) {
        mLevelSpin->OnPrevious(true);
    }
    return false;
}

// Stops turning the position or the level back.
bool cFEFLeagueNews::OnPrevious2Released(int pad) {
    if (!mShowsAllStars && mTopic == LEAGUE_NEWS_ALL_STARS) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnPreviousReleased();
    } else if (mTopic >= LEAGUE_NEWS_TEAM_TRANSACTIONS && mTopic <= LEAGUE_NEWS_TEAM_SUSPENSIONS) {
        mLevelSpin->OnPreviousReleased();
    }
    return false;
}

// Leaves the name alone: the layout decides.
void cFEFLeagueNews::GetNextScreen(char* name) {}

// Whether up and down move the table: those of the award races and of the all-star voting fit on
// the screen, the all-star teams don't.
bool cFEFLeagueNews::CanScroll() {
    switch (mTopic) {
    case LEAGUE_NEWS_TEAM_TRANSACTIONS:
        return true;
    case LEAGUE_NEWS_TEAM_INJURIES:
        return true;
    case LEAGUE_NEWS_TEAM_SUSPENSIONS:
        return true;
    case LEAGUE_NEWS_TRANSACTIONS:
        return true;
    case LEAGUE_NEWS_INJURIES:
        return true;
    case LEAGUE_NEWS_SUSPENSIONS:
        return true;
    case LEAGUE_NEWS_ALL_STARS:
        return mShowsAllStars;
    case LEAGUE_NEWS_CY_YOUNG:
        return false;
    case LEAGUE_NEWS_MVP:
        return false;
    default:
        return true;
    }
}
