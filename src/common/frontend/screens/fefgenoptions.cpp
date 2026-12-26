#include "common/frontend/screens/fefgenoptions.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/screens/feftopbar.h"

#include <string.h>

// Whether the budgets were on when the screen was last entered.
static int sUsedBudget = 1;

// Starts with nothing looked up or chosen.
cFEFGenOptions::cFEFGenOptions(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// When the budgets have just been turned on, an organization that has nothing left gets a budget of
// one percent more than its payroll.
void cFEFGenOptions::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (cFESettings::Get()->IsDynasty()) {
        cDatabaseTableManager* tables = lbl_8061930C;
        int usesBudget = tables->GetSavedGameOptions()->mUsesBudget;
        if (!sUsedBudget && usesBudget == 1) {
            int count = tables->CountPayloadRows();
            for (int i = 0; i < count; ++i) {
                unsigned int organization = tables->GetPayloadRowKey(i);
                if (tables->GetMoneyLeft(organization) <= 0.0f) {
                    float payroll = tables->GetPayroll(organization);
                    float budget = payroll * 1.01f;
                    tables->WritePayloadValueByKey(ORG_BUDGET, organization,
                                                   tables->GetMoneySteps(budget));
                }
            }
        }
        sUsedBudget = usesBudget;
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    mCell = Get("CELL", true)->AsGridGroup();
    if (cFESettings::Get()->IsFranchise() && cSeason::Get()->IsSpringTraining()) {
        cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
        cFESettings::Get()->mData.SetUnk600(0);
        topBar->ShowTeam();
        topBar->SetVisible(false);
    }
}

// Every row's button is named after the screen it opens. An owner has a screen of their own for the
// gameplay options.
bool cFEFGenOptions::OnAccept(int pad) {
    const char* button = mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
    cFEScreenName name;
    name = button;
    if (!strcmp(button, "GAMEPLAYOPTIONS") && cFESettings::Get()->IsOwner())
        name = "OM_GAMEPLAYOPTS";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Leaves the screen the way it was entered.
bool cFEFGenOptions::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in the menu.
bool cFEFGenOptions::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFGenOptions::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFGenOptions::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFGenOptions::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick with the pointer works like the accept button.
bool cFEFGenOptions::OnPointer(cFEElement* element, int cell, int row, int column) {
    const char* button = mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
    cFEScreenName name;
    name = button;
    if (!strcmp(button, "GAMEPLAYOPTIONS") && cFESettings::Get()->IsOwner())
        name = "OM_GAMEPLAYOPTS";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}
