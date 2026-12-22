// fecalendarcell.h: the days on the screens that show a month as a calendar. The file and class
// names are ours.
#ifndef FECALENDARCELL_H
#define FECALENDARCELL_H

#include "common/calendar.h"

class cFEButton;
class cFEGroup;

// What a day of the calendar is for the team that is shown.
enum eCalendarDay {
    CALENDAR_DAY_UNKNOWN = -2, // there is a game; Refresh finds out which kind
    CALENDAR_DAY_NONE,         // the square before or after the days of the month
    CALENDAR_DAY_PLAYED,
    CALENDAR_DAY_HOME,
    CALENDAR_DAY_AWAY,
    CALENDAR_DAY_OFF,
    CALENDAR_DAY_ALL_STAR
};

int GetDoubleheaderPhase();
void SetDoubleheaderTurns(bool on);
bool UpdateDoubleheaderPhase();

// One square of the calendar, with the games of its day.
class cFECalendarCell {
public:
    cFECalendarCell();
    virtual ~cFECalendarCell() { sSelectedGroup = 0; }

    // Takes the elements that draw the square.
    virtual void SetElements(cFEGroup* group, cFEButton* highlight) {
        mGroup = group;
        mHighlight = highlight;
    }
    // The selection came to the square, or left it.
    virtual void OnSelected() { sSelectedGroup = mGroup; }
    virtual void OnDeselected() {}
    // The selected square went on to the other game of its day.
    virtual void OnGameChanged() {}
    // The kind of day to draw; a screen that shows only some of the games changes it here.
    virtual int CheckKind(int game) { return mKind; }
    virtual void ShowHomeGame(int game) = 0;
    virtual void ShowAwayGame(int game) = 0;
    virtual void ShowAllStarGame(int game) = 0;
    virtual void ShowPlayedGame(int game) = 0;
    // Whether the square goes back and forth between the two games of its day.
    virtual int TakesTurns() = 0;
    // Draws the square again.
    virtual void Refresh();
    virtual int GetShownGame() { return mShownGame; }

    // Empties the square, and takes the team away that all squares share.
    void Clear();
    // Gives the square its day and the games of it, and draws it.
    void SetDay(int kind, PackedCalendarDate date, int game, int secondGame) {
        mGame = game;
        mSecondGame = secondGame;
        mKind = kind;
        mDate = date;
        Refresh();
        ShowToday();
    }
    // Marks the square when its day is today.
    void ShowToday();
    // Draws the square again if a game of its day can still change it.
    void Update();

    cFEGroup* mGroup;
    cFEButton* mHighlight;
    int mKind;                // 0x8 eCalendarDay
    PackedCalendarDate mDate; // 0xC
    int mGame;                // 0x10 kNoGame when there is none
    int mSecondGame;          // 0x14 of a doubleheader
    int mShownGame;           // 0x18
    unsigned int mOpponent;   // 0x1C

    // The team whose games the calendar shows.
    void SetTeam(unsigned int team) { sTeam = team; }
    static unsigned int GetTeam() { return sTeam; }

protected:
    static unsigned int sTeam;
    static cFEGroup* sSelectedGroup;
};

#endif
