// feseasonoverlay.h: what the popups that play days of the season share. EA's name of the class is
// not known; the names are ours (evidence.tsv).
#ifndef FESEASONOVERLAY_H
#define FESEASONOVERLAY_H

#include "common/frontend/fepopup.h"

// Asks the user what to do when the season stops: a player is hurt or healthy again, another club
// offers a trade, the rosters are not good enough. Each reason has a Show function, which opens the
// popup, and a function that the popup calls with the answer.
class cFESeasonOverlay : public cFEOverlay {
public:
    cFESeasonOverlay(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
        : cFEOverlay(name, visible, enabled, x, y, width, height, layer) {
        mMayQuit = 0;
        mPopup = 0;
        mStop = 0;
        mIsAsking = 1;
        mWasAsking = 0;
        mDoneCallback = 0;
        mLastDays[0] = 0;
        mLastDays[1] = 0;
        mLastDays[2] = 0;
        mLastDays[3] = 0;
    }

    virtual ~cFESeasonOverlay() {}

    virtual void Init();

    // Show why the season has stopped.
    virtual void ShowInjury();
    virtual void ShowHealedPlayer();
    virtual void ShowDisabledPlayer();
    virtual void ShowMessage(const unsigned short* text);
    virtual void ShowAllStars();
    virtual void ShowTradeDeadline();
    virtual void ShowTradeOffer();
    virtual void ShowRosters();
    virtual void ShowPhaseQuestion(int phase);
    virtual void ShowPhaseMessage(int phase);
    virtual void ShowSavedPopup();
    virtual void ShowRainout();
    virtual void ShowLastDay();
    virtual void ShowEndOfRegularSeason();
    virtual void ShowEndOfPlayoffs();
    virtual void ShowSpringTraining();
    virtual void ShowEndOfSpringTraining();
    virtual void ShowOwnerNews();
    // Leaves for the screen REVIEWTRADE with the trade that another club offers.
    virtual void ReviewTrade();
    virtual void AcceptTrade();

    // What the season stopped for has been dealt with. The first is only told; the second ends the
    // run of days, and the third goes on with it.
    virtual void OnStopSeen(int stop) {}
    virtual void QuitDays(int stop) {}
    virtual void ContinueDays(int stop) {}

    // Look whether the season has stopped, before a day and after its games, and show why. The answer
    // is whether the days have to wait.
    int CheckBeforeDay(bool mayQuit);
    int CheckAfterGames(bool mayQuit);

    // Sets what to call when a part of the year is over, to go on to the next screen.
    void SetDoneCallback(void (*callback)()) { mDoneCallback = callback; }

protected:
    cFEPopup* GetPopup() { return mPopup; }
    void ShowTrade();
    void CallDone();
    static const char* GetRosterScreen(int problem);

    // What the popup calls with the user's answer.
    static void OnInjuryAnswer(int choice, cFEMenuScreen* owner);
    static void OnHealedPlayerAnswer(int choice, cFEMenuScreen* owner);
    static void OnDisabledPlayerAnswer(int choice, cFEMenuScreen* owner);
    static void OnTradeOfferAnswer(int choice, cFEMenuScreen* owner);
    static void OnTradeSeen(int choice, cFEMenuScreen* owner);
    static void OnRostersAnswer(int choice, cFEMenuScreen* owner);
    static void OnEndSeen(int choice, cFEMenuScreen* owner);
    static void OnMessageSeen(int choice, cFEMenuScreen* owner);
    static void OnContinueAnswer(int choice, cFEMenuScreen* owner);
    static void OnOwnerNewsAnswer(int choice, cFEMenuScreen* owner);
    static void OnOwnerNewsSeen(int choice, cFEMenuScreen* owner);

    int mMayQuit; // the user sees the days go by, and may end the run
    cFEPopup* mPopup;
    int mStop;      // why the season has stopped, an eSeasonStop
    int mIsAsking;  // the season had stopped the last time it was checked
    int mWasAsking; // and the time before that
    void (*mDoneCallback)(); // called when the user has read that a part of the year is over
    int mLastDays[4]; // the last day of the season of each level
    unsigned int mTeam; // the club that cannot play
    int mProblem;       // and what is wrong with it, an eRosterProblem
};

#endif
