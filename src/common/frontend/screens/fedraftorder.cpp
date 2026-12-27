#include "common/frontend/screens/fedraftorder.h"

#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/happiness.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEDraftOrder::cFEDraftOrder(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPicks = 0;
    mRoundList = 0;
    mRoundSpin = 0;
    mPlayerInfoBar = 0;
    mTopBar = 0;
    mPopup = 0;
    mIsReview = false;
    mHasRounds = false;
    mShownRounds = 0;
}

// Finds the list of picks and the round in the layout.
void cFEDraftOrder::Init() {
    cFEMenuScreen::Init();
    mPicks = Get("CELL", true)->AsGridGroup();
    mRoundList = Get("ROUND", true)->AsTextList();
    mRoundSpin = Get("ROUNDSG", true)->AsSpinGroup();
}

// Shows the order before a draft, or the picks made so far with a list of the rounds.
void cFEDraftOrder::OnEnter() {
    cFEMenuScreen::OnEnter();
    for (int row = 0; row < mPicks->GetRowCount(); ++row) {
        cFEGroup* cell = mPicks->FindCell(row, 1);
        if (cell) {
            cFEShapeList* logo = cell->AsGroup()->Get("TEAMLOGO", true)->AsShapeList();
            if (logo)
                logo->SetFind(false);
        }
    }
    mIsReview = cFESettings::Get()->GetStamp() == FE_STAMP_REVIEW_DRAFT;
    mAsksBeforeLeaving = !mIsReview && cFESettings::Get()->GetStamp() == FE_STAMP_DRAFT_OVER &&
                         cFESettings::Get()->mData.mStaffDraftMode;
    mIsStaffDraft = !mIsReview && cFESettings::Get()->GetStamp() != FE_STAMP_DRAFT_OVER &&
                    cFESettings::Get()->mData.mStaffDraftMode;
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    GetPath("TITLES/TDRAFTORDER")->SetVisible(!mIsReview);
    GetPath("TITLES/TREVIEWDRAFT")->SetVisible(mIsReview);
    Get("ROUNDGP", true)->SetVisible(mIsReview);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    if (!mIsReview || !cSeason::Get()->GetDraft()->IsDone() ||
        cSeason::Get()->GetDraft()->mIsFantasy != 1)
        navBar->AddBack();
    if (!mIsReview || cSeason::Get()->GetDraft()->IsDone())
        navBar->AddAccept();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, false, true, true, false);
    mTopBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
    mTopBar->LockLeague(true);
    if (!mIsReview) {
        mRoundList->SetRange(1.0f, 1.0f, 1.0f, "%.0f");
        Get("PLAYER", true)->SetVisible(false);
        Get("OVERALL", true)->SetVisible(false);
    } else if (!mIsStaffDraft) {
        cPlayerDraft* draft = cSeason::Get()->GetDraft();
        if (draft->mIsFantasy == 1)
            SetFirstRoles();
        int round = draft->mRound;
        if (draft->IsDone() && draft->mPlayers.GetCount())
            --round;
        mRoundList->SetRange(1.0f, round + 1.0f, 1.0f, "%.0f");
        mHasRounds = mRoundList->GetFirstNumber() != mRoundList->GetLastNumber();
    } else {
        mHasRounds = false;
    }
    if (!mHasRounds)
        mRoundSpin->SetArrowsVisible(false);
    if (mIsStaffDraft) {
        int count = cSeason::Get()->GetStaffDraftTurns()->GetCount();
        mPicks->SetRowCount(count, false);
    } else {
        int count = cSeason::Get()->GetDraftTurns()->GetCount();
        mPicks->SetRowCount(count, false);
        if (!mIsReview)
            mPicks->SetVisibleColumnCount(3);
    }
    mPicks->Init();
    mPicks->SetHighlighted(true);
    UpdateRounds();
}

// Goes on with the season. When no other draft comes, the clubs fill their rosters first, and the
// players of the user's four teams are signed. Up to the first day of the first season a message is
// shown before the next screen.
bool cFEDraftOrder::OnAccept(int pad) {
    cSeason* season = cSeason::Get();
    if ((season->mState == SEASON_STOPPED && season->mStop == SEASON_STOP_DRAFT) ||
        season->mStop == SEASON_STOP_DRAFT_DONE)
        season->Resume(1);
    cFEScreenName name;
    bool fillsRosters = false;
    bool showsMessage = false;
    if (mIsStaffDraft) {
        name = "ADVANCE_STAFF";
    } else if (mIsReview && cFESettings::Get()->IsOwner()) {
        name = "ADVANCE_OWNER";
        fillsRosters = true;
        showsMessage = true;
    } else if (cFESettings::Get()->mData.mFantasyDraftMode ||
               cFESettings::Get()->mData.mStaffDraftMode) {
        name = "ADVANCE";
        showsMessage = false;
    } else {
        name = "ADVANCE";
        fillsRosters = true;
        showsMessage = true;
    }
    if (fillsRosters && !cSeason::Get()->IsOffseason()) {
        cSeason::Get()->FillRosters();
        cDatabaseTableManager* manager = gDatabase;
        unsigned int user = manager->GetLabelRowWord(0);
        for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level)
            SignTeamPlayers(manager, manager->ReadPayloadIntByKey(GetLevelTeamField(level), user));
    }
    if (showsMessage && cSeason::Get()->GetDay() <= cSeason::Get()->mCalendar->GetFirstDay() &&
        GetDayDate(cSeason::Get()->GetDay()).year == kFirstOwnerYear) {
        mPopup->Set(this, OnAdvanceAnswer, 0, 24019, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        mPopup->Open();
    } else {
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    return true;
}

// Asks first whether to leave when the order may no longer be changed afterwards, else goes
// straight back.
bool cFEDraftOrder::OnBack(int pad) {
    if (mAsksBeforeLeaving) {
        mPopup->Set(this, OnLeaveAnswer, 0, 19868, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        mPopup->Open();
    } else {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    return true;
}

// The answer to the question OnBack asked: with yes the order is settled where that is still to do,
// and the screen goes back.
void cFEDraftOrder::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    cFEDraftOrder* screen = (cFEDraftOrder*)owner;
    if (choice) {
        if (!screen->mIsReview &&
            (screen->mIsStaffDraft == 1 || cFESettings::Get()->mData.mFantasyDraftMode))
            StartSeasonDrafts();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, screen);
    }
}

// The first command shows or hides the player information bar.
void cFEDraftOrder::OnNavBar(int command, int pad) {
    if (command == COMMAND_INFO) {
        FrontendAudio::Get()->Play(163);
        if (mPlayerInfoBar->mVisible)
            HidePlayerInfo();
        else
            ShowPlayerInfo();
    }
}

// Moves up in the list of picks.
bool cFEDraftOrder::OnUp(int pad) {
    mPicks->OnUp();
    return true;
}

// Up was let go: the list of picks stops scrolling.
bool cFEDraftOrder::OnUpReleased(int pad) {
    mPicks->OnUpReleased();
    return true;
}

// Moves down in the list of picks.
bool cFEDraftOrder::OnDown(int pad) {
    mPicks->OnDown();
    return true;
}

// Down was let go: the list of picks stops scrolling.
bool cFEDraftOrder::OnDownReleased(int pad) {
    mPicks->OnDownReleased();
    return true;
}

// Left turns back to the round before.
bool cFEDraftOrder::OnLeft(int pad) {
    if (mIsReview && mHasRounds)
        mRoundSpin->OnPrevious(true);
    return true;
}

// Left was let go: stops turning back.
bool cFEDraftOrder::OnLeftReleased(int pad) {
    if (mIsReview && mHasRounds)
        mRoundSpin->OnPreviousReleased();
    return true;
}

// Right turns on to the next round.
bool cFEDraftOrder::OnRight(int pad) {
    if (mIsReview && mHasRounds)
        mRoundSpin->OnNext(true);
    return true;
}

// Right was let go: stops turning on.
bool cFEDraftOrder::OnRightReleased(int pad) {
    if (mIsReview && mHasRounds)
        mRoundSpin->OnNextReleased();
    return true;
}

// Remembers the round that is on show.
void cFEDraftOrder::OnBeginFrame() {
    mShownRounds = (int)mRoundList->GetNumber();
}

// Follows the number of rounds, and keeps the selection on the third column, where the picks are.
void cFEDraftOrder::OnEndFrame() {
    if ((int)mRoundList->GetNumber() != mShownRounds)
        UpdateRounds();
    if (mPicks->GetColumn() != 2)
        mPicks->SetColumn(2);
}

// Another round was chosen while the player information bar is up: shows its player.
void cFEDraftOrder::OnSpin(cFESpinGroup* spin, bool next) {
    if (mPlayerInfoBar->mVisible && spin == mRoundSpin)
        ShowPlayerInfo();
}

// Shows the player of the pick that is now selected, while the player information bar is open.
void cFEDraftOrder::OnGridMove(cFEGridGroup* grid) {
    if (mPlayerInfoBar->mVisible && grid == mPicks)
        ShowPlayerInfo();
}

// Shows the player of the selected pick, or closes the bar when nobody was picked there.
void cFEDraftOrder::ShowPlayerInfo() {
    cPlayerDraft* draft = cSeason::Get()->GetDraft();
    int round = (int)mRoundList->GetNumber() - 1;
    unsigned int player = draft->GetPick(mPicks->GetRow(), round);
    if (!player) {
        HidePlayerInfo();
        return;
    }
    mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
    mPlayerInfoBar->SetPlayer2(player);
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->Add(3, 14242, COMMAND_INFO);
}

// Closes the player information bar.
void cFEDraftOrder::HidePlayerInfo() {
    mPlayerInfoBar->SetPlayer2(0);
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->Add(3, 6703, COMMAND_INFO);
}

// Lists the picks of the chosen round: the turn, the team, and in the review the player and his
// overall rating. The user's own teams are lit.
void cFEDraftOrder::UpdateRounds() {
    int numPicked = 0;
    int round = (int)mRoundList->GetNumber() - 1;
    cSeason* season = cSeason::Get();
    cPlayerDraft* draft = season->GetDraft();
    cDatabaseTableManager* database = gDatabase;
    unsigned int count = mIsStaffDraft ? season->GetStaffDraftTurns()->GetCount()
                                       : season->GetDraftTurns()->GetCount();
    unsigned int user = database->GetLabelRowWord(0);
    int majors = database->ReadPayloadIntByKey(ORG_TEAM_MLB, user);
    int tripleA = database->ReadPayloadIntByKey(ORG_TEAM_AAA, user);
    int doubleA = database->ReadPayloadIntByKey(ORG_TEAM_AA, user);
    int singleA = database->ReadPayloadIntByKey(ORG_TEAM_A, user);
    if (!mIsStaffDraft) {
        mPicks->GetPath("X1Y0/TEAMLOGO")->AsShapeList()->SetLeague(
            gDatabase->GetTeamLevel(draft->GetTeam(0, round)), false);
        mPicks->GetPath("X2Y0/TEAMNAME")->AsTextList()->SetLeague(
            gDatabase->GetTeamLevel(draft->GetTeam(0, round)), false);
    } else {
        mPicks->GetPath("X1Y0/TEAMLOGO")->AsShapeList()->SetLeague(kTeamLevelMajor, false);
        mPicks->GetPath("X2Y0/TEAMNAME")->AsTextList()->SetLeague(kTeamLevelMajor, false);
    }
    for (unsigned int i = 0; i < count; ++i) {
        char text[100];
        unsigned int player = mIsStaffDraft ? 0 : draft->GetPick(i, round);
        int team = mIsStaffDraft ? database->ReadPayloadIntByKey(
                                       ORG_TEAM_MLB, (*season->GetStaffDraftTurns())[i])
                                 : draft->GetTeam(i, round);
        int level = database->GetTeamLevel(team);
        bool isUser = team == majors || team == tripleA || team == doubleA || team == singleA;
        sprintf(text, "%2d", i + 1);
        mPicks->SetCellText(i, 0, text, FEELEMENT_TEXT);
        mPicks->SetCellSelected(i, 0, isUser);
        cFEGroup* cell = mPicks->FindCell(i, 1);
        if (cell) {
            cFEShapeList* logo = cell->AsGroup()->Get("TEAMLOGO", true)->AsShapeList();
            logo->SetLeague(level, false);
            logo->AddTeams(false);
        }
        sprintf(text, "%d",
                mPicks->GetPath("X1Y0/TEAMLOGO")->AsShapeList()->FindTeamKey(team));
        mPicks->SetCellText(i, 1, text, FEELEMENT_TEXT);
        cell = mPicks->FindCell(i, 2);
        if (cell) {
            cFETextList* teamName = cell->AsGroup()->Get("TEAMNAME", true)->AsTextList();
            teamName->SetLeague(level, false);
            teamName->AddTeams(false);
        }
        sprintf(text, "%d", mPicks->GetPath("X2Y0/TEAMNAME")->AsTextList()->FindTeamKey(team));
        mPicks->SetCellText(i, 2, text, FEELEMENT_TEXT);
        mPicks->SetCellSelected(i, 2, isUser);
        if (!mIsReview) {
            sprintf(text, "%f", 0.0);
            mPicks->SetCellText(i, 4, text, FEELEMENT_TEXT);
            mPicks->SetCellVisible(i, 4, false);
        } else {
            if (!player) {
                mPicks->SetCellText(i, 3, gLocale->GetText(6731), FEELEMENT_TEXT);
                mPicks->SetCellSelected(i, 3, false);
            } else {
                unsigned short name[100];
                FormatPlayerName(name, player, FENAME_INITIAL);
                ++numPicked;
                mPicks->SetCellText(i, 3, name, FEELEMENT_TEXT);
                mPicks->SetCellSelected(i, 3, isUser);
            }
            if (!player) {
                sprintf(text, "%f", 0.0);
                mPicks->SetCellText(i, 4, text, FEELEMENT_TEXT);
                mPicks->SetCellVisible(i, 4, false);
            } else {
                float overall = GetOverallRating(GetPlayerOverall(player, 0));
                sprintf(text, "%f", overall);
                mPicks->SetCellText(i, 4, text, FEELEMENT_TEXT);
                mPicks->SetCellVisible(i, 4, true);
            }
        }
    }
    mPicks->SetHighlighted(true);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (numPicked > 0) {
        if (mPlayerInfoBar->mVisible)
            navBar->Add(3, 14242, COMMAND_INFO);
        else
            navBar->Add(3, 6703, COMMAND_INFO);
    } else {
        navBar->Remove(3);
    }
}

// The message of OnAccept was read: goes on.
void cFEDraftOrder::OnAdvanceAnswer(int choice, cFEMenuScreen* owner) {
    cFEDraftOrder* screen = (cFEDraftOrder*)owner;
    cFEScreenName name;
    if (screen->mIsReview && cFESettings::Get()->IsOwner())
        name = "ADVANCE_OWNER";
    else
        name = "ADVANCE";
    cFEManager::Get()->GoToScreen(name.mText, screen);
}
