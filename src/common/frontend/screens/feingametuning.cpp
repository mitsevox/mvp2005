#include "common/frontend/screens/feingametuning.h"

#include "common/ai/general/aimanager.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/databaselocale.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/fepausemenu.h"

// The parts are found when the screen comes up.
cFEIngameTuning::cFEIngameTuning(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mSliders(0), mNavBar(0),
      mIsChanged(0) {}

// Only the controller that paused the game works.
void cFEIngameTuning::OnEnter() {
    mPage = cFESettings::Get()->mData.mUnk660;
    ShowTitle();
    int sceneType = GetSceneAt(0)->mBackend->mSettings->GetSceneType();
    if (sceneType != kSceneTypeBaseball)
        ShowModeName(Get("MODE", true)->AsText());
    mIsChanged = 0;
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    mSliders = GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
    mSliders->SetVisible(true);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAt(1, 4, 14536);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    mNavBar->Add(1, 9951);
    mNavBar->Add(0, 6666);
    if (sceneType == kSceneTypeBaseball) {
        Get("GAMEPAUSED", true)
            ->AsGroup()
            ->Get("TX1", true)
            ->AsText()
            ->SetText(GetSceneAt(0)->mBackend->GetSettings()->GetUserName(
                cFESettings::Get()->mData.mController));
        cFEGroup* center =
            Get("GAMEPAUSED", true)->AsGroup()->Get("BASEBALLCENTER", true)->AsGroup();
        ShowGameSituation(center);
        ShowRunners(center);
    }
    FillSliders();
}

// The sliders say how fast the runners are.
void cFEIngameTuning::OnExit() {
    GetSceneAt(0)->mUnk700->RefreshRunRates();
}

// The start button keeps the changes and goes back to the game.
bool cFEIngameTuning::OnButton4(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        StoreSliders();
        cFEScreenName name;
        name = "START";
        cFEManager::Get()->GoToScreen(name.mText, this);
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return true;
}

// The answer to whether to leave without the changes: 1 is yes.
void cFEIngameTuning::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1) {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}

// The question can always be left.
bool cFEIngameTuning::MayLeave() {
    return false;
}

// Back without the changes, but asks first when there are any.
bool cFEIngameTuning::OnBack(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        if (mIsChanged) {
            mPopup->Set(this, OnLeaveAnswer, MayLeave, 13156, 2, -1, 1, 1001, 1000, 0, 0, 0, false);
            mPopup->Open();
        } else {
            OnLeaveAnswer(1, this);
        }
    }
    return true;
}

// Keeps the changes.
bool cFEIngameTuning::OnAccept(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        StoreSliders();
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    return true;
}

// Stores every slider, which goes from -50 to 50, as a setting from 0 to 100. The minigames for two
// play in two scenes.
void cFEIngameTuning::StoreSliders() {
    for (int i = 0; i < mSliders->GetRowCount(); ++i) {
        int value = (int)mSliders->GetCell(i, 0)
                        ->GetType(FEELEMENT_TEXT_LIST, true)
                        ->AsTextList()
                        ->GetNumber() +
                    50;
        int side = cFEPauseMenu::GetPausedSide();
        int tuning = mTunings[i];
        switch (GetSceneType()) {
        case kSceneTypeHomeRunShowdown:
        case kSceneTypePitcherShowdown:
            GetSceneAt(0)->mBackend->mSettings->SetTuning(tuning, value, side, 0);
            GetSceneAt(1)->mBackend->mSettings->SetTuning(tuning, value, side, 0);
            break;
        case kSceneTypeBaseball:
        case kSceneTypeDuel:
        case kSceneTypePitchingMinigame:
            GetSceneAt(0)->mBackend->mSettings->SetTuning(tuning, value, side, 0);
            break;
        }
    }
}

// Shows the sliders of the page: batting, pitching, fielding, base running or injuries.
void cFEIngameTuning::FillSliders() {
    // A setting, and its name in the language file.
    struct cSlider {
        int mTuning;
        int mTextId;
    };

    cSlider page0[] = {{0, 1445}, {1, 1391}, {2, 1392}, {3, 1409}, {4, 1415},
                       {5, 1393}, {6, 1394}, {7, 1375}, {8, 1374}};
    cSlider page1[] = {{9, 1400},   {10, 1418},  {11, 1401},  {12, 1419}, {13, 20315},
                       {14, 20316}, {15, 23741}, {16, 23742}, {17, 23754}};
    cSlider page2[] = {{18, 1379}, {19, 1380}, {20, 1378}, {21, 1404}, {22, 1405},
                       {23, 1410}, {24, 1406}, {25, 1413}, {26, 1412}, {27, 1414},
                       {28, 1434}, {29, 1435}, {30, 1433}, {31, 1446}};
    cSlider page3[] = {{32, 1403}, {33, 1411}, {34, 1416}, {35, 1417}, {36, 1436},
                       {37, 1437}, {38, 1438}, {39, 1439}, {40, 1429}};
    cSlider page4[] = {{41, 1387}, {42, 1388}, {43, 1389}, {44, 1390}};
    cSlider minigame[] = {{45, 1373}};
    const cSlider* sliders = page1;
    int count = 0;
    switch (GetSceneType()) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
    case kSceneTypeDuel:
        count = 2;
        break;
    case kSceneTypePitchingMinigame:
        sliders = minigame;
        count = 1;
        break;
    case kSceneTypeBaseball:
        switch (mPage) {
        case 0:
            sliders = page0;
            count = 9;
            break;
        case 1:
            count = 9;
            break;
        case 2:
            sliders = page2;
            count = 14;
            break;
        case 3:
            sliders = page3;
            count = 9;
            break;
        case 4:
            sliders = page4;
            count = 4;
            break;
        }
        break;
    }
    mSliders->SetRowCount(count, false);
    mSliders->Init();
    int i;
    for (i = 0; i < mSliders->GetRowCount(); ++i) {
        mSliders->SetCellText(i, 0, lbl_8061977C->GetText(sliders[i].mTextId),
                              FEELEMENT_TEXT_BUTTON);
        int side = cFEPauseMenu::GetPausedSide();
        int value =
            GetSceneAt(0)->mBackend->mSettings->GetTuning(sliders[i].mTuning, side, 0);
        cFETextList* list =
            mSliders->GetCell(i, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
        list->SetRange("%.0f", -50.0f, 50.0f, 1.0f);
        list->SetNumber(value - 50);
    }
    for (i = 0; i < count; ++i)
        mTunings[i] = sliders[i].mTuning;
}

// Names the page.
void cFEIngameTuning::ShowTitle() {
    if (GetSceneType() == kSceneTypeBaseball) {
        int titles[] = {3202, 3203, 3204, 3205, 1450, 3202};
        unsigned short text[100];
        const DatabaseLocaleResources* locale = lbl_8061977C;
        USTR_substitute2(text, locale->GetText(1451), locale->GetText(1399),
                         locale->GetText(titles[mPage]));
        Get("TITLE", true)->AsText()->SetText(text);
    }
}

// The sliders follow the screen.
void cFEIngameTuning::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mSliders->SetHighlighted(enabled);
}

// A slider was moved.
void cFEIngameTuning::OnSpin(cFESpinGroup* spin, bool next) {
    mIsChanged = 1;
}

// Moves the selection.
bool cFEIngameTuning::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnUp();
    return true;
}

// The selection stops.
bool cFEIngameTuning::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIngameTuning::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnDown();
    return true;
}

// The selection stops.
bool cFEIngameTuning::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEIngameTuning::OnLeft(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnLeft();
    return true;
}

// The selection stops.
bool cFEIngameTuning::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnLeftReleased();
    return true;
}

// Moves the selection.
bool cFEIngameTuning::OnRight(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnRight();
    return true;
}

// The selection stops.
bool cFEIngameTuning::OnRightReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mSliders->OnRightReleased();
    return true;
}
