#include "common/frontend/screens/fecsupgrademenu.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

// Starts with nothing looked up or chosen.
cFECsUpgradeMenu::cFECsUpgradeMenu(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMenu = 0;
    mInfo = 0;
    mCollection = 0;
    mCollection = lbl_8061930C->GetOwnerStadium();
}

// Makes room for nine pictures and finds the menu and the details next to it.
void cFECsUpgradeMenu::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mMenu = Get("MENU", true)->AsGridGroup();
    mInfo = Get("INFO", true)->AsGroup();
}

// Shows the first part. The navigation bar offers the back button and the one that opens a part.
void cFECsUpgradeMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    ShowPart(0);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->Add(0, 16, COMMAND_ACCEPT);
}

// Stops loading pictures.
void cFECsUpgradeMenu::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Shows the given part of the stadium as it is now, and what its next level costs.
void cFECsUpgradeMenu::ShowPart(int part) {
    cStadiumUpgrade* upgrade = mCollection->GetUpgrade(part);
    float balance = lbl_8061930C->GetOwnerFinances()->GetLedger()->GetBalance();
    int current = upgrade->GetLevel();
    ShowStadiumUpgrade(1, mInfo, upgrade, part, current, balance);
    cFEText* next = mInfo->Get("NEXT", true)->AsText();
    int level = upgrade->GetNextLevel();
    if (level >= 0) {
        unsigned short text[52];
        FormatMoney(text, upgrade->GetItem(level)->mPrice, 0, 3);
        next->SetText(text);
    } else {
        next->SetTextId(6731);
    }
}

// Goes back, or on to the levels of the selected part.
void cFECsUpgradeMenu::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ACCEPT: {
        cFEScreenData* data = &cFESettings::Get()->mData;
        data->mStadiumUpgrade = mMenu->GetRow();
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Moves down in the menu and shows the part there.
bool cFECsUpgradeMenu::OnDown(int pad) {
    mMenu->OnDown();
    ShowPart(mMenu->GetRow());
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFECsUpgradeMenu::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Moves up in the menu and shows the part there.
bool cFECsUpgradeMenu::OnUp(int pad) {
    mMenu->OnUp();
    ShowPart(mMenu->GetRow());
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFECsUpgradeMenu::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}
