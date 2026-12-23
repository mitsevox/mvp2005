// tradeteam.h: what teams have to offer each other in a trade. The file and class names are ours.
#ifndef TRADETEAM_H
#define TRADETEAM_H

// The places on a roster, as a trade sees them.
enum eTradePosition {
    kTradePitcher,
    kTradeCatcher,
    kTradeFirstBase,
    kTradeSecondBase,
    kTradeThirdBase,
    kTradeShortstop,
    kTradeOutfield,
    kTradeInfield,
    kTradeUtility,
    kNumTradePositions,
    kNumSinglePositions = kTradeInfield // without the two for players of several positions
};

int GetTradePosition(int position);

// A player who can be traded.
struct cTradePlayer {
    int mRow;              // 0x00 in the players' table
    unsigned int mPlayer;  // 0x04
    float mRating;         // 0x08
    int mPosition;         // 0x0C an eTradePosition
    int mInjury;           // 0x10
    int mDaysHurt;         // 0x14
    int mAge;              // 0x18
    float mDurability;     // 0x1C
    float mTradeRating;    // 0x20 the rating again, which the value of a trade uses
    float mSalary;         // 0x24
    int mContractYears;    // 0x28
    unsigned int mGrade;   // 0x2C 0 to 4, the player's rating class
    int mIsOnTradeBlock;   // 0x30
};

// How much each part of a player's value counts.
struct cTradeWeights {
    float mAge;
    float mSalary;
    float mGrade;
    float mRating;
    float mOther;  // for a part that nothing sets
};

// A team that takes part in a trade.
class cTradeTeam {
public:
    enum { kMaxPlayers = 29, kNumNeeds = 4 };

    cTradeTeam() {}

    // A position the team is weak at.
    struct Need {
        int mPosition;
        float mStrength;
    };

    // Reads the players the team has on a day, with or without those who are hurt.
    void Load(unsigned int team, int day, int withInjured);

    // What a player is worth to a team of a payroll tier, 0 to 1.
    float GetPlayerValue(int index, int tier) const;
    int IsFairMatch(int index, int tier, float value, float above, float below, float winningPercentage) const;

    unsigned int GetID() const { return mTeam; }
    // The place of a player among the team's, or -1.
    int FindPlayer(unsigned int player) const
    {
        for (unsigned int i = 0; i < mPlayerCount; ++i) {
            if (mPlayers[i].mPlayer == player)
                return i;
        }
        return -1;
    }

    unsigned int mTeam;                    // 0x000
    int mDay;                              // 0x004
    float mStrengths[kNumTradePositions];  // 0x008
    Need mNeeds[kNumNeeds];                // 0x02C the weakest first
    cTradePlayer mPlayers[kMaxPlayers];    // 0x04C
    unsigned int mPlayerCount;             // 0x630

private:
    float GetStrength(int position) const;
    void FindNeeds();
    // The average value of the best players at a position.
    float GetAverageValue(int position, unsigned int count) const;
};

// The teams that may trade with each other.
class cTradeTeams {
public:
    enum { kMaxTeams = 6 };

    // Loads a team and others of its level, taken at random.
    void Load(unsigned int team);
    cTradeTeam* GetTeam(int index);
    // A team that is not there takes the last place.
    cTradeTeam* FindTeam(unsigned int team);

    unsigned int GetCount() const { return mCount; }

private:
    unsigned int mCount;           // 0x0
    cTradeTeam mTeams[kMaxTeams];  // 0x4
};

// Looks for a trade that the computer's teams offer the player's, once a day.
class cTradeOffers {
public:
    enum eState { kOfferWaiting = 1, kNoOffer = 2 };

    cTradeOffers();
    ~cTradeOffers();

    // Begins again with the first team.
    void Start();
    int Update();

    int GetState() const { return mState; }

private:
    int mState;  // 0x0
};

#endif
