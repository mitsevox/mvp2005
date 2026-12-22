#include "common/frontend/screens/feminigamehud.h"

#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "gc/exception/gameloop.h"
#include "unk/audio.h"
#include "unk/soundbank.h"

// How long a message stays, in frames.
#define MESSAGE_FRAMES 120

// Tells the object that draws the overlays that its screen has come up, or has gone.
extern "C" void fn_800AB618(cOverlayManager* screens);
extern "C" void fn_800AB6B8(cOverlayManager* screens);
// Has the "controller unplugged" screen watch only the controllers that play, or all.
extern "C" void fn_801389A4(cFEScreen* screen, bool playersOnly);

// No message yet.
cFEMiniGameHud::cFEMiniGameHud(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMessageEnd(0) {}

// Lets go of the overlays.
cFEMiniGameHud::~cFEMiniGameHud() {
    fn_800AB6B8(lbl_80619D10);
}

// The game runs while the screen is up. The demonstration has a sign of its own.
void cFEMiniGameHud::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings::Get()->mData.mController = -1;
    EnableControllerRumble();
    QueueControllerControlMask(1);
    UseRadialControllerDeadZone();
    gFirstGameLoop->mPaused = false;
    EnableControllerRumble();
    Get("DEMOLOOP", true)->AsGroup()->SetVisible(lbl_806192E0->mGames[0]->mSettings->mIsDemo == 1);
    fn_800AB618(lbl_80619D10);
}

// The game stands still behind what comes next.
void cFEMiniGameHud::OnExit() {
    cFEMenuScreen::OnExit();
    ReadPadBackendWord();
    gFirstGameLoop->mPaused = true;
    fn_802D7ADC();
    QueueControllerControlMask(2);
    UsePerAxisControllerDeadZone();
    fn_802D7ADC();
}

// The elements stand still. Goes on once the message has been there long enough.
void cFEMiniGameHud::Update() {
    FindArrangements();
    UpdateAnims();
    CanPause();
    if (mMessageEnd > 0 && mMessageEnd < cFEManager::sFrameCount) {
        mMessageEnd = 0;
        if (lbl_80619D10->IsPracticeOver())
            GoToGameSummary();
        else
            GoToRoundSummary();
    }
}

// Pauses the game. Any button ends the demonstration, and a controller that does not play is first
// asked to take a side.
bool cFEMiniGameHud::OnButton4(int pad) {
    if (lbl_806192E0->mGames[0]->mSettings->mIsDemo == 1) {
        cFEScreenName name;
        name = "FORCEQUIT";
        cFEManager::Get()->GoToScreen(name, 0);
    } else if (CanPause() && mMessageEnd == 0) {
        bool plays = IsPlaying(pad);
        cFESettings::Get()->mData.mController = pad;
        if (plays) {
            cFEScreenName name;
            name = "PAUSE";
            cFEManager::Get()->GoToScreen(name, 0);
        } else {
            cFESettings::Get()->mData.mController = pad;
            cFEScreenName name;
            name = "EVENT_GOTOCTRL";
            cFEManager::Get()->GoToScreen(name, 0);
        }
    }
    return true;
}

// Not before there is a pitcher.
bool cFEMiniGameHud::CanPause() {
    cPlayer* pitcher = GetSceneAt(0)->mPlayers[kSlotPitcher];
    bool ready = true;
    if (pitcher == 0)
        ready = false;
    return ready;
}

// Whether a controller has a side in the game.
bool cFEMiniGameHud::IsPlaying(int pad) {
    bool plays = false;
    if (IsSplitScreen()) {
        cGameSettings* first = GetShowdownSettings(0);
        cGameSettings* second = GetShowdownSettings(1);
        if (pad == first->mControllerSlots[TEAM_AWAY] ||
            pad == first->mControllerSlots[TEAM_HOME] ||
            pad == second->mControllerSlots[TEAM_AWAY] ||
            pad == second->mControllerSlots[TEAM_HOME])
            plays = true;
    } else {
        cGameSettings* settings = GetSceneAt(0)->mBackend->mSettings;
        if (pad == settings->mControllerSlots[TEAM_AWAY] ||
            pad == settings->mControllerSlots[TEAM_HOME])
            plays = true;
    }
    return plays;
}

// Pauses the game when it is asked to from elsewhere.
void cFEMiniGameHud::OnEvent(int event) {
    if (event == 160) {
        cFEScreenName name;
        name = "PAUSE";
        cFEManager::Get()->GoToScreen(name, this);
    }
}

// The player goes on to the next round.
void cFEMiniGameHud::OnRoundPassed() {
    FindAnim("ROUNDPASS")->Start();
    SoundBankManager::Get()->Play(18, 0, 0, 0, 0);
    mMessageEnd = cFEManager::sFrameCount + MESSAGE_FRAMES;
    gGameLoop->mPaused = true;
    fn_802D7ADC();
    fn_801389A4(cFEManager::Get()->GetScreen("UNPLUGGEDCTRL"), false);
}

// The sound depends on which sounds are loaded.
void cFEMiniGameHud::OnRoundOver() {
    FindAnim("GAMEOVER")->Start();
    if (AudioSystem::Get()->IsModeReady(1))
        SoundBankManager::Get()->Play(37, 0, 0, 0, 0);
    else
        SoundBankManager::Get()->Play(48, 0, 0, 0, 0);
    mMessageEnd = cFEManager::sFrameCount + MESSAGE_FRAMES;
    gGameLoop->mPaused = true;
    fn_802D7ADC();
    fn_801389A4(cFEManager::Get()->GetScreen("UNPLUGGEDCTRL"), false);
}

// Hands over to the summary of the round.
void cFEMiniGameHud::ShowRoundSummary() {
    OnLeave();
    cFEScreenName name;
    name = "ROUNDSUMMARY";
    cFEManager::Get()->GoToScreen(name, 0);
}

// Hands over to the summary of the game.
void cFEMiniGameHud::ShowGameSummary() {
    OnLeave();
    cFEScreenName name;
    name = "GAMEOVER";
    cFEManager::Get()->GoToScreen(name, 0);
}
