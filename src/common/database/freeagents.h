// freeagents.h: the offers that the clubs make to the free agents after a season. The path and the
// names here are ours.
#ifndef FREEAGENTS_H
#define FREEAGENTS_H

#include "common/database/databasetablemanager.h"
#include "common/database/picklist.h"

// What has become of an offer.
enum eOfferStatus {
    OFFER_OPEN,
    OFFER_CLOSED, // turned down, or taken from a club that is not the user's
    OFFER_ACCEPTED
};

// The best offer that a free agent has.
class cFreeAgentOffer {
public:
    cFreeAgentOffer();
    virtual ~cFreeAgentOffer() {}

    void Clear();
    void Improve(unsigned int team, unsigned int player, int round, const cContract& contract);
    void SetStatus(int status);
    void SetUserContract(const cContract& contract);
    const cContract& GetContract() const { return mContract; }
    const cContract& GetUserContract() const { return mUserContract; }
    unsigned int GetPlayer() const { return mPlayer; }
    const int& GetRound() const { return mRound; }
    unsigned int GetTeam() const { return mTeam; }
    const int& GetStatus() const { return mStatus; }

private:
    cContract mContract;     // 0x00
    cContract mUserContract; // 0x0C what the user offered last
    unsigned int mPlayer;    // 0x18
    int mRound;              // 0x1C the round it was made in
    unsigned int mTeam;      // 0x20
    int mStatus;             // 0x24 an eOfferStatus
};

// The offers to all the free agents, and the round of offers that is played.
class cFreeAgentOffers {
public:
    enum { kMaxOffers = 75, kLastRound = 7 };

    // A round has a first stage, in which the players answer, and five in which the clubs make offers.
    enum { STAGE_ANSWER, STAGE_OFFER, STAGE_LAST_OFFER = 5, STAGE_DONE };

    cFreeAgentOffers();
    virtual ~cFreeAgentOffers() {}

    void Clear();
    void StartRound(int round);
    void Update();
    int AddOffer(unsigned int team, unsigned int player, const cContract& contract, int round, int isUser);
    // The round that is played.
    int GetStage() const { return mRound.GetStage(); }
    int IsPlaying() const { return mRound.IsPlaying(); }
    int HasAnswers() const { return mRound.HasAnswers(); }
    void WithdrawOffer(unsigned int player, unsigned int organization);

    // By player.
    int HasOffer(unsigned int player) const;
    const int& GetPlayerStatus(unsigned int player) const;
    const cContract& GetPlayerContract(unsigned int player) const;
    unsigned int GetPlayerTeam(unsigned int player) const;

    // By place in the list.
    unsigned int GetCount() const { return mCount; }
    unsigned int GetTeam(int index) const;
    unsigned int GetPlayer(int index) const;
    const int& GetStatus(int index) const;
    const cContract& GetContract(int index) const;
    const cContract& GetUserContract(int index) const;
    const int& GetRound(int index) const;

private:
    // The round that is played.
    struct Round {
        void Clear()
        {
            mStage = STAGE_DONE;
            mHasAnswers = 0;
            mRound = 0;
        }
        void Start(int round)
        {
            mStage = STAGE_ANSWER;
            mHasAnswers = 0;
            mRound = round;
        }
        // Where the round is, from STAGE_ANSWER to STAGE_DONE.
        int GetStage() const { return mStage; }
        // Whether the round still goes on.
        int IsPlaying() const { return mStage == STAGE_DONE ? 0 : 1; }
        // Whether a player has answered an offer in it.
        int HasAnswers() const { return mHasAnswers; }
        int GetRound() const { return mRound; }
        void SetHasAnswers(int hasAnswers) { mHasAnswers = hasAnswers; }

        int mStage;                 // 0x0
        int mHasAnswers;            // 0x4 a player has answered an offer
        int mRound;                 // 0x8
        cPlayerList<3250> mPlayers; // 0xC those who have no club yet
    };

    void RemoveOffer(int index);
    void RemoveOffers(int status);
    int FindOffer(unsigned int player) const;

    cFreeAgentOffer mOffers[kMaxOffers]; // 0x0000
    unsigned int mCount;                 // 0x0CE4
    Round mRound;                        // 0x0CE8
};

#endif
