#ifndef COMMON_DATABASE_DATABASEEMAILKINDS_H
#define COMMON_DATABASE_DATABASEEMAILKINDS_H

#include "common/database/databaseemail.h"
#include "common/database/databasetablemanager.h"
#include "common/database/seasoncalendar.h"

class cInGameTeam;

// The sixteen kinds of email, by the number an email stores.
enum DatabaseEmailKindId {
    kEmailFanMail,
    kEmailTradeAdvice,
    kEmailLineupAdvice,
    kEmailRosterAdvice,
    kEmailPlayerReport,
    kEmailMoraleReport,
    kEmailDisabledListAdvice,
    kEmailInjuryNews,
    kEmailTradeBlockNews,
    kEmailTradeNews,
    kEmailMinorsReport,
    kEmailScoutingReport,
    kEmailLeaderNews,
    kEmailPlayerAwards,
    kEmailTeamNews,
    kEmailOwnerNews,
    kEmailKindCount
};

// What has happened in the season when the inbox is updated.
enum DatabaseEmailEvent {
    kEmailEventNone,
    kEmailEventGamePlayed,
    kEmailEventDay,
    kEmailEventMonday,
    kEmailEventWednesday,
    kEmailEventFriday,
    kEmailEventSunday,
    kEmailEventFifteenth,
    kEmailEventTwentieth,
    kEmailEventMonthEnd
};

// How the teams of a level rank: 1 is the best.
struct DatabaseTeamRatings {
    // A team's rank at each strength.
    struct Ranks {
        unsigned char mBatting;
        unsigned char mPitching;
        unsigned char mFielding;
        unsigned char mRunning;
        unsigned char mOverall;
    };

    void Load(int level);
    int GetBattingRank(unsigned int team) const;
    int GetPitchingRank(unsigned int team) const;
    int GetFieldingRank(unsigned int team) const;
    int GetRunningRank(unsigned int team) const;
    int GetOverallRank(unsigned int team) const;
    int FindTeam(unsigned int team) const;
    void Rank();

    Ranks mRanks[NUM_TEAMS]; // 0x000
    unsigned int mTeams[NUM_TEAMS]; // 0x26C their keys, in order
    int mTeamCount;                 // 0x45C
};

// A scout's report on the next opponent. The player can ask for one on each of his four teams.
class DatabaseEmailScoutingReport : public DatabaseEmailKind {
public:
    DatabaseEmailScoutingReport();
    virtual ~DatabaseEmailScoutingReport() {}

    virtual int GetKind() const { return kEmailScoutingReport; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionScoutingReport; }
    virtual int CheckAction(const DatabaseCompactRow& email) const { return 2; }
    virtual unsigned int GetPlayer(const DatabaseCompactRow& email) const;
    virtual void Update(int day);
    virtual int CountSlots() const { return 4; }
    virtual const DatabaseEmailSlot* GetSlot(int slot) const;
    virtual DatabaseEmailSlot* GetSlot(int slot);
    virtual int SendReply(int slot, int day);
    virtual int GetReplyTextId(int part, const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    int GetReport(const DatabaseCompactRow& email) const;
    unsigned int GetOpponent(int level, int day) const;
    void SendGameReport(int day, unsigned int team, int level);
    int SendStrengthReport(unsigned int team);
    int SendStandingReport(unsigned int team, int level, int day);
    int SendHitterReport(int game, unsigned int team, int level, int day);
    int SendStarterReport(int game, unsigned int team);
    int SendPitchingReport(unsigned int team, int level, int day);
    int SendBattingReport(unsigned int team, int level, int day);
    int SendRatingReport(unsigned int team, int isReply, int slot);
    int PickBestRating(unsigned int team, int bonus, int* rating) const;
    int PickWorstRating(unsigned int team, int bonus, int* rating) const;

private:
    DatabaseEmailSlot mSlot0;
    DatabaseEmailSlot mSlot1;
    DatabaseEmailSlot mSlot2;
    DatabaseEmailSlot mSlot3;
};

// A report on one player of the organization, sent unasked or as the answer to a question.
class DatabaseEmailPlayerReport : public DatabaseEmailKind {
public:
    DatabaseEmailPlayerReport();
    virtual ~DatabaseEmailPlayerReport() {}

    virtual void Reset();
    virtual int GetKind() const { return kEmailPlayerReport; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionDepth; }
    virtual int CountSlots() const { return 4; }
    virtual const DatabaseEmailSlot* GetSlot(int slot) const;
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual DatabaseEmailSlot* GetSlot(int slot);
    virtual int SendReply(int slot, int day);
    virtual void SetChoice(int slot, int choice) { mPlayers[slot] = choice; }
    virtual int GetReplyTextId(int part, const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendUnasked(unsigned int organization, int sender);

private:
    DatabaseEmailSlot mSlot0;
    DatabaseEmailSlot mSlot1;
    DatabaseEmailSlot mSlot2;
    DatabaseEmailSlot mSlot3;
    unsigned int mPlayers[4]; // The player each slot asks about.
};

// The totals of a season that the news about the leaders follow.
enum eLeaderTotal {
    LEADER_HOME_RUNS,
    LEADER_RUNS_BATTED_IN,
    LEADER_STEALS,
    LEADER_HITS,
    LEADER_DOUBLES,
    LEADER_TRIPLES,
    LEADER_STRIKEOUTS,
    LEADER_WINS,
    LEADER_SAVES,
    NUM_LEADER_TOTALS
};

// A player's season total passed a round number.
class DatabaseEmailLeaderNews : public DatabaseEmailKind {
public:
    DatabaseEmailLeaderNews();
    virtual ~DatabaseEmailLeaderNews() {}

    virtual void Reset();
    virtual int GetKind() const { return kEmailLeaderNews; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionLeaders; }
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    // The total a player would reach by the end of the season at the present rate.
    typedef int (DatabaseEmailLeaderNews::*Projection)(unsigned int player, int total, cInGameTeam* team,
                                                     int games) const;

    void SendGame(cInGameTeam* team);
    int SendTotal(int category, unsigned int player, cInGameTeam* team, int total, int games);
    Projection GetProjection(int category) const;
    int ProjectBatting(unsigned int player, int total, cInGameTeam* team, int games) const;
    int ProjectPitching(unsigned int player, int total, cInGameTeam* team, int games) const;
    int ProjectWins(unsigned int player, int total, cInGameTeam* team, int games) const;

private:
    unsigned short mBest[NUM_LEADER_TOTALS]; // The highest total sent so far, by category.
};

// News about the team's own season.
class DatabaseEmailTeamNews : public DatabaseEmailKind {
public:
    DatabaseEmailTeamNews();
    virtual ~DatabaseEmailTeamNews() {}

    virtual int GetKind() const { return kEmailTeamNews; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 1; }
    virtual unsigned int GetPlayer(const DatabaseCompactRow& email) const { return 0; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    int SendSeries(cInGameTeam* first, cInGameTeam* second, int isDynasty);
    int WereGoalsSent() const;
    void SendGoals(unsigned int team, unsigned int strength);
    void SendWelcome(int isFirst);
    void SendRatingWarning(unsigned int team);
    int WasSent(int code, int first, int second) const;
    int GetCode(const DatabaseCompactRow& email) const;
};

// Letters from fans, and one after the major league team has won the championship.
class DatabaseEmailFanMail : public DatabaseEmailKind {
public:
    DatabaseEmailFanMail();
    virtual ~DatabaseEmailFanMail() {}

    virtual int GetKind() const { return kEmailFanMail; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 0; }
    virtual unsigned int GetPlayer(const DatabaseCompactRow& email) const { return 0; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendLetter();
    void SendTeamLetter();
    int GetCode(const DatabaseCompactRow& email) const;
};

// The league's best batter and pitcher.
class DatabaseEmailPlayerAwards : public DatabaseEmailKind {
public:
    DatabaseEmailPlayerAwards();
    virtual ~DatabaseEmailPlayerAwards() {}

    virtual int GetKind() const { return kEmailPlayerAwards; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 2; }
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionLeagueNews; }
    virtual int CheckAction(const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendAwards(unsigned int team);
    int GetCode(const DatabaseCompactRow& email) const;
};

// A minor league player is doing well.
class DatabaseEmailMinorsReport : public DatabaseEmailKind {
public:
    DatabaseEmailMinorsReport();
    virtual ~DatabaseEmailMinorsReport() {}

    virtual int GetKind() const { return kEmailMinorsReport; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 8; }
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionDepth; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendPitchers(unsigned int organization);
    void SendHitters(unsigned int organization);
};

// Another team put a player on the trade block.
class DatabaseEmailTradeBlockNews : public DatabaseEmailKind {
public:
    DatabaseEmailTradeBlockNews() {}
    virtual ~DatabaseEmailTradeBlockNews() {}
    virtual int GetKind() const { return kEmailTradeBlockNews; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionTradeBlocks; }
    virtual int CheckAction(const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendPlayer(unsigned int player, unsigned int team);
};

// Two other teams made a trade.
class DatabaseEmailTradeNews : public DatabaseEmailKind {
public:
    DatabaseEmailTradeNews() {}
    virtual ~DatabaseEmailTradeNews() {}
    virtual int GetKind() const { return kEmailTradeNews; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 2; }
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionLeagueNews; }
    virtual unsigned int GetPlayer(const DatabaseCompactRow& email) const { return 0; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendTrade(unsigned int firstPlayer, unsigned int firstTeam, unsigned int secondPlayer,
                   unsigned int secondTeam);
};

// An injured player should go on the disabled list.
class DatabaseEmailDisabledListAdvice : public DatabaseEmailKind {
public:
    DatabaseEmailDisabledListAdvice() {}
    virtual ~DatabaseEmailDisabledListAdvice() {}
    virtual int GetKind() const { return kEmailDisabledListAdvice; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 0x10; }
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionDisabled; }
    virtual int CheckAction(const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void CheckTeam(unsigned int team);
};

// A player of another organization was hurt.
class DatabaseEmailInjuryNews : public DatabaseEmailKind {
public:
    DatabaseEmailInjuryNews() {}
    virtual ~DatabaseEmailInjuryNews() {}
    virtual int GetKind() const { return kEmailInjuryNews; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionLeagueNews; }
    virtual int CheckAction(const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendInjury(unsigned int player, unsigned int team, int injury, int days);
};

// A player is unhappy with how he is used, or deserves better.
class DatabaseEmailMoraleReport : public DatabaseEmailKind {
public:
    DatabaseEmailMoraleReport();
    virtual ~DatabaseEmailMoraleReport() {}

    virtual int GetKind() const { return kEmailMoraleReport; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionDepth; }
    virtual unsigned int GetPlayer(const DatabaseCompactRow& email) const { return 0; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void CheckTeam(unsigned int team);
};

// A player should move up or down a level.
class DatabaseEmailRosterAdvice : public DatabaseEmailKind {
public:
    DatabaseEmailRosterAdvice();
    virtual ~DatabaseEmailRosterAdvice() {}

    virtual int GetKind() const { return kEmailRosterAdvice; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionMinors; }
    virtual int CheckAction(const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendDemotion(unsigned int organization);
    void SendPromotion(unsigned int organization);
};

// A player of another team is worth trading for.
class DatabaseEmailTradeAdvice : public DatabaseEmailKind {
public:
    DatabaseEmailTradeAdvice() {}
    virtual ~DatabaseEmailTradeAdvice() {}

    virtual int GetKind() const { return kEmailTradeAdvice; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 0xE; }
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionTrade; }
    virtual int CheckAction(const DatabaseCompactRow& email) const;
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendPlayer(unsigned int organization);
    unsigned int FindPlayer(unsigned int organization, unsigned int staff, float firstOdds, float secondOdds,
                            float thirdOdds) const;
};

// A player is doing well enough for a place in the lineup.
class DatabaseEmailLineupAdvice : public DatabaseEmailKind {
public:
    DatabaseEmailLineupAdvice() {}
    virtual ~DatabaseEmailLineupAdvice() {}

    virtual int GetKind() const { return kEmailLineupAdvice; }
    virtual int GetPicture(const DatabaseCompactRow& email) const;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionDepth; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendPlayer(unsigned int organization, int isPitcher);
    unsigned int FindPlayer(unsigned int organization, int isPitcher, float firstOdds, float secondOdds,
                            float thirdOdds) const;
};

// The owner's own news: his budget, and what the stadium can now build.
class DatabaseEmailOwnerNews : public DatabaseEmailKind {
public:
    DatabaseEmailOwnerNews();
    virtual ~DatabaseEmailOwnerNews() {}

    virtual int GetKind() const { return kEmailOwnerNews; }
    virtual int GetPicture(const DatabaseCompactRow& email) const { return 5; }
    virtual int GetAction(const DatabaseCompactRow& email) const;
    virtual unsigned int GetPlayer(const DatabaseCompactRow& email) const { return 0; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const;

    void SendNews(int code);
    int GetCode(const DatabaseCompactRow& email) const;
};

// The season's inbox: one of each kind of email. The emails themselves are the database's
// compact rows.
class DatabaseEmailInbox {
public:
    DatabaseEmailInbox();
    virtual ~DatabaseEmailInbox();

    void Reset();
    void Clear();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void SetBlocked(unsigned int kind, unsigned int blocked);
    unsigned int IsBlocked(unsigned int kind) const;
    void SendTrade(unsigned int firstPlayer, unsigned int firstTeam, unsigned int secondPlayer,
                   unsigned int secondTeam);
    void SendInjury(unsigned int player, unsigned int team, int injury, int days);
    void SendTradeBlockPlayer(unsigned int player, unsigned int team);
    void SendGoals(unsigned int team, unsigned int strength);
    void SendWelcome(int isFirst);
    void SendOwnerNews(signed char code);
    int RollChance(int percent) const;
    int Update(int event, int day);
    void RemoveExpired(unsigned int day);
    void SetReadExpiry(unsigned int row);
    void UpdateKinds(int day);
    void Ask(unsigned int kind, int slot, int choice);
    const DatabaseEmailKind* GetKind(int kind) const;
    const DatabaseEmailSlot* GetSlot(int kind, int slot) const {
        return GetKind(kind)->GetSlot(slot);
    }
    DatabaseEmailKind* GetKind(int kind);

private:
    DatabaseEmailPlayerAwards mPlayerAwards;
    DatabaseEmailPlayerReport mPlayerReport;             // 0x008
    DatabaseEmailScoutingReport mScoutingReport;         // 0x0D0
    DatabaseEmailLeaderNews mLeaderNews;                 // 0x188
    DatabaseEmailTeamNews mTeamNews;                     // 0x1A4
    DatabaseEmailFanMail mFanMail;                       // 0x1AC
    DatabaseEmailMinorsReport mMinorsReport;             // 0x1B4
    DatabaseEmailTradeBlockNews mTradeBlockNews;         // 0x1BC
    DatabaseEmailTradeNews mTradeNews;                   // 0x1C4
    DatabaseEmailDisabledListAdvice mDisabledListAdvice; // 0x1CC
    DatabaseEmailInjuryNews mInjuryNews;                 // 0x1D4
    DatabaseEmailMoraleReport mMoraleReport;             // 0x1DC
    DatabaseEmailRosterAdvice mRosterAdvice;             // 0x1E4
    DatabaseEmailTradeAdvice mTradeAdvice;               // 0x1EC
    DatabaseEmailLineupAdvice mLineupAdvice;             // 0x1F4
    DatabaseEmailOwnerNews mOwnerNews;                   // 0x1FC
};

// Two lines of the debug menu's email page.
extern bool gTestChampionMail; // the mail about a title comes whether or not it has been won
extern bool gIncreaseSpam;     // the fan mail sends a letter every day

#endif
