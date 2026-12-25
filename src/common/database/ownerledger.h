// ownerledger.h: the money of an owner mode club: what it spends and earns, by account, for every
// home game. Names are ours (evidence.tsv).
#ifndef OWNERLEDGER_H
#define OWNERLEDGER_H

class DatabaseBufferTransfer;

// What an owner pays for.
enum eOwnerExpense {
    kOwnerExpensePayroll = 0,
    kOwnerExpenseMinorsPayroll = 1,
    kOwnerExpenseScoreboard = 2,
    kOwnerExpenseSeats = 3,
    kOwnerExpenseCelebration = 4,
    kOwnerExpenseLighting = 5,
    kOwnerExpenseLogo = 6,
    kOwnerExpenseRestaurant = 7,
    kOwnerExpenseStaff = 8,
    kOwnerExpensePromotions = 9,
    kOwnerExpenseConcessionStands = 10,
    kOwnerExpenseSouvenirStores = 11,
    kOwnerExpenseSeatSections = 12,
    kNumOwnerExpenses
};

// What an owner earns money with.
enum eOwnerRevenue {
    kOwnerRevenueTickets = 0,
    kOwnerRevenueConcessions = 1,
    kOwnerRevenueSouvenirs = 2,
    kOwnerRevenuePayroll = 3, // what a club with a large payroll gets every week
    kNumOwnerRevenues
};

// Every account of the ledger has this many items.
const int kNumLedgerItems = 16;
// The home games of a regular season and of the playoffs that the ledger has room for.
const int kMaxHomeGames = 84;
const int kMaxPlayoffHomeGames = 11;

// The expenses, the revenue and the bank balance of the user's club.
class cOwnerLedger {
public:
    // An amount for a whole year. It is spread over the days of the season.
    struct YearlyAmount {
        YearlyAmount() { mAmount = 0.0f; }

        float mAmount;
    };

    // What was sold of one item at one home game.
    struct Sale {
        Sale() : mPrice(0.0f), mAvailable(0), mSold(0) {}

        float mPrice;
        int mAvailable; // how many could have been sold
        int mSold;
    };

    // A home game that has been played.
    struct Game {
        Game() : mGame(-1), mAttendance(-1), mVisitorStrength(-1.0f), mFanInterest(0) {}

        int mGame; // its place in the calendar
        int mAttendance;
        float mVisitorStrength; // cGameConditions's
        unsigned char mFanInterest; // cGameConditions's
    };

    cOwnerLedger();
    virtual ~cOwnerLedger() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    // Books money spent on an item, either now or as a yearly amount, and the same backwards.
    void AddExpense(float amount, int account, int item, int isYearly);
    void RemoveExpense(float amount, int account, int item, int isYearly);
    void ClearYearlyExpense(int account);
    void ClearYearlyRevenue(int account, int item);
    // Books what the last home game sold, or adds a yearly amount.
    void AddRevenue(int account, int item, float price, int available, int sold, int isYearly);

    // The last home game that was played, or -1, and how many there have been. The playoffs count
    // on their own.
    int GetLastGame();
    int GetGameCount();

    void Reset();
    void ClearYear();
    // Clears the year and counts the days of the new season.
    void StartSeason();
    void SetStartingBalance(float balance);
    // Pays and earns one day's share of the yearly amounts.
    void BookDay();
    void PassDay();

    // The money so far this year.
    float GetExpense(int account);
    float GetExpense(int account, int item);
    float GetRevenue(int account);
    float GetRevenue(int account, int item);
    // What it will be at the end of the season.
    float GetExpectedExpense(int account);
    float GetExpectedExpense(int account, int item);
    float GetExpectedRevenue(int account);
    float GetExpectedRevenue(int account, int item);
    // A day's share of the yearly amounts.
    float GetDailyExpense(int account);
    float GetDailyExpense(int account, int item);
    float GetDailyRevenue(int account);
    float GetDailyRevenue(int account, int item);

    // What an item earns at a home game, over the season or the last games.
    float GetAverageRevenue(int account, int item);
    float GetAverageRevenue(int account, int item, int games);
    // The part of an item that is sold at a home game, in percent.
    int GetAveragePercentSold(int account, int item);
    int GetAveragePercentSold(int account, int item, int games);
    Sale* GetSale(int account, int item, int game);
    float GetGameRevenue(int game);

    // Writes down that a game of the calendar was played at home.
    void RecordGame(int game);
    // The game's place in the calendar, or -1.
    int GetGame(int index);
    // The home game played at that place in the calendar, or -1.
    int FindGame(int game);
    bool HasGame(int game);
    // The last home game against a team, from one index down.
    int FindGameAgainst(int team, int index, int isBefore);
    int GetFanInterest(int game);
    float GetVisitorStrength(int game);
    int GetAttendance(int game);
    int GetAverageAttendance();

    float GetBalance() { return mBalance; }
    void SetBalance(float balance) { mBalance = balance; }

private:
    YearlyAmount mYearlyExpenses[kNumOwnerExpenses][kNumLedgerItems]; // 0x00000
    YearlyAmount mYearlyRevenue[kNumOwnerRevenues][kNumLedgerItems];  // 0x00340
    float mExpenses[kNumOwnerExpenses][kNumLedgerItems];              // 0x00440
    float mRevenue[kNumOwnerRevenues][kNumLedgerItems];               // 0x00780
    Sale mSales[kMaxHomeGames][kNumOwnerRevenues][kNumLedgerItems];   // 0x00880
    Game mGames[kMaxHomeGames];                                       // 0x10480
    Sale mPlayoffSales[kMaxPlayoffHomeGames][kNumOwnerRevenues][kNumLedgerItems]; // 0x109C0
    Game mPlayoffGames[kMaxPlayoffHomeGames];                         // 0x12AC0
    int mLastGame;                                                    // 0x12B70
    int mLastPlayoffGame;                                             // 0x12B74
    float mBalance;                                                   // 0x12B78
    float mStartingBalance;                                           // 0x12B7C
    int mSeasonDays;                                                  // 0x12B80
    int mDaysPassed;                                                  // 0x12B84
    int mAverageAttendance;                                           // 0x12B88
    int mAveragePlayoffAttendance;                                    // 0x12B8C
};

#endif
