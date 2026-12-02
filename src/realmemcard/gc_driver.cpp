// The aligned FIFA and UEFA maps identify the GameCube card driver.
#include "gc_driver.h"

#include "libc/string.h"

namespace Realmc {

enum { SportsBioCard = 1 };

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
        lbl_806EEA34->Yield(1);
    } while (cardResult == CARD_RESULT_BUSY);
    CardResult result = ConvertCardResult(cardResult);
    if (result == CardReady && sectorSize != lbl_806EEA80) {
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

// Checks another slot without leaving the previously mounted card unmounted.
unsigned int GCDriver::GetSectorSize(const CardID& card) {
    CardID previousCard = mMountedCard;
    int switchedCard = 0;
    int temporaryMount = 0;
    if (lbl_806EEA84) {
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
        lbl_806EEA34->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    CardResult result = ConvertCardResult(sdkResult);
    if (result != CardReady) {
        if (result == CardNotPresent) {
            sectorSize = lbl_806EEA80;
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
    lbl_806EEA88 = 0;
}

// Checks the mounted card and records the slot for subsequent file operations.
CardResult GCDriver::Mount(const CardID& card) {
    lbl_806EEA84 = 0;
    s32 memorySize = 0;
    s32 sectorSize = 0;
    int sdkResult;
    do {
        sdkResult = CARDProbeEx(card.mChannel, &memorySize, &sectorSize);
        lbl_806EEA34->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    CardResult result = ConvertCardResult(sdkResult);
    if (result != CardReady) {
        return result;
    }

    do {
        sdkResult = CARDMount(card.mChannel, mMountWorkArea, CardDetachCallback);
        lbl_806EEA34->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    result = ConvertCardResult(sdkResult);
    if (result != CardReady && result != CardEncoding && result != CardBroken) {
        return result;
    }

    do {
        sdkResult = CARDCheck(card.mChannel);
        lbl_806EEA34->Yield(1);
    } while (sdkResult == CARD_RESULT_BUSY);

    result = ConvertCardResult(sdkResult);
    switch (result) {
    case CardReady:
    case CardBroken:
    case CardEncoding:
        lbl_806EEA84 = 1;
        break;
    }
    if (result != CardNotPresent) {
        lbl_806EEA88 = 1;
    }
    if (lbl_806EEA84) {
        mMountedCard = card;
    }
    return result;
}

// Drops the software mount before waiting for the SDK to release the slot.
CardResult GCDriver::Unmount(const CardID& card) {
    if (lbl_806EEA84) {
        lbl_806EEA84 = 0;
        lbl_806EEA88 = 0;
        int result;
        do {
            result = CARDUnmount(card.mChannel);
            lbl_806EEA34->Yield(1);
        } while (result == CARD_RESULT_BUSY);
        return ConvertCardResult(result);
    }
    return CardReady;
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
        lbl_806EEA34->Yield(1);
    } while (result == CardBusy);
    return result;
}

// Renames the directory entry after any in-flight card operation clears.
CardResult GCDriver::RenameFile(const CardID& card, const FileInfo* file, const char* name) {
    int result;
    do {
        result = CARDRename(card.mChannel, file->mName, name);
        lbl_806EEA34->Yield(1);
    } while (result == CARD_RESULT_BUSY);
    return ConvertCardResult(result);
}

// Retries the format while the slot is busy.
CardResult GCDriver::FormatCard(const CardID& card) {
    int result;
    do {
        result = CARDFormat(card.mChannel);
        lbl_806EEA34->Yield(1);
    } while (result == CARD_RESULT_BUSY);
    return ConvertCardResult(result);
}

// Reports the last mounted-card presence state maintained by the removal callback.
int GCDriver::IsCardPresent() {
    return lbl_806EEA88;
}

// Checks both fixed-length disk identifiers before a file appears in the game list.
bool GCDriver::IsOurFile(const char* company, const char* game) {
    return !strncmp(game, mGameName, sizeof(mGameName)) &&
           !strncmp(company, mCompany, sizeof(mCompany));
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
            lbl_806EEA34->Yield(1);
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
        lbl_806EEA34->Yield(1);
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
        lbl_806EEA34->Yield(1);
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
        lbl_806EEA34->Yield(1);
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
        lbl_806EEA34->Yield(1);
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
    int blockSize = lbl_806EEA80;
    int checksum = 0;
    int remaining = file->mHeaderSize - sizeof(int);
    while (remaining > 0) {
        if (remaining < lbl_806EEA80) {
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

// Resets the common metadata before the slot is reused.
inline void CmnFileDescriptor::ResetFileState() {
    memset(&mFile, 0, sizeof(mFile));
    mMode = FileOpenDefault;
    mOpen = 0;
}

// Takes a copy of the new file's metadata before the SDK opens it.
inline void CmnFileDescriptor::SetFileState(const CardID& card, const FileInfo& file, FileOpenMode mode) {
    mCard = card;
    mFile = file;
    mMode = mode;
    mOpen = 0;
}

// Discards the previous file metadata and resets the descriptor for reuse.
void CmnFileDescriptor::Clear() {
    ResetFileState();
}

// Copies the metadata so the handle does not depend on the caller retaining it.
void CmnFileDescriptor::Init(const CardID& card, const FileInfo& file, FileOpenMode mode) {
    SetFileState(card, file, mode);
}

// Clears the SDK handle and resets the buffering state before opening another file.
void GcFileDescriptor::Clear() {
    ResetFileState();
    mFileNumber = 0;
    memset(&mCardFile, 0, sizeof(mCardFile));
    mReadPending = 1;
    mSportsBioError = 0;
    mBufferOffset = 0;
    mCardOffset = 0;
    mWritePending = 0;
    mHeaderSize = 0;
    mBuffered = 0;
}

// Resets the platform state before saving the new card, file and mode.
void GcFileDescriptor::Init(const CardID& card, const FileInfo& file, FileOpenMode mode) {
    Clear();
    SetFileState(card, file, mode);
}

}
