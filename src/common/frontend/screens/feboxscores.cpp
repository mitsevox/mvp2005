#include "common/frontend/screens/feboxscores.h"

#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feboxscore.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"

// Has no state of its own.
cFEBoxScores::cFEBoxScores(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEBoxScores::Init() {
    cFEMenuScreen::Init();
}

// Shows the score by innings and the box score of the game that was played, with the visitors'
// part first, and the logos of both clubs.
void cFEBoxScores::OnEnter() {
    cFEMenuScreen::OnEnter();
    cBackend* game = gGameStore->mGames[0];
    Get("FIRSTCELL", true)->AsGridGroup()->SetSoundEnabled(false);

    cFEBoxScore boxScore;
    boxScore.Init(Get("FIRSTCELL", true)->AsGridGroup(), Get("CELL", true)->AsGridGroup(), game, 1);
    boxScore.SetSideCount(2);
    boxScore.SetSide(0, TEAM_AWAY);
    boxScore.SetSide(1, TEAM_HOME);
    boxScore.Show();
    ShowLineScore(game, 1, Get("BOXSCORE", true)->AsGridGroup(), 0, 0);
    unsigned int away = game->GetTeam(TEAM_AWAY)->GetTeamID();
    unsigned int home = game->GetTeam(TEAM_HOME)->GetTeamID();
    Get("BOXSCOREFRAME", true)->AsGroup()->Get("OPPLOGO", true)->AsShapeList()->SelectTeam(away,
                                                                                         false);
    Get("BOXSCOREFRAME", true)->AsGroup()->Get("OPPLOGO1", true)->AsShapeList()->SelectTeam(home,
                                                                                          false);
    Get("CELL", true)->AsGridGroup()->SetRow(5);
    Get("FIRSTCELL", true)->AsGridGroup()->SetRow(5);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
}

// Has nothing of its own to do each frame.
void cFEBoxScores::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEBoxScores::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEBoxScores::OnExited() {}

// Remembers which part of the box score is in view.
void cFEBoxScores::OnBeginFrame() {
    cFEGridGroup* grid = Get("CELL", true)->AsGridGroup();
    mRow = grid->GetFirstVisibleRow();
    mColumn = grid->GetFirstVisibleColumn();
}

// Scrolls the first column to the row that is in view, after the box score itself has scrolled.
void cFEBoxScores::OnEndFrame() {
    int row = Get("CELL", true)->AsGridGroup()->GetFirstVisibleRow();
    if (row != mRow) {
        cFEGridGroup* grid = Get("FIRSTCELL", true)->AsGridGroup();
        grid->SetFirstVisibleRow(row);
        grid->SetHighlighted(true);
        grid->SetHighlighted(false);
    }
}

// Goes on to the next screen.
bool cFEBoxScores::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves up in both lists.
bool cFEBoxScores::OnUp(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnUp();
    Get("CELL", true)->AsGridGroup()->OnUp();
    return false;
}

// Up was let go: both lists stop scrolling.
bool cFEBoxScores::OnUpReleased(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnUpReleased();
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return false;
}

// Moves down in both lists.
bool cFEBoxScores::OnDown(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnDown();
    Get("CELL", true)->AsGridGroup()->OnDown();
    return false;
}

// Down was let go: both lists stop scrolling.
bool cFEBoxScores::OnDownReleased(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnDownReleased();
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return false;
}

// Always false, as for any screen.
bool cFEBoxScores::OnClick(cFEElement* element) {
    return false;
}
