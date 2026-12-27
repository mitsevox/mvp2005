#include "common/frontend/screens/fepitcherinfo.h"

#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// The parts are found when the screen comes up.
cFEPitcherInfo::cFEPitcherInfo(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Shows the pitcher in the field, or for the overlay of a bullpen the first pitcher who warms up
// there. All but the starting pitcher are shown as relievers.
void cFEPitcherInfo::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(2);
    cTPScene* scene = GetSceneAt(0);
    int side = scene->GetPitchingSide();
    cPlayer* pitcher = 0;
    switch (side) {
    case TEAM_HOME:
    case TEAM_AWAY:
        pitcher = scene->GetLineupPlayer(side, POSITION_PITCHER);
        break;
    }
    int isReliever = 1;
    int overlay = cOverlayManager::sManager->GetOverlay();
    switch (overlay) {
    case OVERLAY_STARTING_PITCHER:
        isReliever = 0;
        break;
    case OVERLAY_RELIEF_PITCHER:
        break;
    case OVERLAY_HOME_BULLPEN:
        side = TEAM_HOME;
        break;
    case OVERLAY_AWAY_BULLPEN:
        side = TEAM_AWAY;
        break;
    }
    if (overlay == OVERLAY_HOME_BULLPEN || overlay == OVERLAY_AWAY_BULLPEN)
        pitcher = scene->mUnk700->mBullpenAI->GetFirstPitcher(side);
    ShowPitcher(side, pitcher, isReliever);
}

// The face may still be on its way.
void cFEPitcherInfo::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Writes the statistics of a pitcher. A reliever has a title and his saves above them.
void cFEPitcherInfo::ShowPitcher(int side, cPlayer* pitcher, int isReliever) {
    cInGameTeam* team = GetSceneAt(0)->GetRoster()->GetTeam(side);
    unsigned int key = team->GetTeamID();
    GetPath("PITCHER/TEAM/TEAMLOGO")->AsShapeList()->SelectTeam(key, false);
    cFEShape* face = GetPath("PITCHER/PORTRAIT")->AsShape();
    cOnDemandManager::Get()->LoadFace(face, pitcher);
    cFEGroup* group = Get("PITCHER", true)->AsGroup();
    cFEGroup* startStats = group->Get("STARTSTATS", true)->AsGroup();
    cFEGroup* reliefStats = group->Get("RELIEFSTATS", true)->AsGroup();
    startStats->SetVisible(false);
    reliefStats->SetVisible(false);
    cFEGroup* stats;
    if (isReliever) {
        stats = reliefStats;
        DatabaseLocaleResources* locale = gLocale;
        group->GetPath("PITCHERGRP/TITLE")->AsText()->SetText(locale->GetText(142));
        ShowSaves(pitcher, team, stats, "SAVES");
    } else {
        stats = startStats;
    }
    stats->SetVisible(true);
    ShowPlayerName(pitcher, group, "NAME", false);
    ShowThrowingHand(pitcher, group, "POSITION");
    ShowJerseyNumber(pitcher, group, "NUMBER");
    ShowGamesPitched(pitcher, stats, "GAMES");
    char text[40];
    sprintf(text, "%d-%d", GetPitchingTotal(PITCHING_WINS, pitcher),
            GetPitchingTotal(PITCHING_LOSSES, pitcher));
    stats->Get("RECORD", true)->AsText()->SetText(text);
    ShowEarnedRunAverage(pitcher, stats, "ERA");
    ShowInningsPitched(pitcher, stats, "IP");
    ShowHitsAllowed(pitcher, stats, "HITS");
    ShowWalks(pitcher, stats, "WALKS");
    ShowStrikeouts(pitcher, stats, "SO");
}
