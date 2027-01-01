#include "common/frontend/screens/fequickmenu.h"

#include "common/audio/audio.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/screens/feingameoverlay.h"
#include "common/frontend/screens/fequickcommands.h"
#include "gc/exception/gameloop.h"

#include "realcore/realmem.h"

// The choices, in the order of eQuickCommand.
static cQuickBackCommand sBack;
static cQuickBullpenCommand sBringInPitcher1(cQuickBullpenCommand::BRING_IN, 0);
static cQuickBullpenCommand sBringInPitcher2(cQuickBullpenCommand::BRING_IN, 1);
static cQuickBullpenCommand sStopPitcher1(cQuickBullpenCommand::STOP_WARMING_UP, 0);
static cQuickBullpenCommand sStopPitcher2(cQuickBullpenCommand::STOP_WARMING_UP, 1);
static cQuickWarmPitchersCommand sWarmPitchers;
static cQuickPitcherSubCommand sPitcherSub;
static cQuickVisitMoundCommand sVisitMound;
static cQuickPinchHitCommand sPinchHit;
static cQuickPinchRunCommand sPinchRun;
static cQuickChangeDefenseCommand sChangeDefense;
static cQuickDefensiveSubCommand sDefensiveSub;
static cQuickDoubleSwitchCommand sDoubleSwitch;
static cQuickArgueCommand sArgue;

// See fequickmenu.h.
int gUnusedQuickMenuWord = -1;

// The pages are found when the layout is read.
cFEQuickMenu::cFEQuickMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mSpin(0),
      mSide(TEAM_HOME) {
    MEM_fill(mPages, 0, sizeof(mPages));
    mPage = PAGE_OWN_LINEUP;
    mCommands[QUICKCOMMAND_BACK] = &sBack;
    mCommands[QUICKCOMMAND_BRING_IN_PITCHER_1] = &sBringInPitcher1;
    mCommands[QUICKCOMMAND_BRING_IN_PITCHER_2] = &sBringInPitcher2;
    mCommands[QUICKCOMMAND_STOP_PITCHER_1] = &sStopPitcher1;
    mCommands[QUICKCOMMAND_STOP_PITCHER_2] = &sStopPitcher2;
    mCommands[QUICKCOMMAND_WARM_PITCHERS] = &sWarmPitchers;
    mCommands[QUICKCOMMAND_PITCHER_SUB] = &sPitcherSub;
    mCommands[QUICKCOMMAND_VISIT_MOUND] = &sVisitMound;
    mCommands[QUICKCOMMAND_PINCH_HIT] = &sPinchHit;
    mCommands[QUICKCOMMAND_PINCH_RUN] = &sPinchRun;
    mCommands[QUICKCOMMAND_CHANGE_DEFENSE] = &sChangeDefense;
    mCommands[QUICKCOMMAND_DEFENSIVE_SUB] = &sDefensiveSub;
    mCommands[QUICKCOMMAND_DOUBLE_SWITCH] = &sDoubleSwitch;
    mCommands[QUICKCOMMAND_ARGUE] = &sArgue;
}

// Whoever opened the menu.
int cFEQuickMenu::GetPad() {
    return cFESettings::Get()->mData.mController;
}

// The menu is no longer up.
cFEQuickMenu::~cFEQuickMenu() {
    gIsQuickMenuUp = false;
}

// Whether the player's club bats now.
bool cFEQuickMenu::IsAtBat() {
    int side = mSide;
    return side == GetSceneAt(0)->GetRoster()->GetBattingSide();
}

// Gives each page its group. A page without one is taken out, though OnEnter goes through all ten
// and allows for none that is missing.
void cFEQuickMenu::Init() {
    cFEMenuScreen::Init();
    mSpin = Get("NEXT", true)->AsSpinGroup();
    mInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPages[PAGE_OWN_LINEUP] = &mOwnLineup;
    mPages[PAGE_OTHER_LINEUP] = &mOtherLineup;
    mPages[PAGE_OWN_BULLPEN] = &mOwnBullpen;
    mPages[PAGE_OTHER_BULLPEN] = &mOtherBullpen;
    mPages[PAGE_OWN_DUGOUT] = &mOwnDugout;
    mPages[PAGE_OTHER_DUGOUT] = &mOtherDugout;
    mPages[PAGE_OUTFIELD] = &mOutfield;
    mPages[PAGE_OUTFIELD_DEPTH] = &mOutfieldDepth;
    mPages[PAGE_INFIELD] = &mInfield;
    mPages[PAGE_INFIELD_OVERRIDE] = &mInfieldOverride;
    const char* groups[NUM_PAGES] = {
        "LINEUP1", "LINEUP1",       "BULLPEN1",       "BULLPEN2",     "DUGOUT1",
        "DUGOUT2", "OUTFIELDALIGN", "OUTFIELDOVRIDE", "INFIELDALIGN", "INFIELDOVRIDE"};
    if (Find("ALIGNDIAMOND", true))
        mDiamond.Init(Get("ALIGNDIAMOND", true)->AsGroup());
    for (int i = 0; i < NUM_PAGES; ++i) {
        if (Find(groups[i], true))
            mPages[i]->Init(this, Get(groups[i], true)->AsGroup());
        else
            mPages[i] = 0;
    }
}

// Adds the title of a page to the list that turns the pages.
void cFEQuickMenu::AddPage(cFETextList* list, int page) {
    int titles[NUM_PAGES] = {22007, 22008, 9781, 9782, 9783, 9784, 11050, 14309, 13650, 14308};
    list->Add(titles[page], page);
}

// Finds out which club the player has, and starts at the lineup of the club at bat. The pages for
// the fielders are only there for the club in the field.
void cFEQuickMenu::OnEnter() {
    cTPScene* scene = GetSceneAt(0);
    mSide = TEAM_HOME;
    if (scene->mBackend->GetSettings()->GetController(mSide) != GetPad())
        mSide = TEAM_AWAY;
    gIsQuickMenuUp = true;
    FrontendAudio::Get()->Play(0x9D);
    for (int i = 0; i < NUM_PAGES; ++i)
        mPages[i]->SetShown(false);
    cFETextList* list = mSpin->Get("TL1", true)->AsTextList();
    list->Clear();
    if (IsAtBat()) {
        AddPage(list, PAGE_OWN_LINEUP);
        AddPage(list, PAGE_OTHER_LINEUP);
        AddPage(list, PAGE_OWN_BULLPEN);
        AddPage(list, PAGE_OTHER_BULLPEN);
        AddPage(list, PAGE_OWN_DUGOUT);
        AddPage(list, PAGE_OTHER_DUGOUT);
    } else {
        AddPage(list, PAGE_OTHER_LINEUP);
        AddPage(list, PAGE_OWN_LINEUP);
        AddPage(list, PAGE_OWN_BULLPEN);
        AddPage(list, PAGE_OTHER_BULLPEN);
        AddPage(list, PAGE_OWN_DUGOUT);
        AddPage(list, PAGE_OTHER_DUGOUT);
        AddPage(list, PAGE_OUTFIELD);
        AddPage(list, PAGE_OUTFIELD_DEPTH);
        AddPage(list, PAGE_INFIELD);
        AddPage(list, PAGE_INFIELD_OVERRIDE);
    }
    mDiamond.LoadAlignments(mSide);
    mPage = NUM_PAGES;
    mSpin->SetIndex(0);
    ShowPage();
    ShowSelectedPlayer();
}

// Turns to the page that the list shows.
void cFEQuickMenu::ShowPage() {
    if (mPage != NUM_PAGES)
        mPages[mPage]->SetShown(false);
    mPage = mSpin->Get("TL1", true)->AsTextList()->GetValue();
    mPages[mPage]->OnEnter();
    mPages[mPage]->SetShown(true);
    ShowSelectedPlayer();
}

// While the game goes on, a button of its own picks the selected choice. It is not the one that
// opens the menu.
void cFEQuickMenu::Update() {
    if (!gFirstGameLoop->IsPaused()) {
        int pad = GetPad();
        if (IsControllerControlActive(pad, 0x78))
            OnNavBar(COMMAND_ACCEPT, pad);
    }
}

// Shows the player of the selected row in the bar, on the side of the picture where the menu is
// not in the way.
void cFEQuickMenu::ShowSelectedPlayer() {
    int side;
    int player;
    mPages[mPage]->GetShownPlayer(&side, &player);
    if (!player) {
        mInfoBar->SetVisible(false);
        mInfoBar->SetController(cFEPlayerInfoBar::PAD_ANY);
    } else {
        mInfoBar->SetVisible(true);
        mInfoBar->SetController(cFEPlayerInfoBar::PAD_OWNER);
        cBackend* backend = GetSceneAt(0)->mBackend;
        if (gBattingHudLeftHanded)
            mInfoBar->ShowGamePlayers(backend, NO_TEAM_SIDE, 0, side, player, false,
                                      STATS_THIS_YEAR, 0, 0, true, false, false, false, true);
        else
            mInfoBar->ShowGamePlayers(backend, side, player, NO_TEAM_SIDE, 0, false,
                                      STATS_THIS_YEAR, 0, 0, true, false, false, false, true);
    }
}

// The page decides what is above. Only the controller that opened the menu works it.
bool cFEQuickMenu::OnUp(int pad) {
    if (GetPad() != pad)
        return false;
    mPages[mPage]->OnUp();
    return true;
}

// The page decides what is below.
bool cFEQuickMenu::OnDown(int pad) {
    if (GetPad() != pad)
        return false;
    mPages[mPage]->OnDown();
    return true;
}

// Turns to the page before.
bool cFEQuickMenu::OnLeft(int pad) {
    if (GetPad() != pad)
        return false;
    mSpin->OnPrevious(true);
    return true;
}

// The pages stop turning.
bool cFEQuickMenu::OnLeftReleased(int pad) {
    if (GetPad() != pad)
        return false;
    mSpin->OnPreviousReleased();
    return true;
}

// Turns to the page after.
bool cFEQuickMenu::OnRight(int pad) {
    if (GetPad() != pad)
        return false;
    mSpin->OnNext(true);
    return true;
}

// The pages stop turning.
bool cFEQuickMenu::OnRightReleased(int pad) {
    if (GetPad() != pad)
        return false;
    mSpin->OnNextReleased();
    return true;
}

// These buttons turn the pages of the bar with the player.
bool cFEQuickMenu::OnNext(int pad) {
    if (GetPad() == pad && mInfoBar && mInfoBar->IsVisible()) {
        mInfoBar->OnNext(pad);
        return true;
    }
    return false;
}

// The bar stops turning.
bool cFEQuickMenu::OnNextReleased(int pad) {
    if (GetPad() == pad && mInfoBar && mInfoBar->IsVisible()) {
        mInfoBar->OnNextReleased(pad);
        return true;
    }
    return false;
}

// Turns the bar the other way.
bool cFEQuickMenu::OnPrevious(int pad) {
    if (GetPad() == pad && mInfoBar && mInfoBar->IsVisible()) {
        mInfoBar->OnPrevious(pad);
        return true;
    }
    return false;
}

// The bar stops turning.
bool cFEQuickMenu::OnPreviousReleased(int pad) {
    if (GetPad() == pad && mInfoBar && mInfoBar->IsVisible()) {
        mInfoBar->OnPreviousReleased(pad);
        return true;
    }
    return false;
}

// Picks the selected choice, or leaves the menu.
void cFEQuickMenu::OnNavBar(int command, int pad) {
    if (GetPad() == pad) {
        cTPScene* scene = GetSceneAt(0);
        switch (command) {
        case COMMAND_ACCEPT:
            mPages[mPage]->OnAccept(scene, mSide);
            break;
        case COMMAND_BACK:
            GoToMenu("BACK", mSide);
            break;
        }
    }
}

// The page decides what is under the pointer.
bool cFEQuickMenu::OnPointer(cFEElement* element, int cell, int row, int column) {
    return mPages[mPage]->OnPointer(element);
}

// The list has moved to another page.
void cFEQuickMenu::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mSpin)
        ShowPage();
}

// Another row is selected: tells the page, and shows the player who goes with it.
void cFEQuickMenu::OnGridMove(cFEGridGroup* grid) {
    mPages[mPage]->OnGridMove(grid);
    ShowSelectedPlayer();
}

// The fielders go where the pages have put them, and the picture beside the page goes away.
void cFEQuickMenu::OnExit() {
    mDiamond.SaveAlignments(mSide);
    if (mPage != NUM_PAGES)
        mPages[mPage]->SetShown(false);
    gIsQuickMenuUp = false;
}
