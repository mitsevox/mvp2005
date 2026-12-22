// fepromocalendar.h: PROMOCALENDAR, one of the menu screens. The factory (0x800BCF98) builds
// cFEPromoCalendar for that name.
#ifndef FEPROMOCALENDAR_H
#define FEPROMOCALENDAR_H

#include "common/database/seasoncalendar.h"
#include "common/frontend/screens/fecalendar.h"
#include "common/frontend/screens/fecalendarcell.h"

class cFEGroup;
class cFENavBar;
class cOwnerPromotions;

// A day of the calendar of promotions: only the club's home games count.
class cFEPromoCalendarCell : public cFECalendarCell {
public:
    cFEPromoCalendarCell() : mPromotion(0) {}
    virtual ~cFEPromoCalendarCell() {
        sNavBar = 0;
        sDetails = 0;
        sPromotions = 0;
    }

    virtual void SetElements(cFEGroup* group, cFEButton* highlight);
    virtual void OnSelected();
    virtual void OnGameChanged();
    virtual int CheckKind(int game);
    virtual void ShowHomeGame(int game) { ShowGame(false, game); }
    virtual void ShowAwayGame(int game) {}
    virtual void ShowAllStarGame(int game) { ShowGame(false, game); }
    virtual void ShowPlayedGame(int game) { ShowGame(true, game); }
    virtual int TakesTurns();
    virtual void Refresh();

    void ShowGame(bool isPlayed, int game);
    bool CanBook();
    // Makes this a day off.
    int DropGames() {
        mGame = kNoGame;
        mSecondGame = kNoGame;
        mShownGame = kNoGame;
        return CALENDAR_DAY_OFF;
    }

    cFEGroup* mPromotion; // the sign of a promotion

    static cFENavBar* sNavBar;
    static cFEGroup* sDetails; // the bar with the details of the selected game
    static cOwnerPromotions* sPromotions;
};

// The home games of the owner's club, month by month. The owner picks one to book a promotion for.
class cFEPromoCalendar : public cFECalendar {
public:
    cFEPromoCalendar(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEPromoCalendar();

    virtual void Init();
    virtual void OnEnter();
    virtual void ShowToday();
    virtual void OnDayPicked(cFECalendarCell* cell);
    virtual cFECalendarCell* GetCell(int index);
    virtual cFECalendarCell* GetCell(int week, int weekday);

private:
    unsigned int mLastTeam; // 0x164 the club that the menus showed before
    cFEPromoCalendarCell mDays[NUM_WEEKS][NUM_WEEKDAYS]; // 0x168
};

#endif
