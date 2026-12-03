#ifndef UNK_800057D8_H
#define UNK_800057D8_H

#include "unk/unk_8016FF40.h"

// In progress. The card-session backend supplies its own storage estimate.
class cCardRecordSessionBase : public cDeferredCallbackOwner {
public:
    virtual unsigned int CalculateBlocks(const cEncodedRecord& record) = 0;
    virtual int GetRequestedBlocks(int blocks);
    virtual bool SupportsCardSlot(int slot) = 0;

private:
    unsigned char mPad3C[0x98]; // Unresolved session state before the native dispatch word.
};

// In progress. Holds the queued operations and active callback for a card session.
class cCardRecordSession : public cCardRecordSessionBase {
public:
    explicit cCardRecordSession(int slot);
    virtual unsigned int CalculateBlocks(const cEncodedRecord& record);
    virtual int GetRequestedBlocks(int blocks);
    virtual bool SupportsCardSlot(int slot);

    // Direct entry. The intervening virtual slots remain unresolved.
    void PollCallback();

private:
    typedef void (cCardRecordSession::*Callback)();

    enum {
        kCallbackIdle = 0,
        kCallbackPending = 2,
        kCallbackComplete = 8
    };

    unsigned char mPadD8[0x6C]; // Unresolved card state before the current callback.
    Callback mPollingCallback;
    unsigned char mPad14C[0x108]; // Unresolved card state after the current callback.
};

extern "C" cCardRecordSession* CreateCardRecordSession(int slot);

#endif
