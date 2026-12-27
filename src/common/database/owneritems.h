// owneritems.h: what an owner can buy for the ballpark, and the prices the fans pay there. Names
// are ours (evidence.tsv).
#ifndef OWNERITEMS_H
#define OWNERITEMS_H

class DatabaseBufferTransfer;
class cOwnerLedger;

// A shop for the owner: things with a price and a yearly cost, and how many the owner has. Buying
// and selling is booked in one account of the ledger.
class cOwnerItems {
public:
    struct Item {
        Item() : mPrice(0.0f), mYearlyCost(0.0f), mLimit(0), mLotSize(0), mName(0) {}

        float mPrice;
        float mYearlyCost;
        int mLimit;   // the most the owner can have
        int mLotSize; // how many come in one lot
        int mName;    // text id
    };

    // Sold items bring resaleRate of their price.
    cOwnerItems(cOwnerLedger* ledger, int account, int count, float resaleRate, int name);
    virtual ~cOwnerItems();
    // Negative amounts stand for the item's own price and yearly cost.
    virtual void Buy(int index, float price, float yearlyCost, int count);
    virtual void Sell(int index, int count);
    virtual float GetResaleValue(int index, int count);
    virtual void Reset() = 0;
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual int GetName() { return mName; }
    virtual void SetItem(int index, float price, float yearlyCost, int name, int limit, int lotSize);

    float GetUnitResaleValue(int index);
    int GetLotSize(int index);
    int GetCount(int index);
    // How many more the owner can buy.
    int GetCountLeft(int index);
    int CanAfford(int index, int count);
    Item* GetItem(int index);
    void ClearCounts();
    int GetItemCount() { return mItemCount; }

protected:
    cOwnerLedger* mLedger;
    int mAccount; // an eOwnerExpense
    float mResaleRate;
    int mName; // text id
    Item* mItems;
    int mItemCount;
    int* mCounts;
};

const int kNumStaffJobs = 6;

// The people who work in the ballpark.
class cOwnerStaff : public cOwnerItems {
public:
    struct Job {
        int mDescription; // text id
        int mRating;
    };

    cOwnerStaff(cOwnerLedger* ledger, float resaleRate, int name);
    virtual ~cOwnerStaff() {}
    virtual void Reset();

    Job* GetJob(int index);
    void SetJob(int index, float price, float yearlyCost, int name, int limit, int lotSize, int rating,
                int description);
    // The part of the jobs that is filled, from 0 to 1.
    float GetRating();

private:
    Job mJobs[kNumStaffJobs]; // 0x20
};

const int kNumConcessionStands = 9;
const int kNumConcessions = 13;

// The stands that sell food and drinks.
class cConcessionStands : public cOwnerItems {
public:
    cConcessionStands(cOwnerLedger* ledger, float resaleRate, int name);
    virtual ~cConcessionStands() {}
    virtual void Reset();

    // How many of one good all the stands have for a game.
    int GetStock(int good);
    int GetStock(int good, int stand);
    // How many a single stand of the kind has.
    int GetStandStock(int good, int stand);
    // The part of the stands that has been built, from 0 to 1.
    float GetRating();

private:
    int mStock[kNumConcessionStands][kNumConcessions]; // 0x20
};

const int kNumSouvenirStores = 6;
const int kNumSouvenirs = 14;

// The stores that sell shirts, caps and other souvenirs.
class cSouvenirStores : public cOwnerItems {
public:
    cSouvenirStores(cOwnerLedger* ledger, float resaleRate, int name);
    virtual ~cSouvenirStores() {}
    virtual void Reset();

    int GetStock(int good);
    int GetStock(int good, int store);
    int GetStoreStock(int good, int store);
    float GetRating();

private:
    int mStock[kNumSouvenirStores][kNumSouvenirs]; // 0x20
};

const int kNumPromotions = 16;
const int kPromotionFreeTickets = 13;
const int kMaxScheduledPromotions = 82;

// The giveaways and the home games they are planned for.
class cOwnerPromotions : public cOwnerItems {
public:
    // Something given away at one home game.
    struct Promotion {
        Promotion() : mDay(0), mIsFirstGame(1), mLots(0), mItem(kNumPromotions) {}

        int mDay;
        int mIsFirstGame; // IsFirstGameOfDay
        int mLots;
        int mItem;
    };

    cOwnerPromotions(cOwnerLedger* ledger, int name);
    virtual ~cOwnerPromotions() {}
    // A promotion is only bought for a game, with Schedule.
    virtual void Buy(int index, float price, float yearlyCost, int count);
    virtual void Sell(int index, int count);
    virtual void Reset();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void ClearSchedule();
    virtual void Schedule(int item, int lots, int game);

    // How strong the visitors of a home game were, or are now if it has not been played.
    float GetVisitorStrength(int game);
    int GetAttendance(int game);
    int GetFanInterest(int game);
    bool HasPromotion(int game);
    Promotion* GetPromotion(int game);
    // How many more fans the promotion of a game brings, as a part of the seats.
    float GetAttendanceBoost(int game);

private:
    // How often an item was given away before a game.
    int CountEarlier(int game, int item);
    // Whether the club has not played before on the day of the game.
    int IsFirstGameOfDay(int game, int day);

    Promotion mPromotions[kMaxScheduledPromotions]; // 0x020
    int mLastPromotion;                             // 0x540
};

// What the fans pay for a kind of goods. The owner sets the prices.
class cOwnerPrices {
public:
    struct Range {
        Range() : mDefault(0.0f), mStep(0.0f), mHighest(0.0f), mLowest(0.0f), mName(0) {}

        float mDefault;
        float mStep;
        float mHighest;
        float mLowest;
        int mName; // text id
    };

    cOwnerPrices(cOwnerLedger* ledger, int count, int name);
    virtual ~cOwnerPrices();
    // Books what the home game that was just played sold.
    virtual void RecordSales() = 0;
    virtual void ResetPrices();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual int GetName() { return mName; }
    virtual Range* GetRange(int index);
    virtual void SetRange(int index, int name, float defaultPrice, float step, float highest,
                          float lowest);

    float GetPrice(int index);
    void SetPrice(int index, float price);
    int GetCount() { return mCount; }

protected:
    cOwnerLedger* mLedger;
    int mName; // text id
    Range* mRanges;
    int mCount;
    float* mPrices;
};

// The prices of food and drinks.
class cConcessionPrices : public cOwnerPrices {
public:
    cConcessionPrices(cConcessionStands* stands, cOwnerLedger* ledger, int name);
    virtual ~cConcessionPrices() {}
    virtual void RecordSales();
    virtual void ResetPrices();
    virtual Range* GetRange(int index);

private:
    // Sets the last good to the one the team's fans know.
    void SetLocalGood(int team);

    cConcessionStands* mStands; // 0x18
};

// The prices of souvenirs.
class cSouvenirPrices : public cOwnerPrices {
public:
    cSouvenirPrices(cSouvenirStores* stores, cOwnerLedger* ledger, int name);
    virtual ~cSouvenirPrices() {}
    virtual void RecordSales();

private:
    cSouvenirStores* mStores; // 0x18
};

// The ticket prices of the five seat sections.
class cTicketPrices : public cOwnerPrices {
public:
    cTicketPrices(cOwnerLedger* ledger, int name);
    virtual ~cTicketPrices() {}
    virtual void RecordSales();

    // How many steps the price is above the lowest one.
    int GetPriceStep(int section);
};

// Three prices with texts of their own that sell nothing.
class cUnkPrices : public cOwnerPrices {
public:
    cUnkPrices(cOwnerLedger* ledger, int name);
    virtual ~cUnkPrices() {}
    virtual void RecordSales();
};

// The numbers of the owner mode that EA's finance page can tune (financetweaker.cpp fills them in).
class cFinanceFactors {
public:
    // How many fans come, by how happy they are with the club,
    static float sFanHappiness[9];
    // by how much they care,
    static float sGameImpact[6];
    // and by the strength of the visitors.
    static float sDrawPower[5];
    // Which part of the fans buys each good at its usual price.
    static float sConcessionShares[kNumConcessions];
    static float sSouvenirShares[kNumSouvenirs];
    // What counts for the happiness of the fans: winning, the ballpark and the stars.
    static float sHappiness[3];
    // How much stands, staff, stores and the stadium count in the rating of the ballpark.
    static float sStadiumScore[4];
    // What a sponsor of each of the six tiers counts. Only the finance page has it.
    static float sSponsorship[6];
    // What a larger and what a smaller payroll brings, as a part of the change.
    static float sPayroll[2];
};

#endif
