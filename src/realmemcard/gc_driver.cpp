#include "gc_driver.h"
#include "gc_messages.h"

#include "libc/string.h"

CARDStat gFindStat;

namespace Realmc {

int GCDriver::MEMCARD_SECTOR_SIZE = 0x2000;
bool GCDriver::mMounted = false;
bool GCDriver::mIsCardPresent = false;

enum { SportsBioCard = 1 };

// Room for one title line in the card menu.
enum { kMenuLineSize = 32 };

// Takes the mount area and one buffered sector from the game's allocator, starts the card library and
// remembers the disc's game and company codes, which mark the game's own saves on a card.
GCDriver::GCDriver(const SystemInterface& system) {
    mAllocator = system.mAllocator;
    mSectorSize = MEMCARD_SECTOR_SIZE;
    mMounted = false;
    mIsCardPresent = false;
    mMountWorkArea = mAllocator->Alloc(CARD_WORKAREA_SIZE,
                                       EA::TagValuePair(EA::Allocator::ATT_NAME, "Memcard Work Area") +
                                           EA::TagValuePair(EA::Allocator::ATT_ALIGNMENT, 32));
    mSectorBuffer = (char*)mAllocator->Alloc(mSectorSize,
                                             EA::TagValuePair(EA::Allocator::ATT_NAME, "Memcard I/O Buffer") +
                                                 EA::TagValuePair(EA::Allocator::ATT_ALIGNMENT, 32));
    CARDInit();
    DVDDiskID* disk = DVDGetCurrentDiskID();
    strncpy(mGameName, disk->gameName, 4);
    strncpy(mCompany, disk->company, 2);
}

// Returns the SDK mount area and buffered sector to the installed allocator.
GCDriver::~GCDriver() {
    mAllocator->Free(mMountWorkArea, 0);
    mAllocator->Free(mSectorBuffer, 0);
}

// Translates SDK outcomes to the result values shared by Realmc tasks.
CardResult GCDriver::ConvertCardResult(int result) {
    switch (result) {
    case CARD_RESULT_READY: return CardReady;
    case CARD_RESULT_BUSY: return CardBusy;
    case CARD_RESULT_WRONGDEVICE: return CardWrongDevice;
    case CARD_RESULT_NOCARD: return CardNotPresent;
    case CARD_RESULT_NOFILE: return CardNoFile;
    case CARD_RESULT_IOERROR: return CardIOError;
    case CARD_RESULT_BROKEN: return CardBroken;
    case CARD_RESULT_EXIST: return CardFileExists;
    case CARD_RESULT_NOENT: return CardNoEntry;
    case CARD_RESULT_INSSPACE: return CardInsufficientSpace;
    case CARD_RESULT_NOPERM: return CardNoPermission;
    case CARD_RESULT_LIMIT: return CardLimit;
    case CARD_RESULT_NAMETOOLONG: return CardNameTooLong;
    case CARD_RESULT_ENCODING: return CardEncoding;
    case CARD_RESULT_CANCELED: return CardCanceled;
    case CARD_RESULT_FATAL_ERROR: return CardFatalError;
    default: return CardUnknownError;
    }
}

// Reserves no slot until the caller has successfully opened a file.
GcFileDescriptor* GCDriver::GetFreeDescriptor() {
    GcFileDescriptor* file = mOpenFiles;
    for (int i = 0; i < 3; ++i, ++file) {
        if (!file->mOpen) {
            return file;
        }
    }
    return 0;
}

// Returns the GameCube state backing a handle opened by this driver.
GcFileDescriptor* GCDriver::GetGcFileDescriptor(OpenFileDescriptor* file) {
    return (GcFileDescriptor*)file;
}

// Requires a responding card with the sector size the driver supports.
CardResult GCDriver::CardExists(const CardID& card) {
    s32 memorySize = 0;
    s32 sectorSize = 0;
    int cardResult;
    do {
        cardResult = CARDProbeEx(card.mChannel, &memorySize, &sectorSize);
        gInterfaceThread->Yield(1);
    } while (cardResult == CARD_RESULT_BUSY);
    CardResult result = ConvertCardResult(cardResult);
    if (result == CardReady && sectorSize != MEMCARD_SECTOR_SIZE) {
        result = CardWrongDevice;
    }
    return result;
}

// Rounds the payload and metadata up to complete sectors. The optional output is the metadata size.
unsigned int GCDriver::GetFileBlocks(const CardID&, const FileInfo* file, unsigned int* bytes) {
    unsigned int size = GetIconSize(file) + 68;
    if (file->mBanner) {
        size += GetBannerSize(file);
    }
    size += sizeof(unsigned int);
    if (bytes) {
        *bytes = size;
    }
    size += file->mSize;
    return (size + mSectorSize - 1) / mSectorSize;
}

// Attempts to restore the previous mount after checking another slot.
unsigned int GCDriver::GetSectorSize(const CardID& card) {
    CardID previousCard = mMountedCard;
    int switchedCard = 0;
    int temporaryMount = 0;
    if (mMounted) {
        if (card.mChannel != mMountedCard.mChannel) {
            Unmount(mMountedCard);
            switchedCard = 1;
            Mount(card);
        }
    } else {
        temporaryMount = 1;
        Mount(card);
    }

    int sdkResult;
    u32 sectorSize = sdkResult = 0;
    do {
        sdkResult = CARDGetSectorSize(card.mChannel, &sectorSize);
        gInterfaceThread->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    CardResult result = ConvertCardResult(sdkResult);
    if (result != CardReady) {
        if (result == CardNotPresent) {
            sectorSize = MEMCARD_SECTOR_SIZE;
        }
    }

    if (switchedCard) {
        Unmount(card);
        Mount(previousCard);
    } else if (temporaryMount) {
        Unmount(card);
    }
    return sectorSize;
}

// Invalidates the card-presence latch when the SDK signals physical removal.
void CardDetachCallback(s32, s32) {
    GCDriver::mIsCardPresent = false;
}

// Checks the mounted card and records the slot for subsequent file operations.
CardResult GCDriver::Mount(const CardID& card) {
    mMounted = false;
    s32 memorySize = 0;
    s32 sectorSize = 0;
    int sdkResult;
    do {
        sdkResult = CARDProbeEx(card.mChannel, &memorySize, &sectorSize);
        gInterfaceThread->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    CardResult result = ConvertCardResult(sdkResult);
    if (result != CardReady) {
        return result;
    }

    do {
        sdkResult = CARDMount(card.mChannel, mMountWorkArea, CardDetachCallback);
        gInterfaceThread->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    result = ConvertCardResult(sdkResult);
    if (result != CardReady && result != CardEncoding && result != CardBroken) {
        return result;
    }

    do {
        sdkResult = CARDCheck(card.mChannel);
        gInterfaceThread->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    result = ConvertCardResult(sdkResult);
    switch (result) {
    case CardReady:
    case CardBroken:
    case CardEncoding:
        mMounted = true;
        break;
    }
    if (result != CardNotPresent) {
        mIsCardPresent = true;
    }
    if (mMounted) {
        mMountedCard = card;
    }
    return result;
}

// Drops the software mount before waiting for the SDK to release the slot.
CardResult GCDriver::Unmount(const CardID& card) {
    if (mMounted) {
        mMounted = false;
        mIsCardPresent = false;
        int result;
        do {
            result = CARDUnmount(card.mChannel);
            gInterfaceThread->Yield(1);
        } while (result == CARD_RESULT_BUSY);
        return ConvertCardResult(result);
    }
    return CardReady;
}

// Publishes a handle for an opened card file and validates its buffered-format header.
CardResult GCDriver::OpenFile(const CardID& card, const FileInfo* file, FileOpenMode mode,
                              OpenFileDescriptor** openedFile) {
    GcFileDescriptor* descriptor = GetFreeDescriptor();
    if (!descriptor) {
        return CardFatalError;
    }

    *openedFile = 0;
    CardResult result = CardFatalError;
    int sdkResult = CARD_RESULT_READY;
    unsigned int blocks = 0;
    descriptor->Init(card, *file, mode);
    if (card.mType != SportsBioCard) {
        blocks = GetFileBlocks(card, &descriptor->mFile, &descriptor->mHeaderSize);
    }

    bool translate = true;
    if (mode & FileOpenCreate) {
        if (card.mType == SportsBioCard) {
            sdkResult = NGCSportsBioCreate(descriptor);
        } else {
            result = DeleteFile(card, file);
            if (result != CardIOError) {
                unsigned int fileSize = blocks * mSectorSize;
                do {
                    sdkResult = CARDCreate(card.mChannel, file->mName, fileSize, &descriptor->mCardFile);
                    gInterfaceThread->Yield(1);
                } while (sdkResult == CARD_RESULT_BUSY);
            } else {
                sdkResult = CARD_RESULT_IOERROR;
            }
        }
    } else {
        do {
            if (card.mType == SportsBioCard) {
                int fileNumber = -1;
                result = FindFileNumber(file->mName, &fileNumber);
                if (result == CardReady) {
                    sdkResult = CARDFastOpen(card.mChannel, fileNumber, &descriptor->mCardFile);
                } else {
                    translate = false;
                }
            } else {
                sdkResult = CARDOpen(card.mChannel, file->mName, &descriptor->mCardFile);
            }
            gInterfaceThread->Yield(1);
        } while (sdkResult == CARD_RESULT_BUSY);
    }

    if (translate) {
        result = ConvertCardResult(sdkResult);
    }
    if (result == CardReady) {
        descriptor->mOpen = 1;
        descriptor->mFileNumber = descriptor->mCardFile.fileNo;
        CARDGetStatus(descriptor->mCard.mChannel, descriptor->mFileNumber, &descriptor->mStatus);
        *openedFile = descriptor;
        if (card.mType == SportsBioCard) {
            descriptor->mBuffered = 0;
        } else {
            descriptor->mBuffered = 1;
            if (mode & FileOpenCreate) {
                if (WriteHeaderData(descriptor) != CardReady) {
                    result = CardFatalError;
                } else if (SetHeaderInfo(descriptor) == -1) {
                    result = CardFatalError;
                }
            } else {
                result = VerifyHeaderChecksum(descriptor);
            }
            if (result != CardReady) {
                CARDClose(&descriptor->mCardFile);
                descriptor->mOpen = 0;
                *openedFile = 0;
            }
        }
    }
    return result;
}

// Writes the header that precedes the game's data in a save file: the size, the two title lines of the
// card menu, the banner and icon pictures, and the byte sum that VerifyHeaderChecksum compares.
CardResult GCDriver::WriteHeaderData(GcFileDescriptor* file) {
    CardResult result = CardReady;
    FileInfo& info = file->mFile;
    if (WriteFile(file, &info.mSize, sizeof(info.mSize), 0) == CardFatalError) {
        result = CardFatalError;
    }

    unsigned int fileSize = info.mSize;
    int checksum = 0;
    signed char* data = (signed char*)&fileSize;
    for (int i = 0; i < (int)sizeof(fileSize); ++i) {
        checksum += *data++;
    }

    char line[kMenuLineSize];
    int length = info.mTitleLength;
    if (length > kMenuLineSize) {
        length = kMenuLineSize;
    }
    memset(line, 0, sizeof(line));
    memcpy(line, info.mTitle, length);
    if (WriteFile(file, line, sizeof(line), 0) == CardFatalError) {
        result = CardFatalError;
    }
    data = (signed char*)line;
    for (int i = 0; i < kMenuLineSize; ++i) {
        checksum += *data++;
    }

    length = info.mCommentLength;
    if (length > kMenuLineSize) {
        length = kMenuLineSize;
    }
    memset(line, 0, sizeof(line));
    memcpy(line, info.mComment, length);
    if (WriteFile(file, line, sizeof(line), 0) == CardFatalError) {
        result = CardFatalError;
    }
    data = (signed char*)line;
    for (int i = 0; i < kMenuLineSize; ++i) {
        checksum += *data++;
    }

    if (info.mBanner) {
        unsigned int size = GetBannerSize(&info);
        if (WriteFile(file, info.mBanner->mPayload, size, 0) == CardFatalError) {
            result = CardFatalError;
        }
        data = info.mBanner->mPayload;
        for (unsigned int i = 0; i < size; ++i) {
            checksum += *data++;
        }
    }

    if (info.mIcon) {
        unsigned int size = GetIconSize(&info);
        if (WriteFile(file, info.mIcon->mPayload, size, 0) == CardFatalError) {
            result = CardFatalError;
        }
        data = info.mIcon->mPayload;
        for (unsigned int i = 0; i < size; ++i) {
            checksum += *data++;
        }
    }

    if (WriteFile(file, &checksum, sizeof(checksum), 0) == CardFatalError) {
        result = CardFatalError;
    }
    return result;
}

// Counts banner pixels and their palette when present.
unsigned int GCDriver::GetBannerSize(const FileInfo* file) {
    return file->mBanner->mFormat ? 0xe00 : 0x1800;
}

// Counts the bytes for all the frames in the icon encoding.
unsigned int GCDriver::GetIconSize(const FileInfo* file) {
    if (!file->mIcon->mPaletteEncoding) {
        return file->mIcon->mFrameCount * 0x800;
    }
    return file->mIcon->mFrameCount * 0x600;
}

// Transfers payload bytes into the current sector and writes each full sector.
CardResult GCDriver::WriteFile(OpenFileDescriptor* file, void* buffer, int count, int* transferred) {
    GcFileDescriptor* descriptor = GetGcFileDescriptor(file);
    if (!descriptor->mBuffered) {
        return NGCSportsBioWrite(descriptor, buffer, count, transferred);
    }

    const char* source = (const char*)buffer;
    if (transferred) {
        *transferred = count;
    }
    CardResult result;
    while (count > 0) {
        while (descriptor->mBufferOffset < mSectorSize && count > 0) {
            mSectorBuffer[descriptor->mBufferOffset++] = *source++;
            --count;
            descriptor->mWritePending = 1;
        }
        if (descriptor->mBufferOffset == mSectorSize) {
            if (descriptor->mCardOffset < 0) {
                break;
            }
            int sdkResult;
            do {
                sdkResult = CARDWrite(&descriptor->mCardFile, mSectorBuffer, mSectorSize, descriptor->mCardOffset);
                gInterfaceThread->Yield(1);
            } while (sdkResult == CARD_RESULT_BUSY);
            result = ConvertCardResult(sdkResult);
            if (result != CardReady) {
                return result;
            }
            descriptor->mWritePending = 0;
            descriptor->mCardOffset += mSectorSize;
            descriptor->mBufferOffset = 0;
            if (GetFileBlocks(descriptor->mCard, &descriptor->mFile, 0) * mSectorSize <
                (unsigned int)descriptor->mCardOffset) {
                do {
                    sdkResult = CARDRead(&descriptor->mCardFile, mSectorBuffer, mSectorSize, descriptor->mCardOffset);
                    gInterfaceThread->Yield(1);
                } while (sdkResult == CARD_RESULT_BUSY);
                result = ConvertCardResult(sdkResult);
                if (result != CardReady) {
                    return result;
                }
                descriptor->mCardOffset += mSectorSize;
            } else {
                memset(mSectorBuffer, 0, mSectorSize);
            }
        }
    }
    return CardReady;
}

// Fills the current sector before issuing the last buffered write.
CardResult GCDriver::FlushWriteBuffer(OpenFileDescriptor* file) {
    CardResult result = CardReady;
    GcFileDescriptor* descriptor = GetGcFileDescriptor(file);
    if (descriptor->mBufferOffset > 0) {
        unsigned int end = descriptor->mHeaderSize + descriptor->mFile.mSize;
        if ((int)end <= descriptor->mCardOffset - mSectorSize + descriptor->mBufferOffset) {
            descriptor->mBufferOffset = end % mSectorSize;
            while (descriptor->mBufferOffset < mSectorSize) {
                mSectorBuffer[descriptor->mBufferOffset] = 0;
                ++descriptor->mBufferOffset;
            }
        }
        int sdkResult;
        do {
            sdkResult = CARDWrite(&descriptor->mCardFile, mSectorBuffer, mSectorSize, descriptor->mCardOffset);
            gInterfaceThread->Yield(1);
        } while (sdkResult == CARD_RESULT_BUSY);
        result = ConvertCardResult(sdkResult);
    }
    descriptor->mWritePending = 0;
    return result;
}

// Sets the save's directory status so the card menu can show its banner and animated icon.
int GCDriver::SetHeaderInfo(GcFileDescriptor* file) {
    memset(&file->mStatus, 0, sizeof(file->mStatus));
    const BannerInfo* banner = file->mFile.mBanner;
    const unsigned int commentAddress = sizeof(file->mFile.mSize);
    CARDSetCommentAddress(&file->mStatus, commentAddress);
    CARDSetIconAddress(&file->mStatus, commentAddress + CARD_COMMENT_SIZE);

    if (banner) {
        if (!banner->mFormat) {
            CARDSetBannerFormat(&file->mStatus, CARD_STAT_BANNER_RGB5A3);
        } else {
            CARDSetBannerFormat(&file->mStatus, CARD_STAT_BANNER_C8);
        }
    } else {
        CARDSetBannerFormat(&file->mStatus, CARD_STAT_BANNER_NONE);
    }

    int count = file->mFile.mIcon->mFrameCount;
    if (count < CARD_ICON_MAX) {
        CARDSetIconFormat(&file->mStatus, count, CARD_STAT_ICON_NONE);
        CARDSetIconSpeed(&file->mStatus, count, CARD_STAT_SPEED_END);
    }

    const int CARD_STAT_ANIM_MASK = 4;
    if (file->mFile.mIcon->mAnimation == 2) {
        CARDSetIconAnim(&file->mStatus, CARD_STAT_ANIM_MASK);
    } else if (file->mFile.mIcon->mAnimation == 1) {
        CARDSetIconAnim(&file->mStatus, 0);
    }

    CARDStat* status = &file->mStatus;
    int i = 0;
    if (i < count) {
        const IconInfo* icon = file->mFile.mIcon;
        do {
            if (!icon->mPaletteEncoding) {
                CARDSetIconFormat(&file->mStatus, i, CARD_STAT_ICON_RGB5A3);
            } else {
                CARDSetIconFormat(&file->mStatus, i, CARD_STAT_ICON_C8);
            }
            switch (file->mFile.mIcon->mFrameSpeed[i]) {
            case 1:
                CARDSetIconSpeed(&file->mStatus, i, CARD_STAT_SPEED_SLOW);
                break;
            case 2:
                CARDSetIconSpeed(&file->mStatus, i, CARD_STAT_SPEED_MIDDLE);
                break;
            case 3:
                CARDSetIconSpeed(&file->mStatus, i, CARD_STAT_SPEED_FAST);
                break;
            default:
                CARDSetIconSpeed(&file->mStatus, i, CARD_STAT_SPEED_MIDDLE);
                break;
            }
        } while (++i < count);
    }

    int result;
    do {
        result = CARDSetStatus(file->mCard.mChannel, file->mFileNumber, status);
        gInterfaceThread->Yield(1);
    } while (result == CARD_RESULT_BUSY);

    if (ConvertCardResult(result) != CardReady) {
        return -1;
    }
    return 0;
}

// Reads logical file bytes from sectors, with a null destination advancing the cursor.
CardResult GCDriver::ReadFile(OpenFileDescriptor* file, void* buffer, int count, int* transferred) {
    GcFileDescriptor* descriptor = GetGcFileDescriptor(file);
    if (!descriptor->mBuffered) {
        return NGCSportsBioRead(descriptor, buffer, count, transferred);
    }

    char* destination = (char*)buffer;
    CardResult result = CardReady;
    int remaining = count;
    if (descriptor->mWritePending) {
        FlushWriteBuffer(file);
    }

    int length = descriptor->mStatus.length;
    int sectorOffset = descriptor->mCardOffset ? descriptor->mCardOffset - mSectorSize : 0;
    while (remaining != 0) {
        int position = sectorOffset + descriptor->mBufferOffset;
        if (position < 0 || position >= length) {
            result = CardLimit;
            break;
        }
        if (descriptor->mReadPending) {
            int sdkResult;
            do {
                sdkResult = CARDRead(&descriptor->mCardFile, mSectorBuffer, mSectorSize, descriptor->mCardOffset);
                gInterfaceThread->Yield(1);
            } while (sdkResult == CARD_RESULT_BUSY);
            result = ConvertCardResult(sdkResult);
            if (result != CardReady) {
                break;
            }
            descriptor->mCardOffset += mSectorSize;
            descriptor->mReadPending = 0;
        }
        while (descriptor->mBufferOffset < mSectorSize && remaining != 0) {
            if (destination) {
                *destination++ = mSectorBuffer[descriptor->mBufferOffset];
            }
            --remaining;
            ++descriptor->mBufferOffset;
        }
        if (descriptor->mBufferOffset == mSectorSize) {
            descriptor->mReadPending = 1;
            descriptor->mBufferOffset = 0;
        }
    }
    if (transferred) {
        *transferred = count - remaining;
    }
    return result;
}

// Releases the slot even if the SDK cannot close a removed card.
CardResult GCDriver::CloseFile(OpenFileDescriptor* file) {
    GcFileDescriptor* descriptor = GetGcFileDescriptor(file);
    CardResult result = CardReady;
    int sdkResult;
    if (!descriptor->mBuffered) {
        result = NGCSportsBioClose(descriptor);
    } else if (descriptor->mMode & FileOpenCreate) {
        if (FlushWriteBuffer(file) == CardFatalError) {
            result = CardFatalError;
        }
        do {
            sdkResult = CARDClose(&descriptor->mCardFile);
            gInterfaceThread->Yield(1);
        } while (sdkResult == CARD_RESULT_BUSY);
    } else {
        do {
            sdkResult = CARDClose(&descriptor->mCardFile);
            gInterfaceThread->Yield(1);
        } while (sdkResult == CARD_RESULT_BUSY);
        result = ConvertCardResult(sdkResult);
    }
    descriptor->mOpen = 0;
    return result;
}

// Reports the saved payload size in the descriptor metadata.
unsigned int GCDriver::GetFileSize(OpenFileDescriptor* file) {
    return GetGcFileDescriptor(file)->mFile.mSize;
}

// Reports free sectors and free directory entries to the file list.
CardResult GCDriver::GetFreeCardSpace(const CardID& card, int* freeBlocks, int* freeFiles) {
    s32 bytes = 0;
    s32 files = 0;
    CardResult result = CardFatalError;
    if (CARDFreeBlocks(card.mChannel, &bytes, &files) == CARD_RESULT_READY) {
        result = CardReady;
    }
    *freeBlocks = bytes / mSectorSize;
    *freeFiles = files;
    return result;
}

// The Sports Bio case uses a directory index for deletion.
CardResult GCDriver::DeleteFile(const CardID& card, const FileInfo* file) {
    CardResult result;
    do {
        if (card.mType == SportsBioCard) {
            int number = -1;
            result = FindFileNumber(file->mName, &number);
            if (result == CardReady) {
                result = ConvertCardResult(CARDFastDelete(card.mChannel, number));
            }
        } else {
            result = ConvertCardResult(CARDDelete(card.mChannel, file->mName));
        }
        gInterfaceThread->Yield(1);
    } while (result == CardBusy);
    return result;
}

// Renames the directory entry after any in-flight card operation clears.
CardResult GCDriver::RenameFile(const CardID& card, const FileInfo* file, const char* name) {
    int result;
    do {
        result = CARDRename(card.mChannel, file->mName, name);
        gInterfaceThread->Yield(1);
    } while (result == CARD_RESULT_BUSY);
    return ConvertCardResult(result);
}

// Retries the format while the slot is busy.
CardResult GCDriver::FormatCard(const CardID& card) {
    int result;
    do {
        result = CARDFormat(card.mChannel);
        gInterfaceThread->Yield(1);
    } while (result == CARD_RESULT_BUSY);
    return ConvertCardResult(result);
}

// Reports the last mounted-card presence state maintained by the removal callback.
bool GCDriver::IsCardPresent() {
    return mIsCardPresent;
}

// Checks both fixed-length disk identifiers before a file appears in the game list.
bool GCDriver::IsOurFile(const char* company, const char* game) {
    return !strncmp(game, mGameName, sizeof(mGameName)) &&
           !strncmp(company, mCompany, sizeof(mCompany));
}

// Resets the directory cursor before returning the first readable entry.
CardResult GCDriver::FindFirst(const CardID& card, FindInfoStruct* info) {
    mFindInfo = info;
    info->mFileName = 0;
    info->mLength = 0;
    info->mTime = 0;
    info->mFileNumber = 0;
    memset(info->mGameName, 0, sizeof(info->mGameName));
    memset(info->mCompany, 0, sizeof(info->mCompany));
    mFindInfo->mCard = card;
    return FindNext();
}

// Advances through directory slots until one yields status or the directory is exhausted.
CardResult GCDriver::FindNext() {
    while (mFindInfo->mFileNumber < CARD_MAX_FILE) {
        int sdkResult;
        do {
            sdkResult = CARDGetStatus(mFindInfo->mCard.mChannel, mFindInfo->mFileNumber, &gFindStat);
            gInterfaceThread->Yield(1);
        } while (sdkResult == CARD_RESULT_BUSY);
        ++mFindInfo->mFileNumber;
        if (ConvertCardResult(sdkResult) == CardReady) {
            mFindInfo->mFileName = gFindStat.fileName;
            mFindInfo->mLength = gFindStat.length;
            memcpy(mFindInfo->mGameName, gFindStat.gameName, sizeof(mFindInfo->mGameName));
            memcpy(mFindInfo->mCompany, gFindStat.company, sizeof(mFindInfo->mCompany));
            mFindInfo->mTime = gFindStat.time;
            return CardReady;
        }
    }
    return CardNoFile;
}

// Repositions the buffered cursor and schedules a read of the destination sector.
CardResult GCDriver::Seek(OpenFileDescriptor* file, int offset, SeekFrom from) {
    GcFileDescriptor* descriptor = GetGcFileDescriptor(file);
    if (!descriptor->mBuffered) {
        return NGCSportsBioSeek(descriptor, offset, from);
    }

    if (descriptor->mWritePending) {
        FlushWriteBuffer(file);
    }
    switch (from) {
    case SeekStart:
        offset += descriptor->mHeaderSize;
        break;
    case SeekCurrent:
        offset += descriptor->mCardOffset - mSectorSize + descriptor->mBufferOffset;
        break;
    case SeekEnd:
        offset = descriptor->mFile.mSize + descriptor->mHeaderSize - offset;
        break;
    }
    if (offset < 0 || offset >= (int)descriptor->mStatus.length) {
        return CardLimit;
    }
    descriptor->mCardOffset = (offset / mSectorSize) * mSectorSize;
    descriptor->mBufferOffset = offset % mSectorSize;
    descriptor->mReadPending = 1;
    return CardReady;
}

// Changes the SDK permission flags for a named directory entry.
CardResult GCDriver::SetAttributes(CardID card, char* filename, FileAttribute attributes) {
    int number = -1;
    CardResult result = FindFileNumber(filename, &number);
    if (result == CardReady) {
        int sdkResult;
        do {
            sdkResult = CARDSetAttributes(card.mChannel, number, attributes);
        } while (sdkResult == CARD_RESULT_BUSY);
        result = ConvertCardResult(sdkResult);
    }
    return result;
}

// Finds a matching directory slot on channel A. Empty and inaccessible entries are skipped.
CardResult GCDriver::FindFileNumber(char* filename, int* number) {
    *number = -1;
    for (int index = 0; index < CARD_MAX_FILE; ++index) {
        CARDStat stat;
        int sdkResult;
        do {
            sdkResult = CARDGetStatus(0, index, &stat);
            gInterfaceThread->Yield(1);
        } while (sdkResult == CARD_RESULT_BUSY);

        CardResult result = ConvertCardResult(sdkResult);
        switch (result) {
        case CardReady:
            if (strcmp(stat.fileName, filename) == 0) {
                *number = index;
                return CardReady;
            }
            break;
        case CardNoFile:
        case CardNoPermission:
            break;
        default:
            return result;
        }
    }
    return CardNoFile;
}

// Moves the raw file cursor. The end of the card file is outside the valid range.
CardResult GCDriver::NGCSportsBioSeek(GcFileDescriptor* file, int offset, SeekFrom from) {
    switch (from) {
    case SeekStart: file->mCardOffset = offset; break;
    case SeekCurrent: file->mCardOffset += offset; break;
    }

    if (file->mCardOffset < 0 || file->mCardOffset >= (int)file->mStatus.length) {
        return CardLimit;
    }
    return CardReady;
}

// Advances the raw file cursor only after the SDK reads the requested bytes.
CardResult GCDriver::NGCSportsBioRead(GcFileDescriptor* file, void* buffer, int count, int* transferred) {
    int sdkResult;
    do {
        sdkResult = CARDRead(&file->mCardFile, buffer, count, file->mCardOffset);
        gInterfaceThread->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    switch (ConvertCardResult(sdkResult)) {
    case CardReady:
        *transferred = count;
        file->mCardOffset += count;
        return CardReady;
    case CardLimit:
        *transferred = 0;
        return CardReady;
    default:
        *transferred = count;
        return CardFatalError;
    }
}

// Uses the Sports Bio transfer-count convention for SDK permission and limit outcomes.
CardResult GCDriver::NGCSportsBioWrite(GcFileDescriptor* file, void* buffer, int count, int* transferred) {
    int sdkResult;
    do {
        sdkResult = CARDWrite(&file->mCardFile, buffer, count, file->mCardOffset);
        gInterfaceThread->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    CardResult result = ConvertCardResult(sdkResult);
    switch (result) {
    case CardReady:
        *transferred = count;
        file->mCardOffset += count;
        break;
    case CardLimit:
        *transferred = 0;
        result = CardReady;
        break;
    case CardNoPermission:
        *transferred = -1;
        result = CardReady;
        break;
    default:
        *transferred = 0;
        break;
    }
    return result;
}

// Releases the descriptor slot after the SDK closes its underlying file.
CardResult GCDriver::NGCSportsBioClose(GcFileDescriptor* file) {
    int sdkResult;
    do {
        sdkResult = CARDClose(&file->mCardFile);
        gInterfaceThread->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    CardResult result = ConvertCardResult(sdkResult);
    if (result == CardReady) {
        file->mOpen = 0;
    }
    return result;
}

// Records the raw format's error value separately from the SDK result returned to the caller.
int GCDriver::NGCSportsBioCreate(GcFileDescriptor* file) {
    int result;
    do {
        result = CARDCreate(file->mCard.mChannel, file->mFile.mName, file->mFile.mSize,
                            &file->mCardFile);
        gInterfaceThread->Yield(1);
    } while (result == CARD_RESULT_BUSY);

    switch (result) {
    case CARD_RESULT_READY:
        file->mBuffered = 0;
        file->mSportsBioError = 0;
        break;
    case CARD_RESULT_FATAL_ERROR: file->mSportsBioError = -1; break;
    case CARD_RESULT_NOCARD: file->mSportsBioError = -2; break;
    case CARD_RESULT_BUSY: file->mSportsBioError = -3; break;
    case CARD_RESULT_EXIST: file->mSportsBioError = -4; break;
    case CARD_RESULT_NOENT: file->mSportsBioError = -5; break;
    case CARD_RESULT_INSSPACE: file->mSportsBioError = -6; break;
    case CARD_RESULT_NAMETOOLONG: file->mSportsBioError = -7; break;
    case CARD_RESULT_IOERROR: file->mSportsBioError = -8; break;
    default: file->mSportsBioError = -10; break;
    }
    return result;
}

// Checks the signed-byte sum of the header against the trailing stored checksum.
CardResult GCDriver::VerifyHeaderChecksum(GcFileDescriptor* file) {
    CardResult result = CardFatalError;
    int blockSize = MEMCARD_SECTOR_SIZE;
    int checksum = 0;
    int remaining = file->mHeaderSize - sizeof(int);
    while (remaining > 0) {
        if (remaining < MEMCARD_SECTOR_SIZE) {
            blockSize = remaining;
        }
        result = ReadFile(file, 0, blockSize, 0);
        if (result != CardReady) {
            break;
        }
        remaining -= blockSize;
        for (int i = 0; i < blockSize; ++i) {
            checksum += mSectorBuffer[i];
        }
    }

    if (result == CardReady) {
        int storedChecksum = 0;
        result = ReadFile(file, &storedChecksum, sizeof(storedChecksum), 0);
        if (result == CardReady) {
            result = CardBroken;
            if (storedChecksum == checksum) {
                result = CardReady;
            }
        }
    }
    return result;
}

}
