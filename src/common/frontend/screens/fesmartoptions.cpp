#include "common/frontend/screens/fesmartoptions.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/screens/feunksmartoptions.h"

class DatabaseLocaleResources;
extern DatabaseLocaleResources* lbl_8061977C;

int CheckControllerAvailable(int slot, int checkMode);

// A line of the language file.
extern "C" unsigned short* fn_80090880(DatabaseLocaleResources* resources, int textId);
// Makes a shape as wide as a line of text.
extern "C" void fn_800DD204(cFEText* text, cFEShape* shape);
// Whether the screen about an unplugged controller looks at every controller.
extern "C" void fn_801389A4(cFEScreen* screen, bool playersOnly);
// Whether a controller can shake.
extern "C" int fn_802D7D64(int pad);

// Makes the rows. They live as long as the screens of the layout.
cFESmartOptions::cFESmartOptions(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer, bool askBeforeLeaving,
                                 int popupText, int rowCount, const eFEOption* options)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer),
      mAskBeforeLeaving(askBeforeLeaving), mPopupText(popupText), mCheckRows(false),
      mChanged(false), mGrid(0), mNavBar(0), mPopup(0), mMaxRows(rowCount), mRowCount(rowCount),
      mOptions(options), mRows(0), mPlayersOnly(false) {
    mPads[0] = 5;
    mPads[1] = 5;
    cMemHeap* heap = cFEManager::Get()->GetScreenHeap();
    mRows = new (heap) cFEOptionRow*[rowCount];
    for (int i = 0; i < mMaxRows; ++i)
        mRows[i] = cFEOptionRows::Get()->Create(mOptions[i]);
}

// Deletes the rows, which can then no longer be found.
cFESmartOptions::~cFESmartOptions() {
    for (int i = 0; i < mMaxRows; ++i)
        delete mRows[i];
    delete[] mRows;
    cFEOptionRows::Get()->Clear();
}

// Finds the table of rows when it is first asked for.
cFEGridGroup* cFESmartOptions::GetGrid() {
    if (!mGrid)
        mGrid = Get("CELL", true)->AsGridGroup();
    return mGrid;
}

// Finds the navigation bar when it is first asked for.
cFENavBar* cFESmartOptions::GetNavBar() {
    if (!mNavBar)
        mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    return mNavBar;
}

// Finds the box that asks questions when it is first asked for.
cFEPopup* cFESmartOptions::GetPopup() {
    if (!mPopup)
        mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    return mPopup;
}

// Writes the title and its shadow, and fits the shape behind them.
void cFESmartOptions::SetTitle(int textId) {
    cFEText* title = Get("TITLE", true)->AsText();
    const unsigned short* text = fn_80090880(lbl_8061977C, textId);
    title->SetText(text);
    Get("TITLETEXTDROP", true)->AsText()->SetText(text);
    fn_800DD204(title, Get("SH1", true)->AsShape());
}

// A row by its place in the menu.
cFEOptionRow* cFESmartOptions::GetRow(int row) {
    return mRows[row];
}

// Looks through all rows.
cFEOptionRow* cFESmartOptions::FindRow(eFEOption option) {
    for (int i = 0; i < mRowCount; ++i) {
        cFEOptionRow* row = GetRow(i);
        if (row->mOption == option)
            return row;
    }
    return 0;
}

// Each row reads its own option.
void cFESmartOptions::LoadRows() {
    for (int i = 0; i < mRowCount; ++i)
        GetRow(i)->Load();
}

// Each row changes its own option.
void cFESmartOptions::StoreRows() {
    for (int i = 0; i < mRowCount; ++i)
        GetRow(i)->Store();
}

// Points the rows at the saved settings for as long as it takes.
void cFESmartOptions::LoadSavedRows() {
    cGameSettings* settings = cFEOptionRow::sSettings;
    cFEOptionRow::sSettings = lbl_8061930C->GetSavedGameOptions();
    LoadRows();
    cFEOptionRow::sSettings = settings;
}

// Points the rows at the saved settings for as long as it takes.
void cFESmartOptions::StoreSavedRows() {
    cGameSettings* settings = cFEOptionRow::sSettings;
    cFEOptionRow::sSettings = lbl_8061930C->GetSavedGameOptions();
    StoreRows();
    cFEOptionRow::sSettings = settings;
}

// All rows know their place before the first one is written: some look for others.
void cFESmartOptions::RefreshRows() {
    int i;
    for (i = 0; i < mRowCount; ++i)
        GetRow(i)->mRow = i;
    for (i = 0; i < mRowCount; ++i)
        GetRow(i)->Refresh();
}

// Every controller can use the screen to begin with.
void cFESmartOptions::Init() {
    cFEMenuScreen::Init();
    SetPlayersOnly(false);
}

// Shows the options as they are saved with the user's data, unless the way here says to show those
// of the game. Changes go to the game's settings in both cases.
void cFESmartOptions::OnEnter() {
    cFEMenuScreen::OnEnter();
    GetGrid();
    GetNavBar();
    GetPopup();
    GetGrid()->SetTableSize(mRowCount, 0);
    GetGrid()->Init();
    cFEOptionRow::sGrid = GetGrid();
    RefreshRows();
    if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_DO_NOT_RETRIEVE_FROM_DB) {
        cFEOptionRow::sSettings = lbl_806192E0->mGames[0]->mSettings;
        LoadRows();
    } else {
        LoadSavedRows();
        cFEOptionRow::sSettings = lbl_806192E0->mGames[0]->mSettings;
    }
    GetNavBar()->Attach(this);
    GetNavBar()->Add(1, 6667);
    GetNavBar()->Add(0, 8161);
    mWaitFrames = 0;
    mWorkDone = false;
}

// Keeps the changes and goes on to the next screen.
bool cFESmartOptions::OnAccept(int pad) {
    if (IsPadAllowed(pad) == true) {
        StoreRows();
        if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SAVE_TO_DB_ON_ACCEPT)
            StoreSavedRows();
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// Goes back, but asks first when something was changed.
bool cFESmartOptions::OnBack(int pad) {
    if (IsPadAllowed(pad)) {
        if (mAskBeforeLeaving && mChanged) {
            GetPopup()->Set(this, OnPopup, CanBackOut, mPopupText, 2, -1, 1, 1001, 1000, 0, 0, 0,
                            0);
            GetPopup()->Open();
        } else {
            cFEScreenName name;
            name = "BACK";
            cFEManager::Get()->GoToScreen(name, this);
        }
    }
    return true;
}

// The table of rows goes with the screen.
void cFESmartOptions::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    GetGrid()->SetHighlighted(enabled);
}

// Passes the arrow on to the row it belongs to.
void cFESmartOptions::OnSpin(cFESpinGroup* spin, bool next) {
    for (int i = 0; i < mRowCount; ++i) {
        if (GetRow(i)->GetSpinGroup() == spin) {
            cFEOptionRow* row = GetRow(i);
            row->OnSpin(next);
            row->OnChanged();
            OnRowChanged(i);
            mChanged = true;
        }
    }
}

// Goes back if the player does not mind losing the changes.
void cFESmartOptions::OnPopup(int choice, cFEMenuScreen* screen) {
    switch (choice) {
    case 0:
        break;
    case 1: {
        ((cFESmartOptions*)screen)->OnDiscard();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name, screen);
        break;
    }
    }
}

// Moves up in the menu.
bool cFESmartOptions::OnUp(int pad) {
    if (IsPadAllowed(pad))
        GetGrid()->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFESmartOptions::OnUpReleased(int pad) {
    if (IsPadAllowed(pad))
        GetGrid()->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFESmartOptions::OnDown(int pad) {
    if (IsPadAllowed(pad))
        GetGrid()->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFESmartOptions::OnDownReleased(int pad) {
    if (IsPadAllowed(pad))
        GetGrid()->OnDownReleased();
    return true;
}

// Turns the choice in the selected row back.
bool cFESmartOptions::OnLeft(int pad) {
    if (IsPadAllowed(pad) && MayChange(pad))
        GetGrid()->GetSelectedCell()->AsGroup()->Get("SG", true)->AsSpinGroup()->OnPrevious(true);
    return true;
}

// Left was let go: the choice stops turning back.
bool cFESmartOptions::OnLeftReleased(int pad) {
    if (IsPadAllowed(pad) && MayChange(pad))
        GetGrid()
            ->GetSelectedCell()
            ->AsGroup()
            ->Get("SG", true)
            ->AsSpinGroup()
            ->OnPreviousReleased();
    return true;
}

// Moves the choice in the selected row on.
bool cFESmartOptions::OnRight(int pad) {
    if (IsPadAllowed(pad) && MayChange(pad))
        GetGrid()->GetSelectedCell()->AsGroup()->Get("SG", true)->AsSpinGroup()->OnNext(true);
    return true;
}

// Right was let go: the choice stops moving on.
bool cFESmartOptions::OnRightReleased(int pad) {
    if (IsPadAllowed(pad) && MayChange(pad))
        GetGrid()->GetSelectedCell()->AsGroup()->Get("SG", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Finds the selected row and compares its option with the four of the controllers.
bool cFESmartOptions::MayChangeRow(int pad) {
    cFEGroup* selected = GetGrid()->GetSelectedCell()->AsGroup();
    for (int i = 0; i < mRowCount; ++i) {
        cFEOptionRow* row = GetRow(i);
        if (row->GetGroup() == selected) {
            for (int option = OPTION_RUMBLE_1; option <= OPTION_RUMBLE_4; ++option) {
                if (row->mOption == option && pad != option - OPTION_RUMBLE_1)
                    return false;
            }
        }
    }
    return true;
}

// Any controller, unless only those of the players count.
bool cFESmartOptions::IsPadAllowed(int pad) {
    if (mPlayersOnly && pad != mPads[1] && pad != mPads[0])
        return false;
    return true;
}

// Some screens leave the check out.
bool cFESmartOptions::MayChange(int pad) {
    if (!mCheckRows || MayChangeRow(pad))
        return true;
    return false;
}

// The box has been drawn by then.
void cFESmartOptions::OnWaitFrame(cFEMenuScreen* screen) {
    cFESmartOptions* options = (cFESmartOptions*)screen;
    if (++options->mWaitFrames > 20)
        options->DoWork();
}

// Looks at each of the four controllers.
void cFESmartOptions::UpdateRumbleRows() {
    for (int option = OPTION_RUMBLE_1; option <= OPTION_RUMBLE_4; ++option) {
        int pad = option - OPTION_RUMBLE_1;
        if (!CheckControllerAvailable(pad, 0) || !fn_802D7D64(pad))
            FindRow((eFEOption)option)->GetGroup()->SetEnabled(false);
        else
            FindRow((eFEOption)option)->GetGroup()->SetEnabled(true);
    }
}

// The screen about an unplugged controller goes by the same rule.
void cFESmartOptions::SetPlayersOnly(bool playersOnly) {
    cFEScreen* unplugged = cFEManager::Get()->FindScreen("UNPLUGGEDCTRL");
    if (unplugged)
        fn_801389A4(unplugged, playersOnly);
    mPlayersOnly = playersOnly;
    if (playersOnly) {
        cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
        mPads[1] = settings->mControllerSlots[0];
        mPads[0] = settings->mControllerSlots[1];
    } else {
        mPads[1] = 5;
        mPads[0] = 5;
    }
}

// Nothing more to do than for any menu of options.
void cFEUnkSmartOptions::OnEnter() {
    cFESmartOptions::OnEnter();
}
