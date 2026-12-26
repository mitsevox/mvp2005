#include "common/frontend/screens/fetbplayerinfo.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"

// Starts with nothing looked up or chosen.
cFETbPlayerInfo::cFETbPlayerInfo(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mName = 0;
    mFace = 0;
    mStats = 0;
    mContract = 0;
    mInfoGroup = 0;
    mContractInfo = 0;
    mTeamLogo = 0;
}

// Finds the elements of the panel, which may sit in a group that slides in from the left, and hides
// the panel until there is a player to show.
void cFETbPlayerInfo::Init() {
    cFEMenuScreen::Init();
    cFEElement* element = FindPath("ANIMFROMLEFT1");
    cFEGroup* root;
    if (element)
        root = GetPath("ANIMFROMLEFT1")->AsGroup();
    else
        root = this;
    mName = root->GetPath("NAME")->AsText();
    mFace = root->GetPath("FACE")->AsShape();
    mStats = root->GetPath("STATS")->AsGridGroup();
    mContract = root->GetPath("CONTRACT")->AsGroup();
    mInfoGroup = root->GetPath("INFOGROUP")->AsGroup();
    mContractInfo = mContract->Get("CONTRACTINFO", true)->AsText();
    mTeamLogo = root->GetPath("TEAMLOGO")->AsShapeList();
    mFace->SetVisible(false);
    Hide();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading pictures.
void cFETbPlayerInfo::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Has nothing of its own to do each frame.
void cFETbPlayerInfo::Update() {
    cFEMenuScreen::Update();
}

// Shows or hides a part of the panel, if the layout has it.
void cFETbPlayerInfo::SetElementVisible(cFEElement* element, bool visible) {
    if (element)
        element->SetVisible(visible);
}

// Hides the panel.
void cFETbPlayerInfo::Hide() {
    SetVisible(false);
}
