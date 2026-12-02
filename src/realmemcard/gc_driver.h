#ifndef REALMEMCARD_GC_DRIVER_H
#define REALMEMCARD_GC_DRIVER_H

#include "dolphin/card.h"
#include "memcard_memvectors.h"

namespace Realmc {

struct FindInfoStruct;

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
    unsigned short mChannel;
    unsigned short mType;
};

// In progress. Icon fields read by the retail driver.
struct IconInfo {
    int mFrameCount;
    signed char* mPayload;
    char mPad08[0x20]; // Unrecovered icon fields between the payload and encoding.
    unsigned int mPaletteEncoding;
};

// In progress. Banner fields read by the retail driver.
struct BannerInfo {
    int mFormat;
    signed char* mPayload;
};

// In progress. These 0x30 bytes are copied into each open descriptor.
class FileInfo {
public:
    char* mName;
    unsigned int mSize;
    char mPad08[0x14]; // Other file metadata before the icon pointer remains unrecovered.
    IconInfo* mIcon;
    BannerInfo* mBanner;
    char mPad24[0xC]; // Unrecovered fields following the banner pointer.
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

// Common handle prefix passed across the memory-card interface.
class OpenFileDescriptor {
public:
    int mFileNumber;
    unsigned int mSignature;
};

// Shared open-file state and initializer slots from the retail descriptor tables.
class CmnFileDescriptor : public OpenFileDescriptor {
public:
    virtual void Clear();
    virtual void Init(const CardID& card, const FileInfo& file, FileOpenMode mode);

    CardID mCard;
    FileInfo mFile;
    FileOpenMode mMode;
    unsigned int mOpen;

protected:
    void ResetFileState();
    void SetFileState(const CardID& card, const FileInfo& file, FileOpenMode mode);
};

// GameCube open-file state, including the SDK handle and sector cursors.
class GcFileDescriptor : public CmnFileDescriptor {
public:
    virtual void Clear();
    virtual void Init(const CardID& card, const FileInfo& file, FileOpenMode mode);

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

// In progress. The GameCube driver owns the open-file slots and card buffers.
class GCDriver : public DriverBase {
public:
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
    int IsCardPresent();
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
    virtual int AddRef() = 0;
    virtual int Release() = 0;
    virtual void SetStackSize(int size) = 0;
    virtual void Begin(int (*entry)(void*)) = 0;
    virtual void WaitForEnd(int timeout) = 0;
    virtual void Yield(int milliseconds) = 0;
    virtual void SetPriority(int priority) = 0;
    virtual ~ThreadInterface();
};

}

extern Realmc::ThreadInterface* lbl_806EEA34;
extern int lbl_806EEA80;
extern int lbl_806EEA84;
extern int lbl_806EEA88;

#endif
