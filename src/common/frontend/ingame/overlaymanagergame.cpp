#include "common/ai/general/aimanager.h"
#include "common/ai/scenes/scene.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ingame/feeventhandlergame.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/script/scriptevent.h"
#include <string.h>

// A game has one scene and one handler.
cOverlayManagerGame::cOverlayManagerGame(cTPScene** scenes, int count)
    : cOverlayManager(scenes, count) {
    cFEEventHandlerGame* handler = 0;
    for (int i = 0; i < count; ++i) {
        handler = new ((cMemHeap*)0x400) cFEEventHandlerGame(i, scenes[i]);
        AddHandler(i, (cFEEventHandler*)handler->GetInterface(FEHANDLER_EVENT_HANDLER));
    }
}

// The one handler of the game.
cFEEventHandlerGame* cOverlayManagerGame::GetGameHandler() {
    cFEEventHandler* handler = GetHandler(0, 0);
    if (handler && handler->IsGame())
        return handler->AsGame();
    return 0;
}

// Shows or hides the batter's last pitches.
void cOverlayManagerGame::SetPitchHistoryShown(int unused, bool shown) {
    cFEEventHandlerGame* handler = GetGameHandler();
    if (handler)
        handler->SetPitchHistoryShown(shown);
}

// Shows or hides the frame around the small view.
void cOverlayManagerGame::SetReplayViewShown(bool shown) {
    cFEEventHandlerGame* handler = GetGameHandler();
    if (handler)
        handler->SetReplayViewShown(shown);
}

// The edges of the hole in that frame.
void cOverlayManagerGame::GetReplayView(float* left, float* top, float* right, float* bottom) {
    cFEEventHandlerGame* handler = GetGameHandler();
    if (handler)
        handler->GetReplayView(left, top, right, bottom);
}

// Whether the screen over the game is up.
int cOverlayManagerGame::IsScreenOpen() {
    cFEEventHandlerGame* handler = GetGameHandler();
    return handler ? handler->IsScreenOpen() : 0;
}

// The small view has begun to show a replay.
void cOverlayManagerGame::OnReplayStarted() {
    cFEEventHandlerGame* handler = GetGameHandler();
    if (handler)
        handler->OnReplayStarted();
}

// Always 0 in this build.
int cOverlayManagerGame::HidesPlayInsets() {
    cFEEventHandlerGame* handler = GetGameHandler();
    return handler ? handler->HidesPlayInsets() : 0;
}

// Most overlays are screens of their own, and some are a part of the screen over the game. A
// bullpen shows its pitcher when just one is warm, and a list otherwise.
void cOverlayManagerGame::ShowOverlay(int overlay) {
    mOverlay = overlay;
    const char* screens[NUM_OVERLAYS] = {
        "",           "PLAYERGRP",   "PITCHERINFO",   "PITCHERINFO",   "",
        "",           "ONDECKBATTER", "GAMESTATUS",   "TEAMSMATCHUP",  "GAMESTANDINGS",
        "BATLINEUP",  "BATLINEUP",   "DEFENSIVEPOS",  "DUEUP",         "REPLAYENTER",
        "REPLAYEXIT", "",            "",              "PITCHEREFFECT", "PITCHEREFFECT",
        "PITCHEREFFECT"
    };
    if (overlay > OVERLAY_NONE && overlay < NUM_OVERLAYS) {
        cScriptOverlayEvent event(overlay);
        RaiseEvent(&GetScene(0)->mSceneEventNode, event.GetCode(), &event, 0, 0);
        if (strlen(screens[overlay])) {
            cFEScreenName name;
            name = screens[overlay];
            cFEManager::Get()->GoToScreen(name, 0);
            cFEScreenData* settings = &cFESettings::Get()->mData;
            settings->mMoundVisit = MOUND_VISIT_NO_EFFECT;
            if (overlay == OVERLAY_MOUND_VISIT_POSITIVE)
                settings->mMoundVisit = MOUND_VISIT_POSITIVE;
            if (overlay == OVERLAY_MOUND_VISIT_NEGATIVE)
                settings->mMoundVisit = MOUND_VISIT_NEGATIVE;
        } else {
            int pitchers = -1;
            switch (overlay) {
            case OVERLAY_HOME_BULLPEN:
                pitchers = GetScene(0)->mUnk700->GetBullpenPitcherCount(TEAM_HOME);
                // Falls through: the rest is the same for both.
            case OVERLAY_AWAY_BULLPEN: {
                if (pitchers == -1)
                    pitchers = GetScene(0)->mUnk700->GetBullpenPitcherCount(TEAM_AWAY);
                cFEScreenName name;
                if (pitchers == 1)
                    name = "PITCHERINFO";
                else
                    name = "BULLPEN";
                cFEManager::Get()->GoToScreen(name, 0);
                break;
            }
            case OVERLAY_CHARGE_MOUND:
                ShowPart(FEHANDLER_PART_CHARGE_MOUND, true, 0);
                break;
            case OVERLAY_TOGGLE_MANAGER_ARGUMENT_METER:
                ShowPart(FEHANDLER_PART_ARGUMENT, true, 0);
                break;
            }
        }
    } else if (overlay == OVERLAY_NONE && !mScreenOpen) {
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name, 0);
    }
}
