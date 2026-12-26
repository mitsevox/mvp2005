#include "common/frontend/screens/felinescorepopup.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fefticker.h"
#include "common/audio/audio.h"
#include "common/calendar.h"

#include <stdio.h>

// It is not seen until it is opened.
cFELineScorePopup::cFELineScorePopup(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, false, false, x, y, width, height, layer) {
    mScore = 0;
    mAway = 0;
    mHome = 0;
    mOnClose = 0;
    mOwner = 0;
}

// Finds the parts of the layout.
void cFELineScorePopup::Init() {
    cFEMenuScreen::Init();
    mScore = Get("CELL", true)->AsGridGroup();
    mAway = Get("AWAY", true)->AsGroup();
    mHome = Get("HOME", true)->AsGroup();
}

// Shows a game: its day, the score by innings and the runs of both clubs. The screen behind cannot
// be used meanwhile, and the news ticker stands still.
void cFELineScorePopup::Open(cFEMenuScreen* owner, unsigned int game, int array,
                             CloseFunction onClose) {
    cDatabaseTableManager* database = gDatabase;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->Add(3, 10199, 0);
    mOnClose = onClose;
    mOwner = owner;
    int homeRuns = database->GetGameRuns(game, TEAM_HOME, array);
    int awayRuns = database->GetGameRuns(game, TEAM_AWAY, array);
    PackedCalendarDate date = GetDayDate(database->GetGameDay(game, array));
    ShowResults(mScore, &game, 1, array, FERESULT_LOGOS);
    unsigned short dateText[32];
    FormatDate(&date, dateText, FEDATE_WEEKDAY);
    Get("DATE", true)->AsText()->SetText(dateText);
    char text[16];
    sprintf(text, "%d", homeRuns);
    GetPath("HOME/SCORE")->AsText()->SetText(text);
    sprintf(text, "%d", awayRuns);
    GetPath("AWAY/SCORE")->AsText()->SetText(text);
    if (mOwner)
        mOwner->SetEnabled(false);
    SetEnabled(true);
    SetVisible(true);
    cFEFTicker* ticker = (cFEFTicker*)cFEManager::Get()->FindScreen("FTICKER");
    if (ticker)
        ticker->SetStopped(1);
}

// Goes back to the screen behind, if the popup is open, and lets the news ticker run.
void cFELineScorePopup::Close() {
    if (mOnClose) {
        FrontendAudio::Get()->Play(160);
        if (mOwner)
            mOwner->SetEnabled(true);
        mOnClose(mOwner);
        mOnClose = 0;
        mOwner = 0;
        SetEnabled(false);
        SetVisible(false);
        cFEFTicker* ticker = (cFEFTicker*)cFEManager::Get()->FindScreen("FTICKER");
        if (ticker)
            ticker->SetStopped(0);
    }
}

// Both buttons of the bar close the popup.
void cFELineScorePopup::OnNavBar(int command, int pad) {
    if (!command)
        Close();
}

// The popup does not use this.
bool cFELineScorePopup::OnRightClick(cFEElement* element, int cell, int row, int column) {
    return false;
}
