// fecalendar.h: a month of the season as a calendar, with the games of one team in it. GAMECALENDAR
// and PROMOCALENDAR are screens of this kind. The file and class names are ours.
#ifndef FECALENDAR_H
#define FECALENDAR_H

#include "common/frontend/fescreen.h"
#include "common/frontend/screens/fecalendarcell.h"

class cFEGridGroup;
class cFEPopup;

// The base of the calendars. The layout of the month is that of the screen CALENDAR: five weeks of
// seven days, so the last days of a month that needs a sixth week show in the first week of the
// next month.
class cFECalendar : public cFEMenuScreen {
public:
    enum { NUM_WEEKS = 5, NUM_WEEKDAYS = 7, NUM_CELLS = NUM_WEEKS * NUM_WEEKDAYS };

    cFECalendar(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);
    virtual ~cFECalendar() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExited();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    // Another team was picked in the top bar.
    virtual void OnTopBarChange(int league, int team);
    // Keeps the selected square, to see whether the selection moves.
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    // Shows the month and the day that the screen was left with.
    virtual void OnBeforeEnterAnim();

    // Shows the month of the current day and selects the day.
    virtual void ShowToday();
    // The squares were filled for another month, or drawn again.
    virtual void OnMonthShown() {}
    // A day was picked with the accept button.
    virtual void OnDayPicked(cFECalendarCell* cell) {}
    // Fills the list of months: from that of the first game to that of the last one.
    virtual void SetUpMonths();
    virtual void OnTeamChanged(unsigned int team) {}
    virtual cFECalendarCell* GetCell(int index) = 0;
    virtual cFECalendarCell* GetCell(int week, int weekday) = 0;

    // Days were simulated, so what the squares show is old.
    static void SetSimulated(bool simulated) { sSimulated = simulated; }

    void ShowTeam();
    void ShowDay(int day);
    int GetWeek(int index);
    int GetWeekday(int index);
    void RefreshMonth();
    void FillMonth(int index);
    int FillLastDays(int month, int day, int index);
    bool FindGames(const int* games, int count, int day, int* first, int* second, int level);
    int GetMonthAt(int index);
    int GetMonthIndex(int month, int day);
    int GetFirstDayLeftOver(int month);
    bool MustUpdate();
    void UpdateSelection(bool always);
    cFECalendarCell* GetSelectedCell();

protected:
    static bool sSimulated;

    cFESpinGroup* mMonths;
    cFEGridGroup* mCells;
    cFEGridGroup* mHighlights; // the frames of the squares: the one that the player moves
    cFEPopup* mPopup;
    int mMonth;                // 0x144 from 0 for January
    int mFirstMonth;           // 0x148
    unsigned int mTeam;        // 0x14C
    int mYear;                 // 0x150
    int mGameCount;
    int mLastWeek;             // 0x158
    int mLastWeekday;          // 0x15C
    int mPlayoffRound;         // 0x160
};

#endif
