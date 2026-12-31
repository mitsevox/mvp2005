// ownerprices.h: what all the prices of the ballpark have in common. Names are ours (evidence.tsv).
#ifndef OWNERPRICES_H
#define OWNERPRICES_H

class DatabaseBufferTransfer;
class cOwnerLedger;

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

#endif
