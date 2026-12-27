// feingameplayergroup.cpp: the card of the batter who comes up. The file name is EA's; the
// __LINE__ value is EA's too, set with #line.
#include "common/frontend/screens/ingame/feingameplayergroup.h"

#include "common/ai/scenes/scene.h"
#include "common/animation/randomgenerator.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include "realcore/realstd/ustr.h"

#include <stdio.h>

// The position that the batter has in the lineup. One who bats for the pitcher has his own.
static void ShowBatterPosition(cPlayer* player, cInGameTeam* team, cFEGroup* group,
                               const char* name) {
    int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
    if (team->FindPositionByPlayer(player->GetRosterID()) == POSITION_PITCHER &&
        position != POSITION_PITCHER && position != POSITION_RELIEVER)
        group->Get(name, true)->AsText()->SetText(GetPositionName(position));
    else
        ShowPosition(player, team, group, name);
}

// The parts are found when the screen comes up.
cFEPlayerGrp::cFEPlayerGrp(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mFace(0), mAnim(0),
      mUnk13C(1) {}

// Shows the batter, or the one after him when the card is for the batter on deck. Before his first
// time at bat the game's settings pick what the card has: his season, his ratings against this
// pitcher, or either by chance.
void cFEPlayerGrp::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(2);
    Get("STATS1", true)->AsGroup()->SetVisible(false);
    Get("STATS3", true)->AsGroup()->SetVisible(false);
    Get("STATS4", true)->AsGroup()->SetVisible(false);
    Get("STATS5", true)->AsGroup()->SetVisible(false);
    Get("DUEUP", true)->AsGroup()->SetVisible(false);
    Get("PLAYER", true)->AsGroup()->SetVisible(false);
    Get("TITLE", true)->AsText()->SetVisible(false);
    Get("TITLE", true)->AsText()->SetText(" ");
    Get("MAINBODY", true)->AsGroup()->SetVisible(true);
    cTPScene* scene = GetSceneAt(0);
    cBackend* backend = scene->mBackend;
    int side = backend->mGame.GetState()->GetBattingSide();
    cInGameTeam* team = backend->mGame.GetState()->GetTeam(side);
    cInGameTeam* opponent = backend->mGame.GetState()->GetTeam(!side);
    cPlayer* player = scene->GetCurrentBatter();
    if (cFESettings::Get()->GetStamp() == FE_STAMP_ON_DECK_BATTER)
        player = scene->GetPlayerByID(side, team->GetBatter(team->GetUpcomingBatter(1)));
    Get("SL1", true)->AsShapeList()->SelectTeam(team->GetTeamID(), false);
    LoadFace(player, GetPath("ALL/MAINBODY/SH1")->AsShape());
    cFEElement* prospect = Find("TOPPROSPECT", true);
    if (prospect) {
        bool isProspect =
            GetPlayerAttribute(backend->mGame.GetState()->mTeams, PLAYERATTRIB_TOPPROSPECT, side,
                               player->GetRosterID()) == 1;
        prospect->SetVisible(isProspect);
    }
    cFEGroup* group = Get("PLAYER", true)->AsGroup();
    group->SetVisible(true);
    group->Get("NAME", true)->AsText()->SetCut(true, 1);
    ShowPlayerName(player, group, "NAME", false);
    ShowJerseyNumber(player, group, "NUMBER");
    ShowBatterPosition(player, team, group, "POSITION");
    if (team->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player->mByte70C, ALL_STAT_SPLITS,
                                  STATS_THIS_GAME) == 0) {
        int card = backend->mSettings->GetBatterCard();
        if (card == BATTER_CARD_EITHER)
#line 122 "/mvp2004/source/common/frontend/screens/ingame/feingameplayergroup.cpp"
            card = GetSceneAt(0)->mRandom->Random(2, __FILE__, __LINE__);
        switch (card) {
        case BATTER_CARD_RATINGS:
            ShowRatings(player, opponent, team);
            break;
        case BATTER_CARD_SEASON:
            ShowSeason(player);
            break;
        }
    } else {
        ShowGame(player, team);
    }
    FindAnim("SHOW")->Start();
    cFEManager::Get()->GetScreen("JUMBOBIO")->SetVisible(false);
    SetVisible(true);
}

// The face may still be on its way.
void cFEPlayerGrp::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}

// The face stays hidden until it has been loaded.
void cFEPlayerGrp::LoadFace(cPlayer* player, cFEShape* shape) {
    mFace = shape;
    shape->SetVisible(false);
    cOnDemandManager::Get()->LoadFace(mFace, player);
}

// Writes the batter's season: average, home runs, runs batted in, hits and on-base average.
void cFEPlayerGrp::ShowSeason(cPlayer* player) {
    cTPScene* scene = GetSceneAt(0);
    cFEGroup* stats = Get("STATS5", true)->AsGroup();
    stats->SetVisible(true);
    stats->Get("LABEL1", true)->AsText()->SetTextId(6506);
    ShowBattingAverage(player, scene, stats, "STAT1", true);
    stats->Get("LABEL2", true)->AsText()->SetTextId(6507);
    ShowHomeRuns(player, stats, "STAT2");
    stats->Get("LABEL3", true)->AsText()->SetTextId(6558);
    ShowRunsBattedIn(player, stats, "STAT3");
    stats->Get("LABEL4", true)->AsText()->SetTextId(6551);
    ShowHits(player, stats, "STAT4");
    stats->Get("LABEL5", true)->AsText()->SetTextId(8210);
    ShowOnBaseAverage(player, stats, "STAT5");
    FindAnim("SHOWSTATS5")->Start();
}

// Adds one thing the batter did to the line. The number is only written when it is more than one.
void cFEPlayerGrp::AppendCount(unsigned short* text, int count, int textId, int isNext) {
    DatabaseLocaleResources* locale = gLocale;
    unsigned short part[20];
    part[0] = 0;
    if (isNext)
        AppendText(part, locale->GetText(6581));
    if (count > 1) {
        unsigned short number[12];
        USTR_sprintf(number, locale->GetText(6579), count, locale->GetText(textId));
        AppendText(part, number);
    } else {
        AppendText(part, locale->GetText(textId));
    }
    AppendText(text, part);
}

// How often the batter has done something in this game. Row is his place on the roster.
int cFEPlayerGrp::GetGameStat(cInGameTeam* team, int row, int stat) {
    int column = BATTING_HOME_RUNS;
    switch (stat) {
    case GAMESTAT_STEALS:
        return team->GetBattingStat(BATTING_STEALS, (unsigned char)row, STATS_THIS_GAME);
    case GAMESTAT_SINGLES:
        column = BATTING_SINGLES;
        break;
    case GAMESTAT_DOUBLES:
        column = BATTING_DOUBLES;
        break;
    case GAMESTAT_TRIPLES:
        column = BATTING_TRIPLES;
        break;
    case GAMESTAT_HOME_RUNS:
        column = BATTING_HOME_RUNS;
        break;
    case GAMESTAT_RUNS_BATTED_IN:
        column = BATTING_RUNS_BATTED_IN;
        break;
    case GAMESTAT_WALKS:
        column = BATTING_WALKS;
        break;
    case GAMESTAT_STRIKEOUTS:
        column = BATTING_STRIKEOUTS;
        break;
    case GAMESTAT_HIT_BY_PITCH:
        column = BATTING_HIT_BY_PITCH;
        break;
    case GAMESTAT_SACRIFICE_FLIES:
        column = BATTING_SACRIFICE_FLIES;
        break;
    case GAMESTAT_SACRIFICE_BUNTS:
        column = BATTING_SACRIFICE_BUNTS;
        break;
    }
    return team->GetBattingSplitStat(column, (unsigned char)row, ALL_STAT_SPLITS, STATS_THIS_GAME);
}

// Writes the hits and the times at bat in this game, and below them all he did but his singles.
void cFEPlayerGrp::ShowGame(cPlayer* player, cInGameTeam* team) {
    // One thing a batter can do. A plate appearance that is no time at bat is taken off.
    struct GameStat {
        int mIsNamed;
        int mIsHit;
        int mIsNoAtBat;
        int mTextId;
    };
    GameStat stats[NUM_GAMESTATS] = {
        {0, 1, 0, 0},    // GAMESTAT_SINGLES
        {1, 1, 0, 8202}, // GAMESTAT_DOUBLES
        {1, 1, 0, 8203}, // GAMESTAT_TRIPLES
        {1, 1, 0, 6507}, // GAMESTAT_HOME_RUNS
        {1, 0, 0, 6558}, // GAMESTAT_RUNS_BATTED_IN
        {1, 0, 0, 6508}, // GAMESTAT_STEALS
        {1, 0, 1, 8205}, // GAMESTAT_WALKS
        {1, 0, 1, 6560}, // GAMESTAT_SACRIFICE_FLIES
        {1, 0, 1, 6559}, // GAMESTAT_SACRIFICE_BUNTS
        {1, 0, 0, 6583}, // GAMESTAT_STRIKEOUTS
        {1, 0, 1, 6561}  // GAMESTAT_HIT_BY_PITCH
    };
    unsigned short line[100];
    int row = player->mByte70C;
    int hits = 0;
    line[0] = 0;
    int isNext = 0;
    int atBats =
        team->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
    for (int i = 0; i < NUM_GAMESTATS; ++i) {
        const GameStat* stat = &stats[i];
        int count = GetGameStat(team, row, i);
        if (count) {
            if (stat->mIsNamed) {
                AppendCount(line, count, stat->mTextId, isNext);
                isNext = 1;
            }
            if (stat->mIsHit)
                hits += count;
            if (stat->mIsNoAtBat)
                atBats -= count;
        }
    }
    char number[16];
    cFEGroup* group = Get("STATS1", true)->AsGroup();
    group->SetVisible(true);
    sprintf(number, "%d", hits);
    group->Get("NUMBER", true)->AsText()->SetText(number);
    sprintf(number, "%d", atBats);
    group->Get("NUMBER1", true)->AsText()->SetText(number);
    group->Get("DESCRIPTION", true)->AsText()->SetText(line);
    FindAnim("SHOWSTATS1")->Start();
}

// Writes the batter's contact and power against pitchers of this one's hand, and his speed.
void cFEPlayerGrp::ShowRatings(cPlayer* player, cInGameTeam* opponent, cInGameTeam* team) {
    int row = player->mByte70C;
    bool isLeftHanded = opponent->GetPitchingHand() == HAND_LEFT;
    int split = isLeftHanded ? SPLIT_LEFT : SPLIT_RIGHT;
    int contact = team->GetHandRating(LRATTRIB_CONTACT, (unsigned char)row, split);
    int power = team->GetHandRating(LRATTRIB_POWER, (unsigned char)row, split);
    int speed = team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_SPEED, (unsigned char)row);
    cFEGroup* stats = Get("STATS3", true)->AsGroup();
    stats->SetVisible(true);
    stats->Get("LABEL1", true)->AsText()->SetTextId(split == SPLIT_LEFT ? 9283 : 9282);
    ShowNumber(contact, stats, "STAT1");
    stats->Get("LABEL2", true)->AsText()->SetTextId(split == SPLIT_LEFT ? 9285 : 9284);
    ShowNumber(power, stats, "STAT2");
    stats->Get("LABEL3", true)->AsText()->SetTextId(9303);
    ShowNumber(speed, stats, "STAT3");
    FindAnim("SHOWSTATS3")->Start();
}

// Would move on once the animation is over.
void cFEPlayerGrp::Update() {
    cFEMenuScreen::Update();
    if (mAnim && !mAnim->mPlaying) {
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}
