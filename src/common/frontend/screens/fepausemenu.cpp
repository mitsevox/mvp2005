#include "common/frontend/screens/fepausemenu.h"

#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/script/scriptcommandcontext.h"
#include "gc/exception/gameloop.h"

// Whether there are recorded frames to show.
extern "C" int fn_80326C20(cTimelineSamples* samples);

// The menu is found when the screen comes up.
cFEPauseMenu::cFEPauseMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(0), mPopup(0),
      mUnk13C(0), mIsFranchise(false), mCanRestart(false) {}

// Stops the game and turns off what cannot be done now: the replays without a finished play to
// show, the manager's choices during a play or for a team that the computer manages, and a new start
// in a franchise.
void cFEPauseMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (!gFirstGameLoop->mPaused) {
        cFEScreenAnim* anim = FindAnim("PAUSEDANIM");
        if (anim)
            anim->Start();
    }
    ReadPadBackendWord();
    cTPScene* scene = gFirstGameLoop->mScenes[0];
    cScriptPlayback* playback = scene->GetLayerPlayback(cSceneBase::kInsetLayer);
    if (playback && playback->GetPlaybackActive())
        playback->StopAll();
    gFirstGameLoop->mPaused = true;
    DisableControllerRumble();
    mMenu = Get("MENUOPTIONS", true)->AsGridGroup();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    bool canReplay = scene->GetLayer(1)->mReplay == 0;
    if (!fn_80326C20(&scene->mSamples))
        canReplay = false;
    if (!scene->GetLayerPlayback(1)->Unk8016AEEC())
        canReplay = false;
    mMenu->SetCellEnabled(CHOICE_REPLAY, 0, canReplay);
    bool canQuickReplay = canReplay && scene->mReplay->CanReplay();
    mMenu->SetCellEnabled(CHOICE_QUICK_REPLAY, 0, canQuickReplay);
    mMenu->SetCellEnabled(CHOICE_MANAGER, 0, scene->mUnk700->IsBetweenPlays());
    mMenu->SetCellEnabled(CHOICE_UNK3, 0, scene->mUnk700->IsBetweenPlays());
    mCanRestart = !cFESettings::Get()->IsFranchise();
    mMenu->SetCellEnabled(CHOICE_CONTROLLERS, 0, true);
    cFEElement* chat = mMenu->Find("CHAT", true);
    if (chat) {
        chat->SetVisible(false);
        chat->SetEnabled(false);
    }
    mMenu->SetCellEnabled(CHOICE_RESTART, 0, mCanRestart);
    FindController();
    SetOwnId(cFESettings::Get()->mData.mController);
    ShowBallpark(Get("DETAILS", true)->AsGroup());
    cFEGroup* paused = Get("GAMEPAUSED", true)->AsGroup();
    ShowMatchup(paused);
    cFEGroup* situation = paused->Get("BASEBALLCENTER", true)->AsGroup();
    ShowGameSituation(situation);
    ShowRunners(situation);
    int away = scene->mBackend->mSettings->mControllerSlots[TEAM_AWAY];
    int home = scene->mBackend->mSettings->mControllerSlots[TEAM_HOME];
    if (away == -1 && home == -1)
        mMenu->SetCellEnabled(CHOICE_MANAGER, 0, false);
    else if (scene->IsManagedByCPU(scene->GetSideForController(GetId())))
        mMenu->SetCellEnabled(CHOICE_MANAGER, 0, false);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAt(0, 4, 14536, 0);
    mNavBar->Add(0, 6669, 1);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    mIsFranchise = cFESettings::Get()->IsFranchise();
    if (mIsFranchise) {
        mMenu->Get("QUIT", true)->AsTextButton()->SetTextId(20334);
        mMenu->Get("RESTART", true)->AsTextButton()->SetEnabled(mCanRestart);
        bool canQuit = true;
        for (int side = TEAM_HOME; side <= TEAM_AWAY; ++side) {
            if (GetSceneAt(0)->mUnk700->GetLineupProblem(side, 0))
                canQuit = false;
        }
        mMenu->SetCellEnabled(CHOICE_QUIT, 0, canQuit);
    }
    scene->SetManagerMenuOpen(0);
}

// When no controller is known to have paused the game, the first one whose button is down is it.
void cFEPauseMenu::FindController() {
    int controller = cFESettings::Get()->mData.mController;
    if (controller == -1) {
        cFESettings::Get()->mData.mController = 0;
        for (controller = 0; controller < 4; ++controller) {
            if (IsControllerControlActive(controller, 5)) {
                cFESettings::Get()->mData.mController = controller;
                break;
            }
        }
    }
}

// The side of the controller that paused the game, the home side when it has none.
int cFEPauseMenu::GetPausedSide() {
    int side = TEAM_HOME;
    cBackend* backend = GetSceneAt(0)->mBackend;
    if (cFESettings::Get()->mData.mController == backend->mSettings->mControllerSlots[TEAM_AWAY])
        side = TEAM_AWAY;
    else if (cFESettings::Get()->mData.mController ==
             backend->mSettings->mControllerSlots[TEAM_HOME])
        side = TEAM_HOME;
    return side;
}

// Asks before the game ends. In a franchise it cannot end during a play.
void cFEPauseMenu::AskToQuit() {
    if (mIsFranchise == true) {
        if (CanQuit() == true)
            Ask(14817, BOX_QUESTION);
        else
            Ask(14818, BOX_CANNOT_QUIT);
    } else {
        Ask(14806, BOX_QUESTION);
    }
}

// Whether no play is going on.
bool cFEPauseMenu::CanQuit() {
    switch (gGameLoop->mScenes[0]->GetCurrentId()) {
    case kStateLivePlay:
    case kStateEndOfPlay:
        return false;
    default:
        return true;
    }
}

// Asks a question, or tells the user something.
void cFEPauseMenu::Ask(int text, int kind) {
    switch (kind) {
    case BOX_QUESTION:
        mPopup->Set(this, OnAnswer, IgnoreBack, text, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
        break;
    case BOX_MESSAGE:
        mPopup->Set(this, OnMessageRead, IgnoreBack, text, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        break;
    case BOX_CANNOT_QUIT:
        mPopup->Set(this, OnCannotQuitRead, IgnoreBack, text, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        break;
    }
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    mPopup->SetOwnId(cFESettings::Get()->mData.mController);
    mPopup->Open();
}

// No or yes.
void cFEPauseMenu::OnAnswer(int answer, cFEMenuScreen* owner) {
    switch (answer) {
    case 0:
        ((cFEPauseMenu*)owner)->OnDeclined();
        break;
    case 1:
        ((cFEPauseMenu*)owner)->Leave();
        break;
    }
}

// Empty in the game.
void cFEPauseMenu::OnMessageRead(int answer, cFEMenuScreen* owner) {}

// Empty in the game.
void cFEPauseMenu::OnCannotQuitRead(int answer, cFEMenuScreen* owner) {}

// Empty in the game.
void cFEPauseMenu::OnDeclined() {}

// Does what the selected row says. False when the menu has no such row.
bool cFEPauseMenu::Leave() {
    switch (mMenu->GetRow()) {
    case CHOICE_RESTART:
        if (mCanRestart) {
            SetUnk130(true);
            gFirstGameLoop->mExitCode = 2;
            cFEScreenName name;
            name = GetRowName();
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        return true;
    case CHOICE_REPLAY:
    case CHOICE_UNK3:
    case CHOICE_UNK4:
    case CHOICE_CONTROLLERS: {
        cFEScreenName name;
        name = GetRowName();
        cFEManager::Get()->GoToScreen(name.mText, this);
        return true;
    }
    case CHOICE_MANAGER: {
        cFEScreenName name;
        name = GetRowName();
        cFEManager::Get()->GoToScreen(name.mText, this);
        return true;
    }
    case CHOICE_QUICK_REPLAY:
        GetSceneAt(0)->mReplay->StartQuickReplay(cFESettings::Get()->mData.mController);
        return true;
    case CHOICE_QUIT: {
        SetUnk130(true);
        lbl_806192E0->mGames[0]->ClearGameOver();
        cFEScreenName name;
        name = GetRowName();
        cFEManager::Get()->GoToScreen(name.mText, this);
        return true;
    }
    }
    return false;
}

// The name of the selected row's button says where the row leads.
const char* cFEPauseMenu::GetRowName() {
    const char* name = mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
    if (strcasecmp(name, "CHAT") == 0)
        name = "CONTROLLERS";
    return name;
}

// Back to the game, or the selected row. Those that end the game ask first.
void cFEPauseMenu::OnNavBar(int command, int pad) {
    if (IsPadAllowed(pad)) {
        switch (command) {
        case 0: {
            cFEScreenName name;
            name = "START";
            cFEManager::Get()->GoToScreen(name.mText, this);
            cFESettings::Get()->mData.mController = -1;
            ClearId();
            cReturnFromPauseMenuEvent event;
            RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
            break;
        }
        case 1:
            switch (mMenu->GetRow()) {
            case CHOICE_QUIT:
                AskToQuit();
                break;
            case CHOICE_RESTART:
                if (mCanRestart)
                    Ask(1300, BOX_QUESTION);
                break;
            default:
                Leave();
                break;
            }
            break;
        }
    }
}

// The front end's pointer picks as the button does.
bool cFEPauseMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mMenu) {
        OnNavBar(1, GetId());
        return true;
    }
    return false;
}

// Only the controller that paused the game.
bool cFEPauseMenu::IsPadAllowed(int pad) {
    return cFESettings::Get()->mData.mController == pad;
}

// Moves the selection.
bool cFEPauseMenu::OnUp(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEPauseMenu::OnUpReleased(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEPauseMenu::OnDown(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEPauseMenu::OnDownReleased(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnDownReleased();
    return true;
}
