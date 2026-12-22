#include "common/frontend/screens/fecalendarcell.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/febutton.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// What a day with two games shows, one after the other.
enum eDoubleheaderPhase {
    DOUBLEHEADER_OFF = -1,
    DOUBLEHEADER_GAME_1_TITLE,
    DOUBLEHEADER_GAME_1,
    DOUBLEHEADER_GAME_2_TITLE,
    DOUBLEHEADER_GAME_2,
    NUM_DOUBLEHEADER_PHASES
};

const int kDoubleheaderFrames = 60;

extern int gDoubleheaderPhase;
extern int gDoubleheaderFrame;

// Which part of a doubleheader the calendar shows now.
int GetDoubleheaderPhase() {
    return gDoubleheaderPhase;
}

// Shows this part of a doubleheader for a second.
void RestartDoubleheaderTimer() {
    gDoubleheaderFrame = cFEManager::sFrameCount + kDoubleheaderFrames;
}

// The month has a doubleheader, so its squares take turns; or there is none.
void SetDoubleheaderTurns(bool on) {
    if (on) {
        gDoubleheaderPhase = DOUBLEHEADER_GAME_1_TITLE;
        RestartDoubleheaderTimer();
    } else {
        gDoubleheaderPhase = DOUBLEHEADER_OFF;
    }
}

// Goes on to the next part of a doubleheader when its time has come. Returns whether it did.
bool UpdateDoubleheaderPhase() {
    if (gDoubleheaderPhase != DOUBLEHEADER_OFF && cFEManager::sFrameCount >= gDoubleheaderFrame) {
        gDoubleheaderPhase = (gDoubleheaderPhase + 1) % NUM_DOUBLEHEADER_PHASES;
        RestartDoubleheaderTimer();
        return true;
    }
    return false;
}

// Starts with no elements and no day.
cFECalendarCell::cFECalendarCell() {
    mDate.Clear();
    mGroup = 0;
    mHighlight = 0;
    Clear();
}

// Empties the square, and takes the team away that all squares share.
void cFECalendarCell::Clear() {
    mKind = CALENDAR_DAY_OFF;
    mDate.day = 0;
    mDate.month = 3;
    mDate.year = 1000;
    sTeam = 0;
    mOpponent = 0;
    mGame = kNoGame;
    mSecondGame = kNoGame;
    mShownGame = kNoGame;
}

// Draws the square: the number of the day, and the game the way the kind of day wants it.
void cFECalendarCell::Refresh() {
    unsigned short text[52];
    char number[4];
    int game = 0;
    int level = lbl_8061930C->GetTeamLevel(GetTeam());
    cFEGroup* contents = mGroup->Get("CONTENTS", true)->AsGroup();
    cFEText* day = mGroup->Get("DAY", true)->AsText();
    cFEShapeList* box = mGroup->Get("BOX", true)->AsShapeList();
    contents->Get("STAR", true)->SetVisible(false);
    cFEGroup* doubleheader = mGroup->Get("DH", true)->AsGroup();
    doubleheader->SetVisible(false);
    contents->SetVisible(true);

    bool played = mGame != kNoGame && lbl_8061930C->IsGamePlayed(mGame, level);
    bool hasSecond = mSecondGame != kNoGame;
    bool secondPlayed = !hasSecond || lbl_8061930C->IsGamePlayed(mSecondGame, level);

    int titleId = 0;
    sprintf(number, "%d", mDate.day);
    day->SetText(number);
    day->SetVisible(true);

    if (hasSecond && TakesTurns()) {
        switch (GetDoubleheaderPhase()) {
        case DOUBLEHEADER_GAME_1_TITLE:
            game = mGame;
            titleId = 12101;
            break;
        case DOUBLEHEADER_GAME_2_TITLE:
            game = mSecondGame;
            titleId = 12102;
            break;
        case DOUBLEHEADER_GAME_2:
            game = mSecondGame;
            break;
        case DOUBLEHEADER_GAME_1:
            game = mGame;
            break;
        }
    } else {
        game = mGame;
    }

    int lastGame = mShownGame;
    mShownGame = game;
    if (lastGame != kNoGame && game != lastGame && mGroup == sSelectedGroup)
        OnGameChanged();

    if (mKind == CALENDAR_DAY_UNKNOWN) {
        if (played && secondPlayed)
            mKind = CALENDAR_DAY_PLAYED;
        else if (lbl_8061930C->GetGameTeam(game, TEAM_AWAY, level) == GetTeam())
            mKind = CALENDAR_DAY_AWAY;
        else if (GetTeam() == lbl_8061930C->GetGameTeam(game, TEAM_HOME, level))
            mKind = CALENDAR_DAY_HOME;
        else
            mKind = CALENDAR_DAY_ALL_STAR;
    } else if ((mKind == CALENDAR_DAY_HOME || mKind == CALENDAR_DAY_AWAY ||
                mKind == CALENDAR_DAY_ALL_STAR) &&
               played && secondPlayed) {
        mKind = CALENDAR_DAY_PLAYED;
    }
    mKind = CheckKind(game);

    if (hasSecond && TakesTurns() &&
        (GetDoubleheaderPhase() == DOUBLEHEADER_GAME_2_TITLE ||
         GetDoubleheaderPhase() == DOUBLEHEADER_GAME_1_TITLE)) {
        const unsigned short* format = lbl_8061977C->GetText(4799);
        USTR_sprintf(text, format, lbl_8061977C->GetText(titleId));
        doubleheader->Get("TX1", true)->AsText()->SetText(text);
        doubleheader->SetVisible(true);
        contents->SetVisible(false);
        return;
    }

    mOpponent = 0;
    switch (mKind) {
    case CALENDAR_DAY_NONE:
        day->SetVisible(false);
        box->SetVisible(false);
        contents->SetVisible(false);
        return;
    case CALENDAR_DAY_PLAYED:
        if (cSeason::Get()->mCalendar->FindAllStarGame(level) == game) {
            mOpponent =
                GetAllStarOpponent(lbl_8061930C->ReadLookupIntByKey(TEAM_LEAGUE, GetTeam()));
            contents->Get("STAR", true)->SetVisible(true);
        } else {
            mOpponent = cSeason::Get()->mCalendar->GetOpponent(level, game, GetTeam());
        }
        ShowPlayedGame(game);
        break;
    case CALENDAR_DAY_HOME:
        mOpponent = lbl_8061930C->GetGameTeam(game, TEAM_AWAY, level);
        ShowHomeGame(game);
        break;
    case CALENDAR_DAY_AWAY:
        mOpponent = lbl_8061930C->GetGameTeam(game, TEAM_HOME, level);
        ShowAwayGame(game);
        break;
    case CALENDAR_DAY_OFF:
        contents->SetVisible(false);
        break;
    case CALENDAR_DAY_ALL_STAR:
        mOpponent = GetAllStarOpponent(lbl_8061930C->ReadLookupIntByKey(TEAM_LEAGUE, GetTeam()));
        contents->Get("STAR", true)->SetVisible(true);
        ShowAllStarGame(game);
        break;
    }
    box->SetVisible(true);
    if (mKind != CALENDAR_DAY_ALL_STAR)
        box->SetIndex(mKind);
    else
        box->SetIndex(CALENDAR_DAY_OFF);
}

// Marks the square when its day is today.
void cFECalendarCell::ShowToday() {
    PackedCalendarDate today = fn_80329FA0(cSeason::Get()->GetCurrentDay());
    if (mDate.month == today.month && mDate.day == today.day && mDate.year == today.year)
        mHighlight->SetSelected(true);
    else
        mHighlight->SetSelected(false);
}

// Draws the square again if a game of its day can still change it.
void cFECalendarCell::Update() {
    if (mKind == CALENDAR_DAY_HOME || mKind == CALENDAR_DAY_AWAY ||
        (mKind == CALENDAR_DAY_PLAYED && mSecondGame != kNoGame) ||
        mKind == CALENDAR_DAY_ALL_STAR)
        Refresh();
    ShowToday();
}
