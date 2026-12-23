// trademaker.h: how the computer's teams find free agents and trades, and which trades they take. The file and
// class names are ours.
#ifndef TRADEMAKER_H
#define TRADEMAKER_H

#include "common/database/databaserows.h"
#include "common/database/picklist.h"
#include "common/database/tradeteam.h"

// The best free agents at a position, by row in the players' table.
class cTradeCandidates {
public:
    enum { kMaxPlayers = 5 };

    cTradeCandidates() : mRows(mRowStorage, kMaxPlayers), mRatings(mRatingStorage, kMaxPlayers) {}

    void Insert(int row, float rating, int mode);

    unsigned int GetCount() const { return mRows.GetCount(); }
    unsigned int GetRow(unsigned int index) const { return mRows[index]; }

private:
    cPickListBase<unsigned int> mRows;      // 0x00
    cPickListBase<float> mRatings;          // 0x14
    unsigned int mRowStorage[kMaxPlayers];  // 0x28
    float mRatingStorage[kMaxPlayers];      // 0x3C
};

// Looks for a move that makes one of the computer's teams better.
class cTradeMaker {
public:
    // What a team thinks of a trade.
    enum eVerdict {
        TRADE_ONE_SIDED, // a team gives nobody
        TRADE_INJURED,
        TRADE_DISABLED, // a player is on a disabled list
        TRADE_TOO_EXPENSIVE,
        TRADE_TOO_LITTLE,
        TRADE_NO_STAR, // many players for a better one
        TRADE_NOT_WORTH_SALARY,
        TRADE_WRONG_AGE,
        TRADE_NO_PLACE, // a new player would not make the club
        TRADE_ACCEPTED
    };
    enum { kMaxTradedPlayers = 3 };

    cTradeMaker();

    void SetTeam(unsigned int team, int day);
    int Judge(const DatabaseLinkRow* trade);
    int LoadTeams();
    int FindMove(cPickList<int>* freeAgents, DatabaseLinkRow* trade, DatabaseLinkCompanionRow* signing,
                 int* isTrade, int onlyFreeAgents);
    void FillTradeBlock();

private:
    int FindTrade(int position, DatabaseLinkRow* trade);
    int SignFreeAgent(int row, DatabaseLinkCompanionRow* signing);
    int FindSpare(int position, unsigned int* player);
    int IsWaiting(const DatabaseLinkRow* trade);
    int IsPlayerWaiting(unsigned int player);

    DatabaseLinkRow mUnk00;          // 0x00 nothing uses it, nor the next two
    DatabaseLinkCompanionRow mUnk2C; // 0x2C
    char mUnk38[8];                  // 0x38
    int mDay;                        // 0x40
    unsigned int mTeam;              // 0x44
};

// The most that the rules leave an organization after a trade.
enum { kMaxOrganizationPlayers = 100, kMaxOrganizationPitchers = 60 };

// What the rules of the league have against a trade, with an entry for each of the two sides.
enum eTradeProblem {
    TRADE_ALLOWED,
    TRADE_EMPTY, // has a text and is never found: with two empty sides it is the second that gives nobody
    TRADE_FIRST_GIVES_NOBODY,
    TRADE_SECOND_GIVES_NOBODY,
    TRADE_FIRST_HAS_TOO_MANY, // more than kMaxOrganizationPlayers
    TRADE_SECOND_HAS_TOO_MANY,
    TRADE_FIRST_HAS_TOO_FEW, // the next four have a text and are never found
    TRADE_SECOND_HAS_TOO_FEW,
    TRADE_FIRST_HAS_TOO_FEW_AT_POSITION,
    TRADE_SECOND_HAS_TOO_FEW_AT_POSITION,
    TRADE_FIRST_HAS_TOO_MANY_PITCHERS, // more than kMaxOrganizationPitchers
    TRADE_SECOND_HAS_TOO_MANY_PITCHERS,
    TRADE_FIRST_CANNOT_PAY,
    TRADE_SECOND_CANNOT_PAY
};

// Looks for a trade from the first team on.
void ResetTradeSearch();
int FindTradeOffer(DatabaseLinkRow* offer, int unused);

// Whether the rules allow a trade, whether the second team takes it, and the trade itself.
eTradeProblem CheckTradeRules(const DatabaseLinkRow* trade, int ignoresBudget);
int CheckTrade(const DatabaseLinkRow* trade, int usesBudget, const unsigned short** message);
int IsTradeAccepted(const DatabaseLinkRow* trade);
void MakeTrade(const DatabaseLinkRow* trade);

#endif
