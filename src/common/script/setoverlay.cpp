#include "common/script/setoverlay.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/script/scriptcommandcontext.h"

// The overlays a script can show.
const char* gOverlayNames =
    "NONE,BATTER_INTRO,STARTING_PITCHER,RELIEF_PITCHER,HOME_BULLPEN,AWAY_BULLPEN,ON_DECK_BATTER,"
    "GAME_STATUS,TEAMS_MATCHUP,STANDINGS,AWAY_BATTING_LINEUP,HOME_BATTING_LINEUP,"
    "DEFENSIVE_ALIGNMENT_INTRO,DUE_UP,AUTO_REPLAY_ENTER,AUTO_REPLAY_EXIT,CHARGE_MOUND,"
    "TOGGLE_MANAGER_ARGUMENT_METER,MOUND_VISIT_POSITIVE,MOUND_VISIT_NO_EFFECT,MOUND_VISIT_NEGATIVE,";

// The first overlay choice represents no overlay.
cSetOverlay::cSetOverlay() : cScriptCommand(0xAC7B7956), mOverlay(0)
{
}

// Registers the overlay selector and the text used to label it.
void cSetOverlay::Register()
{
    AddEnum("Overlay", &mOverlay, gOverlayNames, 0);
    AddString("ScriptInfo", 0, 0, "Overlay");
}

// Shows the selected overlay, unless the script plays on the scene's back layer.
void cSetOverlay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cScriptPlayback* playback = context->mPlayback;
    if (playback != context->mScene->GetLayerPlayback(cSceneBase::kJumboLayer))
        cOverlayManager::sManager->ShowOverlay(mOverlay);
}

// Allocates an overlay command from the game heap.
cTunables* cSetOverlay::Create()
{
    return new (cMemHeap::sMain) cSetOverlay;
}
