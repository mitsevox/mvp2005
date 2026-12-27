#include "common/frontend/screens/fedefensivepos.h"

#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

// The parts are found when the screen comes up.
cFEDefensivePos::cFEDefensivePos(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// The fielders stay the same for as long as the screen is up.
void cFEDefensivePos::OnEnter() {
    cFEMenuScreen::OnEnter();
    ShowFielders();
}

// The faces may still be on their way. From here on only two pictures are loaded at a time.
void cFEDefensivePos::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
    cOnDemandManager::Get()->StoreFileLimit(2);
}

// Writes the name and the position of each fielder and loads all nine faces at once.
void cFEDefensivePos::ShowFielders() {
    const char* groups[] = {"PITCHERINFO", "CATCHERINFO", "FIRSTINFO",  "SECONDINFO", "THIRDINFO",
                            "SHORTINFO",   "LEFTINFO",    "CENTERINFO", "RIGHTINFO"};
    int side = !GetSceneAt(0)->GetRoster()->GetBattingSide();
    int count = NUM_LINEUP_SPOTS;
    cOnDemandManager::Get()->SetFileLimit(count);
    int first = POSITION_PITCHER;
    for (int i = 0; i < count; ++i) {
        // FAKEMATCH: *& keeps the first position, a 0, in a register that is added each time.
        int position = i + *&first;
        cFEGroup* group = Get(groups[position], true)->AsGroup();
        cPlayer* player = GetSceneAt(0)->GetLineupPlayer(side, position);
        ShowPlayerName(player, group, "NAME", true);
        cOnDemandManager::Get()->LoadFace(group->Get("FACE", true)->AsShape(), player);
        group->Get("POSITION", true)->AsText()->SetText(GetLineupPositionName(position));
    }
}
