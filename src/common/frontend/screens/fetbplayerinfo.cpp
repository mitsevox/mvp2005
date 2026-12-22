#include "common/frontend/screens/fetbplayerinfo.h"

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

// Has nothing of its own to do each frame.
void cFETbPlayerInfo::Update() {
    cFEMenuScreen::Update();
}
