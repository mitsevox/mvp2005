#include "common/frontend/ingame/overlaymanagerbmg.h"

#include "common/frontend/femanager.h"
#include "common/frontend/ingame/feeventhandlerbmg2.h"

// Every scene gets the handler of the minigame.
cOverlayManagerBMG::cOverlayManagerBMG(cTPScene** scenes, int count)
    : cOverlayManager(scenes, count) {
    for (int i = 0; i < count; ++i) {
        cFEEventHandlerBMG2* handler = new ((cMemHeap*)0x400) cFEEventHandlerBMG2(i, scenes[i]);
        AddHandler(i, (cFEEventHandler*)handler->GetInterface(FEHANDLER_EVENT_HANDLER));
    }
}

// Only the first scene has a batter who scores.
cFEEventHandlerBMG2* cOverlayManagerBMG::GetHandler() {
    cFEEventHandler* handler = cOverlayManager::GetHandler(0, 0);
    if (handler && handler->IsBMG2())
        return handler->AsBMG2();
    return 0;
}

// Without a handler the pitch goes down the middle.
int cOverlayManagerBMG::GetPitchThird() {
    cFEEventHandlerBMG2* handler = GetHandler();
    if (handler)
        return handler->mHit.GetThird();
    return 1;
}

// Goes to the screen of an overlay. After OVERLAY_NONE the minigame goes on.
void cOverlayManagerBMG::ShowOverlay(int overlay) {
    mOverlay = overlay;
    const char* screens[NUM_OVERLAYS] = {
        "",             "PLAYERGRP",     "PITCHERINFO",  "PITCHERINFO",  "",
        "",             "ONDECKBATTER",  "GAMESTATUS",   "TEAMSMATCHUP", "GAMESTANDINGS",
        "BATLINEUP",    "BATLINEUP",     "DEFENSIVEPOS", "DUEUP",        "REPLAYENTER",
        "REPLAYEXIT",   "",              "",             "PITCHEREFFECT", "PITCHEREFFECT",
        "PITCHEREFFECT"
    };
    if (overlay > OVERLAY_NONE && overlay < NUM_OVERLAYS) {
        if (strlen(screens[overlay]) > 0) {
            cFEScreenName name;
            name = screens[overlay];
            cFEManager::Get()->GoToScreen(name, 0);
        }
    } else if (overlay == OVERLAY_NONE && !mScreenOpen) {
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name, 0);
    }
}
