#include "common/frontend/simyearsubmenu.h"

// Plays the seasons.
extern "C" void fn_80440210(void);

// The lines "Sim Year" of the two pages. They show the date while the seasons are played.
extern cMenuAction* gSimYearAction;
extern cMenuAction* gOwnerSimYearAction;

// How often the rosters are written to a file while the seasons are played.
enum eDumpSpan { DUMPSPAN_NONE, DUMPSPAN_DAY, DUMPSPAN_MONTH, DUMPSPAN_YEAR, NUM_DUMPSPANS };

extern const char* sDumpSpanNames[NUM_DUMPSPANS];

extern int gDumpSpan; // the eDumpSpan that was chosen; nothing reads it
extern int gNumSimYears; // how many seasons to play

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
            gNumSimYears = mYears.GetValue();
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
      mSimYear("Sim Year", fn_80440210),
      mYears("Number of Sim Years", 1, 1, 0, 100),
      mDumpSpan("Time span between roster dumps", sDumpSpanNames, NUM_DUMPSPANS, DUMPSPAN_NONE) {
    AddItem(&mSimYear);
    gSimYearAction = &mSimYear;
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
    if (button == MENU_DECREASE || button == MENU_INCREASE) {
        if (mItems[mCurrent] == &mYears)
            gNumSimYears = mYears.GetValue();
    }
}

// Fills the page.
cOwnerSimSubMenu::cOwnerSimSubMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mSimYear("Sim Year", fn_80440210),
      mYears("Number of Sim Years", 1, 1, 0, 100) {
    AddItem(&mSimYear);
    gOwnerSimYearAction = &mSimYear;
    AddItem(&mYears);
}
