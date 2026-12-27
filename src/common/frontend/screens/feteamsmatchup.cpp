#include "common/frontend/screens/feteamsmatchup.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"

#include <stdio.h>

// The parts are found when the screen comes up.
cFETeamsMatchup::cFETeamsMatchup(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Shows both clubs with their wins and losses, which an all-star team does not have. The minor
// league ballparks are not in the list of names.
void cFETeamsMatchup::OnEnter() {
    cFEMenuScreen::OnEnter();
    cTPScene* scene = GetSceneAt(0);
    cFEGroup* all = Get("ALL", true)->AsGroup();
    cInGameState* game = scene->GetRoster();
    unsigned int away = game->GetTeam(TEAM_AWAY)->GetTeamID();
    unsigned int home = game->GetTeam(TEAM_HOME)->GetTeamID();
    bool isAwayAllStar = IsAllStarTeam(away);
    bool isHomeAllStar = IsAllStarTeam(home);
    all->Get("AWAYFULLNAME", true)->AsTextList()->SelectTeam(away, false);
    all->Get("AWAY", true)->AsGroup()->Get("SL1", true)->AsShapeList()->SelectTeam(away, false);
    all->Get("AWAY", true)->AsGroup()->Get("SL1", true)->AsShapeList()->SetFind(false);
    all->GetPath("TEAMNAMES/X0Y0/AWAYGRADIENT")->AsShapeList()->SelectTeam(away, false);
    all->GetPath("TEAMNAMES/X0Y0/AWAYGRADIENT")->AsShapeList()->SetFind(false);
    all->Get("HOMEFULLNAME", true)->AsTextList()->SelectTeam(home, false);
    all->Get("HOME", true)->AsGroup()->Get("SL1", true)->AsShapeList()->SelectTeam(home, false);
    all->Get("HOME", true)->AsGroup()->Get("SL1", true)->AsShapeList()->SetFind(false);
    all->GetPath("TEAMNAMES/X0Y1/HOMEGRADIENT")->AsShapeList()->SelectTeam(home, false);
    all->GetPath("TEAMNAMES/X0Y1/HOMEGRADIENT")->AsShapeList()->SetFind(false);
    all->Get("WINLOSSA", true)->SetVisible(!isAwayAllStar);
    all->Get("WINLOSS", true)->SetVisible(!isHomeAllStar);
    cFEText* awayRecord = all->Get("AWAYRECORD", true)->AsText();
    cFEText* homeRecord = all->Get("HOMERECORD", true)->AsText();
    awayRecord->SetVisible(!isAwayAllStar);
    homeRecord->SetVisible(!isHomeAllStar);
    char text[100];
    if (!isAwayAllStar) {
        cInGameTeam* team = game->GetTeam(TEAM_AWAY);
        sprintf(text, "%d-%d", (int)team->mTeamRecord.ReadFloat(TEAM_RECORD_WINS, 0),
                (int)team->mTeamRecord.ReadFloat(TEAM_RECORD_LOSSES, 0));
        awayRecord->SetText(text);
    }
    if (!isHomeAllStar) {
        cInGameTeam* team = game->GetTeam(TEAM_HOME);
        sprintf(text, "%d-%d", (int)team->mTeamRecord.ReadFloat(TEAM_RECORD_WINS, 0),
                (int)team->mTeamRecord.ReadFloat(TEAM_RECORD_LOSSES, 0));
        homeRecord->SetText(text);
    }
    cFETextList* stadiums = all->Get("STADIUMNAME", true)->AsTextList();
    stadiums->AddStadiums(false, true, false);
    int stadium = scene->mBackend->mConditions->mStadium;
    switch (stadium) {
    case STADIUM_AAA1NITE:
    case STADIUM_AAA2NITE:
    case STADIUM_AAA3NITE:
    case STADIUM_AA01NITE:
    case STADIUM_AA02NITE:
    case STADIUM_AA03NITE:
        stadiums->SetVisible(false);
        break;
    default: {
        int ballpark = GetStadiumBallpark(stadium);
        stadiums->SelectValue(ballpark);
        break;
    }
    }
    all->SetVisible(true);
}

// Leaves, or goes on to the game.
void cFETeamsMatchup::OnNavBar(int command, int pad) {
    cFEScreenName name;
    const char* next = 0;
    switch (command) {
    case COMMAND_BACK:
        next = "BACK";
        break;
    case COMMAND_ADVANCE:
        next = "ADVANCE";
        break;
    }
    if (next) {
        name = next;
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}
