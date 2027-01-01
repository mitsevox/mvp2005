// fehelplayout.cpp: the layout with the help line. See fehelplayout.h.
#include "common/frontend/fehelplayout.h"

// Finds the line among the elements the layout file has just made.
cFEHelpLayout::cFEHelpLayout(const char* name) : cFELayout(name)
{
    cFEElement* element = FindElement("HELPTEXT");
    mHelpText = element ? element->AsText() : 0;
}

// From the last screen to the first, stopping at the first enabled one that used the button.
void cFEHelpLayout::CallFromLastScreen(int pad, ButtonFunction function)
{
    for (int screen = mNumScreens - 1; screen >= 0; --screen) {
        if (mScreens[screen]->IsEnabled() && mScreens[screen]->CallButton(pad, function))
            break;
    }
}
