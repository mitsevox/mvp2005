#include "common/frontend/simyearsubmenu.h"

#include "common/frontend/screens/fedebugactions.h"

// How often the rosters are written to a file while the seasons are played.
enum eDumpSpan { DUMPSPAN_NONE, DUMPSPAN_DAY, DUMPSPAN_MONTH, DUMPSPAN_YEAR, NUM_DUMPSPANS };

extern const char* sDumpSpanNames[NUM_DUMPSPANS];

extern int gDumpSpan; // the eDumpSpan that was chosen; nothing reads it

// Opens the page at its first line.
void cSimLogSubMenu::Enter() {
    cMenuPages::Enter();
}

// Does nothing: the lines have been read already.
void cSimLogSubMenu::Leave() {}

// Takes over a number that was changed.
void cSimLogSubMenu::HandleButton(int button) {
    cMenuPages::HandleButton(button);
    if (button == MENU_DECREASE || button == MENU_INCREASE) {
        if (mItems[mCurrent] == &mYears) {
            gSimYearCount = mYears.GetValue();
        } else if (mItems[mCurrent] == &mDumpSpan) {
            gDumpSpan = mDumpSpan.GetChoice();
            if (gDumpSpan < DUMPSPAN_NONE || gDumpSpan > DUMPSPAN_YEAR)
                gDumpSpan = DUMPSPAN_NONE;
        }
    }
}

// Fills the page.
cSimLogSubMenu::cSimLogSubMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mSimYear("Sim Year", SimYears),
      mYears("Number of Sim Years", 1, 1, 0, 100),
      mDumpSpan("Time span between roster dumps", sDumpSpanNames, NUM_DUMPSPANS, DUMPSPAN_NONE) {
    AddItem(&mSimYear);
    gSimDateLabel = &mSimYear;
    AddItem(&mYears);
    AddItem(&mDumpSpan);
}

// Opens the page at its first line.
void cOwnerSimSubMenu::Enter() {
    cMenuPages::Enter();
}

// Does nothing: the line has been read already.
void cOwnerSimSubMenu::Leave() {}

// Takes over the number of seasons when it was changed.
void cOwnerSimSubMenu::HandleButton(int button) {
    cMenuPages::HandleButton(button);
    if ((button == MENU_DECREASE || button == MENU_INCREASE) && mItems[mCurrent] == &mYears)
        gSimYearCount = mYears.GetValue();
}

// Fills the page.
cOwnerSimSubMenu::cOwnerSimSubMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mSimYear("Sim Year", SimYears),
      mYears("Number of Sim Years", 1, 1, 0, 100) {
    AddItem(&mSimYear);
    gOwnerSimDateLabel = &mSimYear;
    AddItem(&mYears);
}
