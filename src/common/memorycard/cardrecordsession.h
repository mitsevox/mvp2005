// cardrecordsession.h: the requests that the game makes of a memory card, the part that is the same
// on every console. The console's own part is in gc/cardsession.h.
#ifndef CARDRECORDSESSION_H
#define CARDRECORDSESSION_H

#include "common/memorycard/encodedrecord.h"

// The console may be reset, and its disc drive opened, only while this is set. The console's
// session clears it for as long as it writes to the card.
extern int gPlatformPollingGate;

namespace Realmc {
class BaseInterface;
}

// Loads and saves the game's records on a memory card. The console's own session does the work;
// this part queues what the game asked for and holds the text and the buttons shown to the player.
class cCardRecordSessionBase {
public:
    typedef void (cCardRecordSessionBase::*Callback)();

    // How a request goes on. The game reads it every frame. What is not here is unknown: the driver
    // has a question for 5, 6 and 7, but nothing sets them.
    enum Status {
        STATUS_IDLE = 0,
        STATUS_UNK1 = 1, // The console's part is asked twice in a frame. Nothing sets it.
        STATUS_PENDING = 2,
        STATUS_QUEUE_FULL = 4,
        STATUS_UNK5 = 5,
        STATUS_UNK6 = 6,
        STATUS_UNK7 = 7,
        STATUS_LIST_FULL = 8, // The card has more saves than the caller has room for.
        STATUS_NO_FILES = 9   // Nothing sets it.
    };

    // What can be asked for.
    enum Request {
        REQUEST_LOAD,
        REQUEST_SAVE,
        REQUEST_DELETE,
        REQUEST_SET_FILE_NAME,
        REQUEST_GET_CARD_INFO,
        REQUEST_LIST_FILES,
        REQUEST_START_GAME,
        REQUEST_NONE
    };

    cCardRecordSessionBase(int slot); // 0x80170518

    void Start(cEncodedRecord* record, int request);
    void ListRecords(cEncodedRecord** records, int count, const unsigned short* kind,
                     unsigned int key);
    void RunNextCallback();
    int Update();
    int QueueCallback(Callback callback);
    Callback PopCallback();
    void ClearCallbacks();
    bool RecheckRecord();
    void Answer(int option);

    // How many blocks of the card the record's file takes.
    virtual unsigned int CalculateBlocks(const cEncodedRecord& record) = 0;
    // Turns a size that the game asked for into blocks.
    virtual int GetRequestedBlocks(int blocks) { return blocks; }
    // Whether the console has this card slot.
    virtual bool SupportsCardSlot(int slot) = 0;
    // The console's own name for the card slot, null for the game's word.
    virtual const unsigned short* GetSlotName() { return 0; }
    // Gives the record the name of its file.
    virtual void SetFileName(cEncodedRecord& record) {}
    // Whether there is a card in the slot. The driver always gives 1, and nothing uses it.
    virtual int CardExists(int unused) { return mCardPresent; }
    // Leaves the game for the console's own card screen.
    virtual void OpenCardScreen() {}
    // Adds one kind of save to the room that the game needs.
    virtual void AddFileSize(const unsigned short* name, int bytes, bool first) {}
    // No call of it is known. It gives 0.
    virtual int GetUnusedResult();
    // Goes on with the request that is under way.
    virtual void PollCallback() = 0;
    // Takes the file name of the record that is to be loaded, saved or deleted.
    virtual void SetCurrentFileName() = 0;
    virtual void Load() = 0;
    virtual void Save() = 0;
    virtual void Delete() = 0;
    // Looks at the card before the game starts.
    virtual void StartGame() = 0;
    // Asks how much room the card has.
    virtual void GetCardInfo() = 0;
    // Finds the saves on the card.
    virtual void ListFiles() = 0;
    virtual ~cCardRecordSessionBase(); // 0x8017061C

    void SetInterface(Realmc::BaseInterface* interface) { mInterface = interface; }
    void SetRecord(cEncodedRecord* record) { mRecord = record; }
    int GetFreeBlocks() const { return mFreeBlocks; }
    const unsigned short* GetMessageText() const { return mMessageText; }
    const unsigned short* GetOptionText(int option) const { return mOptionTexts[option]; }
    int NeedsAnswer() const { return mAnswerNeeded; }
    int Succeeded() const { return mSuccess; }
    void SetSucceeded(int success) { mSuccess = success; }

    enum { NUM_OPTIONS = 4 };

    // Takes the text and the buttons away.
    void ClearMessage() {
        mMessageText = 0;
        for (int i = 0; i < NUM_OPTIONS; ++i)
            mOptionTexts[i] = 0;
    }

protected:
    enum { kCapacity = 5 };

    Callback mEntries[kCapacity];
    int mRequest;
    int mSlot;
    int mStatus;
    int mFreeBlocks; // -1 until the card has been asked.
    cEncodedRecord* mRecord;
    cEncodedRecord** mRecords; // Where the list of saves goes, and how many fit.
    int mRecordCount;
    void* mTransferBytes; // The part of the record that is being read or written.
    int mTransferLength;
    int* mTransferLengthPointer;
    char mKeyName[16]; // The kind of save to list.
    unsigned int mKey;
    Realmc::BaseInterface* mInterface;
    unsigned short mGameTitle[28];
    const unsigned short* mMessageText; // 0xA0 the dialog for the player, null for none
    const unsigned short* mOptionTexts[NUM_OPTIONS]; // null where there is no button
    int mUnkB4; // Set, the next answer is sent as another message. Only cleared.
    int mUnkB8; // The same, for a question with two answers. Only cleared.
    int mAnswerNeeded; // Set while the player has to choose a button.
    int mCardPresent;
    int mSuccess; // How the last request ended.
    int mUnkC8; // Only set, to 1.
    int mUnkCC; // Only cleared.
    int mUnkD0; // Only cleared.
};

#endif
