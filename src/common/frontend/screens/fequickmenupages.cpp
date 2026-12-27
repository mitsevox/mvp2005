#include "common/frontend/screens/fequickmenupages.h"

#include "common/ai/bench/benchai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/basedirections.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/database/gamesettings.h"
#include "common/frontend/febutton.h"
#include "common/frontend/fechoices.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/ferect.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/screens/fequickcommands.h"
#include "common/frontend/screens/fequickmenu.h"
#include "common/input/controllers.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameloop.h"

#include <math.h>
#include <stdio.h>

// Goes to a screen, which belongs to the controller of the side, and stops the game. "BACK", which
// the choices pass to return to the game, stops it like any other name. Without a name it goes back
// and lets the game run, but every caller here gives one.
void GoToMenu(const char* name, int side) {
    if (!name) {
        name = "BACK";
    } else {
        int controller = GetSceneAt(0)->mBackend->GetSettings()->GetController(side);
        cFESettings::Get()->mData.mController = controller;
        ReadPadBackendWord();
        gFirstGameLoop->mPaused = 1;
        DisableControllerRumble();
    }
    cFEScreenName screen;
    screen = name;
    cFEManager::Get()->GoToScreen(screen.mText, 0);
}

// Nothing is on the page yet.
cQuickMenuPage::cQuickMenuPage() : mMenu(0), mGroup(0), mGrid(0) {}

// The menu does this once, when its layout is read.
void cQuickMenuPage::Init(cFEQuickMenu* menu, cFEGroup* group) {
    mMenu = menu;
    mGroup = group;
}

// Selects the row above.
void cQuickMenuPage::OnUp() {
    if (mGrid)
        mGrid->SelectPreviousRow();
}

// Selects the row below.
void cQuickMenuPage::OnDown() {
    if (mGrid)
        mGrid->SelectNextRow();
}

// There is nothing to pick: the menu closes.
void cQuickMenuPage::OnAccept(cTPScene* scene, int side) {
    mMenu->OnNavBar(cFEQuickMenu::COMMAND_BACK, mMenu->GetPad());
}

// Shows a pitcher in the bullpen: how warm he is, or how much is left in him once he is warm.
static void ShowBullpenPitcher(cPlayer* pitcher, cFEGroup* group) {
    int width = group->Get("BARSIZE", true)->mWidth;
    cFEElement* readiness = group->Get("READINESS", true);
    cFEElement* meter = group->Get("READYMETER", true);
    if (pitcher) {
        ShowPlayerName(pitcher, group, "NAME", true);
        ShowThrowingHand(pitcher, group, "HAND");
        cFEElement* bar = group->Get("BAR", true);
        float warmth = pitcher->GetWarmth();
        if (warmth < 1.0f) {
            bar->AsRect()->SetFillColor(cFloatColor(9, 162, 0, 255));
            SetMeterBarValue(bar, width, warmth);
            readiness->AsText()->SetTextId(17000);
        } else {
            bar->AsRect()->SetFillColor(cFloatColor(162, 9, 0, 255));
            SetMeterBarValue(bar, width, pitcher->GetEffectiveStamina());
            readiness->AsText()->SetTextId(22275);
        }
        readiness->SetVisible(true);
        meter->SetVisible(true);
    } else {
        group->Get("NAME", true)->AsText()->SetTextId(9789);
        group->Get("HAND", true)->AsText()->SetText("");
        SetMeterBarValue(group->Get("BAR", true), width, 0.0f);
        readiness->SetVisible(false);
        meter->SetVisible(false);
    }
}

// Writes whose manager is in the picture beside the page.
static void ShowManager(int side, cFEGroup* group) {
    if (side == TEAM_HOME)
        group->Get("MANAGERNAME", true)->AsText()->SetTextId(20364);
    else
        group->Get("MANAGERNAME", true)->AsText()->SetTextId(20365);
    group->Get("MANAGERNUMBER", true)->AsText()->SetText("");
}

// The rows do not follow the pointer.
cQuickCommandPage::cQuickCommandPage() : mFollowsPointer(0) {}

// Takes the rows.
void cQuickCommandPage::SetGrid(cFEGridGroup* grid) {
    mGrid = grid;
    grid->mFollowsPointer = mFollowsPointer;
}

// Takes all the choices away.
void cQuickCommandPage::Clear() {
    mCount = 0;
    mGrid->SetRowCount(0, false);
}

// A club that is left to the computer can only go back.
void cQuickCommandPage::AddCommand(int command) {
    int side = mMenu->GetSide();
    cQuickCommand* choice = mMenu->GetCommand(command);
    cTPScene* scene = GetSceneAt(0);
    if (choice->IsShown(scene, side)) {
        mGrid->SetRowCount(mCount + 1, false);
        choice->SetLabel(mGrid->GetCell(mCount, 0)->Get("TB1", true)->AsTextButton(), scene, side);
        bool enabled = choice->IsEnabled(scene, side);
        if (command != QUICKCOMMAND_BACK && scene->IsManagedByCPU(side))
            enabled = false;
        mGrid->SetCellEnabled(mCount, 0, enabled);
        mCommands[mCount++] = command;
    }
}

// The bar shows the player whom the selected choice is about.
void cQuickCommandPage::GetShownPlayer(int* side, int* player) {
    int row = mGrid->GetRow();
    *side = mMenu->GetSide();
    *player = mMenu->GetCommand(mCommands[row])->GetPlayer(*side);
}

// Picks the choice under the pointer.
bool cQuickCommandPage::OnPointer(cFEElement* element) {
    if (element == mGrid) {
        OnAccept(GetSceneAt(0), mMenu->GetSide());
        return true;
    }
    return false;
}

// Does what the selected choice says.
void cQuickCommandPage::OnAccept(cTPScene* scene, int side) {
    mMenu->GetCommand(mCommands[mGrid->GetRow()])->Run(scene, side);
}

// The club of the player who opened the menu, until a page says otherwise.
int cQuickLineupPage::GetSide() {
    return mMenu->GetSide();
}

// The picture beside the page: the batter who is next for the club at bat, or else the manager in the
// dugout.
void cQuickLineupPage::SetShown(bool shown) {
    mGroup->SetVisible(shown);
    if (GetSide() == GetSceneAt(0)->GetRoster()->GetBattingSide()) {
        cBenchAI* bench = GetSceneAt(0)->mUnk700->mBenchAI;
        if (shown == true)
            bench->AssignOnDeckBatter(mNextBatter);
        else
            bench->ReleaseOnDeckBatter();
        GetSceneAt(0)->SetPinchHitMenuOpen(shown);
    } else {
        GetSceneAt(0)->SetBenchMenuOpen(shown);
    }
}

// Lists the batters by their turn, with "at bat" and "on deck" instead of the number for those two,
// and the side of the plate that each bats from.
void cQuickLineupPage::OnEnter() {
    cFEGridGroup* grid = mGroup->Get("MENU", true)->AsGridGroup();
    SetGrid(grid);
    cTPScene* scene = GetSceneAt(0);
    int side = GetSide();
    cInGameTeam* team = scene->GetRoster()->GetTeam(side);
    bool isAtBat = scene->GetRoster()->GetBattingSide() == side;
    scene->mBenchMenuSide = side;
    unsigned char current = team->mLineup.mOrder.GetPosition();
    unsigned char next = team->GetUpcomingBatter(1);
    cFEText* label = mGroup->Get("PIPLABEL", true)->AsText();
    if (isAtBat) {
        label->SetTextId(22009);
        mNextBatter = scene->GetPlayerByID(side, team->GetBatter(team->GetUpcomingBatter(1)));
    } else if (side == TEAM_HOME) {
        label->SetTextId(20364);
    } else {
        label->SetTextId(20365);
    }
    unsigned char count = team->mLineup.mOrder.GetCount();
    for (unsigned char i = 0; i < count; ++i) {
        cPlayer* player = scene->FindPlayer(team->GetBatter(i));
        cFEGroup* cell = grid->GetCell(i, 0);
        cFEText* position = cell->Get("POSITION", true)->AsText();
        cFEText* hand = cell->Get("HANDEDNESS", true)->AsText();
        if (isAtBat && current == i) {
            position->SetTextId(22127);
        } else if (isAtBat && next == i) {
            position->SetTextId(22128);
        } else {
            char number[8];
            sprintf(number, "%d", i + 1);
            position->SetText(number);
        }
        ShowPlayerName(player, cell, "NAME", true);
        switch (player->Get(PLAYERATTRIB_BATS)) {
        case HAND_LEFT:
            hand->SetTextId(11059);
            break;
        case HAND_RIGHT:
            hand->SetTextId(11060);
            break;
        case HAND_BOTH:
            hand->SetTextId(11061);
            break;
        }
    }
    ShowColors();
    grid->SetRow(current);
}

// The bar shows the batter of the selected row.
void cQuickLineupPage::GetShownPlayer(int* side, int* player) {
    *side = GetSide();
    cInGameTeam* team = GetSceneAt(0)->GetRoster()->GetTeam(*side);
    if (!mGrid)
        *player = 0;
    else
        *player = team->GetBatter(mGrid->GetRow());
}

// Gives a text the same color whether its row is selected or not.
static void SetRowColor(cFETextButton* text, cFloatColor color) {
    text->SetHighlightedColor(color);
    text->SetSelectedColor(color);
    text->SetNormalColor(color);
}

// Colors the rows. For the club at bat the batter and the one on deck stand out, for the other club
// the first three who come up in its next inning. The red of the batter is EA's 284, more than the
// 255 of full red.
void cQuickLineupPage::ShowColors() {
    cTPScene* scene = GetSceneAt(0);
    int side = GetSide();
    cInGameTeam* team = scene->GetRoster()->GetTeam(side);
    bool isAtBat = scene->GetRoster()->GetBattingSide() == side;
    cFEGridGroup* grid = mGroup->Get("MENU", true)->AsGridGroup();
    unsigned char current = team->mLineup.mOrder.GetPosition();
    unsigned char next = team->GetUpcomingBatter(1);
    unsigned char third = team->GetUpcomingBatter(2);
    cFloatColor atBatColor(284, 185, 80, 255);
    cFloatColor nextColor(188, 162, 115, 255);
    cFloatColor otherColor(190, 190, 190, 255);
    unsigned char count = team->mLineup.mOrder.GetCount();
    for (unsigned char i = 0; i < count; ++i) {
        cFEGroup* cell = grid->GetCell(i, 0);
        cFETextButton* position = cell->Get("POSITION", true)->AsTextButton();
        cFETextButton* name = cell->Get("NAME", true)->AsTextButton();
        cFETextButton* hand = cell->Get("HANDEDNESS", true)->AsTextButton();
        cFloatColor color = otherColor;
        if (isAtBat) {
            if (current == i)
                color = atBatColor;
            else if (next == i)
                color = nextColor;
        } else if (current == i || next == i || third == i) {
            color = nextColor;
        }
        SetRowColor(position, color);
        SetRowColor(name, color);
        SetRowColor(hand, color);
    }
}

// The picture beside the page shows the bullpen.
void cQuickBullpenPage::SetShown(bool shown) {
    mGroup->SetVisible(shown);
    GetSceneAt(0)->SetBullpenMenuOpen(shown);
}

// Shows the two pitchers who warm up, and what can be done about them.
void cQuickBullpenPage::OnEnter() {
    cTPScene* scene = GetSceneAt(0);
    int side = mMenu->GetSide();
    scene->mManagerMenuSide = side;
    cPlayer* first = 0;
    cPlayer* second = 0;
    scene->mUnk700->GetBullpenPitchers(side, &first, &second);
    ShowBullpenPitcher(first, mGroup->Get("PITCHER1", true)->AsGroup());
    ShowBullpenPitcher(second, mGroup->Get("PITCHER2", true)->AsGroup());
    cFEGridGroup* grid = mGroup->Get("MENU", true)->AsGridGroup();
    SetGrid(grid);
    Clear();
    AddCommand(QUICKCOMMAND_BACK);
    AddCommand(QUICKCOMMAND_BRING_IN_PITCHER_1);
    AddCommand(QUICKCOMMAND_BRING_IN_PITCHER_2);
    AddCommand(QUICKCOMMAND_STOP_PITCHER_1);
    AddCommand(QUICKCOMMAND_STOP_PITCHER_2);
    AddCommand(QUICKCOMMAND_WARM_PITCHERS);
    AddCommand(QUICKCOMMAND_PITCHER_SUB);
    AddCommand(QUICKCOMMAND_VISIT_MOUND);
    grid->SetRow(0);
}

// The picture beside the page shows the bullpen.
void cQuickOtherBullpenPage::SetShown(bool shown) {
    mGroup->SetVisible(shown);
    GetSceneAt(0)->SetBullpenMenuOpen(shown);
}

// Shows the two pitchers of the other club who warm up.
void cQuickOtherBullpenPage::OnEnter() {
    cTPScene* scene = GetSceneAt(0);
    int side = !mMenu->GetSide();
    scene->mManagerMenuSide = side;
    cPlayer* first = 0;
    cPlayer* second = 0;
    scene->mUnk700->GetBullpenPitchers(side, &first, &second);
    ShowBullpenPitcher(first, mGroup->Get("PITCHER1", true)->AsGroup());
    ShowBullpenPitcher(second, mGroup->Get("PITCHER2", true)->AsGroup());
}

// The picture beside the page shows the manager.
void cQuickDugoutPage::SetShown(bool shown) {
    mGroup->SetVisible(shown);
    GetSceneAt(0)->SetBenchMenuOpen(shown);
}

// Lists the changes that can be made now.
void cQuickDugoutPage::OnEnter() {
    int side = mMenu->GetSide();
    GetSceneAt(0)->mBenchMenuSide = side;
    cFEGridGroup* grid = mGroup->Get("MENU", true)->AsGridGroup();
    SetGrid(grid);
    ShowManager(side, mGroup->Get("MANAGER", true)->AsGroup());
    Clear();
    AddCommand(QUICKCOMMAND_BACK);
    AddCommand(QUICKCOMMAND_PINCH_HIT);
    AddCommand(QUICKCOMMAND_PINCH_RUN);
    AddCommand(QUICKCOMMAND_CHANGE_DEFENSE);
    AddCommand(QUICKCOMMAND_DEFENSIVE_SUB);
    AddCommand(QUICKCOMMAND_DOUBLE_SWITCH);
    AddCommand(QUICKCOMMAND_WARM_PITCHERS);
    AddCommand(QUICKCOMMAND_VISIT_MOUND);
    AddCommand(QUICKCOMMAND_ARGUE);
    grid->SetRow(0);
}

// The picture beside the page shows the manager.
void cQuickOtherDugoutPage::SetShown(bool shown) {
    mGroup->SetVisible(shown);
    GetSceneAt(0)->SetBenchMenuOpen(shown);
}

// The other club's manager is only there to look at.
void cQuickOtherDugoutPage::OnEnter() {
    cTPScene* scene = GetSceneAt(0);
    int side = !mMenu->GetSide();
    scene->mBenchMenuSide = side;
    ShowManager(side, mGroup->Get("MANAGER", true)->AsGroup());
}

// The buttons of the fielders, and the fielders in the same order.
static const char* sFielderButtons[] = {
    "BASE1", "BASE2", "BASE3", "SHORTSTOP", "RIGHTOUTFIELD", "CENTREOUTFIELD", "LEFTOUTFIELD"};
const int cQuickDiamond::sFielderPositions[] = {
    POSITION_FIRST_BASE,  POSITION_SECOND_BASE,  POSITION_THIRD_BASE, POSITION_SHORTSTOP,
    POSITION_RIGHT_FIELD, POSITION_CENTER_FIELD, POSITION_LEFT_FIELD};

// Home plate is at the bottom in the middle. First and third base are 36 units apart on the
// screen, and the picture is 400 feet high.
void cQuickDiamond::Init(cFEGroup* group) {
    mGroup = group;
    cFEShape* diamond = group->Get("DIAMOND", true)->AsShape();
    mX = diamond->mX;
    mY = diamond->mY;
    mWidth = diamond->mWidth;
    mHeight = diamond->mHeight;
    mButtonWidth = mGroup->Get(sFielderButtons[0], true)->AsButton()->mWidth;
    mButtonHeight = mGroup->Get(sFielderButtons[0], true)->AsButton()->mHeight;
    mScaleX = 36.0f / Length(Subtract(kBasePositions[0], kBasePositions[2]));
    mScaleY = mHeight / 4800.0f;
    for (int i = 0; i < NUM_BUTTONS; ++i)
        mGroup->Get(sFielderButtons[i], true)->AsButton()->SetSelected(true);
}

// Moves the outfielders.
void cQuickDiamond::SetOutfieldAlignment(int alignment) {
    mOutfieldAlignment = alignment;
    PlaceFielders();
}

// Moves the outfielders forward or back.
void cQuickDiamond::SetOutfieldDepth(int depth) {
    mOutfieldDepth = depth;
    PlaceFielders();
}

// Moves the infielders.
void cQuickDiamond::SetInfieldAlignment(int alignment) {
    mInfieldAlignment = alignment;
    PlaceFielders();
}

// Moves the infielders at the corners.
void cQuickDiamond::SetInfieldOverride(int override) {
    mInfieldOverride = override;
    PlaceFielders();
}

// Starts from what the club plays now.
void cQuickDiamond::LoadAlignments(int side) {
    cDefStrategyMgr* strategy = GetSceneAt(0)->mUnk700->mDefStrategy;
    mOutfieldAlignment = strategy->GetOutfieldAlignment(side);
    mOutfieldDepth = strategy->GetOutfieldDepth(side);
    mInfieldAlignment = strategy->GetInfieldAlignment(side);
    mInfieldOverride = strategy->GetInfieldOverride(side);
}

// Works out where each fielder would stand for the choices and his job (mode 2), turns the field by
// 45 degrees so that second base is straight above home plate, and centers the button on that spot.
void cQuickDiamond::PlaceFielders() {
    cTPScene* scene = GetSceneAt(0);
    cFielderAIPrivate* fielders = scene->mUnk700->mFielderAI->GetPrivate();
    cDefStrategyMgr* strategy = scene->mUnk700->mDefStrategy;
    int infield = strategy->ResolveInfieldAlignment(mInfieldAlignment);
    int override = strategy->ResolveInfieldOverride(mInfieldOverride);
    int outfield = strategy->ResolveOutfieldAlignment(mOutfieldAlignment);
    int depth = strategy->ResolveOutfieldDepth(outfield, mOutfieldDepth);
    for (int i = 0; i < NUM_BUTTONS; ++i) {
        COORD3 spot =
            fielders->GetSpot(sFielderPositions[i], infield, override, outfield, depth, 2).Coords;
        float x = mX + mWidth * 0.5f +
                  mScaleX * (spot.z * cosf(M_PI / 4.0f) - spot.x * sinf(M_PI / 4.0f));
        float y =
            mY + mHeight - mScaleY * (spot.z * sinf(M_PI / 4.0f) + spot.x * cosf(M_PI / 4.0f));
        mGroup->Get(sFielderButtons[i], true)->AsButton()->SetX(x - mButtonWidth * 0.5f);
        mGroup->Get(sFielderButtons[i], true)->AsButton()->SetY(y - mButtonHeight * 0.5f);
    }
}

// The club plays from now on what was chosen.
void cQuickDiamond::SaveAlignments(int side) {
    cDefStrategyMgr* strategy = GetSceneAt(0)->mUnk700->mDefStrategy;
    strategy->SetOutfieldAlignment(side, mOutfieldAlignment);
    strategy->SetOutfieldDepth(side, mOutfieldDepth);
    strategy->SetInfieldAlignment(side, mInfieldAlignment);
    strategy->SetInfieldOverride(side, mInfieldOverride);
}

// Shows or hides the picture with the buttons.
void cQuickDiamond::SetVisible(bool visible) {
    mGroup->SetVisible(visible);
}

// The picture of the field comes with the page.
void cQuickAlignmentPage::SetShown(bool shown) {
    mGroup->SetVisible(shown);
    mMenu->GetDiamond()->SetVisible(shown);
}

// Finds the rows, and looks at the batter: some alignments differ for the two sides of the plate.
void cQuickAlignmentPage::Init(cFEQuickMenu* menu, cFEGroup* group) {
    cQuickMenuPage::Init(menu, group);
    SetGrid(mGroup->Get("CELL", true)->AsGridGroup());
    mStrategy = GetSceneAt(0)->mUnk700->mDefStrategy;
    mIsBatterRightHanded = !IsBatterLeftHanded();
}

// The rows of the outfield page, for a left-handed batter and for a right-handed one.
const int cQuickOutfieldPage::sOutfieldAlignments[][2] = {{kOutfieldAutomatic, kOutfieldAutomatic},
                                             {kOutfieldStandard + 1, kOutfieldStandard},
                                             {kOutfieldSlapHitter + 1, kOutfieldSlapHitter},
                                             {kOutfieldPullHitter + 1, kOutfieldPullHitter},
                                             {kOutfieldSpray + 1, kOutfieldSpray},
                                             {kOutfieldBunt, kOutfieldBunt},
                                             {kOutfieldIn, kOutfieldIn},
                                             {kOutfieldExtremeShift + 1, kOutfieldExtremeShift}};

// Moves the outfielders on the picture.
void cQuickOutfieldPage::Apply() {
    int row = mGrid->GetRow();
    mMenu->GetDiamond()->SetOutfieldAlignment(sOutfieldAlignments[row][mIsBatterRightHanded]);
}

// Starts at the row of what the club plays now.
void cQuickOutfieldPage::Init(cFEQuickMenu* menu, cFEGroup* group) {
    cQuickAlignmentPage::Init(menu, group);
    int alignment = mStrategy->GetOutfieldAlignment(mMenu->GetSide());
    for (int i = 0; i < FE_NUM_ELEMENTS(sOutfieldAlignments); ++i) {
        if (alignment == sOutfieldAlignments[i][mIsBatterRightHanded]) {
            mGrid->SetRow(i);
            Apply();
            return;
        }
    }
}

// The rows of the outfield depth page.
const int cQuickOutfieldDepthPage::sOutfieldDepths[] = {kDepthAutomatic, kDepthNormal, kDepthPlayDeep,
                                      kDepthPlayShallow};

// Moves the outfielders forward or back on the picture.
void cQuickOutfieldDepthPage::Apply() {
    int row = mGrid->GetRow();
    mMenu->GetDiamond()->SetOutfieldDepth(sOutfieldDepths[row]);
}

// With the outfield drawn in, only the automatic and the normal depth can be picked.
void cQuickOutfieldDepthPage::OnEnter() {
    bool isIn = mMenu->GetDiamond()->GetOutfieldAlignment() == kOutfieldIn;
    for (int i = 0; i < FE_NUM_ELEMENTS(sOutfieldDepths); ++i) {
        bool enabled = true;
        if (isIn && sOutfieldDepths[i] != kDepthNormal && sOutfieldDepths[i] != kDepthAutomatic)
            enabled = false;
        mGrid->SetRowEnabled(i, enabled);
    }
}

// Starts at the row of what the club plays now.
void cQuickOutfieldDepthPage::Init(cFEQuickMenu* menu, cFEGroup* group) {
    cQuickAlignmentPage::Init(menu, group);
    int depth = mStrategy->GetOutfieldDepth(mMenu->GetSide());
    for (int i = 0; i < FE_NUM_ELEMENTS(sOutfieldDepths); ++i) {
        if (depth == sOutfieldDepths[i]) {
            mGrid->SetRow(i);
            Apply();
            return;
        }
    }
}

// The rows of the infield page, for a left-handed batter and for a right-handed one.
const int cQuickInfieldPage::sInfieldAlignments[][2] = {{kInfieldAutomatic, kInfieldAutomatic},
                                            {kInfieldStandard + 1, kInfieldStandard},
                                            {kInfieldSlapHitter + 1, kInfieldSlapHitter},
                                            {kInfieldPullHitter + 1, kInfieldPullHitter},
                                            {kInfieldSpray, kInfieldSpray},
                                            {kInfieldIn, kInfieldIn},
                                            {kInfieldDoublePlay + 1, kInfieldDoublePlay},
                                            {kInfieldBunt + 1, kInfieldBunt},
                                            {kInfieldBuntSecondTaken, kInfieldBuntSecondTaken},
                                            {kInfieldExtremeShift + 1, kInfieldExtremeShift}};

// Moves the infielders on the picture.
void cQuickInfieldPage::Apply() {
    int row = mGrid->GetRow();
    mMenu->GetDiamond()->SetInfieldAlignment(sInfieldAlignments[row][mIsBatterRightHanded]);
}

// Starts at the row of what the club plays now.
void cQuickInfieldPage::Init(cFEQuickMenu* menu, cFEGroup* group) {
    cQuickAlignmentPage::Init(menu, group);
    int alignment = mStrategy->GetInfieldAlignment(mMenu->GetSide());
    for (int i = 0; i < FE_NUM_ELEMENTS(sInfieldAlignments); ++i) {
        if (alignment == sInfieldAlignments[i][mIsBatterRightHanded]) {
            mGrid->SetRow(i);
            Apply();
            return;
        }
    }
}

// The rows of the page for the corners, for a left-handed batter and for a right-handed one.
const int cQuickInfieldOverridePage::sInfieldOverrides[][2] = {{kOverrideAutomatic, kOverrideAutomatic},
                                           {kOverrideNone, kOverrideNone},
                                           {kOverrideBaseHitBunt, kOverrideBaseHitBunt},
                                           {kOverrideGuardLines + 1, kOverrideGuardLines}};

// Moves the infielders at the corners on the picture.
void cQuickInfieldOverridePage::Apply() {
    int row = mGrid->GetRow();
    mMenu->GetDiamond()->SetInfieldOverride(sInfieldOverrides[row][mIsBatterRightHanded]);
}

// Starts at the row of what the club plays now.
void cQuickInfieldOverridePage::Init(cFEQuickMenu* menu, cFEGroup* group) {
    cQuickAlignmentPage::Init(menu, group);
    int override = mStrategy->GetInfieldOverride(mMenu->GetSide());
    for (int i = 0; i < FE_NUM_ELEMENTS(sInfieldOverrides); ++i) {
        if (override == sInfieldOverrides[i][mIsBatterRightHanded]) {
            mGrid->SetRow(i);
            Apply();
            return;
        }
    }
}
