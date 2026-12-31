#ifndef COMMON_DATABASE_DATABASEEMAIL_H
#define COMMON_DATABASE_DATABASEEMAIL_H

#include "common/database/databasecompactrow.h"
#include "common/database/picklist.h"

// The text ids of an email's three parts.
struct DatabaseEmailText {
    int mSender;
    int mSubject;
    int mBody;
};

// Reads the values an email carries.
class DatabaseEmailReader {
public:
    DatabaseEmailReader(const DatabaseCompactRow& email)
        : mEmail(email)
    {
    }
    ~DatabaseEmailReader() {}

    void FormatText(const unsigned short* source, unsigned short* output, int limit) const;
    unsigned int GetPlayer() const;

    DatabasePackedCodesRow mEmail;
};

// An email whose reply arrives after the next update.
class DatabaseEmailSlot {
public:
    DatabaseEmailSlot(int sender, int subject, int unk28)
        : mAsked(0), mReplied(false), mEmail(0x10), mSender(sender), mSubject(subject),
          mUnk28(unk28)
    {
    }

    void Clear()
    {
        mAsked = 0;
        mReplied = false;
        mEmail = DatabasePackedCodesRow(0x10);
    }
    void ClearReply()
    {
        mEmail = DatabasePackedCodesRow(0x10);
        mReplied = false;
    }
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    bool IsAsked() const { return mAsked != 0; }
    DatabasePackedCodesRow GetEmail() const { return mEmail; }

    unsigned int mAsked;   // The day the player asked, or 0.
    bool mReplied;         // The reply is ready in mEmail.
    DatabasePackedCodesRow mEmail;
    int mSender;
    int mSubject;
    int mUnk28;
};

// What the button on an email opens. The names are the game's own.
enum DatabaseEmailAction {
    kEmailActionNone = -1,
    kEmailActionTrade,
    kEmailActionDepth,
    kEmailActionMinors,
    kEmailActionDisabled,
    kEmailActionLeagueNews,
    kEmailActionTradeBlocks,
    kEmailActionScoutingReport,
    kEmailActionLeaders,
    kEmailActionUpgrade,
    kEmailActionConcession,
    kEmailActionStore,
    kEmailActionPromoDay,
    kEmailActionAttractions
};

// What CheckAction finds out about the button on an email.
enum DatabaseEmailActionCheck {
    kEmailCheckNoAction,
    kEmailCheckUsable,
    kEmailCheckSameDayOnly,       // usable on the day the email came
    kEmailCheckTradesOnly,        // usable until the trade deadline
    kEmailCheckRegularSeasonOnly, // usable in the regular season
    kEmailCheckLevel,             // usable while the player is at the same level
    kEmailCheckTradeBlock,        // usable while the player is on the trade block
    kEmailCheckLeftOrganization,
    kEmailCheckWithoutTeam,
    kEmailCheckJoinedOrganization,
    kEmailCheckRecovered,
    kEmailCheckSuspensionOver
};

// One of the sixteen kinds of email a season sends. Each kind decides when to send,
// and gives the sender, the text and the button for the emails it sent.
class DatabaseEmailKind {
public:
    DatabaseEmailKind();
    virtual ~DatabaseEmailKind() {}
    virtual void Reset();
    virtual int GetKind() const = 0;
    virtual int GetPicture(const DatabaseCompactRow& email) const = 0;
    virtual void GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    virtual int GetAction(const DatabaseCompactRow& email) const { return kEmailActionNone; }
    virtual int CheckAction(const DatabaseCompactRow& email) const;
    virtual unsigned int GetPlayer(const DatabaseCompactRow& email) const;
    virtual void Update(int day);
    virtual int CountSlots() const { return 0; }
    virtual const DatabaseEmailSlot* GetSlot(int slot) const { return 0; }
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual DatabaseEmailSlot* GetSlot(int slot) { return 0; }
    virtual int SendReply(int slot, int day) { return 0; }
    virtual void SetChoice(int slot, int choice) {}
    virtual int GetReplyTextId(int part, const DatabaseCompactRow& email) const { return -1; }
    virtual int GetTextId(int part, const DatabaseCompactRow& email) const = 0;

    void GetDateText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    void GetSubjectText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    void GetBodyText(const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    int HasAction(const DatabaseCompactRow& email) const;
    int GetActionButton(const DatabaseCompactRow& email, int* textId, const char** name) const;
    bool IsSlotAsked(int slot) const { return GetSlot(slot)->IsAsked(); }
    void Ask(int slot, int day, int choice);
    void ClearSlots();
    void ClearReplies();

    unsigned int mBlocked; // Set while the player has this kind of email turned off.

protected:
    void GetText(int part, const DatabaseCompactRow& email, unsigned short* text, int limit) const;
    int Send(DatabasePackedCodesRow* email, int day, int isReply, int slot);
    int PickText(int part, DatabaseEmailText text) const;
    int WasPlayerEmailed(unsigned int player, int kind) const;
    int PickBySkill(int skill) const;
    unsigned int PickPlayer(cPickList<int>& players, int kind) const;
    int GetPitcherRole(unsigned int player) const;
    int PickWeighted(int first, int second, int third, float firstOdds, float secondOdds, float thirdOdds) const;
    int IsPlayerInOrganization(unsigned int player, unsigned int team) const;
    int IsPlayerWithoutTeam(unsigned int player) const;
    int IsPlayerOnOrganizationTeam(unsigned int player, unsigned int organization) const;
    int CheckInjury(unsigned int player, int injury) const;
};

#endif
