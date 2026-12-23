#ifndef GC_CARDSESSION_H
#define GC_CARDSESSION_H

#include "realmemcard/gc_interface.h"
#include "unk/unk_8016FF40.h"

// The GameCube's memory card. The card library runs each request and asks for the
// player's answers; an update function reads its messages every frame until the request has ended.
class cCardRecordSession : public cCardRecordSessionBase {
public:
    explicit cCardRecordSession(int slot);
    virtual ~cCardRecordSession();

    virtual unsigned int CalculateBlocks(const cEncodedRecord& record);
    // An explicit block count already uses the GameCube card's units.
    virtual int GetRequestedBlocks(int blocks) { return blocks; }
    virtual bool SupportsCardSlot(int slot);
    virtual void SetFileName(cEncodedRecord& record);
    virtual int CardExists(int slot);
    virtual void OpenCardScreen();
    virtual void AddFileSize(const unsigned short* name, int bytes, bool first);
    virtual void PollCallback();
    virtual void SetCurrentFileName();
    virtual void Load();
    virtual void Save();
    virtual void Delete();
    virtual void StartGame();
    virtual void GetCardInfo();
    virtual void ListFiles();

private:
    typedef void (cCardRecordSession::*UpdateCallback)();

    enum { MAX_FILES = 5 };

    // A kind of save that the game makes.
    struct RequiredFile {
        const unsigned short* mName;
        int mFound; // Set when the search at the start has found it.
        int mBlocks;
    };

    // The parts of a record in its file, by number.
    enum Segment { SEGMENT_HEADER, SEGMENT_DATA, SEGMENT_ICON, SEGMENT_BANNER };

    // Which part of the file is being moved.
    enum TransferStep { TRANSFER_NONE, TRANSFER_HEADER, TRANSFER_DATA };

    // In front of each picture. The card wants the picture alone.
    enum { PICTURE_HEADER_SIZE = 0x40 };

    virtual void MakeFileName(cEncodedRecord& record);
    void FillFileInfo();
    void UpdateStartGame();
    void UpdateCardInfo();
    void UpdateListFiles();
    void SortRecords();
    void UpdateDelete();
    void UpdateLoad();
    void UpdateSave();
    void SetMessage(const Realmc::GCMessage* message);
    void SetNoSpaceMessage(const Realmc::GCMessage* message);
    void SetOverwriteMessage(const Realmc::GCMessage* message);
    void ShowMessage(const Realmc::GCMessage* message);

    // Copies the texts of the buttons under the dialog.
    void SetOptions(const Realmc::GCMessage* message) {
        const unsigned short** options = mOptionTexts;
        options[0] = message->mData.mOptionCount > 0 ? message->mData.mOptionText[0] : 0;
        options[1] = message->mData.mOptionCount > 1 ? message->mData.mOptionText[1] : 0;
        options[2] = message->mData.mOptionCount > 2 ? message->mData.mOptionText[2] : 0;
        options[3] = message->mData.mOptionCount > 3 ? message->mData.mOptionText[3] : 0;
    }

    // Frees the text that was written for the last dialog.
    void FreeMessageText() {
        if (mOwnedText) {
            delete mOwnedText;
            mOwnedText = 0;
        }
    }

    char mFileName[56];
    Realmc::FileInfo mFile;
    Realmc::CardID mCard;
    UpdateCallback mUpdate; // 0x144 what goes on with the request, null when none is under way
    Realmc::OpenFileDescriptor* mOpenFile;
    int mFoundCount; // The saves in the list so far.
    int mFileCount;
    Realmc::IconInfo mIcon;
    Realmc::BannerInfo mBanner;
    char mTitle[27]; // 0x190 the two lines that the console's card screen shows
    char mComment[81];
    unsigned short* mOwnedText; // 0x1FC
    int mTransferStep;
    RequiredFile mFiles[MAX_FILES];
    int mTotalBlocks; // 0x240 the room that all the kinds of save take
    int mStarting; // Set by the check at the start of the game and never cleared.
    int mLoadPending; // Set by the first load after that check and never cleared. The check then ends in a load.
    int mOptionsFound; // Set when the check has found the options.
    int mSavedStarting; // Always 0.
};

cCardRecordSession* CreateCardRecordSession(int slot);
void DeleteCardRecordSession(cCardRecordSession* session);

#endif
