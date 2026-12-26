// fenotifiedsimprog.h: NOTIFIEDSIMPROG, one of the menu screens. The factory (0x800BCF98) builds
// cFENotifiedSimProg for that name.
#ifndef FENOTIFIEDSIMPROG_H
#define FENOTIFIEDSIMPROG_H

#include "common/frontend/feseasonoverlay.h"

class cFEText;

typedef void (*cFESimEndCallback)(int cancelled, int value);
typedef void (*cFESimStopCallback)();

// Up to when the popup plays.
enum eSimTarget {
    SIM_TARGET_DAY,
    SIM_TARGET_NEXT_DAY,
    SIM_TARGET_SCHEDULE = 3,
    SIM_TARGET_NEXT_GAME,
    SIM_TARGET_YEAR_END,
    SIM_TARGET_REGULAR_SEASON,
    SIM_TARGET_PLAYOFF_ROUND,
    SIM_TARGET_OFFSEASON,
    SIM_TARGET_ROSTERS,
    SIM_TARGET_SPRING_TRAINING,
    SIM_TARGET_FREE_AGENTS,
    SIM_TARGET_NEXT_STAGE,
    SIM_TARGET_UNK13
};

// What the popup is doing. Four of the names are EA's (evidence.tsv).
enum eSimState {
    SIMSTATE_IDLE,
    SIMSTATE_SIMMING,
    SIMSTATE_YEAR_END, // plays the last days before the new year
    SIMSTATE_WAITING_FOR_LOADING_TO_END,
    SIMSTATE_CHECKING_AFTER_GAME_TASKS,
    SIMSTATE_CHECKING_START_DAY_TASKS,
    SIMSTATE_OFFSEASON
};

// The popup that plays days of the season without the user and shows how far it is. In progress.
class cFENotifiedSimProg : public cFESeasonOverlay {
public:
    cFENotifiedSimProg(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);
    virtual ~cFENotifiedSimProg() {}

    virtual void Init();
    virtual void Update();
    virtual void SetEnabled(bool enabled) {
        cFEScreen::SetEnabled(enabled);
        SetVisible(enabled);
    }
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnClick(cFEElement* element);
    virtual void ReviewTrade();
    virtual void OnStopSeen(int stop);
    virtual void QuitDays(int stop);
    virtual void ContinueDays(int stop);

    // Closes the popup and tells the screen that opened it. The reason is for the programmers.
    virtual void End(const char* reason);
    // Shows where the season is before the first day is played.
    virtual void ShowStart();
    virtual void UpdateMeter();
    virtual void Hide();
    virtual void Show();
    // Whether the meter may go away.
    virtual bool IsMeterFull() { return true; }

    // Start playing.
    void PlayToDay(int day, int withDates, int value2, int title, int value4);
    void PlayPastDay(int day, int withDates, int value2, int title, int value4);
    void PlaySchedule(int withDates, int value2, int title, int value4);
    void PlayNextGame(int withDates, int value2, int title, int value4);
    void PlayToYearEnd(int withDates, int value2, int value3);
    void DoStartDayTasksHidden(int value);
    void DoAfterGameTasksHidden(int value);

    int GetState() const { return mState; }
    void SetEndCallback(cFESimEndCallback callback) { mEndCallback = callback; }
    void SetStopCallback(cFESimStopCallback callback) { mStopCallback = callback; }

protected:
    void Start(int withDates, int value2, int title, int value4);
    // Goes on after the season has stopped.
    void Resume();
    // Shows the arrangement that goes with mWithDates.
    void ShowArrangement();
    // Shows one of the texts above the meter, 0 to leave it as it is.
    void ShowTitle(int title);
    // Shows the day and how the user's clubs are doing.
    void ShowProgress();
    // Shows the chemistry of the club of a level when it plays on that day.
    void ShowChemistry(int row, int day, int level, int* lastDay);
    void Cancel();

    cFESimEndCallback mEndCallback;
    cFESimStopCallback mStopCallback;
    int mTarget; // an eSimTarget
    int mTargetDay;
    int mUnk31C;
    unsigned int mTeam; // the user's club
    int mValue; // handed on to the callback at the end
    int mFirstDay;
    float mMeterWidth;
    int mState; // an eSimState
    int mCancelled;
    int mUnk338;
    int mWithDates; // which of the two arrangements is shown, -1 for none yet
    cFEText* mCurrentDate;
    cFEText* mTargetDate;
    cFEGroup* mArrangement;
    cFEElement* mMeterBar;
    cFEGridGroup* mCell;
    int mRatingDay; // the day of the owner's rating
    int mRatingText;
};

#endif
