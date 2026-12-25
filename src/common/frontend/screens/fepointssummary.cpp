#include "common/frontend/screens/fepointssummary.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/mvppoints.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "realcore/realstd/ustr.h"

#include <string.h>
#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEPointsSummary::cFEPointsSummary(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mPoints = 0;
    mInfo = 0;
    mTotals = 0;
}

// Shows the points of the first profile that has some, and tells the user once how many there are
// in all.
void cFEPointsSummary::OnEnter() {
    unsigned short text[1000];
    cFEMenuScreen::OnEnter();
    cSeason* season = cSeason::Get();
    int total = 0;
    season->mData.mPoints->DropEmpty();
    for (int i = 0; i < cSeasonPoints::NUM_PROFILES; i++) {
        if (season->GetPoints()->mProfiles[i].mIsUsed)
            total += season->GetPoints()->mProfiles[i].mTotal
                     * (season->GetPoints()->mProfiles[i].mDifficulty + 1);
    }
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(0, 6669, COMMAND_ACCEPT);
    navBar->Add(3, 16306, COMMAND_SPEND);
    mProfile = season->GetPoints()->FindUsed();
    mPoints = Get("POINTS", true)->AsGridGroup();
    mInfo = Get("INFO", true)->AsGridGroup();
    mTotals = Get("TOTALS", true)->AsGridGroup();
    if (season->GetPoints()->CountUsed() > 1)
        mInfo->Get("SG1", true)->AsSpinGroup()->SetVisible(true);
    else
        mInfo->Get("SG1", true)->AsSpinGroup()->SetVisible(false);
    ShowDetails(1);
    USTR_sprintf(text, lbl_8061977C->GetText(18563), total);
    if (!season->GetPoints()->mWasShown) {
        popup->SetReward(this, OnTotalAnswer, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0,
                         0, 0);
        popup->SetOpenSound(1);
        popup->Open();
        season->GetPoints()->mWasShown = 1;
    }
}

// Moves up in the list of points and shows what they were given for.
bool cFEPointsSummary::OnUp(int pad) {
    mPoints->OnUp();
    ShowDetails(0);
    return true;
}

// Up was let go: the list of points stops scrolling.
bool cFEPointsSummary::OnUpReleased(int pad) {
    mPoints->OnUpReleased();
    return true;
}

// Moves down in the list of points and shows what they were given for.
bool cFEPointsSummary::OnDown(int pad) {
    mPoints->OnDown();
    ShowDetails(0);
    return true;
}

// Down was let go: the list of points stops scrolling.
bool cFEPointsSummary::OnDownReleased(int pad) {
    mPoints->OnDownReleased();
    return true;
}

// Goes back to the profile before that has points.
bool cFEPointsSummary::OnLeft(int pad) {
    if (cSeason::Get()->GetPoints()->CountUsed() > 1) {
        mInfo->OnLeft();
        do {
            mProfile--;
            if (mProfile < 0)
                mProfile = cSeason::Get()->GetPoints()->GetProfileCount() - 1;
        } while (!cSeason::Get()->GetPoints()->mProfiles[mProfile].mIsUsed);
        ShowDetails(1);
    }
    return true;
}

// Left was let go: the list below stops scrolling.
bool cFEPointsSummary::OnLeftReleased(int pad) {
    mInfo->OnLeftReleased();
    return false;
}

// Goes on to the next profile that has points.
bool cFEPointsSummary::OnRight(int pad) {
    if (cSeason::Get()->GetPoints()->CountUsed() > 1) {
        mInfo->OnRight();
        do {
            mProfile++;
            if (mProfile >= cSeason::Get()->GetPoints()->GetProfileCount())
                mProfile = 0;
        } while (!cSeason::Get()->GetPoints()->mProfiles[mProfile].mIsUsed);
        ShowDetails(1);
    }
    return true;
}

// Right was let go: the list below stops scrolling.
bool cFEPointsSummary::OnRightReleased(int pad) {
    mInfo->OnRightReleased();
    return false;
}

// The pointer clicked an arrow beside the name: goes to another profile that has points.
bool cFEPointsSummary::Unk248(cFEElement* element) {
    if (!strcmp(element->mName, "NEXT")) {
        if (cSeason::Get()->GetPoints()->CountUsed() > 1) {
            do {
                mProfile++;
                if (mProfile >= cSeason::Get()->GetPoints()->GetProfileCount())
                    mProfile = 0;
            } while (!cSeason::Get()->GetPoints()->mProfiles[mProfile].mIsUsed);
            ShowDetails(1);
        }
    } else if (!strcmp(element->mName, "PREV")) {
        if (cSeason::Get()->GetPoints()->CountUsed() > 1) {
            do {
                mProfile--;
                if (mProfile < 0)
                    mProfile = cSeason::Get()->GetPoints()->GetProfileCount() - 1;
            } while (!cSeason::Get()->GetPoints()->mProfiles[mProfile].mIsUsed);
            ShowDetails(1);
        }
    }
    return false;
}

// The pointer selects a row.
bool cFEPointsSummary::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mPoints) {
        mPoints->SetRow(row);
        return true;
    }
    return false;
}

// The points have been seen and are forgotten. Goes on: to the next screen, back to the menus, or to
// what the points can buy.
void cFEPointsSummary::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_ACCEPT:
        cSeason::Get()->GetPoints()->Clear();
        if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SAVE_TO_DB_ON_ACCEPT))
            name = "ADV_PSM";
        else if (cFESettings::Get()->IsFranchise())
            name = "ADVANCE";
        else
            name = "ADVANCEMM";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_CANCEL:
        cSeason::Get()->GetPoints()->Clear();
        if (cFESettings::Get()->IsFranchise())
            name = "DYN_MAN";
        else
            name = "CANCEL";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_SPEND:
        cSeason::Get()->GetPoints()->Clear();
        if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SAVE_TO_DB_ON_ACCEPT))
            name = "MYMVP_PSM";
        else
            name = "MYMVP";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
}

// Has nothing of its own to do each frame.
void cFEPointsSummary::Update() {
    cFEMenuScreen::Update();
}

// Shows the points of the profile: the goals it reached, how often, the sum, and what the
// difficulty makes of it. Without isNewProfile only the points beside the visible goals change.
void cFEPointsSummary::ShowDetails(int isNewProfile) {
    char number[256];
    unsigned short format[8];
    unsigned short text[256];
    cSeason* season = cSeason::Get();
    if (isNewProfile) {
        mInfo->SetCellText(0, 0, lbl_8061930C->GetRow(mProfile)->mLabel, FEELEMENT_TEXT);
        mPoints->SetRowCount(season->GetPoints()->mProfiles[mProfile].mGoalCount, false);
        mPoints->SetRow(0);
        mPoints->Init();
        for (int i = 0; i < (int)season->GetPoints()->mProfiles[mProfile].mGoalCount; i++) {
            if (season->GetPoints()->mProfiles[mProfile].mGoals[i].mCount == 1) {
                mPoints->SetCellValue(
                    i, 0, kGoalTextIds[(char)season->GetPoints()->mProfiles[mProfile].mGoals[i].mGoal],
                    FEELEMENT_TEXT_BUTTON);
            } else if (season->GetPoints()->mProfiles[mProfile].mGoals[i].mCount > 1) {
                USTR_frombytes(format, (const unsigned char*)"%s x%d");
                USTR_sprintf(text, format,
                             lbl_8061977C->GetText(
                                 kGoalTextIds[(char)season->GetPoints()->mProfiles[mProfile].mGoals[i].mGoal]),
                             season->GetPoints()->mProfiles[mProfile].mGoals[i].mCount);
                mPoints->SetCellText(i, 0, text, FEELEMENT_TEXT_BUTTON);
            }
        }
        sprintf(number, "%d", season->GetPoints()->mProfiles[mProfile].mTotal);
        mTotals->SetCellText(0, 1, number, FEELEMENT_TEXT);
        sprintf(number, "x%d", season->GetPoints()->mProfiles[mProfile].mDifficulty + 1);
        mTotals->SetCellText(1, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d",
                season->GetPoints()->mProfiles[mProfile].mTotal
                    * (season->GetPoints()->mProfiles[mProfile].mDifficulty + 1));
        mTotals->SetCellText(2, 1, number, FEELEMENT_TEXT);
        USTR_frombytes(format, (const unsigned char*)"%s %s");
        switch (season->GetPoints()->mProfiles[mProfile].mDifficulty) {
        case DIFFICULTY_ROOKIE:
            USTR_sprintf(text, format, lbl_8061977C->GetText(3208), lbl_8061977C->GetText(3316));
            break;
        case DIFFICULTY_PRO:
            USTR_sprintf(text, format, lbl_8061977C->GetText(3209), lbl_8061977C->GetText(3316));
            break;
        case DIFFICULTY_ALLSTAR:
            USTR_sprintf(text, format, lbl_8061977C->GetText(3210), lbl_8061977C->GetText(3316));
            break;
        case DIFFICULTY_MVP:
            USTR_sprintf(text, format, lbl_8061977C->GetText(19818), lbl_8061977C->GetText(3316));
            break;
        }
        mTotals->SetCellText(1, 0, text, FEELEMENT_TEXT);
    }
    if ((int)season->GetPoints()->mProfiles[mProfile].mGoalCount + 1 < mInfo->GetCellRowCount())
        mInfo->SetRowCount(season->GetPoints()->mProfiles[mProfile].mGoalCount + 1, false);
    else
        mInfo->SetRowCount(mInfo->GetCellRowCount(), false);
    for (int row = 0; row < mInfo->GetRowCount() - 1; row++) {
        sprintf(number, "%d",
                season->GetPoints()
                    ->mProfiles[mProfile]
                    .mGoals[row + mPoints->GetFirstVisibleRow()]
                    .mPoints);
        mInfo->SetCellText(row + 1, 0, number, FEELEMENT_TEXT);
    }
    mInfo->SetHighlighted(true);
}
