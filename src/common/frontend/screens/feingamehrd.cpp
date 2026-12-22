#include "common/frontend/screens/feingamehrd.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feelement.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "gc/exception/gameloop.h"

// The short name of a position on the field.
extern "C" const char* fn_800E5F38(int position);

// The base does the work.
cFEIngameHrd::cFEIngameHrd(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMiniGameHud(name, visible, enabled, x, y, width, height, layer) {}

// Both batters with their teams and what they have hit.
void cFEIngameHrd::OnEnter() {
    cFEMiniGameHud::OnEnter();
    cFESettings::Get()->mData.mController = -1;
    cTPScene* first = gGameLoop->mScenes[0];
    ShowBatter(first, Get("HRGAMEPLAY", true)->AsGroup()->Get("PLAYER1", true)->AsGroup());
    ShowMatchup(first, Get("HRDMATCHUP", true)->AsGroup()->Get("PLAYER1", true)->AsGroup());
    cTPScene* second = gGameLoop->mScenes[1];
    ShowBatter(second, Get("HRGAMEPLAY", true)->AsGroup()->Get("PLAYER2", true)->AsGroup());
    ShowMatchup(second, Get("HRDMATCHUP", true)->AsGroup()->Get("PLAYER2", true)->AsGroup());
    SetOwnId(cFESettings::Get()->mData.mController);
}

// The screen shows only while neither scene plays a script.
void cFEIngameHrd::Update() {
    cFEMiniGameHud::Update();
    cTPScene* first = gGameLoop->mScenes[0];
    cTPScene* second = gGameLoop->mScenes[1];
    if (first->GetLayerPlayback(1)->GetPlaybackActive() ||
        second->GetLayerPlayback(1)->GetPlaybackActive())
        SetVisible(false);
    else
        SetVisible(true);
}

// The batter before the showdown: his team, his picture and his average and home runs.
void cFEIngameHrd::ShowMatchup(cTPScene* scene, cFEGroup* group) {
    char text[100] = "";
    cInGameTeam* team =
        scene->mBackend->mGame.GetState()->GetTeam(scene->mBackend->GetBattingSide());
    cPlayer* batter = scene->GetCurrentBatter();
    group->Get("TEAMLOGO", true)->AsShapeList()->SelectTeam(team->mRecord.mKey, false);
    sprintf(text, "%04d", batter->Get(PLAYERATTRIB_PHOTO));
    group->Get("SH1", true)->AsShape()->SetTexture(text, true);
    cFEGroup* player = group->Get("PLAYER", true)->AsGroup();
    ShowPlayerName(batter, player, "NAME", false);
    int position = batter->Get(PLAYERATTRIB_PRIMARY_POSITION);
    player->Get("POSITION", true)->AsText()->SetText(fn_800E5F38(position));
    ShowJerseyNumber(batter, player, "NUMBER");
    cFEGroup* stats = group->Get("STATS2", true)->AsGroup();
    stats->Get("LABEL1", true)->AsText()->SetTextId(6507);
    ShowHomeRuns(batter, stats, "STAT1");
    stats->Get("LABEL2", true)->AsText()->SetTextId(6506);
    ShowBattingAverage(batter, scene, stats, "STAT2", 0);
}

// The batter's name, position and number during the showdown.
void cFEIngameHrd::ShowBatter(cTPScene* scene, cFEGroup* group) {
    cPlayer* batter = scene->GetCurrentBatter();
    cFEGroup* player = group->Get("PLAYER", true)->AsGroup();
    ShowPlayerName(batter, player, "NAME", true);
    int position = batter->Get(PLAYERATTRIB_PRIMARY_POSITION);
    player->Get("POSITION", true)->AsText()->SetText(fn_800E5F38(position));
    ShowJerseyNumber(batter, player, "NUMBER");
}

// Nothing of its own.
void cFEIngameHrd::OnLeave() {}
