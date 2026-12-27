#include "common/frontend/screens/fescenariooptions.h"

#include "common/ai/player/player.h"
#include "common/clamp.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fescenariostamina.h"
#include "common/audio/audio.h"

#include <stdlib.h>

// The rows from top to bottom.
static eFEOption sScenarioOptions[] = {
    OPTION_SCENARIO_INNING,    OPTION_SCENARIO_HALF,         OPTION_SCENARIO_OUTS,
    OPTION_SCENARIO_RUNS_1,    OPTION_SCENARIO_RUNS_2,       OPTION_SCENARIO_BATTER,
    OPTION_SCENARIO_RUNNER_1,  OPTION_SCENARIO_RUNNER_2,     OPTION_SCENARIO_RUNNER_3,
    OPTION_SCENARIO_PITCHER_1, OPTION_SCENARIO_STAMINA_1,    OPTION_SCENARIO_PITCHER_2,
    OPTION_SCENARIO_STAMINA_2, OPTION_SCENARIO_OTHER_BATTER, OPTION_SCENARIO_STRIKES,
    OPTION_SCENARIO_BALLS};

// Lets the player leave without a question.
cFEScenarioOptions::cFEScenarioOptions(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sScenarioOptions), sScenarioOptions),
      mFirstPitcher(0), mSecondPitcher(0) {}

// The player who bats for a team now.
static inline int GetBatterNow(cInGameTeam* team) {
    return team->mPlayers.mEntries[team->GetCurrentBatterIndex()].mPlayerID;
}

// Starts from the first pitch of the game, with the pitchers and the batters the lineups have now.
void cFEScenarioOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(1351);
    ((cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR"))->Add(2, 1371, 0);
    SetPlayersOnly(true);
    cGameSettings* settings = gDatabase->GetSavedGameOptions();
    settings->mScenarioInning = 1;
    settings->mScenarioBottom = 0;
    settings->mScenarioOuts = 0;
    settings->mScenarioBalls = 0;
    settings->mScenarioStrikes = 0;
    settings->SetScenarioRuns(TEAM_HOME, 0);
    settings->SetScenarioRuns(TEAM_AWAY, 0);
    settings->SetScenarioPitcherStamina(TEAM_HOME, 100);
    settings->SetScenarioPitcherStamina(TEAM_AWAY, 100);
    cInGameState* game = gGameStore->mGames[0]->mGame.GetState();
    cInGameTeam* home = game->GetTeam(TEAM_HOME);
    cInGameTeam* away = game->GetTeam(TEAM_AWAY);
    mFirstPitcher = home->GetPlayerAtPosition(POSITION_PITCHER);
    mSecondPitcher = away->GetPlayerAtPosition(POSITION_PITCHER);
    settings->SetScenarioPlayer(kScenarioFirstPitcher, mFirstPitcher);
    settings->SetScenarioPlayer(kScenarioSecondPitcher, mSecondPitcher);
    settings->SetScenarioPlayer(kScenarioBatter, GetBatterNow(away));
    settings->SetScenarioPlayer(kScenarioNextBatter, GetBatterNow(home));
    settings->SetScenarioPlayer(kScenarioRunnerFirst, 0);
    settings->SetScenarioPlayer(kScenarioRunnerSecond, 0);
    settings->SetScenarioPlayer(kScenarioRunnerThird, 0);
    LoadSavedRows();
    OnRowChanged(-1);
    PlaceTitle(Get("TITLE", true)->AsText(), Get("SH1", true)->AsShape());
}

// The situation is gone with the menu: the game itself has nine innings.
void cFEScenarioOptions::OnExited() {
    gGameStore->mGames[0]->mSettings->mInningLimit = 9;
    gGameStore->mGames[0]->OnStartOfGame();
}

// How many batters come up from one spot in the batting order until another one does.
static int CountBattersUntil(int from, int to, int count) {
    if (to >= from)
        return to - from;
    return to + count - from;
}

// Who is at bat and who is on the bases.
struct cScenarioBases {
    int mPlayers[4]; // the batter, then the runners from first to third

    cScenarioBases() {}
    // Takes them from the settings of the scenario.
    cScenarioBases(cGameSettings* settings) {
        mPlayers[0] = settings->GetScenarioPlayer(kScenarioBatter);
        mPlayers[1] = settings->GetScenarioPlayer(kScenarioRunnerFirst);
        mPlayers[2] = settings->GetScenarioPlayer(kScenarioRunnerSecond);
        mPlayers[3] = settings->GetScenarioPlayer(kScenarioRunnerThird);
    }
};

// Whether a player can be at bat (place 0) or on a base (1 to 3): not in another place too, not
// from so long ago that there would be too few outs for it, and no runner ahead of one who batted
// before. In the first inning the order tells who has batted.
static bool CanBeOnBase(cGameSettings* settings, int side, cInGameTeam* team, int player,
                        int place) {
    if (player) {
        int i;
        int runs = settings->GetScenarioRuns(side);
        int outs = settings->GetScenarioOuts();
        int inning = settings->GetScenarioInning();
        cScenarioBases bases;
        cScenarioBases atStart;
        atStart = cScenarioBases(settings);
        bases = atStart;
        // FAKEMATCH: a copy of the side and a test that is never true, for the registers of the
        // two copies of the bases.
        int sameSide = side;
        for (i = 0; i < 4; ++i) {
            if (i != place && player == bases.mPlayers[i])
                return false;
            if (sameSide + 1 == sameSide)
                side = sameSide;
        }
        int count = team->mLineup.mOrder.GetCount();
        unsigned char spot = team->FindLineupSpot(team->FindRosterIndex(player, 1));
        unsigned char batter = team->FindLineupSpot(team->FindRosterIndex(bases.mPlayers[0], 1));
        int distance = CountBattersUntil(spot, batter, count);
        if (distance > place + outs)
            return false;
        int runners = 0;
        for (i = 1; i < 4; ++i) {
            if (bases.mPlayers[i])
                ++runners;
        }
        if (inning == 1) {
            if (batter - distance < 0 && runners + runs + outs < count)
                return false;
            if (place == 0 && batter != (runners + runs + outs) % count)
                return false;
        }
        for (i = place - 1; i > 0; --i) {
            if (bases.mPlayers[i]) {
                unsigned char other =
                    team->FindLineupSpot(team->FindRosterIndex(bases.mPlayers[i], 1));
                if (CountBattersUntil(other, batter, count) > distance)
                    return false;
            }
        }
        for (i = place + 1; i < 4; ++i) {
            if (bases.mPlayers[i]) {
                unsigned char other =
                    team->FindLineupSpot(team->FindRosterIndex(bases.mPlayers[i], 1));
                if (CountBattersUntil(other, batter, count) < distance)
                    return false;
            }
        }
    }
    return true;
}

// White for what can be, red for what cannot.
void cFEScenarioOptions::ShowPossible(cFETextList* text, int possible) {
    cFloatColor color = possible ? cFloatColor(224, 224, 224, 255) : cFloatColor(218, 30, 34, 255);
    text->ShowColor(color);
    text->SetNormalColor(color);
    text->SetHighlightedColor(color);
}

// Whether the score is one that cannot be: the home side has won already, or has runs before it
// has been at bat.
static bool IsScoreImpossible(cGameSettings* settings) {
    bool impossible = false;
    if (settings->GetScenarioRuns(TEAM_HOME) > settings->GetScenarioRuns(TEAM_AWAY)) {
        impossible |= settings->GetScenarioInning() > 9;
        impossible |= settings->GetScenarioInning() == 9 && settings->mScenarioBottom == true;
    }
    impossible |= settings->GetScenarioInning() == 1 && settings->mScenarioBottom == 0 &&
                  settings->GetScenarioRuns(TEAM_HOME) > 0;
    return impossible;
}

// Whether the side in the field can have that batter up next. In the top of the first inning it has
// not batted yet. After its first turn at bat it has sent up three to six men more than it has runs.
static bool CanBatNext(cGameSettings* settings, int side, cInGameTeam* team) {
    unsigned char spot = team->FindLineupSpot(
        team->FindRosterIndex(settings->GetScenarioPlayer(kScenarioNextBatter), 1));
    int count = team->mLineup.mOrder.GetCount();
    int distance = CountBattersUntil(spot, (settings->GetScenarioRuns(side) + 6) % count, count);
    switch (settings->GetScenarioInning()) {
    case 1:
        if (side == TEAM_HOME)
            return spot == 0;
        return distance >= 0 && distance <= 3;
    case 2:
        if (side == TEAM_HOME)
            return distance >= 0 && distance <= 3;
        break;
    }
    return true;
}

// The players at bat and on the bases, in the order of cScenarioBases.
namespace {
const int sBasePlayers[] = {kScenarioBatter, kScenarioRunnerFirst, kScenarioRunnerSecond,
                            kScenarioRunnerThird};
}

// Whether a game can come to the situation.
static bool IsPossible(cGameSettings* settings, int side, cInGameTeam* team, cInGameTeam* other) {
    bool possible = true;
    for (int i = 0; i < 4; ++i)
        possible &=
            CanBeOnBase(settings, side, team, settings->GetScenarioPlayer(sBasePlayers[i]), i);
    possible &= !IsScoreImpossible(settings);
    possible &= CanBatNext(settings, !side, other);
    return possible;
}

enum { ROW_RUNS_1 = 3, ROW_BATTER = 5, ROW_OTHER_BATTER = 13 };

// Puts right what no longer fits what was changed, and shows in red what a game cannot come to. A
// change of side brings other batters, and a pitcher does not bat: the one who pitches does.
void cFEScenarioOptions::OnRowChanged(int row) {
    int index = row == -1 ? 0 : GetRow(row)->GetIndex();
    LoadSavedRows();
    if (row != -1)
        GetRow(row)->SetIndex(index);
    StoreSavedRows();
    cDatabaseTableManager* tables = gDatabase;
    cBackend* backend = gGameStore->mGames[0];
    cGameSettings* settings = tables->GetSavedGameOptions();
    cInGameState* game = backend->mGame.GetState();
    int side = settings->mScenarioBottom == 0;
    cInGameTeam* team = game->GetTeam(side);
    cInGameTeam* other = game->GetTeam(!side);
    if (!tables->IsOnTeam(settings->GetScenarioPlayer(kScenarioBatter), team->mRecord.mKey)) {
        settings->SetScenarioPlayer(kScenarioNextBatter, GetBatterNow(other));
        settings->SetScenarioPlayer(kScenarioBatter, GetBatterNow(team));
        settings->SetScenarioPlayer(kScenarioRunnerFirst, 0);
        settings->SetScenarioPlayer(kScenarioRunnerSecond, 0);
        settings->SetScenarioPlayer(kScenarioRunnerThird, 0);
    }
    for (int i = 0; i < 4; ++i) {
        if (tables->IsPitcher(settings->GetScenarioPlayer(sBasePlayers[i])))
            settings->SetScenarioPlayer(sBasePlayers[i], settings->GetScenarioPlayer(side));
    }
    if (tables->IsPitcher(settings->GetScenarioPlayer(kScenarioNextBatter)))
        settings->SetScenarioPlayer(kScenarioNextBatter, settings->GetScenarioPlayer(side != 1));
    ShowPossible(GetRow(ROW_RUNS_1)->GetGroup()->FindType(FEELEMENT_TEXT_LIST, true)->AsTextList(),
                 !IsScoreImpossible(settings));
    ShowPossible(
        GetRow(ROW_OTHER_BATTER)->GetGroup()->FindType(FEELEMENT_TEXT_LIST, true)->AsTextList(),
        CanBatNext(settings, !side, other));
    for (int i = 0; i < 4; ++i) {
        int player = settings->GetScenarioPlayer(sBasePlayers[i]);
        bool possible = CanBeOnBase(settings, side, team, player, i);
        ShowPossible(
            GetRow(i + ROW_BATTER)->GetGroup()->FindType(FEELEMENT_TEXT_LIST, true)->AsTextList(),
            possible);
    }
    LoadSavedRows();
}

// Goes through the batting order until the player is at bat.
static void BringToBat(cInGameTeam* team, int player) {
    while (GetBatterNow(team) != player)
        team->mLineup.mOrder.Step();
}

// Puts a side's pitcher on the mound. One who has been there from the start has faced a batter for
// each out, each run and each runner.
static void PlacePitcher(cGameSettings* settings, cInGameState* game, int side) {
    int pitcher = side == TEAM_HOME ? kScenarioFirstPitcher : kScenarioSecondPitcher;
    cInGameTeam* team = game->GetTeam(side);
    const bool isPitching = (side == TEAM_HOME && settings->mScenarioBottom == 0) ||
                            (side == TEAM_AWAY && settings->mScenarioBottom == 1);
    int runners = 0;
    if (isPitching == true) {
        for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
            if (game->GetBaseRunner(base)->mRosterIndex != NO_ROSTER_INDEX)
                ++runners;
        }
    }
    if (team->GetPlayerAtPosition(POSITION_PITCHER) != settings->GetScenarioPlayer(pitcher)) {
        team->ChangePitcher(settings->GetScenarioPlayer(pitcher), 0, 0,
                            settings->GetScenarioInning(), runners);
    } else {
        int other = !side;
        int batters = (settings->GetScenarioInning() - 1) * 3;
        int outs;
        if (isPitching == true)
            outs = settings->GetScenarioOuts();
        else
            outs = settings->mScenarioBottom == 1 ? 3 : 0;
        team->SetPitchingSplitStat(PITCHING_BATTERS_FACED,
                                   team->mLineup.mPositions[POSITION_PITCHER], SPLIT_RIGHT,
                                   batters + outs + settings->GetScenarioRuns(other) + runners, 0);
    }
}

// Called when the player has read a warning.
void cFEScenarioOptions::OnWarningRead(int choice, cFEMenuScreen* screen) {
    ((cFEScenarioOptions*)screen)->CloseWarning();
}

// Takes the box away and gives the menu back.
void cFEScenarioOptions::CloseWarning() {
    GetPopup()->SetEnabled(false);
    GetPopup()->SetVisible(false);
    SetEnabled(true);
    GetNavBar()->SetEnabled(true);
}

// Has the player read a warning before anything else.
void cFEScenarioOptions::ShowWarning(int textId) {
    if (GetPopup())
        CloseWarning();
    SetEnabled(false);
    GetNavBar()->SetEnabled(false);
    GetPopup()->Set(this, OnWarningRead, 0, textId, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    GetPopup()->SetPad(cFESettings::Get()->mData.mController);
    GetPopup()->SetOwnId(cFESettings::Get()->mData.mController);
    GetPopup()->Open();
}

// Gives the situation to the game, or says that it cannot be.
bool cFEScenarioOptions::OnAccept(int pad) {
    if (IsPadAllowed(pad) == true) {
        cBackend* backend = gGameStore->mGames[0];
        cInGameState* game = backend->mGame.GetState();
        cGameSettings* settings = gDatabase->GetSavedGameOptions();
        int side = settings->mScenarioBottom == 0;
        cInGameTeam* team = game->GetTeam(side);
        cInGameTeam* other = game->GetTeam(!side);
        if (!IsPossible(settings, side, team, other)) {
            ShowWarning(1372);
            return true;
        }
        backend->SetBalls(settings->GetScenarioBalls());
        backend->SetStrikes(settings->GetScenarioStrikes());
        backend->SetOuts(settings->GetScenarioOuts());
        if (settings->mScenarioBottom == 0)
            backend->SetBattingSide(TEAM_AWAY);
        else
            backend->SetBattingSide(TEAM_HOME);
        backend->SetInning(settings->GetScenarioInning() - 1);
        int runners[3][2] = {{BASE_THIRD, kScenarioRunnerThird},
                             {BASE_SECOND, kScenarioRunnerSecond},
                             {BASE_FIRST, kScenarioRunnerFirst}};
        int pitcher = other->mLineup.mPositions[POSITION_PITCHER];
        for (int i = 0; i < 3; ++i) {
            int player = settings->GetScenarioPlayer(runners[i][1]);
            if (player) {
                FieldBase base = (FieldBase)runners[i][0];
                unsigned char spot = team->FindLineupSpot(team->FindRosterIndex(player, 1));
                game->SetBaseRunner(base, team->mLineup.mOrder[spot], pitcher, 0);
            } else {
                game->ClearBaseRunner((FieldBase)runners[i][0]);
            }
        }
        PlacePitcher(settings, game, TEAM_HOME);
        PlacePitcher(settings, game, TEAM_AWAY);
        BringToBat(team, settings->GetScenarioPlayer(kScenarioBatter));
        BringToBat(other, settings->GetScenarioPlayer(kScenarioNextBatter));
        MarkEntered();
    }
    return cFESmartOptions::OnAccept(pad);
}

// The pitchers are those from before again.
bool cFEScenarioOptions::OnBack(int pad) {
    cInGameState* game = gGameStore->mGames[0]->mGame.GetState();
    game->GetTeam(TEAM_AWAY)->SetPitcher(mSecondPitcher);
    game->GetTeam(TEAM_HOME)->SetPitcher(mFirstPitcher);
    return cFESmartOptions::OnBack(pad);
}

// A number from low to high.
static inline int RandomBetween(int low, int high) {
    int count = high - low + 1;
    int number = low;
    if (count > 0)
        number = low + rand() % count;
    return number;
}

// The first command makes a situation up. It tries until it has one that a game can come to.
void cFEScenarioOptions::OnNavBar(int command, int pad) {
    if (IsPadAllowed(pad) && command == 0) {
        FrontendAudio::Get()->Play(157);
        cGameSettings* settings = gDatabase->GetSavedGameOptions();
        cBackend* backend = gGameStore->mGames[0];
        int side;
        cInGameTeam* team;
        cInGameTeam* other;
        do {
            settings->mScenarioInning = rand() % 10 + 1;
            settings->mScenarioBottom = rand() % 2;
            settings->mScenarioOuts = rand() % 3;
            settings->mScenarioBalls = rand() % 4;
            settings->mScenarioStrikes = rand() % 3;
            settings->SetScenarioRuns(TEAM_HOME, rand() % 7);
            int runs = settings->GetScenarioRuns(TEAM_HOME);
            int away = Max(0, runs + (rand() % 3 - 1) * (rand() % 4));
            settings->SetScenarioRuns(TEAM_AWAY, away);
            if (settings->GetScenarioRuns(TEAM_HOME) > away && settings->mScenarioBottom == 1 &&
                settings->GetScenarioInning() > 8)
                settings->SetScenarioRuns(TEAM_HOME, Max(0, away - rand() % 3));
            PickStamina(settings);
            side = settings->mScenarioBottom == 0;
            team = backend->mGame.GetState()->GetTeam(side);
            other = backend->mGame.GetState()->GetTeam(!side);
            OnRowChanged(-1);
            int count = team->mLineup.mOrder.GetCount();
            int spot = count > 0 ? rand() % count : 0;
            settings->SetScenarioPlayer(kScenarioBatter, team->GetBatter(spot));
            settings->SetScenarioPlayer(kScenarioNextBatter,
                                        other->GetBatter(other->mLineup.mOrder.PickPosition()));
            int used = 0;
            // One time out of so many there is somebody on the base.
            int runners[3][2] = {
                {kScenarioRunnerFirst, 3}, {kScenarioRunnerSecond, 4}, {kScenarioRunnerThird, 5}};
            int outs = settings->GetScenarioOuts();
            for (int i = 0; i < 3; ++i) {
                if (runners[i][1] <= 0 || rand() % runners[i][1] == 0) {
                    used = RandomBetween(used, outs);
                    spot = (spot - used + count - 1) % count;
                    int player = team->GetBatter(spot);
                    if (CanBeOnBase(settings, side, team, player, i + 1))
                        settings->SetScenarioPlayer(runners[i][0], player);
                } else {
                    settings->SetScenarioPlayer(runners[i][0], 0);
                }
            }
            OnRowChanged(-1);
        } while (!IsPossible(settings, side, team, other));
    }
}

// A starter is the more tired the later it is; a reliever has just come in.
void cFEScenarioOptions::PickStamina(cGameSettings* settings) {
    cDatabaseTableManager* tables = gDatabase;
    cBackend* backend = gGameStore->mGames[0];
    int inning = Min(settings->GetScenarioInning(), 10);
    if (tables->IsStarter(backend->mGame.GetState()->GetTeam(TEAM_HOME)->mRecord.mKey,
                          settings->GetScenarioPlayer(kScenarioFirstPitcher)))
        settings->SetScenarioPitcherStamina(TEAM_HOME, sStamina[inning - 1] + rand() % 10);
    else
        settings->SetScenarioPitcherStamina(TEAM_HOME, 100);
    if (tables->IsStarter(backend->mGame.GetState()->GetTeam(TEAM_AWAY)->mRecord.mKey,
                          settings->GetScenarioPlayer(kScenarioSecondPitcher)))
        settings->SetScenarioPitcherStamina(TEAM_AWAY, sStamina[inning - 1] + rand() % 10);
    else
        settings->SetScenarioPitcherStamina(TEAM_AWAY, 100);
}
