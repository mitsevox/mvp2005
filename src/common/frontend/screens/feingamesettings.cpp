#include "common/frontend/screens/feingamesettings.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/general/stadium.h"
#include "common/ai/scenes/scene.h"
#include "common/camera/presentationcamera.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fesettingslists.h"
#include "common/audio/audio.h"
#include "common/audio/volumes.h"
#include "common/input/controllers.h"

// The four pages, as the layout names them.
static const char* sSettingsPageNames[] = {"GAMEPLAY", "VISUAL", "CONTROLLER", "AUDIO"};

// The parts are found when the screen comes up.
cFEIngameSettings::cFEIngameSettings(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mNavBar = 0;
    mFieldingRow = 1;
    mFieldingDifficulty = 0;
    mBattingRow = 0;
    mBattingDifficulty = 0;
    mIsChanged = 0;
    mPopup = 0;
}

// The start button keeps the settings and goes back to the game. When the game is made harder or
// easier for either side it earns the MVP Points of a short game only, and the player is asked first.
bool cFEIngameSettings::OnButton4(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        Store();
        if (mPage == PAGE_GAMEPLAY) {
            cBackend* game = gGameStore->mGames[0];
            int fielding = GetChoices(mGrid, mFieldingRow)->GetIndex();
            int batting = GetChoices(mGrid, mBattingRow)->GetIndex();
            if ((mBattingDifficulty != batting || mFieldingDifficulty != fielding) &&
                !game->mConditions->mShortGame) {
                AskAboutPoints(1);
                return true;
            }
        }
        cFEScreenName name;
        name = "START";
        cFEManager::Get()->GoToScreen(name.mText, this);
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return true;
}

// Back without the changes, but asks first when there are any.
bool cFEIngameSettings::OnBack(int pad) {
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
void cFEIngameSettings::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1) {
        ((cFEIngameSettings*)owner)->Restore();
        cFEScreenName name;
        name = "BACK";
        owner->SetQuiet(1);
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}

// Puts back what the player has already seen or heard of the changes.
void cFEIngameSettings::Restore() {
    RestoreCamera();
    if (mPage == PAGE_AUDIO)
        RestoreVolumes();
}

// Keeps the settings of the page, and asks as the start button does.
bool cFEIngameSettings::OnAccept(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        cFEScreenName name;
        name = "ADVANCE";
        switch (mPage) {
        case PAGE_GAMEPLAY: {
            int fielding = GetChoices(mGrid, mFieldingRow)->GetIndex();
            int batting = GetChoices(mGrid, mBattingRow)->GetIndex();
            cBackend* game = gGameStore->mGames[0];
            if ((mBattingDifficulty != batting || mFieldingDifficulty != fielding) &&
                !game->mConditions->mShortGame) {
                AskAboutPoints(0);
                break;
            }
            StoreGameplay();
            Save();
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        }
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

// Lets the player hear or see a change at once. When only one of the two teams has a controller, the
// other one plays at the same difficulty.
void cFEIngameSettings::OnSpin(cFESpinGroup* spin, bool next) {
    mIsChanged = 1;
    cBackend* backend = GetSceneAt(0)->mBackend;
    switch (mPage) {
    case PAGE_GAMEPLAY: {
        const int away = backend->mSettings->GetController(TEAM_AWAY);
        const int home = backend->mSettings->GetController(TEAM_HOME);
        cFETextList* awayList = GetChoices(mGrid, 0);
        cFETextList* homeList = GetChoices(mGrid, 1);
        if (home != -1 && away == -1)
            awayList->SetIndex(homeList->GetIndex());
        else if (away != -1 && home == -1)
            homeList->SetIndex(awayList->GetIndex());
        break;
    }
    case PAGE_AUDIO:
        StoreVolumes();
        break;
    case PAGE_VISUAL: {
        int view = GetChoices(mGrid, 0)->GetIndex();
        GetSceneAt(0)->GetLayerCamera(1)->SetBattingView(view, 1);
        break;
    }
    }
}

// Finds the page that the stamp names. A controller can only change its own rumble, and two lines of
// the first page are only there in a play now game.
void cFEIngameSettings::OnEnter() {
    for (int i = 0; i < NUM_PAGES; ++i)
        GetPage(i)->SetVisible(false);
    ShowGameSituation(Get("GAMEPAUSED", true)->AsGroup()->Get("BASEBALLCENTER", true)->AsGroup());
    mFieldingRow = GetSceneAt(0)->mBackend->GetBattingSide();
    mBattingRow = !mFieldingRow;
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAt(1, 4, 14536);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    int rows[] = {0, 1, 2, 3};
    for (int i = 0; i < 4; ++i) {
        if (i != cFESettings::Get()->mData.mController)
            GetPage(PAGE_CONTROLLER)->SetCellEnabled(rows[i], 0, false);
        else
            GetPage(PAGE_CONTROLLER)->SetRow(i);
    }
    GetPage(PAGE_GAMEPLAY)->SetCellEnabled(3, 0, cFESettings::Get()->IsPlayNow());
    GetPage(PAGE_GAMEPLAY)->SetCellEnabled(4, 0, cFESettings::Get()->IsPlayNow());
    GetPage(PAGE_CONTROLLER)->SetSkipsDisabled(false);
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
        mFieldingDifficulty = GetChoices(mGrid, mFieldingRow)->GetIndex();
        mBattingDifficulty = GetChoices(mGrid, mBattingRow)->GetIndex();
    }
}

// Puts the camera back where the settings have it.
void cFEIngameSettings::OnExit() {
    cFEMenuScreen::OnExit();
    RestoreCamera();
}

// Moves the selection.
bool cFEIngameSettings::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnUp();
    return true;
}

// The selection stops.
bool cFEIngameSettings::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIngameSettings::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnDown();
    return true;
}

// The selection stops.
bool cFEIngameSettings::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEIngameSettings::OnRight(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnRight();
    return true;
}

// The selection stops.
bool cFEIngameSettings::OnRightReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnRightReleased();
    return true;
}

// Moves the selection.
bool cFEIngameSettings::OnLeft(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnLeft();
    return true;
}

// The selection stops.
bool cFEIngameSettings::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mGrid->OnLeftReleased();
    return true;
}

// The lines of a page.
cFEGridGroup* cFEIngameSettings::GetPage(int page) {
    return Get(sSettingsPageNames[page], true)->AsGridGroup();
}

// Shows a page with its title and what is set.
void cFEIngameSettings::ShowPage(int page) {
    mPage = page;
    mNavBar->Add(0, 6666);
    int titles[] = {13200, 14455, 15294, 13190};
    Get("GAMEPAUSED", true)->AsGroup()->Get("PAUSE", true)->AsText()->SetTextId(titles[mPage]);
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

// Stores how hard the game is for either side, and its rules.
void cFEIngameSettings::StoreGameplay() {
    cBackend* backend = GetSceneAt(0)->mBackend;
    int away = GetChoices(mGrid, 0)->GetIndex();
    int home = GetChoices(mGrid, 1)->GetIndex();
    backend->mSettings->SetDifficulty(TEAM_AWAY, away);
    backend->mSettings->SetDifficulty(TEAM_HOME, home);
    backend->mSettings->mMode = GetChoices(mGrid, 2)->GetValue();
    backend->mSettings->mFieldingErrors = GetChoices(mGrid, 3)->GetIndex();
    backend->mSettings->mInjuries = GetChoices(mGrid, 4)->GetIndex();
    backend->mSettings->mUnk10 = GetChoices(mGrid, 5)->GetIndex();
    backend->mSettings->mUnk188 = GetChoices(mGrid, 6)->GetIndex();
    backend->mSettings->mUnk148 = GetChoices(mGrid, 7)->GetIndex();
    backend->mSettings->mUnk14C = GetChoices(mGrid, 8)->GetIndex();
}

// Stores the cameras and what is drawn. The line for old film loses its picture at once when it is
// turned off.
void cFEIngameSettings::StoreVisual() {
    cBackend* backend = GetSceneAt(0)->mBackend;
    backend->mSettings->mBattingView = GetChoices(mGrid, 0)->GetIndex();
    backend->mSettings->mFieldingView = GetChoices(mGrid, 1)->GetIndex();
    backend->mSettings->mStrikeZoneShown = GetChoices(mGrid, 2)->GetIndex();
    backend->mSettings->mZoneCellsSetting = GetChoices(mGrid, 3)->GetIndex();
    backend->mSettings->mPitchCursorSetting = GetChoices(mGrid, 4)->GetIndex();
    backend->mSettings->mShowPitchTrail = GetChoices(mGrid, 5)->GetIndex();
    backend->mSettings->mThrowMeterShown = GetChoices(mGrid, 6)->GetIndex();
    if (GetLine(mGrid, 7)->mEnabled)
        backend->mSettings->mLandingSpotShown = GetChoices(mGrid, 7)->GetIndex();
    backend->mSettings->mHitLineShown = GetChoices(mGrid, 8)->GetIndex();
    backend->mSettings->mPlayerNamesShown = GetChoices(mGrid, 9)->GetIndex();
    backend->mSettings->mPlayerIconsShown = GetChoices(mGrid, 10)->GetIndex();
    backend->mSettings->mReplaySetting = GetChoices(mGrid, 11)->GetIndex();
    backend->mSettings->mCheckedSwingErrors = GetChoices(mGrid, 12)->GetIndex();
    backend->mSettings->mBatterCard = GetChoices(mGrid, 13)->GetIndex();
    backend->mSettings->mNoMissedSwingReplay = GetChoices(mGrid, 14)->GetIndex();
    int film = GetChoices(mGrid, 15)->GetIndex();
    backend->mSettings->mOldFilmShown = film;
    if (!film)
        gAssetManager->GetFilmGrain()->ClearQueue();
}

// Stores which controllers shake.
void cFEIngameSettings::StoreRumble() {
    cBackend* backend = GetSceneAt(0)->mBackend;
    int rumble = GetChoices(mGrid, 0)->GetIndex();
    backend->mSettings->SetRumble(0, rumble);
    rumble = GetChoices(mGrid, 1)->GetIndex();
    backend->mSettings->SetRumble(1, rumble);
    rumble = GetChoices(mGrid, 2)->GetIndex();
    backend->mSettings->SetRumble(2, rumble);
    rumble = GetChoices(mGrid, 3)->GetIndex();
    backend->mSettings->SetRumble(3, rumble);
}

// Stores how loud everything is: the lists go from 0 to 5.
void cFEIngameSettings::StoreVolumes() {
    FrontendAudio* audio = FrontendAudio::Get();
    float speech = GetLine(mGrid, 0)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_COMMENTARY, speech / 5.0f, true);
    float music = GetLine(mGrid, 1)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_MUSIC, music / 5.0f, true);
    float sounds = GetLine(mGrid, 2)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_SOUNDS, sounds / 5.0f, true);
    float frontend = GetLine(mGrid, 3)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_FRONTEND, frontend / 5.0f, true);
    float crowd = GetLine(mGrid, 4)->Get("TL1", true)->AsTextList()->GetIndex();
    audio->SetGroupVolume(VOLUME_GROUP_CROWD, crowd / 5.0f, true);
}

// Shows a setting on its line of the page.
static inline void SetChoice(cFEGridGroup* grid, int row, int choice) {
    GetChoices(grid, row)->SetIndex(choice);
}

// Shows how hard the game is for either side, and its rules. A player can only change the difficulty
// of their own side. Injuries that follow the level of the league show as on in the major leagues.
void cFEIngameSettings::ShowGameplay() {
    unsigned short text[100];
    cFEGroup* group = Get("GAMEPAUSED", true)->AsGroup()->Get("BASEBALLCENTER", true)->AsGroup();
    const unsigned short* away =
        group->Get("TEAMSCORE", true)->AsGroup()->Get("TEAM1", true)->AsTextList()->GetText();
    const unsigned short* home =
        group->Get("TEAMSCORE", true)->AsGroup()->Get("TEAM2", true)->AsTextList()->GetText();
    text[0] = 0;
    AppendText(text, away);
    AppendText(text, gLocale->GetText(3004));
    AppendText(text, gLocale->GetText(3316));
    GetLine(Get("GAMEPLAY", true)->AsGridGroup(), 0)
        ->Get("DIFFICULTY", true)
        ->AsTextButton()
        ->SetText(text);
    text[0] = 0;
    AppendText(text, home);
    AppendText(text, gLocale->GetText(3004));
    AppendText(text, gLocale->GetText(3316));
    GetLine(Get("GAMEPLAY", true)->AsGridGroup(), 1)
        ->Get("DIFFICULTY", true)
        ->AsTextButton()
        ->SetText(text);
    cGameSettings* settings = GetSceneAt(0)->mBackend->mSettings;
    int awayDifficulty = settings->GetDifficulty(TEAM_AWAY);
    int homeDifficulty = settings->GetDifficulty(TEAM_HOME);
    SetChoice(mGrid, 0, awayDifficulty);
    SetChoice(mGrid, 1, homeDifficulty);
    cBackend* backend = GetSceneAt(0)->mBackend;
    int awayController = backend->mSettings->GetController(TEAM_AWAY);
    int homeController = backend->mSettings->GetController(TEAM_HOME);
    int controller = cFESettings::Get()->mData.mController;
    mGrid->SetCellEnabled(0, 0, awayController == controller);
    mGrid->SetCellEnabled(1, 0, homeController == controller);
    int mode = settings->mMode;
    cFETextList* modes = GetChoices(mGrid, 2);
    modes->Clear();
    modes->Add(13208, FIELDING_MODE_AUTOMATIC);
    modes->Add(13207, FIELDING_MODE_ASSISTED);
    modes->Add(13206, FIELDING_MODE_MANUAL);
    modes->Add(13205, FIELDING_MODE_MVP);
    modes->SelectValue(mode);
    SetChoice(mGrid, 3, settings->mFieldingErrors);
    int injuries = settings->mInjuries;
    if (injuries == 2)
        injuries = GetSceneAt(0)->mBackend->mConditions->mLevel == kTeamLevelMajor;
    SetChoice(mGrid, 4, injuries);
    SetChoice(mGrid, 5, settings->mUnk10);
    SetChoice(mGrid, 6, backend->mSettings->mUnk188);
    SetChoice(mGrid, 7, settings->mUnk148);
    SetChoice(mGrid, 8, settings->mUnk14C);
}

// Shows the cameras and what is drawn. The line for old film is only there in the old ballparks, and
// one line stays off while the fielding is automatic.
void cFEIngameSettings::ShowVisual() {
    cBackend* backend = GetSceneAt(0)->mBackend;
    SetChoice(mGrid, 0, backend->GetSettings()->GetBattingView());
    SetChoice(mGrid, 1, backend->GetSettings()->GetFieldingView());
    SetChoice(mGrid, 2, backend->GetSettings()->GetStrikeZoneShown());
    SetChoice(mGrid, 3, backend->GetSettings()->GetZoneCellsSetting());
    SetChoice(mGrid, 4, backend->GetSettings()->GetPitchCursorSetting());
    SetChoice(mGrid, 5, backend->GetSettings()->GetPitchTrailSetting());
    SetChoice(mGrid, 6, backend->GetSettings()->GetThrowMeterShown());
    SetChoice(mGrid, 7, backend->GetSettings()->GetLandingSpotSetting());
    SetChoice(mGrid, 8, backend->GetSettings()->GetHitLineShown());
    SetChoice(mGrid, 9, backend->GetSettings()->GetPlayerNamesShown());
    SetChoice(mGrid, 10, backend->GetSettings()->GetPlayerIconsShown());
    SetChoice(mGrid, 11, backend->GetSettings()->GetReplaySetting());
    SetChoice(mGrid, 12, backend->GetSettings()->GetCheckedSwingErrors());
    SetChoice(mGrid, 13, backend->GetSettings()->GetBatterCard());
    SetChoice(mGrid, 14, backend->GetSettings()->GetNoMissedSwingReplay());
    int stadium = backend->mConditions->mStadium;
    SetChoice(mGrid, 15, backend->GetSettings()->GetOldFilmShown());
    if (stadium == STADIUM_POLODAY || stadium == STADIUM_GRIFDAY || stadium == STADIUM_SHIBDAY ||
        stadium == STADIUM_FENCDAY || stadium == STADIUM_SPOTDAY || stadium == STADIUM_CROSDAY ||
        stadium == STADIUM_FORBDAY)
        GetLine(mGrid, 15)->SetEnabled(true);
    else
        GetLine(mGrid, 15)->SetEnabled(false);
    if (backend->mSettings->mMode == FIELDING_MODE_AUTOMATIC) {
        GetLine(mGrid, 6)->SetEnabled(false);
        SetChoice(mGrid, 6, 0);
    } else {
        GetLine(mGrid, 6)->SetEnabled(true);
    }
}

// Shows which controllers shake. One that is gone, or cannot shake, is off.
void cFEIngameSettings::ShowRumble() {
    cBackend* backend = GetSceneAt(0)->mBackend;
    cFETextList* list = GetChoices(mGrid, 0);
    if (!CheckControllerAvailable(0, 0) || !ControllerHasRumble(0))
        list->SetIndex(0);
    else {
        int rumble = backend->mSettings->GetRumble(0);
        list->SetIndex(rumble);
    }
    list = GetChoices(mGrid, 1);
    if (!CheckControllerAvailable(1, 0) || !ControllerHasRumble(1))
        list->SetIndex(0);
    else {
        int rumble = backend->mSettings->GetRumble(1);
        list->SetIndex(rumble);
    }
    int rumble;
    if (!CheckControllerAvailable(2, 0) || !ControllerHasRumble(2))
        rumble = 0;
    else
        rumble = backend->mSettings->GetRumble(2);
    SetChoice(mGrid, 2, rumble);
    if (!CheckControllerAvailable(3, 0) || !ControllerHasRumble(3))
        rumble = 0;
    else
        rumble = backend->mSettings->GetRumble(3);
    SetChoice(mGrid, 3, rumble);
}

// Shows how loud everything is, and remembers it in case the player changes their mind.
void cFEIngameSettings::ShowVolumes() {
    mGrid->SetRowCount(5, false);
    mGrid->Init();
    cBackend* backend = GetSceneAt(0)->mBackend;
    int speech = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_COMMENTARY) * 5.0f);
    GetLine(mGrid, 0)->Get("TL1", true)->AsTextList()->SetIndex((int)(speech + 0.5f));
    mSpeechVolume = speech;
    int music = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_MUSIC) * 5.0f);
    GetLine(mGrid, 1)->Get("TL1", true)->AsTextList()->SetIndex((int)(music + 0.5f));
    mMusicVolume = music;
    int sounds = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_SOUNDS) * 5.0f);
    GetLine(mGrid, 2)->Get("TL1", true)->AsTextList()->SetIndex((int)(sounds + 0.5f));
    mSoundVolume = sounds;
    int frontend = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_FRONTEND) * 5.0f);
    GetLine(mGrid, 3)->Get("TL1", true)->AsTextList()->SetIndex((int)(frontend + 0.5f));
    mFrontendVolume = frontend;
    int crowd = (int)(backend->mSettings->GetVolume(VOLUME_GROUP_CROWD) * 5.0f);
    GetLine(mGrid, 4)->Get("TL1", true)->AsTextList()->SetIndex((int)(crowd + 0.5f));
    mCrowdVolume = crowd;
}

// Plays everything as loud as before.
void cFEIngameSettings::RestoreVolumes() {
    FrontendAudio* audio = FrontendAudio::Get();
    float speech = mSpeechVolume;
    audio->SetGroupVolume(VOLUME_GROUP_COMMENTARY, speech / 5.0f, true);
    float music = mMusicVolume;
    audio->SetGroupVolume(VOLUME_GROUP_MUSIC, music / 5.0f, true);
    float sounds = mSoundVolume;
    audio->SetGroupVolume(VOLUME_GROUP_SOUNDS, sounds / 5.0f, true);
    float frontend = mFrontendVolume;
    audio->SetGroupVolume(VOLUME_GROUP_FRONTEND, frontend / 5.0f, true);
    float crowd = mCrowdVolume;
    audio->SetGroupVolume(VOLUME_GROUP_CROWD, crowd / 5.0f, true);
}

// Puts the camera back where the settings have it.
void cFEIngameSettings::RestoreCamera() {
    int view = GetSceneAt(0)->mBackend->mSettings->mBattingView;
    GetSceneAt(0)->GetLayerCamera(1)->SetBattingView(view, 0);
}

// The lines follow the screen.
void cFEIngameSettings::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mGrid->SetHighlighted(enabled);
}

// The arrows of a line change it. A new difficulty for the side in the field also picks
// how much of the fielding the user does.
bool cFEIngameSettings::OnClick(cFEElement* element) {
    if (!strcmp(element->mName, "PREV") || !strcmp(element->mName, "NEXT")) {
        if (mPage == PAGE_GAMEPLAY) {
            int difficulty = GetChoices(mGrid, mFieldingRow)->GetIndex();
            if (mFieldingDifficulty != difficulty) {
                mFieldingDifficulty = difficulty;
                int mode = FIELDING_MODE_MANUAL;
                if (difficulty == DIFFICULTY_ROOKIE)
                    mode = FIELDING_MODE_ASSISTED;
                else if (difficulty == DIFFICULTY_MVP)
                    mode = FIELDING_MODE_MVP;
                GetChoices(mGrid, 2)->SelectValue(mode);
            }
        }
    }
    return false;
}

// The settings are not saved from here.
void cFEIngameSettings::Save() {}

// Stores the settings of the page.
void cFEIngameSettings::Store() {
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
void cFEIngameSettings::ClosePopup() {
    mPopup->SetEnabled(false);
    mPopup->SetVisible(false);
    SetEnabled(true);
    mNavBar->SetEnabled(true);
}

// Asks whether the game may count as a short one from now on.
void cFEIngameSettings::AskAboutPoints(int toGame) {
    if (mPopup)
        ClosePopup();
    if (!mPopup) {
        mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        mPopup->SetPad(cFEPopup::PAD_OWNER);
    }
    SetEnabled(false);
    mNavBar->SetEnabled(false);
    if (toGame)
        mPopup->Set(this, OnPointsAnswerToGame, 0, 23771, 2, -1, 1, 9951, 9950, 0, 0, 0, false);
    else
        mPopup->Set(this, OnPointsAnswer, 0, 23771, 2, -1, 1, 9951, 9950, 0, 0, 0, false);
    mPopup->Open();
}

// The answer when the player was going back to the game: 1 is yes.
void cFEIngameSettings::OnPointsAnswerToGame(int choice, cFEMenuScreen* owner) {
    cFEIngameSettings* screen = (cFEIngameSettings*)owner;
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
void cFEIngameSettings::OnPointsAnswer(int choice, cFEMenuScreen* owner) {
    cFEIngameSettings* screen = (cFEIngameSettings*)owner;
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

// Keeps the settings and goes back to the game.
void cFEIngameSettings::StoreAndResume(cFEMenuScreen* owner) {
    Store();
    Save();
    cFEScreenName name;
    name = "START";
    cFEManager::Get()->GoToScreen(name.mText, this);
    cReturnFromPauseMenuEvent event;
    RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
}

// Keeps the settings and leaves the page.
void cFEIngameSettings::StoreAndLeave() {
    cFEScreenName name;
    name = "ADVANCE";
    Store();
    Save();
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Nothing of its own to do for a frame.
void cFEIngameSettings::Update() {
    cFEMenuScreen::Update();
}
