#include "common/frontend/screens/feigminisettings.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/camera/presentationcamera.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/screens/fesettingslists.h"
#include "gc/exception/gameloop.h"
#include "common/audio/audio.h"
#include "common/audio/volumes.h"
#include "common/input/controllers.h"

// The four pages, as the layout names them.
static const char* sPageNames[] = {"GAMEPLAY", "VISUAL", "CONTROLLER", "AUDIO"};

// The parts are found when the screen comes up.
cFEIGMiniSettings::cFEIGMiniSettings(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), cFECardAccess(false) {
    mGrid = 0;
    mNavBar = 0;
    mFirstRow = 0;
    mFirstDifficulty = 0;
    mSecondRow = 0;
    mSecondDifficulty = 0;
    mIsChanged = 0;
    mPopup = 0;
    mOtherSettings = 0;
    mSettings = 0;
}

// The start button keeps the settings and goes back to the minigame. When a showdown is made harder
// or easier the score no longer counts, and the player is asked first.
bool cFEIGMiniSettings::OnButton4(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        if (mPage == PAGE_GAMEPLAY && mSceneType == kSceneTypeHomeRunShowdown) {
            cBackend* game = gGameStore->mGames[0];
            int first = GetChoices(mGrid, mFirstRow)->GetIndex();
            int second = GetChoices(mGrid, mSecondRow)->GetIndex();
            if ((mFirstDifficulty != first || mSecondDifficulty != second) &&
                !game->mConditions->mShortGame) {
                AskAboutScore(1);
                return true;
            }
        }
        Store();
        cFEScreenName name;
        name = "START";
        cFEManager::Get()->GoToScreen(name.mText, this);
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return true;
}

// Back without the changes, but asks first when there are any.
bool cFEIGMiniSettings::OnBack(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        if (!mIsChanged) {
            cFEScreenName name;
            name = "BACK";
            SetQuiet(0);
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            popup->SetPad(cFEPopup::PAD_OWNER);
            popup->Set(this, OnLeaveAnswer, 0, 13156, 2, -1, 1, 1001, 1000, 0, 0, 0, false);
            popup->Open();
            return true;
        }
    }
    return true;
}

// The answer to whether to leave without the changes: 1 is yes.
void cFEIGMiniSettings::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1) {
        ((cFEIGMiniSettings*)owner)->Restore();
        cFEScreenName name;
        name = "BACK";
        owner->SetQuiet(1);
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}

// Puts back what the player has already seen or heard of the changes.
void cFEIGMiniSettings::Restore() {
    RestoreCamera();
    if (mPage == PAGE_AUDIO)
        RestoreVolumes();
}

// Keeps the settings of the page.
bool cFEIGMiniSettings::OnAccept(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        cFEScreenName name;
        name = "ADVANCE";
        switch (mPage) {
        case PAGE_GAMEPLAY:
            if (mSceneType == kSceneTypeHomeRunShowdown) {
                int first = GetChoices(mGrid, mFirstRow)->GetIndex();
                int second = GetChoices(mGrid, mSecondRow)->GetIndex();
                cBackend* game = gGameStore->mGames[0];
                if ((mFirstDifficulty != first || mSecondDifficulty != second) &&
                    !game->mConditions->mShortGame) {
                    AskAboutScore(0);
                    break;
                }
            }
            StoreGameplay();
            Save();
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        case PAGE_VISUAL:
            StoreVisual();
            Save();
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        case PAGE_CONTROLLER:
            StoreRumble();
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        case PAGE_AUDIO:
            StoreVolumes();
            Save();
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        }
    }
    return true;
}

// Finds the page that the stamp names. A controller can only change its own rumble, and the
// batting minigame has no crowd.
void cFEIGMiniSettings::OnEnter() {
    ShowModeName(Get("MODE", true)->AsText());
    mSceneType = (eSceneType)gFirstGameLoop->GetScene(0)->mBackend->mSettings->GetSceneType();
    mSettings = GetSceneAt(0)->mBackend->mSettings;
    switch (mSceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        mOtherSettings = GetSceneAt(1)->mBackend->mSettings;
        break;
    case kSceneTypeDuel:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        mOtherSettings = 0;
        break;
    }
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAt(1, 4, 14536);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    int stamp = cFESettings::Get()->GetStamp();
    mPage = PAGE_NONE;
    if (stamp == FE_STAMP_INGAMESETTINGS_GAMEPLAY)
        ShowPage(PAGE_GAMEPLAY);
    if (stamp == FE_STAMP_INGAMESETTINGS_VISUAL)
        ShowPage(PAGE_VISUAL);
    if (stamp == FE_STAMP_INGAMESETTINGS_CONTROLLER)
        ShowPage(PAGE_CONTROLLER);
    if (stamp == FE_STAMP_INGAMESETTINGS_AUDIO)
        ShowPage(PAGE_AUDIO);
    if (mPage == PAGE_GAMEPLAY) {
        mFirstRow = 0;
        mSecondRow = 1;
        mFirstDifficulty = GetChoices(mGrid, mFirstRow)->GetIndex();
        mSecondDifficulty = GetChoices(mGrid, mSecondRow)->GetIndex();
    } else if (mPage == PAGE_CONTROLLER) {
        int rows[] = {0, 1, 2, 3};
        for (int i = 0; i < 4; ++i) {
            if (i != cFESettings::Get()->mData.mController)
                GetPage(PAGE_CONTROLLER)->SetCellEnabled(rows[i], 0, false);
            else
                GetPage(PAGE_CONTROLLER)->SetRow(i);
        }
        GetPage(PAGE_CONTROLLER)->SetSkipsDisabled(false);
    } else if (mPage == PAGE_AUDIO && mSceneType == kSceneTypeBattingMinigame) {
        GetLine(mGrid, 3)->SetEnabled(false);
    }
}

// Puts the camera back where the settings have it.
void cFEIGMiniSettings::OnExit() {
    cFEMenuScreen::OnExit();
    RestoreCamera();
}

// Moves the selection.
bool cFEIGMiniSettings::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnUp();
    return true;
}

// The selection stops.
bool cFEIGMiniSettings::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIGMiniSettings::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnDown();
    return true;
}

// The selection stops.
bool cFEIGMiniSettings::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEIGMiniSettings::OnRight(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnRight();
    return true;
}

// The selection stops.
bool cFEIGMiniSettings::OnRightReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnRightReleased();
    return true;
}

// Moves the selection.
bool cFEIGMiniSettings::OnLeft(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnLeft();
    return true;
}

// The selection stops.
bool cFEIGMiniSettings::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnLeftReleased();
    return true;
}

// Lets the player hear or see a change at once. When only one of the two players of a showdown has a
// controller, the other one plays at the same difficulty.
void cFEIGMiniSettings::OnSpin(cFESpinGroup* spin, bool next) {
    mIsChanged = 1;
    switch (mPage) {
    case PAGE_AUDIO:
        StoreVolumes();
        break;
    case PAGE_VISUAL:
        switch (mSceneType) {
        case kSceneTypeHomeRunShowdown:
        case kSceneTypeDuel:
        case kSceneTypePitchingMinigame: {
            int view = GetChoices(mGrid, 0)->GetIndex();
            GetSceneAt(0)->GetLayerCamera(1)->SetBattingView(view, 1);
            if (mOtherSettings)
                GetSceneAt(1)->GetLayerCamera(1)->SetBattingView(view, 1);
            break;
        }
        }
        break;
    case PAGE_GAMEPLAY:
        switch (mSceneType) {
        case kSceneTypeHomeRunShowdown:
        case kSceneTypePitcherShowdown:
            if (HasPlayer(0) && !HasPlayer(1)) {
                cFETextList* first = GetChoices(mGrid, 0);
                cFETextList* second = GetChoices(mGrid, 1);
                second->SetIndex(first->GetIndex());
            } else if (HasPlayer(1) && !HasPlayer(0)) {
                cFETextList* first = GetChoices(mGrid, 0);
                cFETextList* second = GetChoices(mGrid, 1);
                first->SetIndex(second->GetIndex());
            }
            break;
        }
        break;
    }
}

// The lines of a page. The first two pages are different for every minigame.
cFEGridGroup* cFEIGMiniSettings::GetPage(int page) {
    cFEGridGroup* grid = 0;
    switch (page) {
    case PAGE_GAMEPLAY: {
        cFEGroup* group = 0;
        switch (mSceneType) {
        case kSceneTypeHomeRunShowdown:
        case kSceneTypeDuel:
            group = Get("HRDBPD", true)->AsGroup();
            break;
        case kSceneTypePitcherShowdown:
            group = Get("PRS", true)->AsGroup();
            break;
        }
        group->SetVisible(true);
        grid = group->Get(sPageNames[page], true)->AsGridGroup();
        break;
    }
    case PAGE_VISUAL: {
        cFEGroup* group = 0;
        switch (mSceneType) {
        case kSceneTypeHomeRunShowdown:
            group = Get("HRD", true)->AsGroup();
            break;
        case kSceneTypePitcherShowdown:
            group = Get("PRS", true)->AsGroup();
            break;
        case kSceneTypeDuel:
            group = Get("BPD", true)->AsGroup();
            break;
        case kSceneTypePitchingMinigame:
            group = Get("PMG", true)->AsGroup();
            break;
        case kSceneTypeBattingMinigame:
            group = Get("BMG", true)->AsGroup();
            break;
        }
        group->SetVisible(true);
        grid = group->Get(sPageNames[page], true)->AsGridGroup();
        break;
    }
    case PAGE_CONTROLLER:
    case PAGE_AUDIO:
        grid = Get(sPageNames[page], true)->AsGridGroup();
        break;
    }
    return grid;
}

// Shows a page with its title and what is set.
void cFEIGMiniSettings::ShowPage(int page) {
    mPage = page;
    mNavBar->Add(0, 6666);
    int titles[] = {13200, 14455, 15294, 13190};
    Get("MINI", true)->AsGroup()->Get("TITLE", true)->AsText()->SetTextId(titles[mPage]);
    if (mGrid)
        mGrid->SetVisible(false);
    mGrid = GetPage(page);
    mNavBar->Add(1, 9951);
    switch (page) {
    case PAGE_GAMEPLAY:
        ShowGameplay();
        break;
    case PAGE_VISUAL:
        ShowVisual();
        break;
    case PAGE_CONTROLLER:
        ShowRumble();
        break;
    case PAGE_AUDIO:
        ShowVolumes();
        break;
    }
    mGrid->SetVisible(true);
}

// Stores how hard the showdown is for either player.
void cFEIGMiniSettings::StoreGameplay() {
    int first = GetChoices(mGrid, 0)->GetIndex();
    int second = GetChoices(mGrid, 1)->GetIndex();
    SetShowdownDifficulty(mSceneType, 0, first);
    SetShowdownDifficulty(mSceneType, 1, second);
}

// Stores the camera, and for the minigames of one player what is drawn to help them.
void cFEIGMiniSettings::StoreVisual() {
    switch (mSceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        break;
    case kSceneTypePitchingMinigame: {
        int view =
            GetLine(mGrid, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
        int value =
            GetLine(mGrid, 1)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
        mSettings->mBattingView = view;
        mSettings->mPitchCursorSetting = value;
        break;
    }
    case kSceneTypeBattingMinigame:
        mSettings->mShowPitchTrail =
            GetLine(mGrid, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
        break;
    case kSceneTypeDuel: {
        int view = GetChoices(mGrid, 0)->GetIndex();
        mSettings->mBattingView = view;
        if (mOtherSettings)
            mOtherSettings->mBattingView = view;
        break;
    }
    }
}

// Stores which controllers shake.
void cFEIGMiniSettings::StoreRumble() {
    int rumble = GetChoices(mGrid, 0)->GetIndex();
    mSettings->SetRumble(0, rumble);
    if (mOtherSettings)
        mOtherSettings->SetRumble(0, rumble);
    rumble = GetChoices(mGrid, 1)->GetIndex();
    mSettings->SetRumble(1, rumble);
    if (mOtherSettings)
        mOtherSettings->SetRumble(1, rumble);
    rumble = GetChoices(mGrid, 2)->GetIndex();
    mSettings->SetRumble(2, rumble);
    if (mOtherSettings)
        mOtherSettings->SetRumble(2, rumble);
    rumble = GetChoices(mGrid, 3)->GetIndex();
    mSettings->SetRumble(3, rumble);
    if (mOtherSettings)
        mOtherSettings->SetRumble(3, rumble);
}

// Stores how loud everything is: the lists go from 0 to 5.
void cFEIGMiniSettings::StoreVolumes() {
    FrontendAudio* audio = FrontendAudio::Get();
    float music = GetLine(mGrid, 0)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_MUSIC, music / 5.0f, true);
    float sounds = GetLine(mGrid, 1)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_SOUNDS, sounds / 5.0f, true);
    float frontend = GetLine(mGrid, 2)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_FRONTEND, frontend / 5.0f, true);
    float crowd = GetLine(mGrid, 3)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_CROWD, crowd / 5.0f, true);
}

// Whether one of the two players of the showdown has a controller.
bool cFEIGMiniSettings::HasPlayer(int player) {
    switch (player) {
    case 0:
    case 1:
        if (GetShowdownController(mSceneType, player) != -1)
            return true;
        break;
    }
    return false;
}

// Shows how hard the showdown is for either player. Each can only change their own.
void cFEIGMiniSettings::ShowGameplay() {
    int first = GetShowdownDifficulty(mSceneType, 0);
    int second = GetShowdownDifficulty(mSceneType, 1);
    GetChoices(mGrid, 0)->SetIndex(first);
    GetChoices(mGrid, 1)->SetIndex(second);
    bool isFirst = GetShowdownController(mSceneType, 0) == cFESettings::Get()->mData.mController;
    bool isSecond = GetShowdownController(mSceneType, 1) == cFESettings::Get()->mData.mController;
    mGrid->SetCellEnabled(0, 0, isFirst);
    mGrid->SetCellEnabled(1, 0, isSecond);
}

// Shows the camera, and for the minigames of one player what is drawn to help them.
void cFEIGMiniSettings::ShowVisual() {
    switch (mSceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        break;
    case kSceneTypePitchingMinigame: {
        int view = mSettings->GetBattingView();
        int value = mSettings->GetPitchCursorSetting();
        GetLine(mGrid, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetIndex(view);
        GetLine(mGrid, 1)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetIndex(value);
        break;
    }
    case kSceneTypeBattingMinigame: {
        int value = mSettings->GetPitchTrailSetting();
        GetLine(mGrid, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetIndex(value);
        break;
    }
    case kSceneTypeDuel: {
        int view = mSettings->GetBattingView();
        GetChoices(mGrid, 0)->SetIndex(view);
        break;
    }
    }
    mGrid->SetRow(0);
}

// Shows which controllers shake. One that is gone, or cannot shake, is off.
void cFEIGMiniSettings::ShowRumble() {
    cFETextList* list = GetChoices(mGrid, 0);
    if (!CheckControllerAvailable(0, 0) || !ControllerHasRumble(0))
        list->SetIndex(0);
    else {
        int rumble = mSettings->GetRumble(0);
        list->SetIndex(rumble);
    }
    list = GetChoices(mGrid, 1);
    if (!CheckControllerAvailable(1, 0) || !ControllerHasRumble(1))
        list->SetIndex(0);
    else {
        int rumble = mSettings->GetRumble(1);
        list->SetIndex(rumble);
    }
    int rumble;
    if (!CheckControllerAvailable(2, 0) || !ControllerHasRumble(2))
        rumble = 0;
    else
        rumble = mSettings->GetRumble(2);
    GetChoices(mGrid, 2)->SetIndex(rumble);
    if (!CheckControllerAvailable(3, 0) || !ControllerHasRumble(3))
        rumble = 0;
    else
        rumble = mSettings->GetRumble(3);
    GetChoices(mGrid, 3)->SetIndex(rumble);
}

// Shows how loud everything is, and remembers it in case the player changes their mind.
void cFEIGMiniSettings::ShowVolumes() {
    cBackend* backend = GetSceneAt(0)->mBackend;
    int music = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_MUSIC) * 5.0f);
    GetLine(mGrid, 0)->Get("TL1", true)->AsTextList()->SetIndex((int)(music + 0.5f));
    mMusicVolume = music;
    int sounds = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_SOUNDS) * 5.0f);
    GetLine(mGrid, 1)->Get("TL1", true)->AsTextList()->SetIndex((int)(sounds + 0.5f));
    mSoundVolume = sounds;
    int frontend = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_FRONTEND) * 5.0f);
    GetLine(mGrid, 2)->Get("TL1", true)->AsTextList()->SetIndex((int)(frontend + 0.5f));
    mFrontendVolume = frontend;
    int crowd = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_CROWD) * 5.0f);
    GetLine(mGrid, 3)->Get("TL1", true)->AsTextList()->SetIndex((int)(crowd + 0.5f));
    mCrowdVolume = crowd;
}

// Plays everything as loud as before.
void cFEIGMiniSettings::RestoreVolumes() {
    FrontendAudio* audio = FrontendAudio::Get();
    float music = mMusicVolume;
    audio->SetGroupVolume(VOLUME_GROUP_MUSIC, music / 5.0f, true);
    float sounds = mSoundVolume;
    audio->SetGroupVolume(VOLUME_GROUP_SOUNDS, sounds / 5.0f, true);
    float frontend = mFrontendVolume;
    audio->SetGroupVolume(VOLUME_GROUP_FRONTEND, frontend / 5.0f, true);
    float crowd = mCrowdVolume;
    audio->SetGroupVolume(VOLUME_GROUP_CROWD, crowd / 5.0f, true);
}

// Puts the camera of every scene back where its settings have it.
void cFEIGMiniSettings::RestoreCamera() {
    cTPScene* scene = GetSceneAt(0);
    int view = scene->mBackend->mSettings->GetBattingView();
    scene->GetLayerCamera(1)->SetBattingView(view, 0);
    if (mOtherSettings) {
        cTPScene* other = GetSceneAt(1);
        int otherView = other->mBackend->mSettings->GetBattingView();
        other->GetLayerCamera(1)->SetBattingView(otherView, 0);
    }
}

// The lines follow the screen.
void cFEIGMiniSettings::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mGrid->SetHighlighted(enabled);
}

// The pointer does nothing here.
bool cFEIGMiniSettings::OnClick(cFEElement* element) {
    return false;
}

// The settings are not saved from here.
void cFEIGMiniSettings::Save() {}

// Stores the settings of the page.
void cFEIGMiniSettings::Store() {
    switch (mPage) {
    case PAGE_GAMEPLAY:
        StoreGameplay();
        Save();
        break;
    case PAGE_VISUAL:
        StoreVisual();
        Save();
        break;
    case PAGE_CONTROLLER:
        StoreRumble();
        break;
    case PAGE_AUDIO:
        StoreVolumes();
        Save();
        break;
    }
}

// Closes the question.
void cFEIGMiniSettings::ClosePopup() {
    mPopup->SetEnabled(false);
    mPopup->SetVisible(false);
    mPopup = 0;
    SetEnabled(true);
    mNavBar->SetEnabled(true);
}

// Asks whether the score of the showdown may stop to count.
void cFEIGMiniSettings::AskAboutScore(int toGame) {
    if (mPopup)
        ClosePopup();
    if (!mPopup) {
        mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        mPopup->SetPad(cFEPopup::PAD_OWNER);
    }
    SetEnabled(false);
    mNavBar->SetEnabled(false);
    if (toGame)
        mPopup->Set(this, OnScoreAnswerToGame, 0, 23771, 2, -1, 1, 9951, 9950, 0, 0, 0, false);
    else
        mPopup->Set(this, OnScoreAnswer, 0, 23771, 2, -1, 1, 9951, 9950, 0, 0, 0, false);
    mPopup->Open();
}

// The answer when the player was going back to the minigame: 1 is yes.
void cFEIGMiniSettings::OnScoreAnswerToGame(int choice, cFEMenuScreen* owner) {
    cFEIGMiniSettings* screen = (cFEIGMiniSettings*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        gGameStore->mGames[0]->mConditions->mShortGame = true;
        screen->StoreAndResume(owner);
        break;
    }
    screen->ClosePopup();
}

// The answer when the player was going on in the menu: 1 is yes.
void cFEIGMiniSettings::OnScoreAnswer(int choice, cFEMenuScreen* owner) {
    cFEIGMiniSettings* screen = (cFEIGMiniSettings*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        gGameStore->mGames[0]->mConditions->mShortGame = true;
        screen->StoreAndLeave();
        break;
    }
    screen->ClosePopup();
}

// Keeps the settings and goes back to the minigame.
void cFEIGMiniSettings::StoreAndResume(cFEMenuScreen* owner) {
    Store();
    Save();
    cFEScreenName name;
    name = "START";
    cFEManager::Get()->GoToScreen(name.mText, this);
    cReturnFromPauseMenuEvent event;
    RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
}

// Keeps the settings and leaves the page.
void cFEIGMiniSettings::StoreAndLeave() {
    cFEScreenName name;
    name = "ADVANCE";
    Store();
    Save();
    cFEManager::Get()->GoToScreen(name.mText, this);
}
