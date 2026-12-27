#include "common/frontend/screens/fepitchereffect.h"

#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"

// The parts are found when the screen comes up.
cFEPitcherEffect::cFEPitcherEffect(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Writes how the pitcher took the visit, beside the logo of his club.
void cFEPitcherEffect::OnEnter() {
    cFEMenuScreen::OnEnter();
    cInGameState* game = GetSceneAt(0)->GetRoster();
    cInGameTeam* team = game->GetTeam(!game->GetBattingSide());
    cFEText* text = Get("PITCHERREACTION", true)->AsText();
    switch (cFESettings::Get()->mData.mMoundVisit) {
    case MOUND_VISIT_NO_EFFECT:
        text->SetTextId(9735);
        break;
    case MOUND_VISIT_POSITIVE:
        text->SetTextId(16481);
        break;
    case MOUND_VISIT_NEGATIVE:
        text->SetTextId(16482);
        break;
    }
    Get("TEAMLOGO", true)->AsShapeList()->SelectTeam(team->GetTeamID(), false);
}
