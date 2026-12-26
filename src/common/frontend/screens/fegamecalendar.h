// fegamecalendar.h: GAMECALENDAR, one of the menu screens. The factory (0x800BCF98) builds
// cFEGameCalendar for that name.
#ifndef FEGAMECALENDAR_H
#define FEGAMECALENDAR_H

#include "common/frontend/screens/fecalendar.h"
#include "common/frontend/screens/fecalendarcell.h"

class cFENavBar;
class cFENotifiedSimProg;
class cFEShapeList;
class cFEText;
class cFETextList;

// A day of the calendar of games: the other team, and the result once the game has been played.
class cFEGameCalendarCell : public cFECalendarCell {
public:
    cFEGameCalendarCell() {}
    virtual ~cFEGameCalendarCell() { sShowsPromotions = false; }

    virtual void OnSelected();
    virtual void OnDeselected();
    virtual void ShowHomeGame(int game) { ShowGame(false, game); }
    virtual void ShowAwayGame(int game) { ShowGame(false, game); }
    virtual void ShowAllStarGame(int game) { ShowGame(false, game); }
    virtual void ShowPlayedGame(int game) { ShowGame(true, game); }
    virtual int TakesTurns();
    virtual void Refresh();

    void ShowGame(bool isPlayed, int game);

    cFEGroup* mPromotion; // the sign of a promotion

    // Whether the owner looks at the promotions.
    static int sShowsPromotions;
};

// The games of the user's organization, month by month. The user picks a day to see its games or to
// have the season played up to it.
class cFEGameCalendar : public cFECalendar {
public:
    cFEGameCalendar(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEGameCalendar() {}

    virtual void Init();
    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
    virtual void OnTopBarChange(int league, int team);
    virtual void OnMonthShown();
    virtual void OnDayPicked(cFECalendarCell* cell);
    virtual void SetUpMonths();
    virtual void OnTeamChanged(unsigned int team);
    virtual cFECalendarCell* GetCell(int index);
    virtual cFECalendarCell* GetCell(int week, int weekday);

    void ShowGamesBehind(unsigned int team);
    void ShowMonthRecord();
    bool IsPast(PackedCalendarDate date);
    void TellAfterSeason(int level, int lastDay);
    void AskWhatToDo(bool maySimulate);

    static void OnDayAnswer(int choice, cFEMenuScreen* owner);
    static void OnPastDayAnswer(int choice, cFEMenuScreen* owner);
    static void OnSimulationDone(int cancelled, int value);
    static void OnSeasonPartOver();
    static void OnSimulationStopped();
    static bool OnBackFromQuestion();
    static void IgnoreAnswer(int choice, cFEMenuScreen* owner) {}

private:
    cFENotifiedSimProg* mSimulation; // 0x164
    cFEShapeList* mTeamLogo;         // 0x168
    cFETextList* mTeamName;          // 0x16C
    cFENavBar* mNavBar;              // 0x170
    cFEGameCalendarCell mDays[NUM_WEEKS][NUM_WEEKDAYS]; // 0x174
    cFEText* mAttendanceTitle;       // 0x6EC
    cFEText* mAttendance;            // 0x6F0
    cFEText* mAverageTitle;          // 0x6F4
    cFEText* mAverage;               // 0x6F8
};

#endif
