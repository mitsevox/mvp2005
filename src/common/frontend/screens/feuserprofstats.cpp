#include "common/frontend/screens/feuserprofstats.h"

#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEUserProfStats::cFEUserProfStats(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mStats = 0;
    mSpin = 0;
}

// Offers the way back, finds the table and fills it.
void cFEUserProfStats::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    mStats = Get("STATS", true)->AsGridGroup();
    mSpin = mStats->Get("SG1", true)->AsSpinGroup();
    UpdateStats();
}

// Leaves the screen.
bool cFEUserProfStats::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in the table of statistics.
bool cFEUserProfStats::OnUp(int pad) {
    mStats->OnUp();
    return true;
}

// Up was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnUpReleased(int pad) {
    mStats->OnUpReleased();
    return true;
}

// Moves down in the table of statistics.
bool cFEUserProfStats::OnDown(int pad) {
    mStats->OnDown();
    return true;
}

// Down was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnDownReleased(int pad) {
    mStats->OnDownReleased();
    return true;
}

// Moves left in the table of statistics.
bool cFEUserProfStats::OnLeft(int pad) {
    mStats->OnLeft();
    return true;
}

// Left was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnLeftReleased(int pad) {
    mStats->OnLeftReleased();
    return true;
}

// Moves right in the table of statistics.
bool cFEUserProfStats::OnRight(int pad) {
    mStats->OnRight();
    return true;
}

// Right was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnRightReleased(int pad) {
    mStats->OnRightReleased();
    return true;
}

// The pointer selects a field of the table.
bool cFEUserProfStats::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mStats) {
        mStats->SetSelection(row, column);
        return true;
    }
    return false;
}

// Fills the table: a column for each profile, with its games and wins, all of them, those against
// the computer and those in the playoffs, and what else it has done.
void cFEUserProfStats::UpdateStats() {
    unsigned short label[9];
    char text[400];
    int columns[MAX_PROFILES];
    int values[NUM_STATS];
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int count = database->GetStoredRowCount();
    mStats->SetRowCount(NUM_STATS + 1, false);
    mStats->SetColumnCount(count + 1, false);
    mStats->Init();
    mStats->SetCellValue(0, 0, 3109, FEELEMENT_TEXT);
    mStats->SetCellValue(1, 0, 16731, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(2, 0, 16732, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(3, 0, 16733, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(4, 0, 16740, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(5, 0, 16741, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(6, 0, 16742, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(7, 0, 16734, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(8, 0, 16735, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(9, 0, 16736, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(10, 0, 16738, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(11, 0, 16739, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(12, 0, 16743, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(13, 0, 16744, FEELEMENT_TEXT_BUTTON);
    mStats->SetCellValue(14, 0, 16745, FEELEMENT_TEXT_BUTTON);
    if ((int)count <= mStats->GetCellColumnCount() - 1)
        mSpin->SetVisible(false);
    if (count) {
        ListColumns(columns, count);
        for (unsigned int i = 0; i < count; i++) {
            int profile = columns[i] - 1;
            database->CopyRowLabel(profile, label, 9);
            mStats->SetCellText(0, columns[i], label, FEELEMENT_TEXT);
            values[0] = database->GetRowColumn(profile, PROFILE_GAMES);
            values[1] = database->GetRowColumn(profile, PROFILE_WINS);
            values[3] = database->GetRowColumn(profile, PROFILE_COMPUTER_GAMES);
            values[4] = database->GetRowColumn(profile, PROFILE_COMPUTER_WINS);
            values[6] = database->GetRowColumn(profile, PROFILE_PLAYOFF_GAMES);
            values[7] = database->GetRowColumn(profile, PROFILE_PLAYOFF_WINS);
            values[9] = database->GetRowColumn(profile, PROFILE_NO_HITTERS);
            values[10] = database->GetRowColumn(profile, PROFILE_SHUTOUTS);
            values[11] = database->GetRowColumn(profile, PROFILE_PERFECT_GAMES);
            values[12] = database->GetRowSectionCount(profile, 2);
            values[13] = database->GetRowSectionCount(profile, 0);
            for (int row = 1; row <= NUM_STATS; row++) {
                int kind = row - 1;
                switch (kind) {
                case 2:
                    if (values[0] > 0)
                        sprintf(text, "%.4f", (float)values[1] / values[0]);
                    else
                        sprintf(text, "N/A");
                    mStats->SetCellText(row, columns[i], text, FEELEMENT_TEXT);
                    break;
                case 5:
                    if (values[3] > 0)
                        sprintf(text, "%.4f", (float)values[4] / values[3]);
                    else
                        sprintf(text, "N/A");
                    mStats->SetCellText(row, columns[i], text, FEELEMENT_TEXT);
                    break;
                case 8:
                    if (values[6] > 0)
                        sprintf(text, "%.4f", (float)values[7] / values[6]);
                    else
                        sprintf(text, "N/A");
                    mStats->SetCellText(row, columns[i], text, FEELEMENT_TEXT);
                    break;
                default:
                    sprintf(text, "%d", values[kind]);
                    mStats->SetCellText(row, columns[i], text, FEELEMENT_TEXT);
                    break;
                }
            }
        }
    }
    mStats->SetHighlighted(true);
}

// The columns that the profiles get, in their order: the first one has the titles.
void cFEUserProfStats::ListColumns(int* columns, int count) {
    for (int i = 0; i < MAX_PROFILES; i++)
        columns[i] = i + 1;
}
