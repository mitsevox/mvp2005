#include "common/frontend/screens/fedepthchart.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasetablemanager.h"
#include "common/database/happiness.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/feframe.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"

#include <stdio.h>
#include <string.h>

// The position the depth chart opens with.
static int sLastPosition = cFEDepthchart::PLACE_LEFT_FIELD;

// Where up and down lead from each position, or NUM_PLACES for nowhere.
static const int sPlacesAbove[cFEDepthchart::NUM_PLACES] = {
    cFEDepthchart::NUM_PLACES,         cFEDepthchart::NUM_PLACES,
    cFEDepthchart::NUM_PLACES,         cFEDepthchart::PLACE_LEFT_FIELD,
    cFEDepthchart::PLACE_CENTER_FIELD, cFEDepthchart::PLACE_SHORTSTOP,
    cFEDepthchart::PLACE_SHORTSTOP,    cFEDepthchart::PLACE_SECOND_BASE,
    cFEDepthchart::PLACE_STARTER,      cFEDepthchart::PLACE_FIRST_BASE};
static const int sPlacesBelow[cFEDepthchart::NUM_PLACES] = {
    cFEDepthchart::PLACE_SHORTSTOP,   cFEDepthchart::PLACE_SECOND_BASE,
    cFEDepthchart::PLACE_SECOND_BASE, cFEDepthchart::PLACE_STARTER,
    cFEDepthchart::PLACE_FIRST_BASE,  cFEDepthchart::PLACE_CATCHER,
    cFEDepthchart::PLACE_CATCHER,     cFEDepthchart::PLACE_RELIEVER,
    cFEDepthchart::NUM_PLACES,        cFEDepthchart::NUM_PLACES};
// The title above the players of each position.
static const int sPlaceTitles[cFEDepthchart::NUM_PLACES] = {15717, 15715, 15716, 15714, 15712,
                                                            15713, 15718, 15711, 15710, 15719};

// Starts with the positions, without anything looked up.
cFEDepthchart::cFEDepthchart(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeam = 0;
    mPositionMeterWidth = 0;
    mPlayerMeterWidth = 0;
    mPosition = PLACE_LEFT_FIELD;
    mLitPosition = PLACE_LEFT_FIELD;
    mLeftOverlay = 0;
    mPlayerInfoBar = 0;
    mBackArt = 0;
    mState = STATE_POSITIONS;
    mIsFromEmail = false;
    for (int i = 0; i < NUM_PLACES; ++i) {
        mGroups[i] = 0;
        mGrids[i] = 0;
    }
}

// Finds the parts of the screen, measures the meters of the ratings while they are full, and fills
// in the user's team.
void cFEDepthchart::Init() {
    cFEMenuScreen::Init();
    cFEGroup* positions = Get("POSITIONS", true)->AsGroup();
    mGroups[PLACE_LEFT_FIELD] = positions->Get("LF", false)->AsGroup();
    mGroups[PLACE_CENTER_FIELD] = positions->Get("CF", false)->AsGroup();
    mGroups[PLACE_RIGHT_FIELD] = positions->Get("RF", false)->AsGroup();
    mGroups[PLACE_SHORTSTOP] = positions->Get("SS", false)->AsGroup();
    mGroups[PLACE_SECOND_BASE] = positions->Get("B2", false)->AsGroup();
    mGroups[PLACE_THIRD_BASE] = positions->Get("B3", false)->AsGroup();
    mGroups[PLACE_STARTER] = positions->Get("SP", false)->AsGroup();
    mGroups[PLACE_FIRST_BASE] = positions->Get("B1", false)->AsGroup();
    mGroups[PLACE_CATCHER] = positions->Get("C", false)->AsGroup();
    mGroups[PLACE_RELIEVER] = positions->Get("RP", false)->AsGroup();
    mGrids[PLACE_LEFT_FIELD] = mGroups[PLACE_LEFT_FIELD]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_CENTER_FIELD] = mGroups[PLACE_CENTER_FIELD]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_RIGHT_FIELD] = mGroups[PLACE_RIGHT_FIELD]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_SHORTSTOP] = mGroups[PLACE_SHORTSTOP]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_SECOND_BASE] = mGroups[PLACE_SECOND_BASE]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_THIRD_BASE] = mGroups[PLACE_THIRD_BASE]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_STARTER] = mGroups[PLACE_STARTER]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_FIRST_BASE] = mGroups[PLACE_FIRST_BASE]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_CATCHER] = mGroups[PLACE_CATCHER]->Get("CELL", true)->AsGridGroup();
    mGrids[PLACE_RELIEVER] = mGroups[PLACE_RELIEVER]->Get("CELL", true)->AsGridGroup();
    mLeftOverlay = Get("LEFTOVERLAY", true)->AsGroup();
    mLeftOverlay->SetVisible(false);
    mPositionMeterWidth =
        positions->GetPath("LF/CELL")->AsGridGroup()->GetCell(0, 1)->Get("METERBAR", true)->mWidth;
    mPlayerMeterWidth = GetPath("LEFTOVERLAY/PLAYERS/PLAYERGRID")
                            ->AsGridGroup()
                            ->GetCell(0, 1)
                            ->Get("METERBAR", true)
                            ->mWidth;
    SetTeam(cFESettings::Get()->mData.GetUnk600Payload());
    mBackArt = GetPath("LEFTOVERLAY/BACKART1/ART/RT2");
}

// Opens on the positions, at the one of the last visit. An email about a player, or a screen that
// was opened for one from here, comes with that player instead: the screen then goes on to the
// options for the player. It leaves again when the player in an email is no longer with the
// club. After the trade deadline the first two options are off, and while no roster moves are
// allowed the first four.
void cFEDepthchart::OnEnter() {
    cFEMenuScreen::OnEnter();
    mLitPosition = PLACE_LEFT_FIELD;
    mPosition = sLastPosition;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, false, true, true, false);
    mPlayerInfoBar->SetTitlesDark(true);
    mIsFromEmail =
        cFESettings::Get()->GetStamp() == FE_STAMP_EMAIL || cFESettings::Get()->mData.mUnk06C;
    if (mIsFromEmail) {
        if (cFESettings::Get()->mData.mUnk590)
            cFESettings::Get()->mData.mUnk590 = 0;
        cFESettings::Get()->mData.mUnk06C = 1;
        unsigned int player = cFESettings::Get()->mData.mUnk070;
        if (player) {
            int page = cFESettings::Get()->mData.GetUnk074();
            unsigned int team = lbl_8061930C->GetPlayerTeam(player);
            unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
            if (!team || !IsAffiliate(organization, team)) {
                DoStep(STEP_BACK, false);
                SetUnk130(1);
            } else {
                ((cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR"))->SetTeam(team);
                cFESettings::Get()->mData.SetUnk600(lbl_8061930C->GetTeamLevel(team));
                SetTeam(team);
                mPlayerInfoBar->SetPlayer2(player);
                mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
                mPlayerInfoBar->SetVisible(true);
                Get("POSITIONS", true)->SetVisible(false);
                mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, page);
                mState = STATE_PLAYERS;
                DoStep(STEP_ON, false);
            }
        }
    } else {
        if (cFESettings::Get()->mData.mUnk590) {
            mPlayerInfoBar->SetPlayer2(cFESettings::Get()->mData.mUnk594);
            mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
            mPlayerInfoBar->SetVisible(true);
            Get("POSITIONS", true)->SetVisible(false);
            mState = STATE_PLAYERS;
            DoStep(STEP_ON, false);
            cFESettings::Get()->mData.mUnk590 = 0;
        }
        SelectPosition(mPosition);
    }

    int movesAllowed = AreRosterMovesAllowed();
    bool hasDeadline = lbl_8061930C->GetSavedGameOptions()->mTradeDeadline == 1;
    if (!movesAllowed || (hasDeadline && cSeason::Get()->IsTradeDeadlineOver())) {
        cFEGridGroup* batting = mLeftOverlay->Get("BATTING", true)->AsGridGroup();
        cFEGridGroup* pitching = mLeftOverlay->Get("PITCHING", true)->AsGridGroup();
        batting->SetCellEnabled(OPTION_TRADE_1, 0, false);
        pitching->SetCellEnabled(OPTION_TRADE_1, 0, false);
        batting->SetCellEnabled(OPTION_TRADE_2, 0, false);
        pitching->SetCellEnabled(OPTION_TRADE_2, 0, false);
        batting->SetRow(0);
        pitching->SetRow(0);
    }
    if (!movesAllowed) {
        cFEGridGroup* batting = mLeftOverlay->Get("BATTING", true)->AsGridGroup();
        cFEGridGroup* pitching = mLeftOverlay->Get("PITCHING", true)->AsGridGroup();
        batting->SetCellEnabled(OPTION_MOVE_1, 0, false);
        pitching->SetCellEnabled(OPTION_MOVE_1, 0, false);
        batting->SetCellEnabled(OPTION_MOVE_2, 0, false);
        pitching->SetCellEnabled(OPTION_MOVE_2, 0, false);
        batting->SetRow(0);
        pitching->SetRow(0);
    }
}

// Remembers the position for the next visit.
void cFEDepthchart::OnExit() {
    sLastPosition = mPosition;
}

// Offers the accept button only where it does something.
void cFEDepthchart::Update() {
    cFEMenuScreen::Update();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (mState == STATE_POSITIONS && mIsEmpty[mPosition])
        navBar->Remove(0);
    else
        navBar->AddAccept();
}

// Goes one step on.
bool cFEDepthchart::OnAccept(int pad) {
    DoStep(STEP_ON, true);
    return true;
}

// Goes one step back. Without a picked player the screen is left, and it starts at the first
// position next time.
bool cFEDepthchart::OnBack(int pad) {
    if (mState == STATE_POSITIONS)
        mPosition = PLACE_LEFT_FIELD;
    DoStep(STEP_BACK, true);
    return true;
}

// The pointer is over the frame of a position: that position becomes the selected one.
bool cFEDepthchart::Unk248(cFEElement* element) {
    if (element->GetElementType() == FEELEMENT_FRAME) {
        for (int i = 0; i < NUM_PLACES; ++i) {
            if (mGroups[i]->Get("FC2", false) == element) {
                mPosition = i;
                SelectPosition(i);
                return true;
            }
        }
    }
    return false;
}

// A pick in the list of players shows that player, and a pick in the options is like the accept
// button. Picks count only while the left overlay shows.
bool cFEDepthchart::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (!mLeftOverlay->IsVisible())
        return false;
    if (mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup() == element) {
        cPlayerList<40> players;
        int position = GetPositionOfRow(mPosition);
        ListPlayersAtPosition(&players, mTeam, position, 0);
        SortByOverall(&players, 1);
        mPlayerInfoBar->SetPlayer2(players[row]);
        mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
        ((cFEGridGroup*)element)->SetSelection(row, 0);
        return true;
    }
    if (mLeftOverlay->Get("BATTING", true)->AsGridGroup() == element)
        OnAccept(GetId());
    if (mLeftOverlay->Get("PITCHING", true)->AsGridGroup() == element)
        OnAccept(GetId());
    return false;
}

// Goes to the position on the left, unless this is the last one in its row. The way round from the
// first position to the last is never taken: the first one ends its row.
bool cFEDepthchart::OnLeft(int pad) {
    if (mState == STATE_POSITIONS) {
        if (mPosition == PLACE_LEFT_FIELD || mPosition == PLACE_SHORTSTOP ||
            mPosition == PLACE_THIRD_BASE || mPosition == PLACE_CATCHER)
            return false;
        if (mPosition == PLACE_LEFT_FIELD)
            mPosition = NUM_PLACES - 1;
        else
            --mPosition;
        SelectPosition(mPosition);
        FrontendAudio::Get()->Play(153);
        return true;
    }
    return false;
}

// Goes to the position on the right, unless this is the last one in its row.
bool cFEDepthchart::OnRight(int pad) {
    if (mState == STATE_POSITIONS) {
        if (mPosition == PLACE_RIGHT_FIELD || mPosition == PLACE_SECOND_BASE ||
            mPosition == PLACE_FIRST_BASE || mPosition == PLACE_RELIEVER)
            return false;
        ++mPosition;
        SelectPosition(mPosition);
        FrontendAudio::Get()->Play(154);
        return true;
    }
    return false;
}

// Goes to the position above, or up in the list that shows. The bar follows to the new player.
bool cFEDepthchart::OnUp(int pad) {
    if (mState != STATE_POSITIONS) {
        cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
        if (grid->IsVisible()) {
            grid->OnUp();
            cPlayerList<40> players;
            int position = GetPositionOfRow(mPosition);
            ListPlayersAtPosition(&players, mTeam, position, 0);
            SortByOverall(&players, 1);
            mPlayerInfoBar->SetPlayer2(players[grid->GetRow()]);
            mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
            return true;
        }
        cFEGridGroup* batting = mLeftOverlay->Get("BATTING", true)->AsGridGroup();
        cFEGridGroup* pitching = mLeftOverlay->Get("PITCHING", true)->AsGridGroup();
        if (batting->IsVisible()) {
            batting->OnUp();
            return true;
        }
        if (pitching->IsVisible()) {
            pitching->OnUp();
            return true;
        }
    } else {
        int place = sPlacesAbove[mPosition];
        if (place != NUM_PLACES) {
            mPosition = place;
            SelectPosition(place);
            FrontendAudio::Get()->Play(153);
        }
        return true;
    }
    return false;
}

// Up was let go: the list that shows stops scrolling.
bool cFEDepthchart::OnUpReleased(int pad) {
    if (mState != STATE_POSITIONS) {
        cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
        if (grid->IsVisible()) {
            grid->OnUpReleased();
            return true;
        }
        cFEGridGroup* batting = mLeftOverlay->Get("BATTING", true)->AsGridGroup();
        cFEGridGroup* pitching = mLeftOverlay->Get("PITCHING", true)->AsGridGroup();
        if (batting->IsVisible()) {
            batting->OnUpReleased();
            return true;
        }
        if (pitching->IsVisible()) {
            pitching->OnUpReleased();
            return true;
        }
    }
    return false;
}

// Goes to the position below, or down in the list that shows. The bar follows to the new player.
bool cFEDepthchart::OnDown(int pad) {
    if (mState != STATE_POSITIONS) {
        cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
        if (grid->IsVisible()) {
            grid->OnDown();
            cPlayerList<40> players;
            int position = GetPositionOfRow(mPosition);
            ListPlayersAtPosition(&players, mTeam, position, 0);
            SortByOverall(&players, 1);
            mPlayerInfoBar->SetPlayer2(players[grid->GetRow()]);
            mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
            return true;
        }
        cFEGridGroup* batting = mLeftOverlay->Get("BATTING", true)->AsGridGroup();
        cFEGridGroup* pitching = mLeftOverlay->Get("PITCHING", true)->AsGridGroup();
        if (batting->IsVisible()) {
            batting->OnDown();
            return true;
        }
        if (pitching->IsVisible()) {
            pitching->OnDown();
            return true;
        }
    } else {
        int place = sPlacesBelow[mPosition];
        if (place != NUM_PLACES) {
            mPosition = place;
            SelectPosition(place);
            FrontendAudio::Get()->Play(154);
        }
        return true;
    }
    return false;
}

// Down was let go: the list that shows stops scrolling.
bool cFEDepthchart::OnDownReleased(int pad) {
    if (mState != STATE_POSITIONS) {
        cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
        if (grid->IsVisible()) {
            grid->OnDownReleased();
            return true;
        }
        cFEGridGroup* batting = mLeftOverlay->Get("BATTING", true)->AsGridGroup();
        cFEGridGroup* pitching = mLeftOverlay->Get("PITCHING", true)->AsGridGroup();
        if (batting->IsVisible()) {
            batting->OnDownReleased();
            return true;
        }
        if (pitching->IsVisible()) {
            pitching->OnDownReleased();
            return true;
        }
    }
    return false;
}

// Shows the given team from its first player on.
void cFEDepthchart::Unk230(int value, int team) {
    SetTeam(team);
    cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
    if (grid->IsVisible())
        grid->SetRow(0);
}

// Moves the light and the turning star from the position they are at to this one.
void cFEDepthchart::SelectPosition(int position) {
    mGroups[mLitPosition]->Get("FC2", false)->AsFrame()->SetHighlighted(false);
    mGroups[mLitPosition]->Get("STARGLOW", false)->SetVisible(false);
    mGroups[mLitPosition]->Get("STARSPIN", false)->SetVisible(false);
    mGroups[mLitPosition]->Get("POSITION", false)->SetHighlighted(false);
    mGroups[mLitPosition]->Get("NUM", false)->SetHighlighted(false);
    mGroups[position]->Get("FC2", false)->AsFrame()->SetHighlighted(true);
    mGroups[position]->Get("STARGLOW", false)->AsShape()->SetVisible(true);
    mGroups[position]->Get("STARSPIN", false)->AsShape()->SetVisible(true);
    mGroups[position]->Get("STARSPIN", false)->AsShape()->SetHighlighted(true);
    mGroups[position]->Get("POSITION", false)->SetHighlighted(true);
    mGroups[position]->Get("NUM", false)->SetHighlighted(true);
    mGrids[position]->SetHighlighted(false);
    mLitPosition = position;
}

// Shows another team, with the number of its players. The list of players stays open and shows
// those of the new team.
void cFEDepthchart::SetTeam(int team) {
    char text[8];
    mTeam = team;
    UpdatePositions();
    SelectPosition(mPosition);
    sprintf(text, "%d", lbl_8061930C->CountTeamPlayers(team));
    Get("NUMPLAYERS", true)->AsText()->SetText(text);
    if (mState != STATE_POSITIONS) {
        cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
        if (grid->IsVisible()) {
            DoStep(STEP_UPDATE, true);
            cPlayerList<40> players;
            int position = GetPositionOfRow(mPosition);
            ListPlayersAtPosition(&players, mTeam, position, 0);
            SortByOverall(&players, 1);
            mPlayerInfoBar->SetPlayer2(players[grid->GetRow()]);
            mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
        }
    }
}

// Fills in the best three players of every position.
void cFEDepthchart::UpdatePositions() {
    for (unsigned int i = 0; i < NUM_PLACES; ++i) {
        ShowPlayers(mGrids[i], i, 3, true);
        mGrids[i]->SetHighlighted(false);
    }
}

// Goes on, goes back or updates the list. The screen has three states: the positions, the players
// at one of them, and what can be done with one of the players. From the last a step on goes to
// the screen for the selected option.
void cFEDepthchart::DoStep(int step, bool playSound) {
    cFEText* title = mLeftOverlay->Get("TITLE", false)->AsText();
    cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
    cFEGroup* options = mLeftOverlay->Get("OPTIONS", true)->AsGroup();
    if (mIsFromEmail && step == STEP_BACK) {
        cFEScreenName name;
        cFESettings::Get()->mData.mUnk06C = 0;
        cFESettings::Get()->mData.SetUnk070(0);
        name = "EMAIL";
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else if (mState == STATE_POSITIONS && step == STEP_BACK) {
        cFEScreenName name;
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else if ((mState == STATE_POSITIONS && step == STEP_ON) ||
               (mState == STATE_OPTIONS && step == STEP_BACK)) {
        Get("POSITIONS", true)->SetVisible(false);
        title->SetTextId(sPlaceTitles[mPosition]);
        title->SetVisible(true);
        options->SetVisible(false);
        cPlayerList<40> players;
        int position = GetPositionOfRow(mPosition);
        ListPlayersAtPosition(&players, mTeam, position, 0);
        SortByOverall(&players, 1);
        if (players.GetCount()) {
            mPlayerInfoBar->SetPlayer2(players[mGrids[mPosition]->GetRow()]);
            mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
            mPlayerInfoBar->SetVisible(true);
            ShowPlayers(grid, mPosition, grid->GetCellRowCount(), false);
            grid->SetSelection(0, 0);
            grid->SetVisible(true);
            grid->SetHighlighted(true);
            mBackArt->SetVisible(true);
            mLeftOverlay->SetVisible(true);
            mState = STATE_PLAYERS;
            if (playSound)
                FrontendAudio::Get()->Play(step == STEP_ON ? 157 : 160);
        } else {
            mState = STATE_PLAYERS;
            DoStep(STEP_BACK, false);
        }
    } else if (mState == STATE_PLAYERS && step == STEP_ON) {
        title->SetVisible(false);
        grid->SetVisible(false);
        options->SetVisible(true);
        unsigned int player = mPlayerInfoBar->GetPlayer2();
        int isPitcher = lbl_8061930C->IsPitcher(player);
        if (lbl_8061930C->GetPlayerTeam(player) != mTeam) {
            mState = STATE_OPTIONS;
            DoStep(STEP_BACK, false);
            return;
        }
        if (isPitcher) {
            options->Get("PITCHING", true)->SetVisible(true);
            options->Get("BATTING", true)->SetVisible(false);
        } else {
            options->Get("PITCHING", true)->SetVisible(false);
            options->Get("BATTING", true)->SetVisible(true);
        }
        mBackArt->SetVisible(false);
        mLeftOverlay->SetVisible(true);
        mState = STATE_OPTIONS;
        if (playSound)
            FrontendAudio::Get()->Play(157);
    } else if (mState == STATE_PLAYERS && step == STEP_BACK) {
        mLeftOverlay->SetVisible(false);
        mPlayerInfoBar->SetVisible(false);
        Get("POSITIONS", true)->SetVisible(true);
        mState = STATE_POSITIONS;
        if (playSound)
            FrontendAudio::Get()->Play(160);
    } else if (mState == STATE_PLAYERS && step == STEP_UPDATE) {
        ShowPlayers(grid, mPosition, grid->GetCellRowCount(), false);
        mLeftOverlay->SetVisible(true);
    } else if (mState == STATE_OPTIONS && step == STEP_ON) {
        cFEGridGroup* batting = mLeftOverlay->Get("BATTING", true)->AsGridGroup();
        cFEGridGroup* pitching = mLeftOverlay->Get("PITCHING", true)->AsGridGroup();
        int isBatter = batting->mVisible;
        if (isBatter) {
            const char* option =
                batting->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
            cFESettings::Get()->mData.mUnk590 = 1;
            cFEScreenData* data = &cFESettings::Get()->mData;
            data->mUnk594 = mPlayerInfoBar->GetPlayer2();
            if (!strcmp(option, "TRADE")) {
                cFEScreenData* data = &cFESettings::Get()->mData;
                data->mUnk60C = mPlayerInfoBar->GetPlayer2();
            }
            if (!strcmp(option, "CONTRACT")) {
                cFEScreenData* data = &cFESettings::Get()->mData;
                data->mContractPlayer = mPlayerInfoBar->GetPlayer2();
            }
            cFEScreenName name;
            name = option;
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else if (pitching->IsVisible()) {
            const char* option =
                pitching->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
            cFESettings::Get()->mData.mUnk590 = 1;
            cFEScreenData* data = &cFESettings::Get()->mData;
            data->mUnk594 = mPlayerInfoBar->GetPlayer2();
            if (!strcmp(option, "TRADE")) {
                cFEScreenData* data = &cFESettings::Get()->mData;
                data->mUnk60C = mPlayerInfoBar->GetPlayer2();
            }
            if (!strcmp(option, "CONTRACT")) {
                cFEScreenData* data = &cFESettings::Get()->mData;
                data->mContractPlayer = mPlayerInfoBar->GetPlayer2();
            }
            cFEScreenName name;
            name = option;
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        mLeftOverlay->SetVisible(true);
    }
    bool isLocked = mState != STATE_POSITIONS;
    ((cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR"))->LockLeague(isLocked);
}

// Fills a list with the players at a position, the best first. A list that keeps the texts of all
// its rows gets every player and shows the rating as a number. Any other gets at most count of
// them, shows the rating as a meter, and beside the position stands how many players there are.
void cFEDepthchart::ShowPlayers(cFEGridGroup* grid, int place, int count, bool isPosition) {
    cPlayerList<40> players;
    int position = GetPositionOfRow(place);
    ListPlayersAtPosition(&players, mTeam, position, 0);
    SortByOverall(&players, 1);
    if (players.GetCount() == 0) {
        mIsEmpty[place] = 1;
        grid->SetRowCount(1, false);
        grid->Init();
        grid->GetCell(0, 0)->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton()->SetTextId(1203);
        grid->GetCell(0, 1)->SetVisible(false);
        grid->GetCell(0, 2)->SetVisible(false);
        if (!grid->KeepsTexts())
            mGroups[place]->Get("NUM", false)->AsText()->SetText("(0)");
    } else {
        mIsEmpty[place] = 0;
        unsigned short name[100];
        char text[100];
        unsigned int shown;
        if (grid->KeepsTexts()) {
            shown = players.GetCount();
        } else {
            shown = MIN(count, players.GetCount());
            sprintf(text, "(%d)", players.GetCount());
            mGroups[place]->Get("NUM", false)->AsText()->SetText(text);
        }
        if (grid->GetRowCount() != shown) {
            grid->SetRowCount(shown, false);
            grid->Init();
        }
        KeepTeamHappiness(1);
        for (unsigned int i = 0; i < shown; ++i) {
            grid->SetRowVisible(i, true);
            grid->GetCell(i, 1)->SetVisible(true);
            grid->GetCell(i, 2)->SetVisible(true);
            unsigned int player = players[i];
            FormatPlayerName(name, player, FENAME_INITIAL | FENAME_DROP_FIRST);
            grid->GetCell(i, 0)
                ->GetType(FEELEMENT_TEXT_BUTTON, true)
                ->AsTextButton()
                ->SetCut(true, 1);
            grid->SetCellText(i, 0, name, FEELEMENT_TEXT_BUTTON);
            float overall = GetOverallRating(GetPlayerOverall(player, 0));
            if (grid->KeepsTexts()) {
                sprintf(text, "%f", overall);
                grid->SetCellText(i, 1, text, FEELEMENT_TEXT);
            } else {
                cFEElement* bar = grid->GetCell(i, 1)->Get("METERBAR", true);
                if (isPosition)
                    SetMeterBarValue(bar, mPositionMeterWidth, overall);
                else
                    SetMeterBarValue(bar, mPlayerMeterWidth, overall);
            }
            ShowHappiness(grid->GetCell(i, 2)->Get("HAPPINESS", true)->AsGroup(), player);
        }
        KeepTeamHappiness(0);
    }
}

// The position in the field that a row of the chart stands for.
int cFEDepthchart::GetPositionOfRow(int row) {
    switch (row) {
    case PLACE_LEFT_FIELD:
        return POSITION_LEFT_FIELD;
    case PLACE_CENTER_FIELD:
        return POSITION_CENTER_FIELD;
    case PLACE_RIGHT_FIELD:
        return POSITION_RIGHT_FIELD;
    case PLACE_SHORTSTOP:
        return POSITION_SHORTSTOP;
    case PLACE_SECOND_BASE:
        return POSITION_SECOND_BASE;
    case PLACE_THIRD_BASE:
        return POSITION_THIRD_BASE;
    case PLACE_STARTER:
        return POSITION_PITCHER;
    case PLACE_FIRST_BASE:
        return POSITION_FIRST_BASE;
    case PLACE_CATCHER:
        return POSITION_CATCHER;
    case PLACE_RELIEVER:
        return POSITION_RELIEVER;
    default:
        return NUM_RATED_POSITIONS;
    }
}
