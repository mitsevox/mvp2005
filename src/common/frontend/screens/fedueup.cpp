#include "common/frontend/screens/fedueup.h"

#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

// The parts are found when the screen comes up.
cFEDueUp::cFEDueUp(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// The club in the field bats next.
void cFEDueUp::OnEnter() {
    cFEMenuScreen::OnEnter();
    cInGameState* game = GetSceneAt(0)->GetRoster();
    int side = !game->GetBattingSide();
    ShowBatters(side, game->GetTeam(side));
    ShowScore(cFESettings::FindTeam(game->GetTeam(TEAM_AWAY)->GetTeamID()),
              cFESettings::FindTeam(game->GetTeam(TEAM_HOME)->GetTeamID()));
}

// Writes the name, the number and the average of the next three batters.
void cFEDueUp::ShowBatters(int side, cInGameTeam* team) {
    cTPScene* scene = GetSceneAt(0);
    cFEGroup* group = Get("DUEUP1", true)->AsGroup();
    Get("SL1", true)->AsShapeList()->SelectTeam(team->GetTeamID(), false);
    const char* lines[] = {"LINE1", "LINE2", "LINE3"};
    for (int i = 0; i < 3; ++i) {
        cFEGroup* line = group->Get(lines[i], true)->AsGroup();
        cPlayer* player = scene->GetPlayerByID(side, team->GetBatter(team->GetUpcomingBatter(i)));
        ShowPlayerName(player, line, "NAME1", false);
        ShowJerseyNumber(player, line, "NUMBER1");
        ShowBattingAverage(player, scene, line, "AVERAGE1", true);
    }
}

// Writes the names of the clubs, which are given by their places in the list of teams, and the
// runs, hits and errors.
void cFEDueUp::ShowScore(int awayTeam, int homeTeam) {
    int away = GetTeamName2Id(awayTeam);
    int home = GetTeamName2Id(homeTeam);
    cFEGridGroup* grid = Get("GAMESTATS", true)->AsGridGroup();
    DatabaseLocaleResources* locale = gLocale;
    grid->GetCell(1, 0)->Get("TEXT", true)->AsText()->SetText(locale->GetText(away));
    grid->GetCell(2, 0)->Get("TEXT", true)->AsText()->SetText(locale->GetText(home));
    ShowLineScore(grid);
}
