#include "common/frontend/screens/fesimprogress.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/namelist.h"
#include "common/database/playerlists.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/database/standings.h"
#include "common/database/teamrecords.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feplayoffs.h"
#include "realcore/realstd/ustr.h"
#include "common/audio/audio.h"

// Starts with a meter that takes a second to fill.
cFESimProgress::cFESimProgress(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFENotifiedSimProg(name, visible, enabled, x, y, width, height, layer) {
    mStartFrame = 0;
    mEndFrame = 0;
    mFrames = 60;
    mFilled = 0.0f;
    mIsTimed = 0;
}

// Shows where the season is. A few days, and the parts of the offseason, get the meter that goes by
// time.
void cFESimProgress::ShowStart() {
    int frames = 60;

    int firstDay = cSeason::Get()->mFirstDay;
    if (cSeason::Get()->mTargetDay - firstDay <= 6 || mTarget == SIM_TARGET_YEAR_END ||
        mTarget == SIM_TARGET_FREE_AGENTS || mTarget == SIM_TARGET_NEXT_STAGE) {
        mIsTimed = 1;
        if (mTarget == SIM_TARGET_FREE_AGENTS)
            frames = 480;
    } else {
        mIsTimed = 0;
    }
    if (mIsTimed) {
        mFilled = 0.0f;
        mStartFrame = cFEManager::sFrameCount;
        mEndFrame = cFEManager::sFrameCount + frames;
        SetMeterBarValue(mMeterBar, mMeterWidth, 0.0f);
        ShowProgress();
    } else {
        cFENotifiedSimProg::ShowStart();
    }
}

// Closes the popup, but not before its meter is full.
void cFESimProgress::End(const char* reason) {
    if (mUnk338 && !IsMeterFull()) {
        UpdateMeter();
    } else {
        mIsTimed = 0;
        cFENotifiedSimProg::End(reason);
    }
}

// Fills the meter a little more.
void cFESimProgress::UpdateMeter() {
    if (mIsTimed) {
        if (mUnk338) {
            float value = (cFEManager::sFrameCount - mStartFrame) * (1.0f / 60);
            if (cFEManager::sFrameCount > mEndFrame)
                value = 1.0f;
            if (value > mFilled) {
                mFilled = value;
                SetMeterBarValue(mMeterBar, mMeterWidth, value);
            }
        }
    } else {
        cFENotifiedSimProg::UpdateMeter();
    }
}

// Whether the meter has reached its full width.
bool cFESimProgress::IsMeterFull() {
    if (mIsTimed && mMeterBar->mWidth < mMeterWidth)
        return false;
    return true;
}

// Plays the next round of the playoffs when the last one is over at every level.
void cFESimProgress::SetupNextPlayoffScheduleIfPossible() {
    cDatabaseTableManager* manager = lbl_8061930C;
    mTarget = SIM_TARGET_PLAYOFF_ROUND;
    bool allDone = true;
    bool isRoundLeft = false;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        // Nobody plays on when the round is over, or when the clubs of all users are done with it:
        // the status is 2 for a club that is out and 4 for one that has won its series.
        bool isDone = false;
        if (IsPlayoffRoundOver(level) == 1) {
            isDone = true;
        } else {
            bool isFinished = true;
            unsigned int count = manager->CountLabelRows();
            for (unsigned int i = 0; i < count; i++) {
                int status = GetPlayoffStatus(manager->GetLabelRowWord(i), level);
                if (status != RACE_ELIMINATED && status != RACE_CLINCHED)
                    isFinished = false;
            }
            if (isFinished == true)
                isDone = true;
        }
        allDone = allDone && isDone;
        isRoundLeft = isRoundLeft || (isDone && GetPlayoffRound(level) <= 1);
    }
    if (allDone == true && isRoundLeft == true) {
        int lastDay = -1;
        for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
            int row = manager->GetLastGame(level);
            if (row != -1) {
                int day = manager->GetGameDay(row, level);
                if (day > lastDay)
                    lastDay = day;
            }
        }
        mTargetDay = lastDay + 1;
        cSeason::Get()->Play();
        mState = SIMSTATE_SIMMING;
        Start(0, 1, 6, 0);
    } else {
        End("From SetupNextPlayoffScheduleIfPossible");
    }
}

// Plays the year that is left after the playoffs.
void cFESimProgress::PlayOffseason() {
    mTarget = SIM_TARGET_OFFSEASON;
    if (cSeason::Get()->mStop == SEASON_STOP_END_OF_PLAYOFFS)
        cSeason::Get()->ClearStop();
    mTargetDay = cSeason::Get()->GetCurrentDay() + 365;
    cSeason::Get()->PlayToDay(mTargetDay);
    mState = SIMSTATE_OFFSEASON;
    Start(0, 1, 7, -1);
    cFESettings::Get()->mData.mOffseasonStep = 0;
}

// Plays the rest of the regular season.
void cFESimProgress::PlayRegularSeason() {
    mTarget = SIM_TARGET_REGULAR_SEASON;
    cSeason* season = cSeason::Get();
    if (season->mStop == SEASON_STOP_END_OF_REGULAR_SEASON)
        season->ClearStop();
    season->Play();
    mState = SIMSTATE_WAITING_FOR_LOADING_TO_END;
    Start(0, 1, 5, -1);
    FrontendAudio::Get()->Play(157);
}

// Puts the rosters of the other clubs in order, with the free agents, while the popup is up.
void cFESimProgress::FixOtherRosters() {
    mTarget = SIM_TARGET_ROSTERS;
    mState = SIMSTATE_WAITING_FOR_LOADING_TO_END;
    Start(0, 1, 8, -1);
    ClearSeasonEndsShown();
    cTeamList<130> teams;
    cPlayerList<3250> freeAgents;
    ListTeams(&teams, TEAMS_MAJORS | TEAMS_IN_LEAGUES);
    ListFreeAgents(&freeAgents, 0);
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        unsigned int organization = lbl_8061930C->GetOrganization(teams[i]);
        if (organization != lbl_8061930C->GetLabelRowWord(0))
            FixRosters(organization, &freeAgents);
    }
}

// Plays the rest of spring training.
void cFESimProgress::PlaySpringTraining() {
    mTarget = SIM_TARGET_SPRING_TRAINING;
    cSeason* season = cSeason::Get();
    if (season->mStop == SEASON_STOP_END_OF_SPRING_TRAINING)
        season->ClearStop();
    season->Play();
    mState = SIMSTATE_WAITING_FOR_LOADING_TO_END;
    Start(0, 1, 9, -1);
}

// Tells how the club and its affiliates did in the playoffs before it plays on.
void cFESimProgress::ShowPlayoffResults() {
    unsigned short text[400];
    DatabaseLocaleResources* locale = lbl_8061977C;
    unsigned int team = lbl_8061930C->GetLabelRowWord(0);
    int major = GetPlayoffStatusText(GetPlayoffStatus(team, kTeamLevelMajor));
    int tripleA = GetPlayoffStatusText(GetPlayoffStatus(team, kTeamLevelAAA));
    int doubleA = GetPlayoffStatusText(GetPlayoffStatus(team, kTeamLevelAA));
    int singleA = GetPlayoffStatusText(GetPlayoffStatus(team, kTeamLevelA));
    USTR_sprintf(text, locale->GetText(14576), locale->GetText(major), locale->GetText(tripleA),
                 locale->GetText(doubleA), locale->GetText(singleA));
    GetPopup()->Set(this, OnResultsClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0,
                    1, 0);
    GetPopup()->Open();
}

// Plays on once the popup with the results of the playoffs is closed.
void cFESimProgress::OnResultsClosed(int choice, cFEMenuScreen* screen) {
    ((cFESimProgress*)screen)->SetupNextPlayoffScheduleIfPossible();
}

// Shows the popup while the clubs sign free agents.
void cFESimProgress::WaitForFreeAgents() {
    mTarget = SIM_TARGET_FREE_AGENTS;
    mState = SIMSTATE_WAITING_FOR_LOADING_TO_END;
    Start(0, 1, 10, -1);
}

// Shows the popup until the next stage of the offseason is ready.
void cFESimProgress::WaitForNextStage() {
    mTarget = SIM_TARGET_NEXT_STAGE;
    mState = SIMSTATE_WAITING_FOR_LOADING_TO_END;
    Start(0, 1, 11, -1);
}
