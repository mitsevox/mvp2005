#include "common/frontend/screens/fepsdoptions.h"

// The rows from top to bottom.
static eFEOption sPsdOptions[] = {OPTION_2F};

// Lets the player leave without a question.
cFEPsdOptions::cFEPsdOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sPsdOptions), sPsdOptions) {}

// Only the title is its own.
void cFEPsdOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(14648);
}
