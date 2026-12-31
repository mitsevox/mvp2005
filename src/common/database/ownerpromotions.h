// ownerpromotions.h: what is given away at home games. Names are ours (evidence.tsv).
#ifndef OWNERPROMOTIONS_H
#define OWNERPROMOTIONS_H

#include "common/database/owneritems.h"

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

#endif
