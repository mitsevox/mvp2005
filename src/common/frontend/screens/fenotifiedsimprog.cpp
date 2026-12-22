#include "common/frontend/screens/fenotifiedsimprog.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/feshape.h"
#include "common/frontend/screens/fefticker.h"
#include "common/frontend/screens/feplayoffs.h"
#include "realcore/realstd/ustr.h"
#include "unk/audio.h"
#include "unk/calendar.h"

#include <stdio.h>
#include <string.h>

// The days that the meters of the four levels show.
extern int lbl_806217B0;
extern int lbl_806217B4;
extern int lbl_806217B8;
extern int lbl_806217BC;

// The record of the clubs' days, when one is kept.
struct DiagnosticSample;
extern DiagnosticSample* lbl_806215DC;

// The texts for how well the manager does and how much the fans of a club care.
int GetManagerRatingText();
int GetFanInterestText(unsigned int team);
int CountEmails(int folder);
// Writes down how the clubs of the organization do on a day.
void AddDiagnosticSample(float major, float tripleA, float doubleA, float singleA,
                         float majorWinning, float tripleAWinning, float doubleAWinning,
                         float singleAWinning, const unsigned short* grade);

// Whether samples of how the clubs do are kept, for the programmers.
static inline bool HasDiagnosticSamples() {
    return lbl_806215DC != 0;
}

// Starts with nothing to play.
cFENotifiedSimProg::cFENotifiedSimProg(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFESeasonOverlay(name, false, enabled, x, y, width, height, layer) {
    mEndCallback = 0;
    mStopCallback = 0;
    mTarget = SIM_TARGET_NEXT_DAY;
    mTargetDay = 0;
    mUnk31C = 0;
    mTeam = 0;
    mValue = 0;
    mFirstDay = 0;
    mMeterWidth = 0.0f;
    mState = SIMSTATE_IDLE;
    mCancelled = 0;
    mUnk338 = 0;
    mWithDates = -1;
    mCurrentDate = 0;
    mTargetDate = 0;
    mArrangement = 0;
    mMeterBar = 0;
    mCell = 0;
    mRatingDay = 0;
    mRatingText = 7113;
}

// Looks up the parts of the popup and hides it until there is something to play.
void cFENotifiedSimProg::Init() {
    cFESeasonOverlay::Init();
    cFEGroup* group = Get("FANCY", true)->AsGroup();
    mMeterWidth = group->GetPath("METER/METERBAR")->mWidth;
    mTargetDate = group->Get("DESTNDATE", true)->AsText();
    mCurrentDate = group->Get("CURDATE", true)->AsText();
    mCell = group->Get("CELL", true)->AsGridGroup();
    ShowArrangement();
    ShowTitle(0);
    SetEnabled(false);
    SetVisible(false);
    lbl_806217B0 = 0;
    lbl_806217B4 = 0;
    lbl_806217B8 = 0;
    lbl_806217BC = 0;
}

// Has the manager's record, or the league the club trains in, fit the part of the year.
void cFENotifiedSimProg::OnEnter() {
    cFESeasonOverlay::OnEnter();
    Get("FRANCHISE", true)->SetHighlighted(true);
    if (cSeason::Get()->IsSpringTraining()) {
        Get("MGRRATING", true)->SetVisible(false);
        Get("X0Y1", true)->SetVisible(false);
        Get("X0Y2", true)->SetVisible(false);
        Get("X0Y3", true)->SetVisible(false);
        cDatabaseTableManager* manager = lbl_8061930C;
        unsigned short text[64];
        int league = manager->ReadPayloadValueByKey(ORG_SPRING, manager->GetLabelRowWord(0));
        USTR_strcpy(text, lbl_8061977C->GetText(league ? 16472 : 16471));
        text[3] = 0;
        Get("CELL", true)->AsGridGroup()->Get("X0Y0", true)->AsGroup()->Get("LEAGUE", true)
            ->AsText()->SetText(text);
    }
    if (cFESettings::Get()->IsOwner())
        Get("MGRRATINGTXT", true)->AsText()->SetTextId(23801);
}

// Plays up to a day.
void cFENotifiedSimProg::PlayToDay(int day, int withDates, int value2, int title, int value4) {
    mTarget = SIM_TARGET_DAY;
    mTargetDay = day;
    cSeason::Get()->PlayToDay(day);
    mState = SIMSTATE_SIMMING;
    Start(withDates, value2, title, value4);
}

// Plays a day and stops on the one after it.
void cFENotifiedSimProg::PlayPastDay(int day, int withDates, int value2, int title, int value4) {
    mTarget = SIM_TARGET_NEXT_DAY;
    mTargetDay = day + 1;
    cSeason::Get()->PlayToDay(mTargetDay);
    mState = SIMSTATE_SIMMING;
    Start(withDates, value2, title, value4);
}

// Plays without a day to stop on: the season stops by itself before the next game of a user.
void cFENotifiedSimProg::PlaySchedule(int withDates, int value2, int title, int value4) {
    mTarget = SIM_TARGET_SCHEDULE;
    cSeason::Get()->Play();
    mState = SIMSTATE_SIMMING;
    Start(withDates, value2, title, value4);
}

// Plays the day the user looks at, or else the next one.
void cFENotifiedSimProg::PlayNextGame(int withDates, int value2, int title, int value4) {
    int day;

    mTarget = SIM_TARGET_NEXT_GAME;
    if (value2)
        day = cFESettings::Get()->mData.GetDay();
    else
        day = cSeason::Get()->GetCurrentDay();
    mTargetDay = day + 1;
    cSeason::Get()->PlayToDay(mTargetDay);
    mState = SIMSTATE_SIMMING;
    Start(withDates, value2, title, value4);
}

// Plays the rest of the year, up to the first of January.
void cFENotifiedSimProg::PlayToYearEnd(int withDates, int value2, int value3) {
    int title = 4;

    mTarget = SIM_TARGET_YEAR_END;
    if (GetPlayoffRound(0) == -1) {
        title = 5;
        cSeason* season = cSeason::Get();
        season->ClearStop();
        season->Play();
        ShowStart();
    }
    int lastRow = lbl_8061930C->CountGames(0) - 1;
    PackedCalendarDate lastDate = fn_80329FA0(lbl_8061930C->GetGameDay(lastRow, 0));
    PackedCalendarDate date = fn_80329FA0(mTargetDay);
    date.day = 1;
    date.month = 1;
    date.year = lastDate.year + 1;
    mTargetDay = fn_80329E74(date);
    mState = SIMSTATE_YEAR_END;
    Start(withDates, value2, title, value3);
}

// Plays the next day behind the scenes: the popup stays hidden.
void cFENotifiedSimProg::Unk80470710(int value) {
    cSeason* season = cSeason::Get();
    mValue = value;
    mUnk338 = 1;
    mCancelled = 0;
    mTargetDay = season->GetCurrentDay();
    season->PlayToDay(mTargetDay);
    mTarget = SIM_TARGET_UNK13;
    mState = SIMSTATE_CHECKING_START_DAY_TASKS;
    Unk2C8(false);
    SetVisible(false);
}

// Only deals with what is left to do after a game. The popup stays hidden.
void cFENotifiedSimProg::Unk804707B8(int value) {
    mValue = value;
    mUnk338 = 1;
    mCancelled = 0;
    mTarget = SIM_TARGET_UNK13;
    mState = SIMSTATE_CHECKING_AFTER_GAME_TASKS;
    Unk2C8(false);
    SetVisible(false);
}

// Goes on after the season has stopped.
void cFENotifiedSimProg::Resume() {
    switch (mTarget) {
    case SIM_TARGET_DAY:
    case SIM_TARGET_NEXT_DAY:
    case SIM_TARGET_NEXT_GAME:
        cSeason::Get()->PlayToDay(mTargetDay);
        break;
    case SIM_TARGET_YEAR_END:
        cSeason::Get()->PlayToDay(mTargetDay);
        mState = SIMSTATE_SIMMING;
        break;
    case SIM_TARGET_SCHEDULE:
        cSeason::Get()->Play();
        break;
    case SIM_TARGET_UNK13:
        SetVisible(false);
        cSeason::Get()->PlayToDay(mTargetDay);
        break;
    case SIM_TARGET_REGULAR_SEASON:
    case SIM_TARGET_PLAYOFF_ROUND:
    case SIM_TARGET_OFFSEASON:
    case SIM_TARGET_UNK9:
    case SIM_TARGET_SPRING_TRAINING:
        break;
    }
}

// Shows the arrangement that goes with mWithDates, with an empty meter in the middle of the screen.
void cFENotifiedSimProg::ShowArrangement() {
    if (!cFESettings::Get()->IsTournament())
        mTeam = lbl_8061930C->GetLabelRowWord(0);
    if (mWithDates == 1) {
        mArrangement = Get("FANCY", true)->AsGroup();
        Get("PLAIN", true)->SetVisible(false);
        if (mWithDates == 1) {
            int row = 0;
            cOrganizationWalk walk;
            walk.Start(0, lbl_8061930C->GetLabelRowWord(0));
            for (unsigned int team = walk.GetTeam(); team; team = walk.GetNext()) {
                mCell->GetCell(row, 0)
                    ->Get("TEAMLOGO", true)
                    ->AsShapeList()
                    ->SelectTeam(team, false);
                mCell->GetCell(row, 0)->Get("TEAM", true)->AsText()->SetTextId(
                    GetTeamName2IdByKey(team));
                row++;
            }
        }
    } else {
        mArrangement = Get("PLAIN", true)->AsGroup();
        Get("FANCY", true)->SetVisible(false);
    }
    mMeterBar = mArrangement->GetPath("METER/METERBAR");
    mMeterBar->SetWidth(0);
    CenterOnScreen(mArrangement);
    mArrangement->SetVisible(true);
}

// Shows one of the texts above the meter.
void cFENotifiedSimProg::ShowTitle(int title) {
    if (!title)
        return;
    mArrangement->Get("TEXT", true)->SetVisible(false);
    mArrangement->Get("VARTEXT", true)->SetVisible(true);
    cFEText* caption =
        mArrangement->Get("VARTEXT", true)->AsGroup()->Get("CAPTION", true)->AsText();
    switch (title) {
    case 1:
        caption->SetTextId(14637);
        break;
    case 2:
        caption->SetTextId(14630);
        break;
    case 3:
        caption->SetTextId(14635);
        break;
    case 4:
        caption->SetTextId(14636);
        break;
    case 5:
        caption->SetTextId(14627);
        break;
    case 6:
        caption->SetTextId(14629);
        break;
    case 7:
        caption->SetTextId(14628);
        break;
    case 8:
        caption->SetTextId(14625);
        break;
    case 9:
        caption->SetTextId(14626);
        break;
    case 10:
        caption->SetTextId(16799);
        break;
    case 11:
        caption->SetTextId(20413);
        break;
    }
}

// Opens the popup and starts its meter.
void cFENotifiedSimProg::Start(int withDates, int value2, int title, int value4) {
    mFirstDay = cSeason::Get()->mFirstDay;
    mUnk338 = value2;
    mValue = value4;
    mCancelled = 0;
    if (mWithDates != withDates) {
        mWithDates = withDates;
        ShowArrangement();
    }
    ShowTitle(title);
    Unk2C8(false);
    if (mTarget != SIM_TARGET_YEAR_END)
        ShowStart();
}

// The button stops the season, but only on the way to a day.
bool cFENotifiedSimProg::OnAccept(int pad) {
    if (cSeason::Get()->mState != SEASON_STOPPED &&
        (mTarget == SIM_TARGET_DAY || mTarget == SIM_TARGET_NEXT_DAY))
        Cancel();
    return true;
}

// Closes the popup and tells the screen that opened it.
void cFENotifiedSimProg::End(const char* reason) {
    mState = SIMSTATE_IDLE;
    Unk2C8(true);
    if (!mCancelled && !mUnk338)
        FrontendAudio::Get()->Play(157);
    if (mEndCallback)
        mEndCallback(mCancelled, mValue);
}

// Shows where the season is before the first day is played.
void cFENotifiedSimProg::ShowStart() {
    cSeason* season = cSeason::Get();

    if (season->IsRegularSeason()) {
        cDatabaseTableManager* manager = lbl_8061930C;
        int major = manager->CountGames(kTeamLevelMajor) - 1;
        int tripleA = manager->CountGames(kTeamLevelAAA) - 1;
        int doubleA = manager->CountGames(kTeamLevelAA) - 1;
        int singleA = manager->CountGames(kTeamLevelA) - 1;
        mLastDays[kTeamLevelMajor] = manager->GetGameDay(major, kTeamLevelMajor);
        mLastDays[kTeamLevelAAA] = manager->GetGameDay(tripleA, kTeamLevelAAA);
        mLastDays[kTeamLevelAA] = manager->GetGameDay(doubleA, kTeamLevelAA);
        mLastDays[kTeamLevelA] = manager->GetGameDay(singleA, kTeamLevelA);
    }
    if (mWithDates == 1) {
        unsigned short dateText[100];
        unsigned short text[100];
        PackedCalendarDate date = fn_80329FA0(season->mTargetDay);
        FormatDate(&date, dateText, 2);
        USTR_substitute(text, lbl_8061977C->GetText(16834), dateText);
        mTargetDate->SetText(text);
    }
    ShowProgress();
}

// Shows the chemistry of the club of a level, on the days it plays.
void cFENotifiedSimProg::ShowChemistry(int row, int day, int level, int* lastDay) {
    cSeason* season = cSeason::Get();
    unsigned int major = lbl_8061930C->GetLabelRowWord(0);

    if (*lastDay == day)
        return;
    unsigned int team = lbl_8061930C->ReadPayloadIntByKey(level, major);
    if (*lastDay && season->mCalendar->HasGame(day, team) != 1)
        return;
    *lastDay = day;
    float chemistry = season->GetTeamStrength(team);
    SetMeterValue(mCell->GetCell(row, 0)->Get("METER", true)->AsGroup(), chemistry);
    if (HasDiagnosticSamples() && level == 0) {
        unsigned int tripleA = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_AAA, major);
        unsigned int doubleA = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_AA, major);
        unsigned int singleA = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_A, major);
        float chemistryAAA = season->GetTeamStrength(tripleA);
        float chemistryAA = season->GetTeamStrength(doubleA);
        float chemistryA = season->GetTeamStrength(singleA);
        float winning = lbl_8061930C->ReadLookupPairFloatByKey(5, team, 1);
        float winningAAA = lbl_8061930C->ReadLookupPairFloatByKey(5, tripleA, 1);
        float winningAA = lbl_8061930C->ReadLookupPairFloatByKey(5, doubleA, 1);
        float winningA = lbl_8061930C->ReadLookupPairFloatByKey(5, singleA, 1);
        AddDiagnosticSample(chemistry, chemistryAAA, chemistryAA, chemistryA, winning, winningAAA,
                            winningAA, winningA, lbl_8061977C->GetText(GetManagerRatingText()));
    }
}

// Shows the day and how the user's clubs are doing: won and lost, games left and chemistry. Below
// that the manager's rating and the number of new messages.
void cFENotifiedSimProg::ShowProgress() {
    unsigned short text[52];
    char number[56];
    cDatabaseTableManager* manager = lbl_8061930C;

    UpdateMeter();
    if (mWithDates != 1)
        return;
    int row = 0;
    cOrganizationWalk walk;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    walk.Start(0, manager->GetLabelRowWord(0));
    unsigned int team = walk.GetTeam();
    for (DatabaseTeamLevel level = kTeamLevelMajor; team; ++level, row++) {
        cFEGroup* cell = mCell->GetCell(row, 0);
        int won = (int)manager->ReadLookupPairFloatByKey(0, team, 1);
        int lost = (int)manager->ReadLookupPairFloatByKey(1, team, 1);
        USTR_sprintf(text, lbl_8061977C->GetText(9013), won, lost);
        cell->Get("WLRECORD", true)->AsText()->SetText(text);
        int left = calendar->CountGamesLeft(team);
        if (left < 0)
            left = 1;
        sprintf(number, "%d", left);
        cell->Get("NUMGAMESLEFT", true)->AsText()->SetText(number);
        team = walk.GetNext();
    }
    int day = cSeason::Get()->GetCurrentDay();
    ShowChemistry(0, day, 0, &lbl_806217B0);
    ShowChemistry(1, day, 1, &lbl_806217B4);
    ShowChemistry(2, day, 2, &lbl_806217B8);
    ShowChemistry(3, day, 3, &lbl_806217BC);
    PackedCalendarDate date = fn_80329FA0(day);
    FormatDate(&date, text, 2);
    mCurrentDate->SetText(text);
    if (cFESettings::Get()->IsDynasty()) {
        int rating = GetManagerRatingText();
        Get("MGRRATINGVAL", true)->AsText()->SetTextId(rating);
    } else if (cFESettings::Get()->IsOwner()) {
        if (day != mRatingDay) {
            mRatingText = GetFanInterestText(
                manager->ReadPayloadIntByKey(ORG_TEAM_MLB, manager->GetLabelRowWord(0)));
            mRatingDay = day;
        }
        Get("MGRRATINGVAL", true)->AsText()->SetTextId(mRatingText);
    }
    cFEGroup* email = Get("EMAIL", true)->AsGroup();
    int count = CountEmails(0);
    if (count > 0) {
        sprintf(number, "(%d)", count);
        email->Get("TXT", true)->AsText()->SetText(number);
        email->SetVisible(true);
    } else {
        email->SetVisible(false);
    }
}

// Fills the meter as far as the days are played.
void cFENotifiedSimProg::UpdateMeter() {
    cSeason* season = cSeason::Get();
    int day = season->mDay;
    float value;
    if (mFirstDay != season->mTargetDay)
        value = (float)(day - mFirstDay) / (float)(season->mTargetDay - mFirstDay);
    else
        value = 1.0f;
    if (value < 0.0f)
        value = 0.0f;
    if (value > 1.0f)
        value = 1.0f;
    SetMeterBarValue(mMeterBar, mMeterWidth, value);
}

// Takes the popup off the screen while it goes on.
void cFENotifiedSimProg::Hide() {
    SetVisible(false);
}

// Shows the popup again, with the news ticker standing still.
void cFENotifiedSimProg::Show() {
    cFEFTicker* ticker = (cFEFTicker*)cFEManager::Get()->FindScreen("FTICKER");
    if (ticker)
        ticker->SetStopped(1);
    SetVisible(true);
}

// Leaves for the trade that another club offers, and tidies the calendar up first.
void cFENotifiedSimProg::Unk370() {
    cFEScreen* calendar = cFEManager::Get()->FindScreen("CALENDAR");
    if (calendar)
        calendar->OnExited();
    ReviewTrade();
}

// Plays on while the season runs, asks the user what to do when it stops, and closes the popup when
// there is nothing left to play and the meter is full.
void cFENotifiedSimProg::Update() {
    cFESeasonOverlay::Update();
    cSeason* season = cSeason::Get();
    if (!mEnabled)
        return;
    int targetDay = season->mTargetDay;
    int day = season->GetCurrentDay();
    bool unk2DC = !mUnk338; // both functions keep it in mUnk2DC
    if ((GetState() == SIMSTATE_SIMMING && mTargetDay != day && targetDay != -1 && !mUnk338) ||
        GetState() == SIMSTATE_CHECKING_START_DAY_TASKS || mTarget == SIM_TARGET_YEAR_END) {
        if (Unk800E8C3C(unk2DC))
            return;
    }
    if (GetState() != SIMSTATE_CHECKING_START_DAY_TASKS) {
        if (Unk800E8E18(unk2DC))
            return;
    }
    if (GetState() == SIMSTATE_YEAR_END) {
        ShowProgress();
        if (season->mState == SEASON_IDLE && IsMeterFull()) {
            ShowTitle(4);
            Resume();
            ShowStart();
        } else if (season->mStop == SEASON_STOP_END_OF_PLAYOFFS && IsMeterFull()) {
            End("Ending Sim because we got into a bad situation");
        }
    } else if (GetState() == SIMSTATE_WAITING_FOR_LOADING_TO_END) {
        ShowProgress();
        if ((season->mState == SEASON_IDLE || season->mState == SEASON_STOPPED) && IsMeterFull())
            End("From SIMSTATE_WATIING_FOR_LOADING_TO_END");
    } else if (GetState() == SIMSTATE_CHECKING_AFTER_GAME_TASKS ||
               GetState() == SIMSTATE_CHECKING_START_DAY_TASKS) {
        End("From SIMSTATE_CHECKING_AFTER_GAME_TASKS || SIMSTATE_CHECKING_START_DAY_TASKS");
    } else if (GetState() == SIMSTATE_OFFSEASON) {
        if (season->mState == SEASON_IDLE || season->ArePlayoffsOver()) {
            season->ClearStop();
            cSeason::Get()->Play();
            mState = SIMSTATE_WAITING_FOR_LOADING_TO_END;
        }
    } else if (GetState() == SIMSTATE_SIMMING) {
        ShowProgress();
        if ((season->mState == SEASON_IDLE || season->mState == SEASON_STOPPED) && IsMeterFull()) {
            if (mTarget == SIM_TARGET_YEAR_END && GetPlayoffRound(0) <= 1) {
                mState = SIMSTATE_YEAR_END;
                season->Play();
            } else {
                End("From SIMSTATE_SIMMING");
            }
        }
    }
}

// The pointer on CANCEL stops the season.
bool cFENotifiedSimProg::Unk248(cFEElement* element) {
    if (element->mType == FEELEMENT_GROUP && strcmp(element->mName, "CANCEL") == 0)
        Cancel();
    return false;
}

// Stops the season at the user's wish.
void cFENotifiedSimProg::Cancel() {
    FrontendAudio::Get()->Play(160);
    cSeason::Get()->Stop();
    mCancelled = 1;
}

// Tells the screen that opened the popup when a game is rained out or the target day is reached.
void cFENotifiedSimProg::Unk380(int stop) {
    if (stop == SEASON_STOP_RAINOUT || stop == SEASON_STOP_TARGET_DAY) {
        if (mStopCallback)
            mStopCallback();
    }
}

// The same, and stops the season for good.
void cFENotifiedSimProg::Unk388(int stop) {
    if (stop == SEASON_STOP_RAINOUT || stop == SEASON_STOP_TARGET_DAY) {
        if (mStopCallback)
            mStopCallback();
    }
    Cancel();
}

// The same, and goes on with the season.
void cFENotifiedSimProg::Unk390(int stop) {
    if (stop == SEASON_STOP_RAINOUT || stop == SEASON_STOP_TARGET_DAY) {
        if (mStopCallback)
            mStopCallback();
    }
    Resume();
}
