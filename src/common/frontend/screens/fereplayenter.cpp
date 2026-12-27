#include "common/frontend/screens/fereplayenter.h"

#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/feshapelist.h"

// The wipe is found when the screen comes up.
cFEReplayEnter::cFEReplayEnter(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mWipe(0) {}

// The logo is that of the side at bat when it gained by the play, otherwise that of the other side.
void cFEReplayEnter::OnEnter() {
    cFEMenuScreen::OnEnter();
    cTPScene* scene = GetSceneAt(0);
    cBackend* backend = scene->mBackend;
    int side = scene->DidBattingSideGain() ? 3 : 4;
    side = scene->GetSide(side);
    cInGameTeam* team = backend->mGame.GetState()->GetTeam(side);
    const char* name;
    if (side == TEAM_HOME)
        name = "ALL/HOMELOGO";
    else
        name = "ALL/AWAYLOGO";
    cFEShapeList* logo = GetPath(name)->AsShapeList();
    logo->SelectTeam(team->mRecord.mKey, false);
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        ShowTeam(child, team->mRecord.mKey);
    mWipe = FindAnim("ENTER");
}

// Every list of team pictures in an element shows the team, however deep it sits.
void cFEReplayEnter::ShowTeam(cFEElement* element, int team) {
    if (element->mType == FEELEMENT_SHAPE_LIST) {
        if (team)
            element->AsShapeList()->SelectTeam(team, false);
    } else if (element->mType == FEELEMENT_GROUP || element->mType == FEELEMENT_GRID_GROUP) {
        for (cFEElement* child = ((cFEGroup*)element)->mFirstChild; child;
             child = child->mNextSibling)
            ShowTeam(child, team);
    }
}

// The replay starts once the wipe has run.
void cFEReplayEnter::Update() {
    cFEMenuScreen::Update();
    if (!mWipe->mPlaying) {
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}
