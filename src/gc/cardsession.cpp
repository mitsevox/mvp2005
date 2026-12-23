// The memory card: loading, saving, deleting and listing the game's files, and the dialogs that the card
// library asks for. The font for the first screens is in here too.
#include "gc/cardsession.h"

#include "common/ai/general/basedirections.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/realsystem.h"
#include "realgraph/realfont/font.h"
#include "unk/platformruntime.h"

#include <dolphin/os/OSReset.h>
#include <stdio.h>
#include <string.h>

extern int gDebugFontReady;
extern FONT gDebugFontData;
extern FONT* gDebugFont;
extern int gPlatformPollingGate;
extern char* kAnyFile;

static const char* kCommentFormat = "%s-%s";
static const char* kFileExtension = ".dat";

// The game's name on the console's card screen, with the trade mark sign.
static const char kGameTitle[] = "MVP Baseball\x99 2005";

// Gives the letters that are built into the game, for text before any file is loaded.
FONT* GetDebugFontData()
{
    return &gDebugFontData;
}

// Gives the font made from those letters.
FONT* GetDebugFont()
{
    return gDebugFont;
}

// Makes the font for the text that the game shows before any file is loaded.
void CreateDebugFont()
{
    gDebugFont = FONT_create(&gDebugFontData);
    FONT_setdepth(gDebugFont, 0.0f);
    gDebugFontReady = 1;
}

// Makes the session for a card slot.
cCardRecordSession* CreateCardRecordSession(int slot)
{
    return new ((cMemHeap*)0x100) cCardRecordSession(slot);
}

// Frees the session.
void DeleteCardRecordSession(cCardRecordSession* session)
{
    delete session;
}

// Starts with no request under way and with the pictures and the two lines for the card screen in place.
cCardRecordSession::cCardRecordSession(int slot)
    : cCardRecordSessionBase(slot), mOpenFile(0), mFoundCount(0), mFileCount(0)
{
    mCard.mChannel = slot;
    mOwnedText = 0;
    mTransferStep = TRANSFER_NONE;
    mStarting = 0;
    mLoadPending = 0;
    mOptionsFound = 0;
    mSavedStarting = 0;
    mUpdate = 0;

    memset(&mIcon, 0, sizeof(mIcon));
    mIcon.mFrameCount = 1;
    mIcon.mPayload = 0;
    mIcon.mPaletteEncoding = 0;
    memset(&mBanner, 0, sizeof(mBanner));
    mBanner.mPayload = 0;
    mBanner.mFormat = 0;

    strcpy(mTitle, kGameTitle);
    strcpy(mComment, kCommentFormat);
    mFile.mTitle = mTitle;
    mFile.mTitleLength = strlen(mTitle);
    mFile.mComment = mComment;
    mFile.mCommentLength = strlen(mComment);
    mFile.mIcon = &mIcon;
    mFile.mBanner = &mBanner;
    mFile.mGameAddsSizes = true;
    mFreeBlocks = -1;
}

// The base class frees what it holds.
cCardRecordSession::~cCardRecordSession()
{
}

// Restarts the console into its own menu, where the player can free room on the card.
void cCardRecordSession::OpenCardScreen()
{
    OSResetSystem(OS_RESET_HOTRESET, 1, TRUE);
}

// Gives the record the name of its file.
void cCardRecordSession::SetFileName(cEncodedRecord& record)
{
    MakeFileName(record);
}

// Builds the file name from the kind of save and the name that the player gave it. The second line of
// the card screen gets both as well.
void cCardRecordSession::MakeFileName(cEncodedRecord& record)
{
    char name[16];
    USTR_strcpyW(name, record.GetShortText());
    char kind[16];
    USTR_strcpyW(kind, record.GetKeyText());

    char fileName[32];
    sprintf(fileName, "%s_%s%s", kind, name, kFileExtension);

    char* space = strchr(kind, ' ');
    if (space)
        *space = 0;

    strcpy(mTitle, kGameTitle);
    sprintf(mComment, kCommentFormat, kind, name);
    record.SetTag(fileName);
}

// The game uses the first of the console's two slots only.
bool cCardRecordSession::SupportsCardSlot(int slot)
{
    return slot <= 0;
}

// Asks the card library how many blocks the record's file takes, with its icon and banner.
unsigned int cCardRecordSession::CalculateBlocks(const cEncodedRecord& record)
{
    Realmc::BlockCalculator* calculator = mInterface->GetBlockCalculator();
    mFile.mName = kAnyFile;
    mFile.mSize = record.GetSegment(SEGMENT_HEADER)->mLength + record.GetSegment(SEGMENT_DATA)->mLength;
    mIcon.mPayload = (signed char*)record.GetSegment(SEGMENT_ICON)->mBytes + PICTURE_HEADER_SIZE;
    mBanner.mPayload = (signed char*)record.GetSegment(SEGMENT_BANNER)->mBytes + PICTURE_HEADER_SIZE;
    calculator->Clear();
    calculator->SetFileInfo(mCard, mFile);
    return calculator->GetResult();
}

// Goes on with the request that is under way. A full list stays reported; anything else is pending
// until the update function has taken itself away.
void cCardRecordSession::PollCallback()
{
    if (mUpdate) {
        mStatus = STATUS_IDLE;
        (this->*mUpdate)();
        if (mStatus != STATUS_LIST_FULL)
            mStatus = mUpdate ? STATUS_PENDING : STATUS_IDLE;
    } else {
        mStatus = STATUS_IDLE;
    }
}

// Describes the current record's file to the card library: its name, size, pictures and texts.
void cCardRecordSession::FillFileInfo()
{
    strncpy(mFileName, mRecord->GetTag(), 27);
    mTransferBytes = mRecord->GetSegment(SEGMENT_HEADER)->mBytes;
    mTransferLength = mRecord->GetSegment(SEGMENT_HEADER)->mLength + mRecord->GetSegment(SEGMENT_DATA)->mLength;
    mTransferStep = TRANSFER_HEADER;
    mIcon.mPayload = (signed char*)mRecord->GetSegment(SEGMENT_ICON)->mBytes + PICTURE_HEADER_SIZE;
    mBanner.mPayload = (signed char*)mRecord->GetSegment(SEGMENT_BANNER)->mBytes + PICTURE_HEADER_SIZE;
    mFile.mTitleLength = strlen(mTitle);
    mFile.mCommentLength = strlen(mComment);
    mFile.mGameTitle = mGameTitle;
    mFile.mTypeText = mRecord->GetKeyText();
    mFile.mNameText = mRecord->GetShortText();
    mFile.mName = mFileName;
    mFile.mSize = mTransferLength;
}

// Takes the file name of the record that is to be loaded, saved or deleted.
void cCardRecordSession::SetCurrentFileName()
{
    MakeFileName(*mRecord);
    strcpy(mFileName, mRecord->GetTag());
}

// Asks whether there is a card and waits for the answer. A card that was just changed counts too.
int cCardRecordSession::CardExists(int slot)
{
    bool answered = false;
    mInterface->CardExists(mCard);
    mCardPresent = 0;
    do {
        Realmc::GCMessage* message = mInterface->GetMessage(10000);
        if (message) {
            if (message->mTaskID == Realmc::kReplyCardExists) {
                answered = true;
                mCardPresent = message->mTaskResult == Realmc::kTaskSuccess ||
                               message->mTaskResult == Realmc::kTaskCardRemoved;
            }
        } else {
            THREAD_yield(1);
        }
    } while (!answered);
    return mCardPresent;
}

// Adds one kind of save to the room that the game needs. The first one starts the count anew.
void cCardRecordSession::AddFileSize(const unsigned short* name, int bytes, bool first)
{
    Realmc::BlockCalculator* calculator = mInterface->GetBlockCalculator();
    if (first) {
        for (int i = 0; i < MAX_FILES; ++i) {
            mFiles[i].mName = 0;
            mFiles[i].mFound = 0;
        }
        mFileCount = 0;
        mTotalBlocks = 0;
    }
    calculator->Clear();
    mIcon.mPayload = (signed char*)mRecord->GetSegment(SEGMENT_ICON)->mBytes + PICTURE_HEADER_SIZE;
    mBanner.mPayload = (signed char*)mRecord->GetSegment(SEGMENT_BANNER)->mBytes + PICTURE_HEADER_SIZE;
    mFile.mName = kAnyFile;
    mFile.mSize = bytes;
    calculator->SetFileInfo(mCard, mFile);
    mTotalBlocks += calculator->GetResult();
    mFiles[mFileCount].mBlocks = calculator->GetResult();
    mFiles[mFileCount++].mName = name;
}

// Starts the check of the card that the console maker asks for when a game starts.
void cCardRecordSession::StartGame()
{
    Realmc::StartGameInfo info;
    MEM_clear(&info, sizeof(info));
    info.mCard = mCard;
    info.mGameTitle = mGameTitle;
    info.mName = kAnyFile;
    info.mBlocksNeeded = mTotalBlocks;
    info.mFilesNeeded = mFileCount;
    info.mSearchSlots = false;
    info.mUsesBackup = false;
    info.mSize = 0;
    info.mGameAddsSizes = true;
    mStarting = 1;
    mOptionsFound = 0;
    TIMER_elapsedticks(); // It gives the ticks since its last call, so this starts the count anew.
    mInterface->TrcStartGame(info);
    mUpdate = &cCardRecordSession::UpdateStartGame;
}

// Goes on with the check at the start. Each kind of save that is found is ticked off in the list of those
// that the game makes. The library asks whether a save will be replaced, so that its room counts as free;
// nothing sets willReplace, so the answer is always no. When a load is waiting, it follows once the options
// were found.
void cCardRecordSession::UpdateStartGame()
{
    if (mUpdate) {
        int elapsed = (int)TIMER_elapsedticks() * 1000 / TIMER_getfrequency();
        Realmc::GCMessage* message = mInterface->GetMessage(elapsed);
        if (message) {
            FreeMessageText();
            switch (message->mTaskID) {
            case Realmc::kReplyMessage:
                ShowMessage(message);
                break;
            case Realmc::kReplyOurFile: {
                char kind[32];
                bool willReplace = false;
                strcpy(kind, message->mData.mFoundFileName);
                char* end = strstr(kind, "_");
                if (end) {
                    *end = 0;
                    for (int i = 0; i < mFileCount; ++i) {
                        char name[16];
                        USTR_strcpyW(name, mFiles[i].mName);
                        if (strcmp(kind, name) == 0) {
                            if (!mFiles[i].mFound) {
                                mFiles[i].mFound = 1;
                                if (strcmp(name, "Options") == 0)
                                    mOptionsFound = 1;
                            }
                            break;
                        }
                    }
                }
                if (willReplace)
                    mInterface->SendMessage(Realmc::kUserMessageOption1, 0);
                else
                    mInterface->SendMessage(Realmc::kUserMessageOption2, 0);
                break;
            }
            case Realmc::kReplyTrcStartGame:
                mUpdate = 0;
                ClearMessage();
                mStarting = 1;
                if (message->mTaskResult == Realmc::kTaskNoCard || message->mTaskResult == Realmc::kTaskCardRemoved)
                    StartGame();
                else if (message->mTaskResult == Realmc::kTaskManageCard)
                    OpenCardScreen();
                else if (mLoadPending) {
                    if (mOptionsFound)
                        Load();
                    else
                        mSuccess = 0;
                } else
                    mSuccess = message->mTaskResult == Realmc::kTaskSuccess;
                break;
            }
        } else {
            THREAD_yield(1);
        }
    }
}

// Asks how much room the card has.
void cCardRecordSession::GetCardInfo()
{
    mInterface->TrcGetCardInfo(mCard);
    TIMER_elapsedticks();
    mUpdate = &cCardRecordSession::UpdateCardInfo;
}

// Waits for the free space of the card. Without a card the question is asked again.
void cCardRecordSession::UpdateCardInfo()
{
    if (mUpdate) {
        int elapsed = (int)TIMER_elapsedticks() * 1000 / TIMER_getfrequency();
        Realmc::GCMessage* message = mInterface->GetMessage(elapsed);
        if (message) {
            switch (message->mTaskID) {
            case Realmc::kReplyMessage:
                ShowMessage(message);
                break;
            case Realmc::kReplyTrcGetCardInfo:
                mFreeBlocks = message->mData.mCardInfo.mFreeBlocks;
                mUpdate = 0;
                ClearMessage();
                if (message->mTaskResult == Realmc::kTaskNoCard || message->mTaskResult == Realmc::kTaskCardRemoved)
                    GetCardInfo();
                else
                    mSuccess = message->mTaskResult == Realmc::kTaskSuccess;
                break;
            }
        } else {
            THREAD_yield(1);
        }
    }
}

// Starts a search for every save on the card.
void cCardRecordSession::ListFiles()
{
    mFile.mName = kAnyFile;
    mInterface->TrcListFiles(mCard, mFile);
    TIMER_elapsedticks();
    mFoundCount = 0;
    mUpdate = &cCardRecordSession::UpdateListFiles;
}

// Puts each save of the wanted kind in the caller's list. An empty card is no failure.
void cCardRecordSession::UpdateListFiles()
{
    if (mUpdate) {
        int elapsed = (int)TIMER_elapsedticks() * 1000 / TIMER_getfrequency();
        Realmc::GCMessage* message = mInterface->GetMessage(elapsed);
        if (message) {
            switch (message->mTaskID) {
            case Realmc::kReplyMessage:
                ShowMessage(message);
                break;
            case Realmc::kReplyFileFound:
                if (strstr(message->mData.mFoundFileName, mKeyName)) {
                    if (mFoundCount < mRecordCount) {
                        mRecords[mFoundCount]->SetTag(message->mData.mFoundFileName);
                        mRecords[mFoundCount]->SetFound(1);
                        mRecords[mFoundCount]->SetTime(message->mData.mFoundTime);
                        ++mFoundCount;
                    } else {
                        mStatus = STATUS_LIST_FULL;
                    }
                }
                break;
            case Realmc::kReplyTrcListFiles:
                mUpdate = 0;
                ClearMessage();
                if (message->mTaskResult == Realmc::kTaskNoCard || message->mTaskResult == Realmc::kTaskCardRemoved) {
                    ListFiles();
                } else {
                    mSuccess = message->mTaskResult == Realmc::kTaskNoFile ||
                               message->mTaskResult == Realmc::kTaskSuccess;
                    if (mSuccess)
                        SortRecords();
                }
                break;
            }
        } else {
            THREAD_yield(1);
        }
    }
}

// Puts the newest save first, then takes each save's name for the menu out of its file name.
void cCardRecordSession::SortRecords()
{
    char fileName[32];
    int i;
    for (i = 0; i < mFoundCount; ++i) {
        for (int j = 0; j < mFoundCount - i - 1; ++j) {
            unsigned int time = mRecords[j]->GetTime();
            unsigned int nextTime = mRecords[j + 1]->GetTime();
            if (time < nextTime) {
                strcpy(fileName, mRecords[j]->GetTag());
                mRecords[j]->SetTag(mRecords[j + 1]->GetTag());
                mRecords[j]->SetTime(nextTime);
                mRecords[j + 1]->SetTag(fileName);
                mRecords[j + 1]->SetTime(time);
            }
        }
    }

    for (i = 0; i < mFoundCount; ++i) {
        strcpy(fileName, mRecords[i]->GetTag());
        char* separator = strstr(fileName, "_");
        if (separator)
            strcpy(fileName, separator + 1);
        fileName[strlen(fileName) - strlen(kFileExtension)] = 0;

        unsigned short name[27];
        USTR_decodehex(name, (const unsigned char*)fileName);
        mRecords[i]->SetShortText(name);

        unsigned short kind[16];
        USTR_decodehex(kind, (const unsigned char*)mKeyName);
        mRecords[i]->SetKeyAndText(kind, mKey);
    }
}

// Asks for the current record's file to be deleted. The reset button waits while the card is in use.
void cCardRecordSession::Delete()
{
    FillFileInfo();
    mInterface->TrcDeleteFile(mCard, mFile);
    TIMER_elapsedticks();
    mUpdate = &cCardRecordSession::UpdateDelete;
    gPlatformPollingGate = 0;
}

// Goes on with the delete. The reset button works again while the player has to answer.
void cCardRecordSession::UpdateDelete()
{
    if (mUpdate) {
        int elapsed = (int)TIMER_elapsedticks() * 1000 / TIMER_getfrequency();
        Realmc::GCMessage* message = mInterface->GetMessage(elapsed);
        gPlatformPollingGate = mAnswerNeeded;
        if (message) {
            switch (message->mTaskID) {
            case Realmc::kReplyMessage:
                ShowMessage(message);
                break;
            case Realmc::kReplyTrcDeleteFile:
                mUpdate = 0;
                ClearMessage();
                gPlatformPollingGate = 1;
                mTransferStep = TRANSFER_NONE;
                if (message->mTaskResult == Realmc::kTaskNoCard || message->mTaskResult == Realmc::kTaskCardRemoved)
                    Delete();
                else
                    mSuccess = message->mTaskResult != Realmc::kTaskCancelled;
                break;
            }
        } else {
            THREAD_yield(1);
        }
    }
}

// Asks for the current record's file to be loaded. Nothing clears mStarting, so after the check at the start
// every load counts as the one that follows it. The files that the check has found are forgotten, because it
// runs again when the card is taken out.
void cCardRecordSession::Load()
{
    FillFileInfo();
    mInterface->TrcLoadFile(mCard, mFile);
    if (mStarting) {
        mLoadPending = 1;
        for (int i = 0; i < mFileCount; ++i)
            mFiles[i].mFound = 0;
    }
    TIMER_elapsedticks();
    mUpdate = &cCardRecordSession::UpdateLoad;
}

// Goes on with the load: the header, then the data, then the check of both. A card that was taken out
// starts the load again, or the whole check of the card when mLoadPending is set. mSavedStarting is always 0,
// so it never changes mStarting.
void cCardRecordSession::UpdateLoad()
{
    if (mUpdate) {
        Realmc::GCMessage* message =
            mInterface->GetMessage((int)TIMER_elapsedticks() * 1000 / TIMER_getfrequency());
        if (message) {
            switch (message->mTaskID) {
            case Realmc::kReplyMessage:
                ShowMessage(message);
                break;
            case Realmc::kReplyOpen:
                mOpenFile = message->mData.mOpenFile;
                break;
            case Realmc::kReplyClose:
                break;
            case Realmc::kReplyReadFile:
                mTransferStep = TRANSFER_HEADER;
                mTransferBytes = mRecord->GetSegment(SEGMENT_HEADER)->mBytes;
                mTransferLength = mRecord->GetSegment(SEGMENT_HEADER)->mLength;
                mInterface->Read(mOpenFile, mTransferBytes, mTransferLength);
                break;
            case Realmc::kReplyRead:
                if (mTransferStep == TRANSFER_DATA) {
                    mInterface->SendMessage(Realmc::kUserMessageReadDone, 0);
                } else {
                    mTransferStep = TRANSFER_DATA;
                    mTransferBytes = mRecord->GetSegment(SEGMENT_DATA)->mBytes;
                    mTransferLength = mRecord->GetSegment(SEGMENT_DATA)->mLength;
                    mInterface->Read(mOpenFile, mTransferBytes, mTransferLength);
                }
                break;
            case Realmc::kReplyVerifyFile:
                if ((mTransferStep == TRANSFER_DATA && RecheckRecord()) || mTransferStep != TRANSFER_DATA)
                    mInterface->SendMessage(Realmc::kUserMessageFileDamaged, 0);
                else
                    mInterface->SendMessage(Realmc::kUserMessageFileGood, 0);
                break;
            case Realmc::kReplyTrcLoadFile:
                mUpdate = 0;
                ClearMessage();
                mTransferStep = TRANSFER_NONE;
                if (message->mTaskResult == Realmc::kTaskNoCard || message->mTaskResult == Realmc::kTaskCardRemoved) {
                    if (!mLoadPending)
                        Load();
                    else
                        StartGame();
                } else {
                    mSuccess = message->mTaskResult == Realmc::kTaskSuccess;
                    if (mSavedStarting) {
                        mStarting = mSavedStarting;
                        mSavedStarting = 0;
                    }
                }
                break;
            }
        } else {
            THREAD_yield(1);
        }
    }
}

// Asks for the current record to be saved. The size is kept for the dialog about a full card.
void cCardRecordSession::Save()
{
    FillFileInfo();
    mRecord->GenerateChecksums();
    mInterface->TrcSaveFile(mCard, mFile);
    TIMER_elapsedticks();
    mUpdate = &cCardRecordSession::UpdateSave;
    gPlatformPollingGate = 0;
    int bytes = mRecord->GetSegment(SEGMENT_HEADER)->mLength + mRecord->GetSegment(SEGMENT_DATA)->mLength;
    AddFileSize(mRecord->GetKeyText(), bytes, true);
}

// Goes on with the save: the header, then the data. A card that was taken out starts it again.
void cCardRecordSession::UpdateSave()
{
    if (mUpdate) {
        int elapsed = (int)TIMER_elapsedticks() * 1000 / TIMER_getfrequency();
        Realmc::GCMessage* message = mInterface->GetMessage(elapsed);
        gPlatformPollingGate = mAnswerNeeded;
        if (message) {
            FreeMessageText();
            switch (message->mTaskID) {
            case Realmc::kReplyMessage:
                ShowMessage(message);
                break;
            case Realmc::kReplyOpen:
                mOpenFile = message->mData.mOpenFile;
                break;
            case Realmc::kReplyWriteFile:
                mTransferStep = TRANSFER_HEADER;
                mTransferBytes = mRecord->GetSegment(SEGMENT_HEADER)->mBytes;
                mTransferLength = mRecord->GetSegment(SEGMENT_HEADER)->mLength;
                mInterface->Write(mOpenFile, mTransferBytes, mTransferLength);
                break;
            case Realmc::kReplyWrite:
                if (mTransferStep == TRANSFER_DATA) {
                    mInterface->SendMessage(Realmc::kUserMessageWriteDone, 0);
                } else {
                    mTransferStep = TRANSFER_DATA;
                    mTransferBytes = mRecord->GetSegment(SEGMENT_DATA)->mBytes;
                    mTransferLength = mRecord->GetSegment(SEGMENT_DATA)->mLength;
                    mInterface->Write(mOpenFile, mTransferBytes, mTransferLength);
                }
                break;
            case Realmc::kReplyTrcSaveFile:
                mUpdate = 0;
                ClearMessage();
                mTransferStep = TRANSFER_NONE;
                gPlatformPollingGate = 1;
                if (message->mTaskResult == Realmc::kTaskNoCard || message->mTaskResult == Realmc::kTaskCardRemoved)
                    Save();
                else
                    mSuccess = message->mTaskResult == Realmc::kTaskSuccess;
                break;
            }
        } else {
            THREAD_yield(1);
        }
    }
}

// Shows the card library's own text and its buttons.
void cCardRecordSession::SetMessage(const Realmc::GCMessage* message)
{
    mMessageText = message->mData.mLocalizedMessage;
    SetOptions(message);
}

// Shows that the card is too full, with the room that each kind of save takes.
void cCardRecordSession::SetNoSpaceMessage(const Realmc::GCMessage* message)
{
    char text[400];
    USTR_strcpyW(text, message->mData.mLocalizedMessage);
    for (int i = 0; i < mFileCount; ++i) {
        char name[32];
        int blocks = mFiles[i].mBlocks;
        USTR_strcpyW(name, mFiles[i].mName);
        sprintf(text, "%s \\n%s requires 1 file and %i blocks.", text, name, blocks);
    }
    sprintf(text, "%s \\nExisting files may be loaded and overwritten.", text);

    mOwnedText = new ((cMemHeap*)0x100) unsigned short[strlen(text) + 1];
    USTR_decodehex(mOwnedText, (const unsigned char*)text);
    mMessageText = mOwnedText;
    SetOptions(message);
}

// Asks whether to write over a save. When the first kind of save is the options, what stands between the
// letter after a 5 and the next M is cut out of the text.
void cCardRecordSession::SetOverwriteMessage(const Realmc::GCMessage* message)
{
    unsigned short text[400];
    bool keep = false;
    USTR_strcpy(text, message->mData.mLocalizedMessage);
    int length = USTR_strlen(text);
    if (mFiles[0].mName[0] == 'O' && mFiles[0].mName[1] == 'p') {
        for (int i = 0; i < length; ++i) {
            if (text[i] == '5') {
                i += 2;
                for (int j = i; j < length; ++j) {
                    if (text[j] == 'M')
                        keep = true;
                    if (keep)
                        text[i++] = text[j];
                }
                text[i] = 0;
                break;
            }
        }
    }

    mOwnedText = new ((cMemHeap*)0x100) unsigned short[USTR_strlen(text) + 1];
    USTR_strcpy(mOwnedText, text);
    mMessageText = mOwnedText;
    SetOptions(message);
}

// Shows a dialog of the card library, or answers it for the player: the notice before a load when mLoadPending
// is set, and a card without use when mStarting is set and the question was only about its free space. The
// text about an unknown dialog goes nowhere.
void cCardRecordSession::ShowMessage(const Realmc::GCMessage* message)
{
    if (message && message->mTaskID == Realmc::kReplyMessage) {
        switch (message->mData.mLocalizationID) {
        case Realmc::kTextNoSpaceNoSizes:
            SetNoSpaceMessage(message);
            break;
        case Realmc::kTextAskOverwrite:
            SetOverwriteMessage(message);
            break;
        default:
            SetMessage(message);
            break;
        }

        switch (message->mData.mLocalizationID) {
        case Realmc::kTextNoSpace:
        case Realmc::kTextNoSpaceWithBackup:
        case Realmc::kTextNoSpaceNoSizes:
            mAnswerNeeded = 1;
            for (int i = 0; i < mFileCount; ++i)
                mFiles[i].mFound = 0;
            break;
        case Realmc::kTextLoadNotice:
            if (mLoadPending) {
                mInterface->SendMessage(Realmc::kUserMessageOption1, 0);
                mMessageText = 0;
            } else {
                mAnswerNeeded = 1;
            }
            break;
        case Realmc::kTextNoCard:
        case Realmc::kTextWrongDevice:
        case Realmc::kTextCardError:
            if (mStarting && mUpdate == &cCardRecordSession::UpdateCardInfo) {
                mInterface->SendMessage(Realmc::kUserMessageOption2, 0);
                mMessageText = 0;
            } else {
                mAnswerNeeded = 1;
            }
            break;
        case Realmc::kTextDamagedCard:
            if (mStarting && mUpdate == &cCardRecordSession::UpdateCardInfo) {
                mInterface->SendMessage(Realmc::kUserMessageOption3, 0);
                mMessageText = 0;
            } else {
                mAnswerNeeded = 1;
            }
            break;
        case Realmc::kTextSaving:
        case Realmc::kTextLoading:
        case Realmc::kTextFormatting:
        case Realmc::kTextDeleting:
            break;
        case Realmc::kTextAskOverwrite:
        case Realmc::kTextSaveNotice:
        case Realmc::kTextSaveFailed:
        case Realmc::kTextFileDamaged:
        case Realmc::kTextLoadFailed:
        case Realmc::kTextAskFormat:
        case Realmc::kTextAskDelete:
        case Realmc::kTextDeleteFailed:
        case Realmc::kTextCardRemoved:
        case Realmc::kTextUnk35:
        case Realmc::kTextUnk36:
        case Realmc::kTextUnk37:
            mAnswerNeeded = 1;
            break;
        default: {
            char text[32];
            sprintf(text, "Unhandled TRC msg: %d\n", message->mData.mLocalizationID);
            break;
        }
        }
    }
}
