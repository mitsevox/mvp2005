#include "common/frontend/screens/femgresults.h"

#include "common/frontend/femanager.h"

// The result is found when the screen comes up.
cFEMGResults::cFEMGResults(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mUnk134(0), mEntry(0),
      mList(0) {}

// Nothing of its own to give back.
cFEMGResults::~cFEMGResults() {}

// There is only one way to go.
void cFEMGResults::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
}
