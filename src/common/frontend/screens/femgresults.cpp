#include "common/frontend/screens/femgresults.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fetext.h"

#include <stdio.h>
#include <string.h>

// The result is found when the screen comes up.
cFEMGResults::cFEMGResults(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mUnk134(0), mEntry(0),
      mList(0) {}

// Nothing of its own to give back.
cFEMGResults::~cFEMGResults() {}

// Shows the last game in the club's list: the player, the points, and how much his skills went up
// or down. For the batting game those are his power and contact against pitchers of one hand.
void cFEMGResults::OnEnter() {
    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* database = lbl_8061930C;
    cFEPlayerInfoBar* infoBar = (cFEPlayerInfoBar*)cFEManager::Get()->FindScreen("PLAYERINFOBAR");
    cSeason::Get()->RecordUserGame();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept(0);

    char text[128];
    mList = database->GetLabelRowWord(0);
    mEntry = database->CountPayloadEntries(mList) - 1;
    infoBar->ShowPlayers(0, database->GetPayloadEntryFirstWord(mList, mEntry), false,
                         STATS_THIS_YEAR, 0, 0, false, false, true, false);
    sprintf(text, "%d", database->GetPayloadEntryThirdWord(mList, mEntry));
    Get("SCOREVALUE", true)->AsText()->SetText(text);
    int miniGame = database->GetPayloadEntrySecondWord(mList, mEntry);
    int reward = database->GetPayloadEntryFourthWord(mList, mEntry);
    if (reward > 0)
        sprintf(text, "+%d", reward);
    else if (reward < 0)
        sprintf(text, "%d", reward);
    else
        strcpy(text, "0");
    cFEGridGroup* grid = Get("DATAGRID", true)->AsGridGroup();
    switch (miniGame) {
    case MINIGAME_BATTING:
        infoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9311);
        if (database->GetPayloadEntryFifthWord(mList, mEntry) == HAND_RIGHT) {
            grid->SetCellValue(0, 0, 9284, FEELEMENT_TEXT);
            grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
            grid->SetCellValue(1, 0, 9282, FEELEMENT_TEXT);
            grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
        } else {
            grid->SetCellValue(0, 0, 9285, FEELEMENT_TEXT);
            grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
            grid->SetCellValue(1, 0, 9283, FEELEMENT_TEXT);
            grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
        }
        break;
    case MINIGAME_PITCHING:
        infoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9310);
        grid->SetCellValue(0, 0, 23402, FEELEMENT_TEXT);
        grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
        grid->SetRowVisible(1, false);
        break;
    }
}

// There is only one way to go.
void cFEMGResults::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
}
