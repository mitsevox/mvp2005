#ifndef REALMEMCARD_GC_DRIVER_H
#define REALMEMCARD_GC_DRIVER_H

#include "dolphin/card.h"
#include "memcard_memvectors.h"

namespace Realmc {

struct FindInfoStruct;
struct SystemInterface;

// Realmc results shared by the SDK wrappers, with values recovered from ConvertCardResult.
enum CardResult {
    CardReady, CardBusy, CardWrongDevice, CardNotPresent, CardNoFile,
    CardIOError, CardBroken, CardFileExists, CardNoEntry, CardInsufficientSpace,
    CardNoPermission, CardLimit, CardNameTooLong, CardEncoding, CardCanceled,
    CardFatalError, CardUnknownError
};

// Identifies the physical slot and the card access type.
class CardID {
public:
    CardID() : mChannel(0), mType(0) {}

    unsigned short mChannel;
    unsigned short mType;
};

// In progress. Icon fields read by the retail driver.
struct IconInfo {
    IconInfo() : mFrameCount(0), mPayload(0) {}

    int mFrameCount;
    signed char* mPayload;
    int mFrameSpeed[CARD_ICON_MAX];
    unsigned int mPaletteEncoding;
    int mAnimation;
};

// In progress. Banner fields read by the retail driver.
struct BannerInfo {
    BannerInfo() : mPayload(0) {}

    int mFormat;
    signed char* mPayload;
};

// In progress. These 0x30 bytes are copied into each open descriptor.
class FileInfo {
public:
    FileInfo()
        : mName(0), mSize(0), mGameTitle(0), mTitle(0), mTitleLength(0), mComment(0), mCommentLength(0), mIcon(0),
          mBanner(0), mTypeText(0), mNameText(0), mGameAddsSizes(false) {}

    char* mName;
    unsigned int mSize;
    const unsigned short* mGameTitle; // The game, the kind of save and its name, for the dialogs.
    char* mTitle; // The two lines that the GameCube's card menu shows for the save.
    int mTitleLength;
    char* mComment;
    int mCommentLength;
    IconInfo* mIcon;
    BannerInfo* mBanner;
    const unsigned short* mTypeText;
    const unsigned short* mNameText;
    bool mGameAddsSizes; // The game itself adds the sizes to the text of a full card.
};

enum FileOpenMode {
    FileOpenDefault = 1,
    FileOpenCreate = 0x200
};

enum SeekFrom {
    SeekStart, SeekCurrent, SeekEnd
};

// The driver forwards the low byte to the SDK. The Realmc enumerator names remain unknown.
enum FileAttribute {};

// Marks a handle that this library opened. The first two bytes spell RM.
enum { kFileSignature = 0x524D4306 };

// Common handle prefix passed across the memory-card interface.
class OpenFileDescriptor {
public:
    OpenFileDescriptor() : mFileNumber(0) {}

    int mFileNumber;
    unsigned int mSignature;
};

// Base of the GameCube driver. The retail table exposes a virtual destructor.
class DriverBase {
public:
    // Returns either driver's object storage to Realmc's allocator after destruction.
    static void operator delete(void* memory, unsigned int size) {
        FreeMemSize(memory, size);
    }

    // The platform driver owns the buffers released during teardown.
    virtual ~DriverBase() {}
};

// Shared open-file state and initializer slots from the retail descriptor tables.
class CmnFileDescriptor : public OpenFileDescriptor {
public:
    CmnFileDescriptor() {
        mSignature = kFileSignature;
        Clear();
    }

    // Discards the previous file metadata and resets the descriptor for reuse.
    virtual void Clear() {
        memset(&mFile, 0, sizeof(mFile));
        mMode = FileOpenDefault;
        mOpen = 0;
    }

    // Copies the metadata so the handle does not depend on the caller retaining it.
    virtual void Init(const CardID& card, const FileInfo& file, FileOpenMode mode) {
        mCard = card;
        mFile = file;
        mMode = mode;
        mOpen = 0;
    }

    CardID mCard;
    FileInfo mFile;
    FileOpenMode mMode;
    unsigned int mOpen;
};

// GameCube open-file state, including the SDK handle and sector cursors.
class GcFileDescriptor : public CmnFileDescriptor {
public:
    GcFileDescriptor() {
        Clear();
    }

    // Clears the SDK handle and resets the buffering state before opening another file.
    virtual void Clear() {
        CmnFileDescriptor::Clear();
        mFileNumber = 0;
        memset(&mCardFile, 0, sizeof(mCardFile));
        mBufferOffset = 0;
        mCardOffset = 0;
        mWritePending = 0;
        mHeaderSize = 0;
        mBuffered = 0;
        mSportsBioError = 0;
        mReadPending = 1;
    }

    // Resets the platform state before saving the new card, file and mode.
    virtual void Init(const CardID& card, const FileInfo& file, FileOpenMode mode) {
        Clear();
        CmnFileDescriptor::Init(card, file, mode);
    }

    CARDFileInfo mCardFile;
    CARDStat mStatus;
    int mBufferOffset;
    int mCardOffset;
    unsigned int mHeaderSize;
    int mWritePending;
    int mSportsBioError;
    int mReadPending;
    int mBuffered;
};

// In progress. The GameCube driver owns the open-file slots and card buffers.
class GCDriver : public DriverBase {
public:
    explicit GCDriver(const SystemInterface& system);

    static void* operator new(unsigned int size) {
        return AllocateMemSize(0, size, 0, 0, 0);
    }

    virtual ~GCDriver();
    CardResult ConvertCardResult(int result);
    CardResult CardExists(const CardID& card);
    unsigned int GetFileBlocks(const CardID& card, const FileInfo* file, unsigned int* bytes);
    unsigned int GetSectorSize(const CardID& card);
    CardResult Mount(const CardID& card);
    CardResult Unmount(const CardID& card);
    CardResult OpenFile(const CardID& card, const FileInfo* file, FileOpenMode mode, OpenFileDescriptor** openedFile);
    unsigned int GetBannerSize(const FileInfo* file);
    unsigned int GetIconSize(const FileInfo* file);
    unsigned int GetFileSize(OpenFileDescriptor* file);
    CardResult GetFreeCardSpace(const CardID& card, int* freeBlocks, int* freeFiles);
    CardResult DeleteFile(const CardID& card, const FileInfo* file);
    CardResult RenameFile(const CardID& card, const FileInfo* file, const char* name);
    CardResult FormatCard(const CardID& card);
    bool IsCardPresent();
    bool IsOurFile(const char* company, const char* game);
    CardResult SetAttributes(CardID card, char* filename, FileAttribute attributes);
    CardResult FindFileNumber(char* filename, int* number);
    CardResult NGCSportsBioSeek(GcFileDescriptor* file, int offset, SeekFrom from);
    CardResult NGCSportsBioRead(GcFileDescriptor* file, void* buffer, int count, int* transferred);
    CardResult NGCSportsBioWrite(GcFileDescriptor* file, void* buffer, int count, int* transferred);
    CardResult NGCSportsBioClose(GcFileDescriptor* file);
    int NGCSportsBioCreate(GcFileDescriptor* file);
    CardResult ReadFile(OpenFileDescriptor* file, void* buffer, int count, int* transferred);
    CardResult WriteFile(OpenFileDescriptor* file, void* buffer, int count, int* transferred);
    CardResult FlushWriteBuffer(OpenFileDescriptor* file);
    CardResult CloseFile(OpenFileDescriptor* file);
    CardResult Seek(OpenFileDescriptor* file, int offset, SeekFrom from);
    CardResult FindFirst(const CardID& card, FindInfoStruct* info);
    CardResult FindNext();
    CardResult VerifyHeaderChecksum(GcFileDescriptor* file);

    static int MEMCARD_SECTOR_SIZE; // The size of a sector, also while no card is in the slot.
    static bool mMounted;           // Whether the card library has the card open.
    static bool mIsCardPresent;

private:
    GcFileDescriptor* GetFreeDescriptor();
    GcFileDescriptor* GetGcFileDescriptor(OpenFileDescriptor* file);
    CardResult WriteHeaderData(GcFileDescriptor* file);
    int SetHeaderInfo(GcFileDescriptor* file);

    FindInfoStruct* mFindInfo;
    GcFileDescriptor mOpenFiles[3];
    int mSectorSize;
    EA::Allocator::IAllocator* mAllocator;
    void* mMountWorkArea;
    char* mSectorBuffer;
    CardID mMountedCard;
    char mGameName[4];
    char mCompany[2];
};

// Thread services supplied to Realmc by the game, in retail virtual-slot order.
class ThreadInterface {
public:
    virtual ThreadInterface* Create() = 0;
    virtual int AddRef() { return 0; }
    virtual int Release() { return 0; }
    virtual void SetStackSize(int size) = 0;
    virtual void Begin(int (*entry)(void*)) = 0;
    virtual void WaitForEnd(int timeout) = 0;
    virtual void Yield(int milliseconds) = 0;
    virtual void SetPriority(int priority) = 0;
};

}

extern Realmc::ThreadInterface* gWorkerThread;

#endif
