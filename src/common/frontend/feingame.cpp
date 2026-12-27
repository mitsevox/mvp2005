#include "common/frontend/feingame.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/team/offsubstitutionmgr.h"
#include "common/ai/team/offstrategymgr.h"
#include "common/ai/umpire/umpireai.h"
#include "common/camera/cameraview.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/database/pitches.h"
#include "common/frontend/febutton.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femeter.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "common/frontend/ingame/feshowdownscore.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fepausemenu.h"
#include "gc/exception/maingameloop.h"
#include "realcore/realmath.h"
#include "common/audio/audio.h"
#include "common/audio/soundbank.h"

#include <stdio.h>
#include <string.h>

static int FindPitcherWith(int stat, cInGameTeam* team, int* playerID);
static int CountPlayersLeft(cTPScene* scene, int side, int pitchers);

// Fills the box: an arrow for the half of the inning, the count, the outs and the score.
void ShowGameSituation(cFEGroup* group) {
    cBackend* backend = GetSceneAt(0)->mBackend;
    cFEGroup* inning = group->Get("INNING", true)->AsGroup();
    if (backend->mGame.GetState()->mState.mBattingSide) {
        inning->Get("HOME", true)->SetVisible(false);
        inning = inning->Get("AWAY", true)->AsGroup();
    } else {
        inning->Get("AWAY", true)->SetVisible(false);
        inning = inning->Get("HOME", true)->AsGroup();
    }
    inning->SetVisible(true);
    cFEShapeList* half = inning->GetType(FEELEMENT_SHAPE_LIST, true)->AsShapeList();
    cFEGroup* count = group->Get("COUNT", true)->AsGroup();
    cFEGroup* outs = group->Get("OUTS", true)->AsGroup();
    cFEGroup* score = group->Get("TEAMSCORE", true)->AsGroup();
    cFETextList* away = score->Get("TEAM1", true)->AsTextList();
    cFETextList* home = score->Get("TEAM2", true)->AsTextList();
    cFEElement* element = score->Find("AWAYCROP", true);
    cFEShapeList* awayLogo = element ? element->AsShapeList() : 0;
    element = score->Find("HOMECROP", true);
    cFEShapeList* homeLogo = element ? element->AsShapeList() : 0;
    ShowGameStatus(inning, half, count, outs, score, away, home, awayLogo, homeLogo);
}

// While the umpire has the last pitch wrong, the box still shows the count from before it.
void ShowGameStatus(cFEGroup* inning, cFEShapeList* half, cFEGroup* count, cFEGroup* outsGroup,
                    cFEGroup* score, cFETextList* away, cFETextList* home, cFEShapeList* awayLogo,
                    cFEShapeList* homeLogo) {
    cTPScene* scene = gGameLoop->GetScene(0);
    cBackend* backend = scene->mBackend;
    ShowNumber(backend->mGame.GetState()->GetInning() + 1, inning, "INNING");
    half->SetIndex(backend->mGame.GetState()->mState.mBattingSide);
    int strikes = backend->mGame.GetState()->GetStrikes();
    int balls = backend->mGame.GetState()->GetBalls();
    int outs = backend->mGame.GetState()->GetOuts();
    if (scene->mUnk700->mUmpireAI->GetBlownCall()) {
        if (scene->mUnk700->mUnk3A4->mOffer.CountsAsSwing()) {
            if (strikes == *gStrikesForOut)
                --outs;
            --strikes;
        } else {
            --balls;
        }
        if (balls < 0)
            balls = 0;
        if (strikes < 0)
            strikes = 0;
        if (outs < 0)
            outs = 0;
    }
    ShowNumber(strikes, count, "STRIKES");
    ShowNumber(balls, count, "BALLS");
    ShowNumber(outs, outsGroup, "NUMBER");
    int team = backend->mGame.GetState()->GetTeam(TEAM_AWAY)->mRecord.mKey;
    away->SelectTeam(team, false);
    ShowNumber(backend->mGame.GetState()->GetTeam(TEAM_AWAY)->GetRuns(), score, "SCORE1");
    if (awayLogo)
        awayLogo->SelectTeam(team, false);
    team = backend->mGame.GetState()->GetTeam(TEAM_HOME)->mRecord.mKey;
    home->SelectTeam(team, false);
    ShowNumber(backend->mGame.GetState()->GetTeam(TEAM_HOME)->GetRuns(), score, "SCORE2");
    if (homeLogo)
        homeLogo->SelectTeam(team, false);
}

// Runs, hits and errors, one column each. The first row is the visitors.
void ShowLineScore(cFEGridGroup* grid) {
    cBackend* backend = GetSceneAt(0)->mBackend;
    ShowNumber(backend->mGame.GetState()->GetTeam(TEAM_AWAY)->GetRuns(), grid->GetCell(1, 1),
               "TEXT");
    ShowNumber(backend->mGame.GetState()->GetTeam(TEAM_HOME)->GetRuns(), grid->GetCell(2, 1),
               "TEXT");
    ShowNumber(GetTeamHits(backend->mGame.GetState()->GetTeam(TEAM_AWAY)), grid->GetCell(1, 2),
               "TEXT");
    ShowNumber(GetTeamHits(backend->mGame.GetState()->GetTeam(TEAM_HOME)), grid->GetCell(2, 2),
               "TEXT");
    ShowNumber(GetTeamErrors(backend->mGame.GetState()->GetTeam(TEAM_AWAY)), grid->GetCell(1, 3),
               "TEXT");
    ShowNumber(GetTeamErrors(backend->mGame.GetState()->GetTeam(TEAM_HOME)), grid->GetCell(2, 3),
               "TEXT");
}

// The team is the one the menu was opened for.
void ShowBallpark(cFEGroup* group) {
    cBackend* backend = GetSceneAt(0)->mBackend;
    int side = cFEPauseMenu::GetPausedSide();
    int key = backend->mGame.GetState()->GetTeam(side)->mRecord.mKey;
    cFEShapeList* logo = group->GetType(FEELEMENT_SHAPE_LIST, true)->AsShapeList();
    logo->SelectTeam(key, false);
    ShowWind(group->Get("WIND", true)->AsGroup());
}

// A base with a runner is lit, and has the runner's name and speed beside it. The batter counts too.
void ShowRunners(cFEGroup* group) {
    cTPScene* scene = GetSceneAt(0);
    const char* bases[] = {"BU4", "BU1", "BU2", "BU3"};
    const char* names[] = {"HOMEPLATE", "FIRSTBASE", "SECONDBASE", "THIRDBASE"};
    int place = 0;
    for (int slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot, ++place) {
        cPlayer* runner = scene->GetPlayer(slot);
        cFEGroup* diamond = group->Get("DIAMOND", true)->AsGroup();
        cFEButton* base = diamond->Get(bases[place], true)->AsButton();
        cFEGroup* name = diamond->Get(names[place], true)->AsGroup();
        if (runner) {
            name->SetVisible(true);
            base->SetPressed(true);
            ShowPlayerName(runner, name, "PLAYERNAME", true);
            ShowSpeed(runner, name, "RATING");
        } else {
            name->SetVisible(false);
            base->SetPressed(false);
        }
    }
}

// The arrow points where the wind blows on the picture: the wind is measured against the side and the
// top of the camera.
void ShowWind(cFEGroup* group) {
    float speed, angle, x, y;
    char text[32];
    COORD3 up, side, ahead, wind;
    cTPScene* scene = GetSceneAt(0);
    wind = scene->mStadium->GetWind();
    speed = Length(wind) / 17.6f;
    wind = Normalize(wind);
    scene->GetLayer(cTPScene::kMainLayer)->mCameraView->CopyViewAxes(&ahead, &up, &side);
    x = DotProduct(wind, side);
    y = DotProduct(wind, up);
    angle = atan2f(x, y) - 1.5707964f;
    sprintf(text, "%.0f MPH", speed);
    group->Get("ARROW", true)->AsShape()->SetAngle(angle);
    group->Get("SPEED", true)->AsText()->SetText(text);
}

// The places in the batting order of the next three batters.
struct cDueUp {
    int mSpots[3];

    cDueUp() {}
    // Asks the lineup for each.
    cDueUp(cInGameTeam* team) {
        mSpots[0] = team->GetUpcomingBatter(1);
        mSpots[1] = team->GetUpcomingBatter(2);
        mSpots[2] = team->GetUpcomingBatter(3);
    }
};

// Each batter with the average and a bar for the overall rating, and the pitcher with the earned
// run average, a bar for the stamina and the pitches thrown.
void ShowMatchup(cFEGroup* group) {
    char text[50] = "";
    unsigned short name[100];
    cTPScene* scene = gGameLoop->GetScene(0);
    float value = 0.0f;
    float width;
    cDueUp next;
    int side = scene->mBackend->GetBattingSide();
    cInGameTeam* team = scene->mBackend->GetTeam(side);
    cFEGridGroup* dueUp = group->Get("DUEUP", true)->AsGridGroup();
    width = dueUp->GetCell(1, 2)->Get("BARBACK", true)->mWidth - 4;
    cDueUp due;
    due = cDueUp(team);
    next = due;
    for (int i = 0; i < 3; ++i) {
        int id = team->GetBatter(next.mSpots[i]);
        cPlayer* player = scene->GetPlayerByID(side, id);
        FormatPlayerName(name, scene->GetPlayerByID(side, id), FENAME_INITIAL);
        dueUp->SetCellText(i + 1, 0, name, FEELEMENT_TEXT);
        dueUp->GetCell(i + 1, 0)->GetType(FEELEMENT_TEXT, true)->AsText()->SetCut(true, 1);
        float average = GetBattingRate(BATTING_AVERAGE, player, ALL_STAT_SPLITS);
        FormatAverage(text, average);
        dueUp->SetCellText(i + 1, 1, text, FEELEMENT_TEXT);
        value = GetPlayerOverall(id, scene->mBackend);
        SetMeterBarValue(dueUp->GetCell(i + 1, 2)->Get("POWERBAR", true), width, value);
    }
    cFEGridGroup* grid = group->Get("PITCHERBATTER", true)->AsGridGroup();
    cPlayer* batter = scene->GetCurrentBatter();
    FormatPlayerName(name, batter, FENAME_INITIAL);
    grid->SetCellText(3, 0, name, FEELEMENT_TEXT);
    grid->GetCell(3, 0)->GetType(FEELEMENT_TEXT, true)->AsText()->SetCut(true, 1);
    float average = GetBattingRate(BATTING_AVERAGE, batter, ALL_STAT_SPLITS);
    FormatAverage(text, average);
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    value = GetPlayerOverall(batter->GetRosterID(), scene->mBackend);
    SetMeterBarValue(grid->GetCell(1, 2)->Get("POWERBAR", true), width, value);
    cPlayer* pitcher = scene->mPlayers[kSlotPitcher];
    FormatPlayerName(name, pitcher, FENAME_INITIAL);
    grid->GetCell(1, 0)->GetType(FEELEMENT_TEXT, true)->AsText()->SetCut(true, 1);
    grid->SetCellText(1, 0, name, FEELEMENT_TEXT);
    float earned = GetPitchingRate(PITCHING_EARNED_RUN_AVERAGE, scene->mPlayers[kSlotPitcher]);
    FormatEarnedRunAverage(text, earned);
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    SetMeterBarValue(grid->GetCell(1, 3)->Get("POWERBAR", true), width,
                     pitcher->GetEffectiveStamina());
    sprintf(text, "%d",
            scene->mBackend->mConditions->mPitchLog->GetPlayerPitchCount(pitcher->GetRosterID(),
                                                                         pitcher->mInt708));
    grid->SetCellText(3, 2, text, FEELEMENT_TEXT);
}

// Each pitch has a color of its own, the one the trail of the ball has too.
void ShowPitchName(int pitch, cFEText* text) {
    if (!text)
        return;
    if (pitch > PITCHTYPE_NONE && pitch < NUM_PITCHES) {
        cFloatColor colors[NUM_PITCHES] = {
            gColorWhite, gColorGreen,  gColorRed,   gColorOrange, gColorRed,   gColorPurple,
            gColorRed,   gColorPurple, gColorWhite, gColorWhite,  gColorGreen, gColorPurple,
            gColorRed,   gColorGreen,  gColorRed,   gColorWhite,
        };
        int texts[NUM_PITCHES] = {
            0x33F4, 0x33F5, 0x33F6, 0x33F7, 0x33F8, 0x33F9, 0x33FA, 0x33FB,
            0x33FC, 0x33FE, 0x3420, 0x3421, 0x3422, 0x3423, 0x3424, 0x33FD,
        };
        text->ShowColor(colors[pitch]);
        text->SetTextId(texts[pitch]);
    }
}

// The pitcher showdown and the duel have other labels than the home run showdown. Before the game is
// over the two lists that show who won are empty.
void ShowShowdownPlayers(cFEGroup* group, int sceneType, int gameOver) {
    const char* names[] = {"PLAYER2", "PLAYER1"};
    cOnDemandManager* manager = cOnDemandManager::Get();
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        for (int i = 0; i < 2; ++i) {
            cTPScene* scene = gFirstGameLoop->GetScene(i);
            cFEGroup* player = group->Get(names[i], true)->AsGroup();
            cFEShape* face = player->GetType(FEELEMENT_SHAPE, false)->AsShape();
            ShowShowdownPlayer(scene, player, gameOver);
            face->SetVisible(false);
            cPlayer* shown;
            unsigned int key;
            if (sceneType == kSceneTypePitcherShowdown) {
                shown = scene->GetPlayer(kSlotPitcher);
                key = scene->mBackend->GetTeam(scene->mBackend->GetFieldingSide())->mRecord.mKey;
            } else {
                shown = scene->GetCurrentBatter();
                key = scene->mBackend->GetTeam(scene->mBackend->GetBattingSide())->mRecord.mKey;
            }
            manager->LoadFace(face, shown);
            player->Get("TEAM", true)->AsShapeList()->SelectTeam(key, false);
        }
        break;
    }
    cFEGroup* first = group->Get("PLAYER1", true)->AsGroup();
    cFEGroup* second = group->Get("PLAYER2", true)->AsGroup();
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
        break;
    case kSceneTypePitcherShowdown:
        second->Get("TOTALHR", true)->AsText()->SetText("TOTAL STRIKES");
        second->Get("LONGEST", true)->AsText()->SetText("TOTAL HOMERUNS");
        second->Get("TOTALDISTANCE", true)->AsText()->SetText("FINAL");
        break;
    case kSceneTypeDuel:
        second->Get("TOTALHR", true)->AsText()->SetText("TOTAL STRIKES");
        second->Get("LONGEST", true)->AsText()->SetText("TOTAL STRIKEOUTS");
        second->Get("TOTALDISTANCE", true)->AsText()->SetTextId(11072);
        break;
    }
    if (!gameOver) {
        cFETextList* firstResult = first->Get("WIN/LOS", true)->AsTextList();
        cFETextList* secondResult = second->Get("WIN/LOS", true)->AsTextList();
        firstResult->SetText("");
        secondResult->SetText("");
    }
}

// The player's name and score, and once the game is over whether the player won. The number of the
// player's photo is written to a text that nothing uses.
void ShowShowdownPlayer(cTPScene* scene, cFEGroup* group, int gameOver) {
    cPlayer* player;
    if (scene->mBackend->mSettings->GetSceneType() == kSceneTypePitcherShowdown)
        player = scene->GetPlayer(kSlotPitcher);
    else
        player = scene->GetCurrentBatter();
    ShowPlayerName(player, group, "NAME", false);
    char text[100] = "";
    sprintf(text, "%04d", player->Get(PLAYERATTRIB_PHOTO));
    group->Get("SH1", true)->AsShape()->SetVisible(false);
    cShowdownScore* score = cOverlayManager::sManager->GetShowdownScore(scene);
    ShowNumber(score->mHomeRuns, group, "TOTALHRNUM");
    ShowNumber(score->mLongest, group, "LONGESTNUM");
    ShowNumber(score->mShownDistance, group, "TDISTANCENUM");
    if (gameOver) {
        group->Get("WIN/LOS", true)->AsTextList()->SetVisible(true);
        bool won = cOverlayManager::sManager->IsWinner(scene);
        group->Get("WIN/LOS", true)->AsTextList()->SetIndex(!won);
    }
}

// An average, without the zero in front.
void FormatAverage(char* text, float average) {
    int thousandths = (int)((average + 0.0005f) * 1000.0f);
    int ones = thousandths / 1000;
    int rest = thousandths - ones * 1000;
    int whole = (int)average;
    if (whole > 0)
        sprintf(text, "%d.%03d", whole, rest);
    else
        sprintf(text, ".%03d", rest);
}

// An earned run average, rounded to two digits.
void FormatEarnedRunAverage(char* text, float average) {
    int thousandths = (int)((average + 0.0005f) * 1000.0f);
    if (thousandths % 10 > 4)
        thousandths += 10;
    thousandths /= 10;
    int whole = thousandths / 100;
    int rest = thousandths % 100;
    sprintf(text, "%d.%02d", whole, rest);
}

// A number as it is.
void ShowNumber(int number, cFEGroup* group, const char* name) {
    char text[40] = "";
    sprintf(text, "%d", number);
    group->Get(name, true)->AsText()->SetText(text);
}

// The first and last name, or the last name behind the first letter of the first.
void ShowPlayerName(cPlayer* player, cFEGroup* group, const char* name, bool shortName) {
    unsigned short text[100];
    FormatPlayerName(text, player, shortName ? FENAME_INITIAL : 0);
    group->Get(name, true)->AsText()->SetText(text);
}

// The position the player has in the lineup.
void ShowPosition(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name) {
    int position = team->FindPositionByPlayer(player->mInt704);
    group->Get(name, true)->AsText()->SetText(GetLineupPositionName(position));
}

// The number on the player's back.
void ShowJerseyNumber(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber(player->Get(PLAYERATTRIB_JERSEYNUM), group, name);
}

// Home runs.
void ShowHomeRuns(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber(GetBattingSplitTotal(BATTING_HOME_RUNS, player, ALL_STAT_SPLITS), group, name);
}

// The batting average. The hand looked at is the player's own, not the pitcher's.
void ShowBattingAverage(cPlayer* player, cTPScene* scene, cFEGroup* group, const char* name,
                        int allPitchers) {
    char text[40] = "";
    bool left = player->Get(PLAYERATTRIB_THROWS) == HAND_LEFT;
    int split;
    if (allPitchers)
        split = ALL_STAT_SPLITS;
    else
        split = left ? SPLIT_LEFT : SPLIT_RIGHT;
    float average = GetBattingRate(BATTING_AVERAGE, player, split);
    FormatAverage(text, average);
    group->Get(name, true)->AsText()->SetText(text);
}

// Runs batted in.
void ShowRunsBattedIn(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber(GetBattingSplitTotal(BATTING_RUNS_BATTED_IN, player, ALL_STAT_SPLITS), group, name);
}

// Hits, which are counted from the singles, doubles and so on.
void ShowHits(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber((int)GetBattingRate(BATTING_HITS, player, ALL_STAT_SPLITS), group, name);
}

// How often the player gets on base.
void ShowOnBaseAverage(cPlayer* player, cFEGroup* group, const char* name) {
    char text[40] = "";
    float average = GetBattingRate(BATTING_ON_BASE, player, ALL_STAT_SPLITS);
    FormatAverage(text, average);
    group->Get(name, true)->AsText()->SetText(text);
}

// The rating for speed, from the game that is on if there is one.
void ShowSpeed(cPlayer* player, cFEGroup* group, const char* name) {
    cInGameTeam* teams = 0;
    if (GetSceneAt(0) && GetSceneAt(0)->mBackend)
        teams = GetSceneAt(0)->mBackend->mGame.GetState()->mTeams;
    ShowNumber(GetPlayerAttribute(teams, PLAYERATTRIB_SPEED, player->mInt708, player->mInt704),
               group, name);
}

// Games the pitcher was in.
void ShowGamesPitched(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber(GetPitchingTotal(PITCHING_GAMES, player), group, name);
}

// Innings, with a third for each out past the last full one.
void ShowInningsPitched(cPlayer* player, cFEGroup* group, const char* name) {
    char text[40];
    int innings = GetPitchingTotal(PITCHING_INNINGS, player);
    int outs = GetPitchingTotal(PITCHING_OUTS, player);
    float value = (float)innings + (float)outs * 0.1f;
    sprintf(text, "%1.1f", value);
    group->Get(name, true)->AsText()->SetText(text);
}

// Hits the pitcher gave up.
void ShowHitsAllowed(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber((int)GetPitchingSplitRate(PITCHING_HITS, player), group, name);
}

// Batters the pitcher struck out.
void ShowStrikeouts(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber(GetPitchingSplitTotal(PITCHING_STRIKEOUTS, player), group, name);
}

// The earned run average.
void ShowEarnedRunAverage(cPlayer* player, cFEGroup* group, const char* name) {
    char text[40];
    float average = GetPitchingRate(PITCHING_EARNED_RUN_AVERAGE, player);
    FormatEarnedRunAverage(text, average);
    group->Get(name, true)->AsText()->SetText(text);
}

// Games won.
void ShowWins(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name) {
    ShowNumber(GetPitchingTotal(PITCHING_WINS, player), group, name);
}

// Games lost.
void ShowLosses(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name) {
    ShowNumber(GetPitchingTotal(PITCHING_LOSSES, player), group, name);
}

// Games saved.
void ShowSaves(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name) {
    ShowNumber(GetPitchingTotal(PITCHING_SAVES, player), group, name);
}

// The hand the player throws with, as a word.
void ShowThrowingHand(cPlayer* player, cFEGroup* group, const char* name) {
    int textId = 0;
    switch (player->Get(PLAYERATTRIB_THROWS)) {
    case HAND_LEFT:
        textId = 6553;
        break;
    case HAND_RIGHT:
        textId = 6554;
        break;
    }
    group->Get(name, true)->AsText()->SetText(gLocale->GetText(textId));
}

// Walks the pitcher gave up.
void ShowWalks(cPlayer* player, cFEGroup* group, const char* name) {
    ShowNumber(GetPitchingSplitTotal(PITCHING_WALKS, player), group, name);
}

// A text as it is.
void ShowText(const char* text, cFEGroup* group, const char* name) {
    group->Get(name, true)->AsText()->SetText(text);
}

// The slots past the last one are empty.
cTPScene* GetSceneAt(unsigned int slot) {
    return gFirstGameLoop->GetScene(slot);
}

// Asks the settings of the first game.
eSceneType GetSceneType() {
    return (eSceneType)gGameStore->mGames[0]->mSettings->GetSceneType();
}

// In a showdown of batters each plays for the team at bat of their game, in one of pitchers for the
// other team.
int GetTeamKey(int side) {
    int key = 0;
    eSceneType type = GetSceneType();
    switch (type) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown: {
        cTPScene* scene = GetSceneAt(side == 0);
        if (type == kSceneTypePitcherShowdown)
            key = scene->mBackend->mGame.GetState()
                      ->GetTeam(scene->mBackend->GetFieldingSide())
                      ->mRecord.mKey;
        else
            key = scene->mBackend->mGame.GetState()
                      ->GetTeam(scene->mBackend->GetBattingSide())
                      ->mRecord.mKey;
        break;
    }
    case kSceneTypeBaseball:
    case kSceneTypeDuel:
    case kSceneTypeBattingPractice:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
    case kSceneTypePreviewStadium:
        key = GetSceneAt(0)->mBackend->mGame.GetState()->GetTeam(side)->mRecord.mKey;
        break;
    }
    return key;
}

// The player of a side is the other one of the showdown.
int GetController(int side) {
    int controller = -1;
    eSceneType type = GetSceneType();
    switch (type) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        controller = GetShowdownController(type, side == 0);
        break;
    case kSceneTypeBaseball:
    case kSceneTypeDuel:
    case kSceneTypeBattingPractice:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
    case kSceneTypePreviewStadium:
        controller = GetSceneAt(0)->mBackend->mSettings->GetController(side);
        break;
    }
    return controller;
}

// Tells the scene at once.
void SetController(int side, int controller) {
    eSceneType type = GetSceneType();
    switch (type) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown: {
        int player = side == 0;
        SetShowdownController(type, player, controller);
        GetSceneAt(player)->CopyControllerSlots(false);
        break;
    }
    case kSceneTypeBaseball:
    case kSceneTypeDuel:
    case kSceneTypeBattingPractice:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
    case kSceneTypePreviewStadium: {
        cTPScene* scene = GetSceneAt(0);
        scene->mBackend->mSettings->SetController(side, controller);
        scene->CopyControllerSlots(true);
        break;
    }
    }
}

// Two games, or one that both play in.
cGameSettings* GetShowdownSettings(int player) {
    cTPScene* scene = 0;
    switch (GetSceneType()) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        scene = GetSceneAt(player);
        break;
    case kSceneTypeDuel:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        scene = GetSceneAt(0);
        break;
    }
    return scene->mBackend->mSettings;
}

// The player of a game of their own has the side at bat or the one in the field.
int GetShowdownController(eSceneType sceneType, int player) {
    cGameSettings* settings = GetShowdownSettings(player);
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        if (sceneType == kSceneTypeHomeRunShowdown)
            return settings->mControllerSlots[TEAM_AWAY];
        return settings->mControllerSlots[TEAM_HOME];
    case kSceneTypeDuel:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        switch (player) {
        case 0:
            return settings->mControllerSlots[TEAM_HOME];
        case 1:
            return settings->mControllerSlots[TEAM_AWAY];
        }
        break;
    }
    return -1;
}

// As GetShowdownController reads it.
void SetShowdownController(eSceneType sceneType, int player, int controller) {
    cGameSettings* settings = GetShowdownSettings(player);
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        if (sceneType == kSceneTypeHomeRunShowdown)
            settings->SetController(TEAM_AWAY, controller);
        else
            settings->SetController(TEAM_HOME, controller);
        break;
    case kSceneTypeDuel:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        switch (player) {
        case 0:
            settings->SetController(TEAM_HOME, controller);
            break;
        case 1:
            settings->SetController(TEAM_AWAY, controller);
            break;
        }
        break;
    }
}

// The difficulty of the side the player has.
int GetShowdownDifficulty(eSceneType sceneType, int player) {
    cGameSettings* settings = GetShowdownSettings(player);
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        if (sceneType == kSceneTypeHomeRunShowdown)
            return settings->mDifficulty[TEAM_AWAY];
        return settings->mDifficulty[TEAM_HOME];
    case kSceneTypeDuel:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        switch (player) {
        case 0:
            return settings->mDifficulty[TEAM_HOME];
        case 1:
            return settings->mDifficulty[TEAM_AWAY];
        }
        break;
    }
    return 1;
}

// As GetShowdownDifficulty reads it.
void SetShowdownDifficulty(eSceneType sceneType, int player, int difficulty) {
    cGameSettings* settings = GetShowdownSettings(player);
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        if (sceneType == kSceneTypeHomeRunShowdown)
            settings->SetDifficulty(TEAM_AWAY, difficulty);
        else
            settings->SetDifficulty(TEAM_HOME, difficulty);
        break;
    case kSceneTypeDuel:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        switch (player) {
        case 0:
            settings->SetDifficulty(TEAM_HOME, difficulty);
            break;
        case 1:
            settings->SetDifficulty(TEAM_AWAY, difficulty);
            break;
        }
        break;
    }
}

// The home run showdown, the pitching minigame, timed or not, and the batting minigame. The other
// modes have a space for a name.
void ShowModeName(cFEText* text) {
    eSceneType sceneType = GetSceneType();
    int textId = 3004;
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
        textId = 16761;
        break;
    case kSceneTypePitchingMinigame:
        textId = cOverlayManager::sManager->AsPMG()->GetHandler()->mTimed == 1 ? 23626 : 281;
        break;
    case kSceneTypeBattingMinigame:
        textId = 23627;
        break;
    }
    text->SetTextId(textId);
}

// The number with its limit, and a bar as high as its share of it. y is where a full bar starts.
void ShowMeter(int value, cFEText* valueText, int limit, cFEText* limitText, int height, int y,
               cFEShape* bar) {
    char text[32];
    sprintf(text, "%d", value);
    valueText->SetText(text);
    sprintf(text, "%d", limit);
    limitText->SetText(text);
    float share = (float)value / (float)limit;
    if (share > 1.0f)
        share = 1.0f;
    int barHeight = (int)((float)height * share);
    bar->SetHeight(barHeight);
    bar->SetY(y + height - barHeight);
}

// Shows a number with the shapes of its digits. A number below 10 has an animation of its own.
void ShowTwoDigits(int number, cFEShapeList* ones, cFEScreenAnim* oneDigit, cFEShapeList* tens,
                   cFEScreenAnim* twoDigits) {
    int one = number % 10;
    int ten = number / 10;
    ones->SetIndex(one);
    cFEScreenAnim* anim;
    if (ten == 0) {
        tens->SetVisible(false);
        anim = oneDigit;
    } else {
        tens->SetIndex(ten);
        tens->SetVisible(true);
        anim = twoDigits;
        if (oneDigit->mPlaying)
            oneDigit->mPlaying = false;
    }
    if (!anim->mPlaying)
        anim->Start();
}

// The sound slides from one height to the other as fast as the meter moves.
void PlayMeterSound(int from, int to, int limit, int frames, int* up, int* down) {
    if (from != to && AudioSystem::Get()->IsEnabled()) {
        float full = (float)limit;
        int start = (int)((float)from * 100.0f / full);
        int end = (int)((float)to * 100.0f / full);
        int rate = (int)Abs((float)(to - from) / (float)frames * (1000.0f * (1.0f / 60.0f)));
        if (end > start)
            *up = SoundBankManager::Get()->Play(15, start, end, rate, 0);
        else
            *down = SoundBankManager::Get()->Play(16, start, end, rate, 0);
    }
}

// Once the meter stands still.
void StopMeterSound(int moving, int* up, int* down) {
    if (AudioSystem::Get()->IsEnabled() && moving == 0) {
        if (*up != -1) {
            SoundBankManager::Get()->StopEvent(15, *up, 0, 0, 0, 0);
            *up = -1;
        }
        if (*down != -1) {
            SoundBankManager::Get()->StopEvent(16, *down, 0, 0, 0, 0);
            *down = -1;
        }
    }
}

// Not past 0, from either side.
int CountDown(int* number, int total, int step) {
    if (*number > 0) {
        *number -= step;
        *number = *number < 0 ? 0 : *number;
    } else if (*number < 0) {
        *number += step;
        *number = *number > 0 ? 0 : *number;
    }
    int left = total - *number;
    return left < 0 ? 0 : left;
}

// Whether anyone is on base, in a game where the runners keep going.
bool AreRunnersOn() {
    if (GetSceneAt(0)->GetRules()->mUnk14) {
        cTPScene* scene = GetSceneAt(0);
        bool first = scene->GetPlayer(kSlotRunnerFirst) != 0;
        bool second = scene->GetPlayer(kSlotRunnerSecond) != 0;
        bool third = scene->GetPlayer(kSlotRunnerThird) != 0;
        return first || second || third;
    }
    return false;
}

// The defence knows whom it plays against.
int IsBatterLeftHanded() {
    return GetSceneAt(0)->mUnk700->mDefStrategy->IsOpposingBatterLeftHanded(2);
}

// The pitcher who gets the save.
int FindSavingPitcher(cInGameTeam* team, int* playerID) {
    return FindPitcherWith(PITCHING_SAVES, team, playerID);
}

// The pitcher who gets the win.
int FindWinningPitcher(cInGameTeam* team, int* playerID) {
    return FindPitcherWith(PITCHING_WINS, team, playerID);
}

// The pitcher who gets the loss.
int FindLosingPitcher(cInGameTeam* team, int* playerID) {
    return FindPitcherWith(PITCHING_LOSSES, team, playerID);
}

// The first pitcher of this game who has some of a statistic. playerID is the last one looked at.
static int FindPitcherWith(int stat, cInGameTeam* team, int* playerID) {
    int found = false;
    for (int i = 0; i < team->GetPitcherUsedCount(); ++i) {
        *playerID = team->GetPitcherUsed(i);
        int row = team->FindRosterIndex(*playerID, true);
        if (team->GetPitchingStat(stat, row, STATS_THIS_GAME) > 0) {
            found = true;
            break;
        }
    }
    return found;
}

// Batting statistics that are one number. The all-star game, a quick game and a showdown have no season
// behind them.
int GetBattingTotal(int stat, cPlayer* player) {
    cBackend* backend = player->mScene->mBackend;
    bool playNow = cFESettings::Get()->IsPlayNow();
    int allStar = backend->IsSeasonAllStarGame();
    bool derby = cFESettings::Get()->IsHomeRunDerby();
    if (allStar || playNow || derby)
        return player->GetBattingStat(stat, STATS_SEASON);
    return player->GetSeasonBattingStat(stat);
}

// Those that are kept for each hand of the pitchers.
int GetBattingSplitTotal(int stat, cPlayer* player, int split) {
    cBackend* backend = player->mScene->mBackend;
    bool playNow = cFESettings::Get()->IsPlayNow();
    int allStar = backend->IsSeasonAllStarGame();
    bool derby = cFESettings::Get()->IsHomeRunDerby();
    if (allStar || playNow || derby)
        return player->GetBattingSplitStat(stat, split, STATS_SEASON);
    return player->GetSeasonBattingSplitStat(stat, split);
}

// Those that are averages.
float GetBattingRate(int stat, cPlayer* player, int split) {
    float value = 0.0f;
    cBackend* backend = player->mScene->mBackend;
    bool playNow = cFESettings::Get()->IsPlayNow();
    int allStar = backend->IsSeasonAllStarGame();
    bool derby = cFESettings::Get()->IsHomeRunDerby();
    if (allStar || playNow || derby)
        value = player->GetBattingSplitAverage(stat, split, STATS_SEASON);
    else
        value = player->GetSeasonBattingSplitAverage(stat, split);
    return value;
}

// Pitching statistics that are one number.
int GetPitchingTotal(int stat, cPlayer* player) {
    cBackend* backend = player->mScene->mBackend;
    bool playNow = cFESettings::Get()->IsPlayNow();
    int allStar = backend->IsSeasonAllStarGame();
    bool derby = cFESettings::Get()->IsHomeRunDerby();
    if (allStar || playNow || derby)
        return player->GetPitchingStat(stat, STATS_SEASON);
    return player->GetSeasonPitchingStat(stat);
}

// Those that are averages.
float GetPitchingRate(int stat, cPlayer* player) {
    float value = 0.0f;
    cBackend* backend = player->mScene->mBackend;
    bool playNow = cFESettings::Get()->IsPlayNow();
    int allStar = backend->IsSeasonAllStarGame();
    bool derby = cFESettings::Get()->IsHomeRunDerby();
    if (allStar || playNow || derby)
        value = player->GetPitchingAverage(stat, STATS_SEASON);
    else
        value = player->GetSeasonPitchingAverage(stat);
    return value;
}

// Those that are kept for each hand of the batters, for both together.
int GetPitchingSplitTotal(int stat, cPlayer* player) {
    cBackend* backend = player->mScene->mBackend;
    bool playNow = cFESettings::Get()->IsPlayNow();
    int allStar = backend->IsSeasonAllStarGame();
    bool derby = cFESettings::Get()->IsHomeRunDerby();
    if (allStar || playNow || derby)
        return player->GetPitchingSplitStat(stat, ALL_STAT_SPLITS, STATS_SEASON);
    return player->GetSeasonPitchingSplitStat(stat, ALL_STAT_SPLITS);
}

// The averages of those.
float GetPitchingSplitRate(int stat, cPlayer* player) {
    float value = 0.0f;
    cBackend* backend = player->mScene->mBackend;
    bool playNow = cFESettings::Get()->IsPlayNow();
    int allStar = backend->IsSeasonAllStarGame();
    bool derby = cFESettings::Get()->IsHomeRunDerby();
    if (allStar || playNow || derby)
        value = player->GetPitchingSplitAverage(stat, ALL_STAT_SPLITS, STATS_SEASON);
    else
        value = player->GetSeasonPitchingSplitAverage(stat, ALL_STAT_SPLITS);
    return value;
}

// Pitchers who have not been used.
int CountPitchersLeft(cTPScene* scene, int side) {
    return CountPlayersLeft(scene, side, true);
}

// Everyone else who has not been used.
int CountHittersLeft(cTPScene* scene, int side) {
    return CountPlayersLeft(scene, side, false);
}

// Leaves out who is about to come in.
static int CountPlayersLeft(cTPScene* scene, int side, int pitchers) {
    cAIManager* manager = scene->mUnk700;
    cInGameTeam* team = scene->mBackend->mGame.GetState()->GetTeam(side);
    int count = 0;
    int players = team->mRosterCount;
    for (int index = 0; index < players; ++index) {
        unsigned char row = index;
        cPlayer* player = scene->GetPlayerByID(side, team->mPlayers.mEntries[row].mPlayerID);
        if (team->GetPlayerStatus(row) != ROSTER_AVAILABLE)
            continue;
        if (manager->mOffSubstitution->IsPending(player))
            continue;
        if (manager->mDefSubstitution->IsPending(player))
            continue;
        int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
        if (pitchers) {
            if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
                ++count;
        } else {
            if (position != POSITION_PITCHER && position != POSITION_RELIEVER)
                ++count;
        }
    }
    return count;
}

// The bullpen of the side whose manager has the menu.
cPlayer* GetBullpenPitcher(int place) {
    cPlayer* first = 0;
    cPlayer* second = 0;
    cTPScene* scene = GetSceneAt(0);
    scene->mUnk700->GetBullpenPitchers(scene->mManagerMenuSide, &first, &second);
    cPlayer* pitcher = 0;
    switch (place) {
    case 0:
        pitcher = first;
        break;
    case 1:
        pitcher = second;
        break;
    }
    return pitcher;
}

// Whether there is anyone to bat or run.
bool HasHittersLeft(cTPScene* scene, int side) {
    if (CountHittersLeft(scene, side) <= 0)
        return false;
    return true;
}

// Needs a pitcher who has not been used, and one that may go.
bool CanReplacePitcher(cTPScene* scene, int side) {
    int left = CountPitchersLeft(scene, side);
    return left > 0 && scene->mBackend->CanChangePitcher(side);
}

// Only for the side at bat, before the pitch.
bool CanPinchHit(cTPScene* scene, int side) {
    if (side == scene->mBackend->GetFieldingSide())
        return false;
    if (!HasHittersLeft(scene, side))
        return false;
    if (scene->mUnk700->GetWindupEvent() || scene->mUnk700->GetEventCode())
        return false;
    return true;
}

// Only for the side at bat. The pitcher can be replaced only when there is another one.
bool CanPinchRun(cTPScene* scene, int side) {
    if (side == scene->mBackend->GetFieldingSide())
        return false;
    if (HasHittersLeft(scene, side)) {
        cInGameTeam* team = scene->mBackend->mGame.GetState()->GetTeam(side);
        int pitchers = CountPitchersLeft(scene, side);
        for (int slot = kSlotRunnerFirst; slot <= kSlotRunnerThird; ++slot) {
            if (scene->GetPlayer(slot)) {
                int playerID = scene->GetPlayer(slot)->mInt704;
                if (playerID != team->GetPlayerAtPosition(POSITION_PITCHER) || pitchers > 0)
                    return true;
            }
        }
    }
    return false;
}

// A new pitcher and a new hitter at once: only where the pitcher bats.
bool CanDoubleSwitch(cTPScene* scene, int side) {
    if (scene->mBackend->mGame.GetState()->GetTeam(TEAM_HOME)->UsesDesignatedHitter())
        return false;
    if (!HasHittersLeft(scene, side))
        return false;
    return CountPitchersLeft(scene, side) > 0 && scene->mBackend->CanChangePitcher(side);
}
