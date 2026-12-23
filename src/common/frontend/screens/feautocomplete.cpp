#include "common/frontend/screens/feautocomplete.h"

#include "common/database/databaselocale.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

const int kJobFrames = 60;

// Starts with nothing to do.
cFEAutoComplete::cFEAutoComplete(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEOverlay(name, visible, enabled, x, y, width, height, layer), mPickCount(0), mMeterWidth(0),
      mStartFrame(0), mEndFrame(0), mFrames(kJobFrames), mFilled(0.0f),
      mTargetStop(SEASON_STOP_NONE), mIsReached(0), mIsRunning(0), mSeason(0), mMeterBar(0),
      mFinished(0), mScreen(0) {}

// Stays hidden until it is started, with the meter empty.
void cFEAutoComplete::Init() {
    SetVisible(false);
    SetEnabled(false);
    mMeterBar = Get("METERBAR", true);
    mMeterWidth = mMeterBar->mWidth;
    mMeterBar->SetWidth(0);
}

// Nothing is left to do when the season has passed the stop already. The season stops in the
// order of the off-season: retirements, the draft, free agents, staff and spring training.
void cFEAutoComplete::Start(int stop, cFEMenuScreen* screen, cFEAutoCompleteCallback finished) {
    mScreen = screen;
    mFinished = finished;
    mTargetStop = stop;
    mSeason = cSeason::Get();
    mIsRunning = 1;
    int current = mSeason->mStop;
    mIsReached = 0;
    if (current != stop) {
        switch (stop) {
        case SEASON_STOP_DRAFT:
            if (current != SEASON_STOP_RETIREMENTS)
                mIsReached = 1;
            break;
        case SEASON_STOP_USER_PICK:
            if (current != SEASON_STOP_RETIREMENTS && current != SEASON_STOP_DRAFT)
                mIsReached = 1;
            break;
        case SEASON_STOP_DRAFT_DONE:
            if (current != SEASON_STOP_RETIREMENTS && current != SEASON_STOP_DRAFT
                && current != SEASON_STOP_USER_PICK)
                mIsReached = 1;
            break;
        case SEASON_STOP_CONTRACTS:
            if (current == SEASON_STOP_FREE_AGENTS
                || current == SEASON_STOP_SPRING_TRAINING
                || current == SEASON_STOP_STAFF)
                mIsReached = 1;
            break;
        case SEASON_STOP_FREE_AGENTS:
            if (current == SEASON_STOP_SPRING_TRAINING || current == SEASON_STOP_STAFF)
                mIsReached = 1;
            break;
        case SEASON_STOP_STAFF:
            if (current == SEASON_STOP_SPRING_TRAINING)
                mIsReached = 1;
            break;
        case SEASON_STOP_SPRING_TRAINING:
            if (current == SEASON_STOP_END_OF_SPRING_TRAINING)
                mIsReached = 1;
            break;
        case SEASON_STOP_TRADE_OFFER:
        case SEASON_STOP_INJURY:
        case SEASON_STOP_PLAYER_HEALED:
        case SEASON_STOP_DISABLED_LIST:
        case SEASON_STOP_ALL_STARS:
        case SEASON_STOP_TRADE_DEADLINE:
        case SEASON_STOP_TARGET_DAY:
        case SEASON_STOP_END_OF_REGULAR_SEASON:
        case SEASON_STOP_END_OF_PLAYOFFS:
        case SEASON_STOP_END_OF_SPRING_TRAINING:
        case SEASON_STOP_REGULAR_SEASON:
        case SEASON_STOP_RAINOUT:
        case SEASON_STOP_RETIREMENTS:
        case SEASON_STOP_OWNER_NEWS:
            mIsReached = 1;
            break;
        }
    }
    if (mIsReached || current == SEASON_STOP_NONE) {
        mTargetStop = SEASON_STOP_NONE;
        Finish();
    } else {
        if (current == mTargetStop)
            mIsReached = 1;
        Open();
        ShowStop();
        mSeason->Resume(1);
    }
}

// Closes and tells the screen that opened it.
void cFEAutoComplete::Finish() {
    Close();
    if (mFinished)
        mFinished(mScreen);
}

// The name of the job that the season has stopped for.
int cFEAutoComplete::GetStopText() {
    switch (mSeason->mStop) {
    case SEASON_STOP_SPRING_TRAINING:
        return 17101;
    case SEASON_STOP_RETIREMENTS:
        return 8090;
    case SEASON_STOP_DRAFT:
        return 15501;
    case SEASON_STOP_USER_PICK:
        return 14997;
    case SEASON_STOP_STAFF:
        return 23704;
    case SEASON_STOP_DRAFT_DONE:
        return 7100;
    case SEASON_STOP_CONTRACTS:
        return 16700;
    case SEASON_STOP_FREE_AGENTS:
        return 6412;
    default:
        return 17101;
    }
}

// Writes what the game is doing now. The user's picks in the draft are counted.
void cFEAutoComplete::WriteCaption(unsigned short* text) {
    unsigned short pick[104];
    unsigned short number[104];
    switch (mSeason->mStop) {
    case SEASON_STOP_USER_PICK:
        ++mPickCount;
        USTR_strcpy(pick, lbl_8061977C->GetText(14997));
        USTR_sprintf(number, lbl_8061977C->GetText(9016), mPickCount);
        AppendText(pick, number);
        USTR_substitute(text, lbl_8061977C->GetText(6418), pick);
        break;
    case SEASON_STOP_RETIREMENTS:
    case SEASON_STOP_DRAFT:
    case SEASON_STOP_STAFF:
        USTR_substitute(text, lbl_8061977C->GetText(6420), lbl_8061977C->GetText(GetStopText()));
        break;
    default:
        USTR_substitute(text, lbl_8061977C->GetText(6418), lbl_8061977C->GetText(GetStopText()));
        break;
    }
}

// Shows the next job for a second.
void cFEAutoComplete::ShowStop() {
    unsigned short text[200];
    mFilled = 0.0f;
    mStartFrame = cFEManager::sFrameCount;
    mEndFrame = cFEManager::sFrameCount + kJobFrames;
    WriteCaption(text);
    Get("CAPTION", true)->AsText()->SetText(text);
}

// Fills the meter with the time that has passed.
void cFEAutoComplete::UpdateMeter() {
    float filled = (cFEManager::sFrameCount - mStartFrame) / (float)kJobFrames;
    if (cFEManager::sFrameCount > mEndFrame)
        filled = 1.0f;
    if (filled > mFilled) {
        mFilled = filled;
        SetMeterBarValue(mMeterBar, mMeterWidth, filled);
    }
}

// Goes on to the next job when the season has stopped again, and finishes after the last one.
void cFEAutoComplete::Update() {
    int running = mIsRunning;
    if (running) {
        if (cFEManager::sFrameCount < mEndFrame) {
            UpdateMeter();
        } else if (running == 1
                   && (mSeason->mState == SEASON_STOPPED || mSeason->mState == SEASON_IDLE)) {
            int stop = mSeason->mStop;
            if (mIsReached == 1) {
                if (stop != mTargetStop) {
                    mTargetStop = SEASON_STOP_NONE;
                    mIsRunning = 0;
                    Finish();
                    return;
                }
            } else if (stop == mTargetStop) {
                mIsReached = 1;
            }
            ShowStop();
            mSeason->Resume(1);
            mIsRunning = running;
        }
    }
}
