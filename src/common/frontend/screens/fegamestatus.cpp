#include "common/frontend/screens/fegamestatus.h"

#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"

// The parts are found when the screen comes up.
cFEGameStatus::cFEGameStatus(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Writes the clubs, the score and the inning. After the last out of the game the state has already
// gone on to the top of the next inning.
void cFEGameStatus::OnEnter() {
    cFEMenuScreen::OnEnter();
    cBackend* backend = GetSceneAt(0)->mBackend;
    cInGameState* game = backend->mGame.GetState();
    cFEGridGroup* grid = Get("GAMESTATS", true)->AsGridGroup();
    grid->GetCell(1, 0)
        ->Get("TEAM1", true)
        ->AsTextList()
        ->SelectTeam(game->GetTeam(TEAM_AWAY)->GetTeamID(), false);
    grid->GetCell(2, 0)
        ->Get("TEAM2", true)
        ->AsTextList()
        ->SelectTeam(game->GetTeam(TEAM_HOME)->GetTeamID(), false);
    ShowLineScore(grid);
    int inning;
    if (backend->mGameOver && backend->mGame.GetState()->mState.mBattingSide)
        inning = backend->mGame.GetState()->GetInning();
    else
        inning = backend->mGame.GetState()->GetInning() + 1;
    cFEGroup* group = Get("INNING", true)->AsGroup();
    ShowNumber(inning, group, "INNING");
    int label = 608;
    if (inning == 1)
        label = 14947;
    group->Get("INNING1", true)->AsText()->SetTextId(label);
}
