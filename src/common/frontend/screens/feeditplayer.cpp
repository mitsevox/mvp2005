#include "common/frontend/screens/feeditplayer.h"

#include "common/database/databasetablemanager.h"
#include "common/database/playerlists.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/febatpitchinfo.h"

// The entries of the list of leagues: the levels and then the free agents.
const int kFreeAgents = 4;

// Starts with no elements.
cFEEditPlayer::cFEEditPlayer(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEPlayerGridScreen(name, visible, enabled, x, y, width, height, layer), mLeagues(0),
      mTeams(0), mLeagueNames(0), mTeamNames(0), mTeamLogos(0), mBatPitchInfo(0) {}

// Takes the lists of leagues and clubs, and the screen with the ratings.
void cFEEditPlayer::Init() {
    cFEPlayerGridScreen::Init();
    mLeagues = Get("LEAGUESG", true)->AsSpinGroup();
    mLeagueNames = mLeagues->Get("LEAGUETL", true)->AsTextList();
    mTeams = Get("TEAMSG", true)->AsSpinGroup();
    mTeamNames = mTeams->Get("TEAMTL", true)->AsTextList();
    mTeamLogos = mTeams->Get("TEAMSL", true)->AsShapeList();
    mBatPitchInfo = (cFEBatPitchInfo*)cFEManager::Get()->GetScreen("BATPITCHINFO");
}

// Turns the lists to a club and shows its players.
inline void cFEEditPlayer::ShowTeam(int league, unsigned int team) {
    mLeagueNames->SetIndex(league);
    mLeagues->Get("LOGO", true)->AsShapeList()->SetIndex(league);
    mTeamNames->SelectTeam(team, false);
    mTeamLogos->SelectTeam(team, false);
    OnNavBar(EDIT_PLAYER_LEAGUE, 0);
}

// Starts with the player that was edited last, else with the user's own club.
void cFEEditPlayer::OnEnter() {
    cFEPlayerGridScreen::OnEnter();
    mTeamNames->SetExtraTeams(false);
    mTeamLogos->SetExtraTeams(false);
    mTeamNames->SetFollowsOrganization(1);
    mTeamLogos->SetFollowsOrganization(1);
    mLeagueNames->SetValueAt(0, 0);
    mLeagueNames->SetValueAt(1, 2);
    mLeagueNames->SetValueAt(2, 4);
    mLeagueNames->SetValueAt(3, 7);
    mLeagueNames->SetValueAt(4, 4);

    cFEScreenData& data = cFESettings::Get()->mData;
    int league = data.mUnk4F8;
    unsigned int team = data.mUnk4FC;
    if (league != -1) {
        unsigned int player = cFESettings::Get()->mData.mEditedPlayer;
        ShowTeam(league, team);
        SelectPlayer(player);
    } else {
        if (cFESettings::Get()->IsFranchise()) {
            league = cFESettings::Get()->mData.mTeamLevel;
            team = GetAffiliate(gDatabase->GetLabelRowWord(0), league);
        } else {
            team = cFESettings::Get()->GetUserTeamKey();
            league = gDatabase->GetTeamLevel(team);
        }
        ShowTeam(league, team);
    }
}

// Fills the list with the clubs of a league and shows the players of one, or shows the free
// agents.
void cFEEditPlayer::ShowLeague(int league) {
    if (league == kFreeAgents) {
        mTeams->SetVisible(false);
        mTeams->SetEnabled(false);
        cPlayerList<MAX_LEAGUE_PLAYERS> players;
        ListFreeAgents(&players, 0);
        ShowList(&players);
    } else {
        int level = kTeamLevelMajor;
        mTeams->SetVisible(true);
        mTeams->SetEnabled(true);
        if (league == 0)
            level = kTeamLevelMajor;
        else if (league == 1)
            level = kTeamLevelAAA;
        else if (league == 2)
            level = kTeamLevelAA;
        else if (league == 3)
            level = kTeamLevelA;
        mTeamNames->SetLeague(level, false);
        mTeamLogos->SetLeague(level, false);
        OnNavBar(EDIT_PLAYER_TEAM, 0);
    }
}

// Shows the ratings of the player.
void cFEEditPlayer::OnPlayerSelected() {
    if (mGrid->GetRowCount() > 0) {
        bool isFranchise = cFESettings::Get()->IsFranchise();
        unsigned int player = GetSelectedPlayer();
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, !isFranchise, 0);
    } else {
        mBatPitchInfo->Hide();
    }
}

// Turns to the club before.
bool cFEEditPlayer::OnPrevious(int pad) {
    mTeams->OnPrevious(true);
    return true;
}

// Turns to the next club.
bool cFEEditPlayer::OnNext(int pad) {
    mTeams->OnNext(true);
    return true;
}

// Stops turning the clubs back.
bool cFEEditPlayer::OnPreviousReleased(int pad) {
    mTeams->OnPreviousReleased();
    return true;
}

// Stops turning the clubs on.
bool cFEEditPlayer::OnNextReleased(int pad) {
    mTeams->OnNextReleased();
    return true;
}

// Turns to the league before.
bool cFEEditPlayer::OnPrevious2(int pad) {
    mLeagues->OnPrevious(true);
    return true;
}

// Turns to the next league.
bool cFEEditPlayer::OnNext2(int pad) {
    mLeagues->OnNext(true);
    return true;
}

// Stops turning the leagues back.
bool cFEEditPlayer::OnPrevious2Released(int pad) {
    mLeagues->OnPreviousReleased();
    return true;
}

// Stops turning the leagues on.
bool cFEEditPlayer::OnNext2Released(int pad) {
    mLeagues->OnNextReleased();
    return true;
}

// Shows the players of the league or the club that was turned to.
void cFEEditPlayer::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mLeagues)
        OnNavBar(EDIT_PLAYER_LEAGUE, 0);
    else if (spin == mTeams)
        OnNavBar(EDIT_PLAYER_TEAM, 0);
}

// The leagues and the clubs stay while the bar with the details is open.
void cFEEditPlayer::OnInfoOpened() {
    mLeagues->SetEnabled(false);
    mTeams->SetEnabled(false);
}

// They can be turned again. The free agents have no clubs.
void cFEEditPlayer::OnInfoClosed() {
    mLeagues->SetEnabled(true);
    int league = mLeagueNames->GetIndex();
    mTeams->SetEnabled(league != kFreeAgents);
}

// Lists the players of another league or club, and keeps the place for when the editor closes.
void cFEEditPlayer::OnNavBar(int command, int pad) {
    switch (command) {
    case EDIT_PLAYER_LEAGUE:
        ShowLeague(mLeagueNames->GetIndex());
        break;
    case EDIT_PLAYER_TEAM: {
        unsigned int team = mTeamNames->GetTeamKey();
        if (team != 0) {
            cPlayerList<40> players;
            ListTeamPlayers(&players, team);
            ShowList(&players);
        }
        break;
    }
    case PLAYER_GRID_BACK: {
        cFEScreenData& data = cFESettings::Get()->mData;
        data.mUnk4F8 = -1;
        data.mUnk4FC = 0;
        cFEPlayerGridScreen::OnNavBar(PLAYER_GRID_BACK, 0);
        break;
    }
    case PLAYER_GRID_EDIT: {
        cFEScreenData& data = cFESettings::Get()->mData;
        int league = mLeagueNames->GetIndex();
        unsigned int team = mTeamNames->GetTeamKey();
        data.mUnk4F8 = league;
        data.mUnk4FC = team;
        cFEScreenData& playerData = cFESettings::Get()->mData;
        playerData.mEditedPlayer = GetSelectedPlayer();
        cFEPlayerGridScreen::OnNavBar(PLAYER_GRID_EDIT, 0);
        break;
    }
    default:
        cFEPlayerGridScreen::OnNavBar(command, pad);
        break;
    }
}
