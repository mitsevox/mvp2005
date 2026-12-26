#include "common/frontend/screens/febackground.h"

// Nothing to set up beyond any other menu screen.
cFEBackground::cFEBackground(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
}
