// owneritems.h: what everything that an owner can buy for the ballpark has in common. Names are ours
// (evidence.tsv).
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

#endif
