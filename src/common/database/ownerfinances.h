// ownerfinances.h: the business side of owner mode: how many fans come to a game, what the owner
// has bought and charges for, and when the owner is told about it. Names are ours (evidence.tsv).
#ifndef OWNERFINANCES_H
#define OWNERFINANCES_H

#include "common/database/ownerstadium.h"

class DatabaseBufferTransfer;
class cConcessionPrices;
class cConcessionStands;
class cOwnerLedger;
class cOwnerPromotions;
class cOwnerStaff;
class cSouvenirPrices;
class cSouvenirStores;
class cTicketPrices;
class cPayrollPrices;

// How many fans came to the last home game, by seat section.
class cOwnerAttendance {
public:
    cOwnerAttendance();
    virtual ~cOwnerAttendance();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    // Fills the sections for the game that is set up. Returns the part of the seats that is taken.
    float Fill(int level);

    int GetSection(int section) { return mSections[section]; }
    int GetTotal()
    {
        int total = 0;
        for (int section = 0; section < kNumSeatSections; ++section)
            total += mSections[section];
        return total;
    }

private:
    float GetHappinessFactor(float percentage);
    float GetInterestFactor(int fanInterest);
    float GetVisitorFactor(float strength);
    float GetPlayoffFactor();

    int mGame;                       // 0x00 its place in the calendar
    int mSections[kNumSeatSections]; // 0x04
};

// The alerts about the club's money, and what the owner has already been told.
class cOwnerNews {
public:
    // The alerts that wait to be shown.
    enum eAlert {
        kAlertNone = 0,
        kAlertDebt = 1,
        kAlertLargeDebt = 2,
        kAlertLargeRevenue = 3
    };

    cOwnerNews();
    virtual ~cOwnerNews();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void Reset();
    // Sends the messages of the day. Returns the alert to show, if any.
    int Update();
    // The text of the alert that waits, or 0. Then it no longer waits.
    int TakeAlert(int isTitle);

private:
    int CheckDebt();
    int CheckGameRevenue();
    void CheckUpgrades();
    void CheckConcessionStands();
    void CheckSouvenirStores();
    void CheckPromotions();
    void CheckStaff();
    void SendSeasonNews();

    int mAlert;                // 0x00
    short mDebtCount;          // 0x04
    int mDebtDay;              // 0x08
    short mLargeDebtCount;     // 0x0C
    int mLargeDebtDay;         // 0x10
    int mHadLargeRevenue;      // 0x14
    int mLargeRevenueDay;      // 0x18
    int mHasUpgrades;          // 0x1C
    int mHasConcessionStands;  // 0x20
    int mHasSouvenirStores;    // 0x24
    int mHasStaff;             // 0x28
    int mHadPromotion;         // 0x2C
    unsigned int mLastDay;     // 0x30
};

const int kMaxOwnerYears = 30;
const int kFirstOwnerYear = 2005;

// Everything about the business of the user's club.
class cOwnerFinances {
public:
    cOwnerFinances();
    virtual ~cOwnerFinances();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    // Gives the club its first money, by the difficulty that was chosen.
    void SetStartingBalance(unsigned int organization);
    void StartSeason();
    void SaveYearBalance();
    void EndSeason();
    void Reset();
    void UpdatePayroll();
    void UpdateMinorsPayroll();
    // Books the game that was just played, if it was at home.
    void RecordGame();
    // Books the days up to the current one.
    void PassDays();
    int UpdateNews();
    int TakeAlert(int isTitle);
    // How good the ballpark is, from 0 to 1.
    float GetBallparkRating();
    float GetYearBalance(int year);
    // Pays the club for a large payroll, once a week.
    void UpdatePayrollRevenue(int isNewSeason);

    cOwnerLedger* GetLedger() { return mLedger; }
    cOwnerAttendance* GetAttendance() { return mAttendance; }
    cConcessionStands* GetStands() { return mStands; }
    cOwnerStaff* GetStaff() { return mStaff; }
    cSouvenirStores* GetStores() { return mStores; }
    cOwnerPromotions* GetPromotions() { return mPromotions; }
    cTicketPrices* GetTicketPrices() { return mTicketPrices; }
    cConcessionPrices* GetConcessionPrices() { return mConcessionPrices; }
    cSouvenirPrices* GetSouvenirPrices() { return mSouvenirPrices; }
    float GetStarPower() const { return mStarPower; }
    void SetStarPower(float starPower) { mStarPower = starPower; }
    cPayrollPrices* GetPayrollPrices() { return mPayrollPrices; }

private:
    cOwnerLedger* mLedger;               // 0x00
    cConcessionStands* mStands;          // 0x04
    cOwnerStaff* mStaff;                 // 0x08
    cSouvenirStores* mStores;            // 0x0C
    cOwnerPromotions* mPromotions;       // 0x10
    cTicketPrices* mTicketPrices;        // 0x14
    cConcessionPrices* mConcessionPrices; // 0x18
    cSouvenirPrices* mSouvenirPrices;    // 0x1C
    cPayrollPrices* mPayrollPrices;      // 0x20 the prices of the payroll, which sell nothing
    int mDay;                            // 0x24 the last day that was booked
    cOwnerNews* mNews;                   // 0x28
    cOwnerAttendance* mAttendance;       // 0x2C
    float mYearBalances[kMaxOwnerYears]; // 0x30
    int mNextPayrollDay;                 // 0xA8
    float mPayrollRevenue;               // 0xAC what a day brings until then
    int mLastPayrollDay;                 // 0xB0
    int mWasWarned;                      // 0xB4 about the payroll
    float mStarPower;                    // 0xB8 of the club when it was first asked for, or 0
    float mPayroll;                      // 0xBC when it was last looked at
    int mHasStartingBalance;             // 0xC0

    friend class cOwnerAttendance;
    friend class cOwnerNews;
    friend class cTicketPrices;
    friend class cOwnerLedger;
};

#endif
