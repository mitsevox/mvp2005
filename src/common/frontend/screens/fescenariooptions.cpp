#include "common/frontend/screens/fescenariooptions.h"

#include "common/ai/player/player.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/audio/audio.h"

#include <stdlib.h>

// The rows from top to bottom.
static eFEOption sScenarioOptions[] = {
    OPTION_SCENARIO_INNING,    OPTION_SCENARIO_HALF,         OPTION_SCENARIO_OUTS,
    OPTION_SCENARIO_RUNS_1,    OPTION_SCENARIO_RUNS_2,       OPTION_SCENARIO_BATTER,
    OPTION_SCENARIO_RUNNER_1,  OPTION_SCENARIO_RUNNER_2,     OPTION_SCENARIO_RUNNER_3,
    OPTION_SCENARIO_PITCHER_1, OPTION_SCENARIO_STAMINA_1,    OPTION_SCENARIO_PITCHER_2,
    OPTION_SCENARIO_STAMINA_2, OPTION_SCENARIO_OTHER_BATTER, OPTION_SCENARIO_STRIKES,
    OPTION_SCENARIO_BALLS};

// Lets the player leave without a question.
cFEScenarioOptions::cFEScenarioOptions(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sScenarioOptions), sScenarioOptions),
      mFirstPitcher(0), mSecondPitcher(0) {}

// The situation is gone with the menu: the game itself has nine innings.
void cFEScenarioOptions::OnExited() {
    lbl_806192E0->mGames[0]->mSettings->mInningLimit = 9;
    lbl_806192E0->mGames[0]->OnStartOfGame();
}

// Called when the player has read a warning.
void cFEScenarioOptions::OnWarningRead(int choice, cFEMenuScreen* screen) {
    ((cFEScenarioOptions*)screen)->CloseWarning();
}

// Takes the box away and gives the menu back.
void cFEScenarioOptions::CloseWarning() {
    GetPopup()->SetEnabled(false);
    GetPopup()->SetVisible(false);
    SetEnabled(true);
    GetNavBar()->SetEnabled(true);
}
