#include "common/frontend/screens/fepitcherinbull.h"

#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// The parts are found when the screen comes up.
cFEPitcherInBull::cFEPitcherInBull(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Shows both pitchers with their faces, or only the logo of the club when there are not two. The
// second pitcher goes to the parts with a 1 in their names, the first one to those with a 2.
void cFEPitcherInBull::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(2);
    cFEGroup* group = Get("PITCHER", true)->AsGroup();
    cFEShapeList* logo = group->GetPath("TEAM/TEAMLOGO")->AsShapeList();
    cFEGroup* texts = group->Get("PITCHERGRP", true)->AsGroup();
    int side = cOverlayManager::sManager->GetOverlay() == OVERLAY_AWAY_BULLPEN;
    cTPScene* scene = GetSceneAt(0);
    logo->SelectTeam(scene->GetRoster()->GetTeam(side)->GetTeamID(), false);
    cPlayer* pitchers[2];
    scene->mUnk700->GetBullpenPitchers(side, &pitchers[0], &pitchers[1]);
    if (pitchers[0] && pitchers[1]) {
        for (int i = 0; i < 2; ++i) {
            int place = scene->mUnk700->mBullpenAI->IsSecondPitcher(pitchers[i]) == 0;
            ++place;
            char name[24];
            sprintf(name, "PORTRAIT%d", place);
            cFEShape* face = group->Get(name, true)->AsShape();
            cOnDemandManager::Get()->LoadFace(face, pitchers[i]);
            sprintf(name, "NAME%d", place);
            ShowPlayerName(pitchers[i], texts, name, false);
            sprintf(name, "NUMBER%d", place);
            ShowJerseyNumber(pitchers[i], texts, name);
            sprintf(name, "POSITION%d", place);
            ShowThrowingHand(pitchers[i], texts, name);
        }
    }
}

// The faces may still be on their way.
void cFEPitcherInBull::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}
