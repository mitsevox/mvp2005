#include "common/frontend/screens/febattinglineup.h"

#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/ingame/overlaymanager.h"

// The two lists are found when the screen comes up.
cFEBattingLineup::cFEBattingLineup(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mHomeLineup(0),
      mAwayLineup(0) {}

// Fills both lists and shows the one that was asked for.
void cFEBattingLineup::OnEnter() {
    cFEMenuScreen::OnEnter();
    mHomeLineup = Get("HOME", true)->AsGroup();
    mHomeLineup->SetVisible(false);
    FillLineup(TEAM_HOME, mHomeLineup);
    mAwayLineup = Get("AWAY", true)->AsGroup();
    FillLineup(TEAM_AWAY, mAwayLineup);
    mAwayLineup->SetVisible(false);
    if (cOverlayManager::sManager->GetOverlay() == OVERLAY_AWAY_BATTING_LINEUP) {
        ShowLineup(TEAM_AWAY);
        HideLineup(TEAM_HOME);
    } else {
        ShowLineup(TEAM_HOME);
        HideLineup(TEAM_AWAY);
    }
}

// Takes the list of a club away.
void cFEBattingLineup::HideLineup(int side) {
    if (side == TEAM_AWAY)
        mAwayLineup->SetVisible(false);
    else if (side == TEAM_HOME)
        mHomeLineup->SetVisible(false);
}

// Brings up the list of a club.
void cFEBattingLineup::ShowLineup(int side) {
    cFEGroup* lineup = 0;
    if (side == TEAM_AWAY)
        lineup = mAwayLineup;
    else if (side == TEAM_HOME)
        lineup = mHomeLineup;
    lineup->SetVisible(true);
}

// Writes the batters in their order: position, the hand each bats with, name, average and home runs.
void cFEBattingLineup::FillLineup(int side, cFEGroup* group) {
    cTPScene* scene = GetSceneAt(0);
    cInGameTeam* team = scene->GetRoster()->GetTeam(side);
    cFEGridGroup* grid = group->Get("BATTERS", true)->AsGridGroup();
    cFEGroup* header = group->Get("TEAM", true)->AsGroup();
    header->Get("TL1", true)->AsTextList()->SelectTeam(team->GetTeamID(), false);
    header->Get("TEAMS", true)->AsShapeList()->SelectTeam(team->GetTeamID(), false);
    int count = team->mLineup.mOrder.GetCount();
    for (int i = 0; i < count; ++i) {
        unsigned char index = team->GetOrder(i);
        int row = i + 1;
        cPlayer* player = scene->GetRosterPlayer(side, index);
        ShowPosition(player, team, grid->GetCell(row, 0)->AsGroup(), "POSITION");
        int hand = team->GetBattingHand(index);
        grid->SetCellValue(row, 1, hand, FEELEMENT_TEXT_LIST);
        ShowPlayerName(player, grid->GetCell(row, 2)->AsGroup(), "NAME", true);
        ShowBattingAverage(player, scene, grid->GetCell(row, 3)->AsGroup(), "AVG", true);
        ShowHomeRuns(player, grid->GetCell(row, 4)->AsGroup(), "HR");
    }
}

// Leaves, or goes on to the game.
void cFEBattingLineup::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ADVANCE:
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
}
