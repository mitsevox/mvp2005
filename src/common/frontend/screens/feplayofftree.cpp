#include "common/frontend/screens/feplayofftree.h"

#include "common/assetmanager/assetmanager.h"
#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/feplayoffs.h"
#include "common/frontend/screens/fesimprogress.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// Empties the groups of files that the caches have on order.
extern "C" void ResetResourceLoadGroups(ResourceArchiveCache* cache);

extern "C" {
// The first round of the playoffs that a level plays.
int fn_80555998(int level);
// Fills in the series of a round at a level, up to the given number, and returns how many there
// are.
int fn_805559D4(int round, cPlayoffSeries* series, int capacity, int level);
// The most games that a series of a league can take in a round, 0 for a round it does not play.
int fn_80555F18(int round, int league);
// Whether the organization has won the playoffs of the major league.
int fn_805562B8(unsigned int organization);
// The home club of the first game of a series, and its opponent.
unsigned int fn_805563C4(cPlayoffSeries* series);
unsigned int fn_80556410(cPlayoffSeries* series);
// The winner of a series, and with it the loser.
unsigned int fn_8055645C(cPlayoffSeries* series, unsigned int* loser);
// Whether a series is over.
int fn_805564DC(cPlayoffSeries* series);
// The games that each club of a series has won, the home club of the first game first.
void fn_8055655C(cPlayoffSeries* series, int* wins1, int* wins2);
}

// Whether a club belongs to the organization of the user.
inline bool IsUserTeam(unsigned int organization, unsigned int team) {
    if (IsAffiliate(organization, team))
        return true;
    return false;
}

// Starts at the first round, without any series.
cFEPlayoffTree::cFEPlayoffTree(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mRound(0), mRoundList(0),
      mLeagueSpin(0), mLeagueList(0), mNavBar(0), mSeriesCount(0) {
    SetUnk8061AC54(1);
}

// Finds the parts of the screen and shows the round that is played now in the league of the user's
// club, or what was shown last when the user comes back.
void cFEPlayoffTree::OnEnter() {
    cFEMenuScreen::OnEnter();
    mLeagueSpin = Get("LEAGUESG", true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->Get("LEAGUETL", true)->AsTextList();
    mRoundList = Get("ROUNDTL", true)->AsTextList();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mRoundList->SetVisible(false);
    cOnDemandManager::Get()->SetFileLimit(9);
    mNavBar->Attach(this);
    if (cFESettings::Get()->mStamp == FE_STAMP_PLAYOFFTREE_STATIC)
        mNavBar->AddAccept(COMMAND_PLAY_ROUND);
    else
        mNavBar->AddBack(COMMAND_BACK);
    int level = cFESettings::Get()->mData.mUnk600;
    eLeague league = LEAGUE_AMERICAN;
    eLeague last = LEAGUE_AMERICAN;
    GetLevelLeagues(level, &league, &last);
    int place = 0;
    mRound = GetPlayoffRound(level);
    if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
        cDatabaseTableManager* tables = lbl_8061930C;
        unsigned int team =
            tables->ReadPayloadIntByKey(GetLevelTeamField(level), tables->GetLabelRowWord(0));
        league = (eLeague)tables->ReadLookupIntByKey(TEAM_LEAGUE, team);
    } else {
        cFESettings::Get()->mData.GetUnk014(&mRound, &place, (int*)&league);
        GetLeagueLevel(league);
    }
    if (mRound == ROUND_OVER)
        mRound = ROUND_WORLD_SERIES;
    ShowLevel(mRound, place, league);
}

// Fills the choices of leagues and rounds for the level of a league, and shows the round of that
// league. The major league has nothing to choose, its tree shows both leagues.
void cFEPlayoffTree::ShowLevel(int round, int place, int league) {
    int level = GetLeagueLevel(league);
    eLeague first;
    eLeague last;
    GetLevelLeagues(level, &first, &last);
    mLeagueList->Clear();
    for (eLeague i = first; i <= last; ++i)
        mLeagueList->Add(GetLeagueShortText(i), i);
    mLeagueList->SelectValue(league);
    if (level == kTeamLevelMajor) {
        Get("MLBONLY", true)->SetVisible(true);
        mLeagueSpin->SetVisible(false);
        mLeagueSpin->SetEnabled(false);
    } else {
        Get("MLBONLY", true)->SetVisible(false);
        mLeagueSpin->SetVisible(true);
        mLeagueSpin->SetEnabled(true);
    }
    const int firstRound = fn_80555998(level);
    const int lastRound = MIN(GetPlayoffRound(level), ROUND_WORLD_SERIES);
    mRoundList->Clear();
    for (int i = firstRound; i <= lastRound; i++)
        mRoundList->Add(3004, i);
    mRoundList->SelectValue(round);
    if (firstRound == lastRound)
        mNavBar->Remove(3);
    else
        mNavBar->Add(3, 4410, COMMAND_NEXT_ROUND);
    mRoundList->SelectValue(round);
    ShowLeague(round, place, league);
}

// Shows the trophy of a league and the games of its playoffs.
void cFEPlayoffTree::ShowLeague(int round, int place, int league) {
    Get("TROPHY", true)->SetVisible(false);
    int award = GetPlayoffTrophy(league);
    cOnDemandManager::Get()->LoadAward(Get("TROPHY", true)->AsShape(), award);
    mLeagueList->SelectValue(league);
    ShowSeries(round, place, league);
}

// Shows the series of a round with the clubs and the games that each has won, and selects the one
// at the given place.
void cFEPlayoffTree::ShowSeries(int round, int place, int league) {
    int length = 0;
    int level = GetLeagueLevel(league);
    mSeriesCount = fn_805559D4(round, mSeries, MAX_SERIES, level);
    int first = FindFirstSeries(league);
    cFEGridGroup* grid = GetGrid();
    switch (fn_80555F18(round, league)) {
    case 1:
        break;
    case 3:
        length = 1;
        break;
    case 5:
        length = 2;
        break;
    case 7:
        length = 3;
        break;
    }
    GetPath("SERIESNUM/NUM")->AsTextList()->SetIndex(length);
    GetRoundGrid(ROUND_DIVISION)->SetVisible(false);
    GetRoundGrid(ROUND_LEAGUE)->SetVisible(false);
    GetRoundGrid(ROUND_WORLD_SERIES)->SetVisible(false);
    grid->SetVisible(true);
    if (round == ROUND_DIVISION) {
        switch (place) {
        case 0:
            grid->SetSelection(0, 0);
            break;
        case 1:
            grid->SetSelection(1, 0);
            break;
        case 2:
            grid->SetSelection(0, 1);
            break;
        case 3:
            grid->SetSelection(1, 1);
            break;
        }
    } else {
        grid->SetSelection(0, place);
    }
    cFEGroup* champions = Get("CHAMPIONS", true)->AsGroup();
    if (round == ROUND_WORLD_SERIES && fn_805564DC(&mSeries[first])) {
        unsigned int loser = 0;
        unsigned int winner = fn_8055645C(&mSeries[first], &loser);
        champions->Get("WINNER", true)->AsShapeList()->SelectTeam(winner, false);
        champions->SetVisible(true);
    } else {
        champions->SetVisible(false);
    }
    int index = first;
    bool isSwapped = false;
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    for (int column = 0; column < grid->GetColumnCount(); column++) {
        for (int row = 0; row < grid->GetRowCount(); row++) {
            cFEGroup* cell = grid->GetCell(row, column);
            unsigned int team1 = fn_805563C4(&mSeries[index]);
            unsigned int team2 = fn_80556410(&mSeries[index]);
            unsigned short name[12];
            if (round == ROUND_WORLD_SERIES
                && lbl_8061930C->ReadLookupIntByKey(TEAM_LEAGUE, team1) == LEAGUE_NATIONAL) {
                unsigned int team = team1;
                team1 = team2;
                team2 = team;
                isSwapped = true;
            }
            if (team1 != team2) {
                if (cell->Find("PLAY", true)) {
                    cell->Get("PLAY", true)->SetVisible(true);
                    cell->Get("NOPLAY", true)->SetVisible(false);
                }
                lbl_8061930C->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION, team1, name);
                cell->Get("NAME1", true)->AsTextButton()->SetText(name);
                lbl_8061930C->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION, team2, name);
                cell->Get("NAME2", true)->AsTextButton()->SetText(name);
                cell->Get("HUMANCPU1", true)
                    ->AsShapeList()
                    ->SetIndex(IsUserTeam(organization, team1));
                cell->Get("HUMANCPU2", true)
                    ->AsShapeList()
                    ->SetIndex(IsUserTeam(organization, team2));
                cell->Get("CROPPEDLOGOS1", true)->AsShapeList()->SelectTeam(team1, false);
                cell->Get("CROPPEDLOGOS2", true)->AsShapeList()->SelectTeam(team2, false);
                int wins1 = 0;
                int wins2 = 0;
                fn_8055655C(&mSeries[index], &wins1, &wins2);
                if (isSwapped) {
                    int wins = wins1;
                    wins1 = wins2;
                    wins2 = wins;
                }
                char digits[4];
                unsigned short text[4];
                sprintf(digits, "%d", wins1);
                USTR_frombytes(text, (const unsigned char*)digits);
                cell->Get("SCORE1", true)->AsTextButton()->SetText(text);
                sprintf(digits, "%d", wins2);
                USTR_frombytes(text, (const unsigned char*)digits);
                cell->Get("SCORE2", true)->AsTextButton()->SetText(text);
                if (fn_805564DC(&mSeries[index]))
                    cell->GetType(FEELEMENT_TEXT, true)->SetVisible(true);
                else
                    cell->GetType(FEELEMENT_TEXT, true)->SetVisible(false);
            } else {
                cell->Get("NOPLAY", true)->SetVisible(true);
                cell->Get("PLAY", true)->SetVisible(false);
                cell->Get("CROPPEDLOGO", true)->AsShapeList()->SelectTeam(team1, false);
                lbl_8061930C->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION, team1, name);
                cell->Get("NAME", true)->AsTextButton()->SetText(name);
            }
            index++;
        }
    }
    if (cFESettings::Get()->mStamp == FE_STAMP_PLAYOFFTREE_STATIC)
        mNavBar->Remove(3);
    cFEGroup* title = Get("SERIESNAME", true)->AsGroup();
    if (round == ROUND_WORLD_SERIES || round == ROUND_DIVISION
        || (round == ROUND_LEAGUE && league == LEAGUE_INTERNATIONAL)) {
        title->Get("SINGLE", true)->SetVisible(true);
        title->Get("SEMI1", true)->SetVisible(false);
        title->Get("SEMI2", true)->SetVisible(false);
        title->Get("SINGLE", true)->AsText()->SetTextId(GetPlayoffRoundText(round, league, 0));
    } else {
        title->Get("SINGLE", true)->SetVisible(false);
        title->Get("SEMI1", true)->SetVisible(true);
        title->Get("SEMI2", true)->SetVisible(true);
        title->Get("SEMI1", true)->AsText()->SetTextId(GetPlayoffRoundText(round, league, 0));
        title->Get("SEMI2", true)->AsText()->SetTextId(GetPlayoffRoundText(round, league, 1));
    }
    grid->SetHighlighted(true);
}

// Stops loading pictures.
void cFEPlayoffTree::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Turns the tree on and off together with the screen.
void cFEPlayoffTree::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled) {
        GetGrid()->SetEnabled(true);
        GetGrid()->SetHighlighted(true);
    } else {
        SetHighlighted(false);
        GetGrid()->SetEnabled(false);
    }
}

// Turns the league back.
bool cFEPlayoffTree::OnPrevious(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEPlayoffTree::OnPreviousReleased(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEPlayoffTree::OnNext(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEPlayoffTree::OnNextReleased(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}

// Moves up in the tree.
bool cFEPlayoffTree::OnUp(int pad) {
    GetGrid()->OnUp();
    return true;
}

// Stops moving up in the tree.
bool cFEPlayoffTree::OnUpReleased(int pad) {
    GetGrid()->OnUpReleased();
    return true;
}

// Moves down in the tree.
bool cFEPlayoffTree::OnDown(int pad) {
    GetGrid()->OnDown();
    return true;
}

// Stops moving down in the tree.
bool cFEPlayoffTree::OnDownReleased(int pad) {
    GetGrid()->OnDownReleased();
    return true;
}

// Moves to the left in the tree.
bool cFEPlayoffTree::OnLeft(int pad) {
    GetGrid()->OnLeft();
    return true;
}

// Stops moving to the left in the tree.
bool cFEPlayoffTree::OnLeftReleased(int pad) {
    GetGrid()->OnLeftReleased();
    return true;
}

// Moves to the right in the tree.
bool cFEPlayoffTree::OnRight(int pad) {
    GetGrid()->OnRight();
    return true;
}

// Stops moving to the right in the tree.
bool cFEPlayoffTree::OnRightReleased(int pad) {
    GetGrid()->OnRightReleased();
    return true;
}

// The round has been played: goes on to the screen for the winner of the playoffs or to the one for
// the next round.
void cFEPlayoffTree::OnRoundPlayed(int cancelled, int value) {
    cFEScreenName name;
    if (fn_805562B8(lbl_8061930C->GetLabelRowWord(0)))
        name = "WINNER";
    else
        name = "ADVANCE";
    cFEManager::Get()->GoToScreen(name.mText,
                                  (cFEMenuScreen*)cFEManager::Get()->GetScreen("PLAYOFFTREE"));
}

// The tree of a round: eight, four or two clubs. 0 for any other round.
cFEGridGroup* cFEPlayoffTree::GetRoundGrid(int round) {
    if (round == ROUND_DIVISION)
        return Get("CELL8TEAMS", true)->AsGridGroup();
    if (round == ROUND_LEAGUE)
        return Get("CELL4TEAMS", true)->AsGridGroup();
    if (round == ROUND_WORLD_SERIES)
        return Get("CELL2TEAMS", true)->AsGridGroup();
    return 0;
}

// The tree of the round shown.
cFEGridGroup* cFEPlayoffTree::GetGrid() {
    return GetRoundGrid(mRound);
}

// The index of the first series of a league; 0 in the major league, whose tree shows both leagues.
int cFEPlayoffTree::FindFirstSeries(int league) {
    int first = 0;
    if (GetLeagueLevel(league) != kTeamLevelMajor) {
        for (int i = 0; i < mSeriesCount; i++) {
            if (mSeries[i].GetLeague() == league) {
                first = i;
                break;
            }
        }
    }
    return first;
}

// Another series was selected: its summary is there once both clubs are known.
void cFEPlayoffTree::OnGridMove(cFEGridGroup* grid) {
    if (grid == GetGrid()) {
        int place = grid->GetColumn() * grid->GetRowCount() + grid->GetRow();
        int index = FindFirstSeries(mLeagueList->GetValue()) + place;
        if (fn_805563C4(&mSeries[index]) != fn_80556410(&mSeries[index]))
            mNavBar->Add(2, 13550, COMMAND_SUMMARY);
        else
            mNavBar->Remove(2);
    }
}

// The league was turned: shows the same place in the tree of the other league.
void cFEPlayoffTree::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mLeagueSpin) {
        int league = mLeagueList->GetValue();
        cFEGridGroup* grid = GetGrid();
        int place = grid->GetColumn() * grid->GetRowCount() + grid->GetRow();
        ShowLeague(mRound, place, league);
    }
}

// The bar at the top turned to another level: shows the round that its first league plays now.
void cFEPlayoffTree::Unk230(int value, int value2) {
    ResetResourceLoadGroups(lbl_8061E978->GetArchiveCache());
    eLeague league = LEAGUE_AMERICAN;
    eLeague last = LEAGUE_AMERICAN;
    GetLevelLeagues(value, &league, &last);
    mRound = MIN(GetPlayoffRound(value), ROUND_WORLD_SERIES);
    ShowLevel(mRound, 0, league);
}

// Goes back, shows the summary of the selected series, plays the round, or turns to the next round.
void cFEPlayoffTree::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK:
        if (cFESettings::Get()->mStamp != FE_STAMP_PLAYOFFTREE_STATIC) {
            cFEScreenName name;
            name = "BACK";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    case COMMAND_SUMMARY: {
        cFEScreenName name;
        name = "SUMMARY";
        int round = mRoundList->GetValue();
        cFEGridGroup* grid = GetGrid();
        int place = grid->GetColumn() * grid->GetRowCount() + grid->GetRow();
        cFESettings::Get()->mData.SetUnk014(round, place, mLeagueList->GetValue());
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_PLAY_ROUND: {
        cFESimProgress* simProgress =
            (cFESimProgress*)cFEManager::Get()->FindScreen("SIMPROGRESS");
        simProgress->SetEndCallback(OnRoundPlayed);
        simProgress->SetupNextPlayoffScheduleIfPossible();
        break;
    }
    case COMMAND_NEXT_ROUND:
        FrontendAudio::Get()->Play(163);
        mRoundList->Next();
        int league = mLeagueList->GetValue();
        mRound = mRoundList->GetValue();
        ShowSeries(mRound, 0, league);
        break;
    }
}
