#include "common/frontend/screens/fedueloptions.h"

// The rows from top to bottom.
static eFEOption sDuelOptions[] = {OPTION_30};

// Lets the player leave without a question.
cFEDuelOptions::cFEDuelOptions(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sDuelOptions), sDuelOptions) {}

// Only the title is its own.
void cFEDuelOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(14649);
}
