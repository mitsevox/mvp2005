// recordcallbackdriver.cpp: how the menus save, load and delete a file on the memory card, step by
// step. The file name is ours (docs/filemap.md).
#include "common/memorycard/recordcallbackdriver.h"

#include "common/assetmanager/assetmanager.h"
#include "common/audio/audio.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fecardaccess.h"
#include "common/memorycard/realmcsystem.h"
#include "gc/cardsession.h"
#include "realcore/realstd/locale.h"
#include "realcore/realstd/ustr.h"
#include "unk/platformruntime.h"

#include <stdio.h>
#include <string.h>

static Realmc::BaseInterface* CreateCardInterface();
static void ReleaseCardInterface(Realmc::BaseInterface* interface);

// Set once the card was looked at before the game starts.
static int sIsCardChecked = 0;
// The card library's own texts.
static void* sCardLocale = 0;

// What is left of a function that began a text file. The game's lists of happiness call it.
extern "C" void StartTextFile(const char* name) {
}

// What is left of one that added to a text file.
extern "C" void AppendTextFile(const char* name, const char* text, int length) {
}

// Starts with nothing to do.
cRecordCallbackDriver::cRecordCallbackDriver() {
    unsigned int i;
    for (i = 0; i < NUM_SESSIONS; ++i)
        mSessions[i] = 0;
    for (i = 0; i < MAX_CARD_FILES; ++i)
        mStoredRecords[i] = 0;
    mTextCollection = new ((cMemHeap*)0x100) cTextRecordCollection;
    mInputText[0] = 0;
    mIsStart = 0;
    mUnk44 = 0;
    mIsOptions = 0;
    mIsSeasonLoad = 0;
    mNeededBlocks = 0;
    mHasInputText = 0;
    mUnk58 = 0;
    mIsListFull = 0;
    mAnswer = -1;
    mNeedsRestart = 0;
    mQuestion = CARD_QUESTION_NONE;
    mInterface = CreateCardInterface();
    CreateSessions();
}

// Gives the card library and everything else back.
cRecordCallbackDriver::~cRecordCallbackDriver() {
    ReleaseCardInterface(mInterface);
    mInterface = 0;
    Reset();
    if (mTextCollection) {
        delete mTextCollection;
        mTextCollection = 0;
    }
}

// Says where a part of the file is in memory, or goes to when it is loaded.
void cRecordCallbackDriver::SetRegion(void* bytes, int length, unsigned int region) {
    mRegions[region].mBytes = bytes;
    mRegions[region].mLength = length;
}

// Keeps what kind of save it is, as the parts of the database and as a word.
void cRecordCallbackDriver::SetRequestText(int sections, const unsigned short* text) {
    mSections = sections;
    if (text)
        USTR_strcpy(mRequestText, text);
    else
        mRequestText[0] = 0;
}

// Begins the work anew.
void cRecordCallbackDriver::Restart() {
    mNeedsRestart = 0;
    GetSession()->SetSucceeded(1);
    SetPendingCallback(CARD_STEP_START, &cRecordCallbackDriver::Start);
}

// Takes a new task over: what is to be done, and with which kind of save.
void cRecordCallbackDriver::QueueTextRequest(int mode, int sections, const unsigned short* text,
                                             const char* tag) {
    mRequestMode = mode;
    mInputState = INPUT_NONE;
    mSessionIndex = 0;
    strcpy(mRequestTag, tag);
    SetRequestText(sections, text);
    SetPendingCallback(CARD_STEP_START, &cRecordCallbackDriver::Start);
}

// Goes on with the work and gives what is to be shown.
cTextRecordSource* cRecordCallbackDriver::RebuildTextSource() {
    mTextCollection->ClearSource();
    Update();
    return mTextCollection->GetSource();
}

// Takes the player's answer: which file, one of the driver's own answers, or a button of the
// console's message. Going to the card screen restarts the console, so the audio is closed first.
bool cRecordCallbackDriver::Answer(int tag) {
    if (mInputState == INPUT_PICK) {
        mAnswer = tag;
        return true;
    } else if (mInputState == INPUT_ANSWER) {
        mInputState = INPUT_NONE;
        switch (tag) {
        case CARD_OPTION_DELETE:
            SetPendingCallback(CARD_STEP_DELETE_BAD_FILE, &cRecordCallbackDriver::AskBeforeDelete);
            break;
        case CARD_OPTION_STOP:
        case CARD_OPTION_CANCEL:
            SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
            break;
        case CARD_OPTION_CARD_SCREEN:
            FrontendAudio::Destroy();
            GetSession()->OpenCardScreen();
            break;
        case CARD_OPTION_GO_ON:
        case CARD_OPTION_FINISH:
            break;
        }
        return true;
    } else if (GetSession()->NeedsAnswer()) {
        GetSession()->Answer(tag);
    }
    return false;
}

// Stops the work, unless a file has been picked already.
int cRecordCallbackDriver::QueueEmptySourceIfDue() {
    if (mStep <= CARD_STEP_PICK_FILE)
        SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
    return 0;
}

// Gives the name of the file, so that the player is not asked for one. Null takes it away.
void cRecordCallbackDriver::SetInputText(const unsigned short* text) {
    int hasText = 0;
    if (text && USTR_strlen(text) > 0)
        hasText = 1;
    mHasInputText = hasText;
    if (hasText)
        USTR_strcpy(mInputText, text);
}

// Takes the name that the player typed, or null when there is none.
bool cRecordCallbackDriver::SubmitInputText(const unsigned short* text) {
    if (mInputState == INPUT_NAME) {
        if (text) {
            USTR_strcpy(mInputText, text);
            mInputState = INPUT_NONE;
            return true;
        }
        mInputText[0] = INPUT_CANCELLED;
    }
    return false;
}

// Makes the session for each card slot.
void cRecordCallbackDriver::CreateSessions() {
    Reset();
    for (unsigned int i = 0; i < NUM_SESSIONS; ++i) {
        mSessions[i] = CreateCardRecordSession(i);
        mSessions[i]->SetInterface(mInterface);
    }
}

// Forgets the task, the files and the sessions.
void cRecordCallbackDriver::Reset() {
    DeleteSessions();
    ClearStoredRecords();
    ClearRegions();
    mStep = CARD_STEP_NONE;
    mReadyCallback = 0;
    mPendingStep = CARD_STEP_NONE;
    mPendingCallback = 0;
    mSessionIndex = NUM_SESSIONS;
    mPicked = NEW_FILE;
}

// Runs the step once the session has nothing to do and the player nothing to answer. An error of
// the session becomes a question, and what it was doing is ended. A message of the console's is
// shown.
void cRecordCallbackDriver::Update() {
    int status = GetSession()->Update();
    if (mReadyCallback && status == cCardRecordSessionBase::STATUS_IDLE &&
        mInputState != INPUT_ANSWER) {
        (this->*mReadyCallback)();
    } else if (AskAboutStatus(status)) {
        if (mStep <= CARD_STEP_UNK5 ||
            (mStep <= CARD_STEP_UNK8 && status == cCardRecordSessionBase::STATUS_UNK7)) {
            mTextCollection->ClearSource();
            mInputState = INPUT_NONE;
        }
        StartRequest(0, cCardRecordSessionBase::REQUEST_NONE);
        while (GetSession()->Update() == cCardRecordSessionBase::STATUS_PENDING)
            ;
    }

    const unsigned short* message = GetSession()->GetMessageText();
    if (message) {
        if (GetSession()->NeedsAnswer()) {
            const unsigned short* option1 = GetSession()->GetOptionText(0);
            const unsigned short* option2 = GetSession()->GetOptionText(1);
            const unsigned short* option3 = GetSession()->GetOptionText(2);
            const unsigned short* option4 = GetSession()->GetOptionText(3);
            mTextCollection->CreateMessage(message, option1, option2, option3, option4);
        } else {
            mTextCollection->CreateMessage(message);
        }
        GetSession()->ClearMessage();
    }
}

// Asks the session for something.
void cRecordCallbackDriver::StartRequest(cEncodedRecord* record, int request) {
    mRequest = request;
    UpdateWords();
    GetSession()->Start(record, mRequest);
}

// Gives the texts their words: the card slot, what is done, and the kind, the name and the size of
// the file.
void cRecordCallbackDriver::UpdateWords() {
    cTextRecordWorkspace* words = mTextCollection->GetWorkspace();
    words->SetKind(mRequestText);
    words->SetSlotName(mSessionIndex, GetSession()->GetSlotName());
    if (mStep == CARD_STEP_CHECK_CARD && mInputState == INPUT_PICK)
        return;

    switch (mRequestMode) {
    case cCardRecordSessionBase::REQUEST_SAVE:
        words->SetAction(cCardRecordSessionBase::REQUEST_SAVE);
        break;
    case cCardRecordSessionBase::REQUEST_LOAD:
        words->SetAction(cCardRecordSessionBase::REQUEST_LOAD);
        break;
    case cCardRecordSessionBase::REQUEST_DELETE:
        words->SetAction(cCardRecordSessionBase::REQUEST_DELETE);
        break;
    default:
        words->SetAction(cCardRecordSessionBase::REQUEST_GET_CARD_INFO);
        break;
    }

    if (mPicked < MAX_CARD_FILES && mStoredRecords[mPicked]) {
        mStoredRecords[mPicked]->SetBlocks(GetSession()->CalculateBlocks(*mStoredRecords[mPicked]));
        words->SetBlocks(GetSession()->GetFreeBlocks(), mStoredRecords[mPicked]->GetBlocks(),
                         false);
        words->SetKind(mStoredRecords[mPicked]->GetKeyText());
        words->SetName(mStoredRecords[mPicked]->GetShortText());
    } else {
        cEncodedRecord record;
        for (int i = cEncodedRecord::SEGMENT_DATA; i < cEncodedRecord::NUM_SEGMENTS; ++i)
            record.SetSegment(i, &mRegions[i]);
        words->SetBlocks(GetSession()->GetFreeBlocks(), GetSession()->CalculateBlocks(record),
                         false);
        words->SetKind(mRequestText);
    }
    if (mNeededBlocks > 0)
        words->SetBlocks(GetSession()->GetFreeBlocks(),
                         GetSession()->GetRequestedBlocks(mNeededBlocks), false);
}

// Asks the player a question. Only six of them are ever shown: too many files of a kind, a full
// list, no files, a load, and that the task is done. The last and no files are left out after an
// error. A load is not asked about for a season, or for a profile that the game has room for and
// does not have yet.
void cRecordCallbackDriver::Ask(int question, int request) {
    int succeeded = GetSession()->Succeeded();
    if (request != KEEP_REQUEST)
        mRequest = request;
    UpdateWords();
    if (request != KEEP_REQUEST)
        mTextCollection->GetWorkspace()->SetAction(request);

    if (question == CARD_QUESTION_LOAD) {
        if (mSections == SECTION_PROFILE_HEADERS) {
            cDatabaseTableManager* database = lbl_8061930C;
            bool isLost = false;
            unsigned int count = database->GetStoredRowCount();
            if (count >= MAX_CARD_FILES) {
                isLost = true;
            } else {
                for (unsigned int i = 0; i < count; ++i) {
                    if (USTR_strcmp((const unsigned short*)database->GetRow(i),
                                    mStoredRecords[mPicked]->GetShortText()) == 0) {
                        isLost = true;
                        break;
                    }
                }
            }
            if (!isLost)
                return;
        } else if (mSections == DYNASTY_SECTIONS || mSections == OWNER_SECTIONS) {
            return;
        }
    }

    if ((!succeeded &&
         (question == CARD_QUESTION_NO_FILES || question == CARD_QUESTION_FINISHED)) ||
        !(question == CARD_QUESTION_TOO_MANY_SAVES ||
          question == CARD_QUESTION_TOO_MANY_PROFILES || question == CARD_QUESTION_LIST_FULL ||
          question == CARD_QUESTION_LOAD || question == CARD_QUESTION_NO_FILES ||
          question == CARD_QUESTION_FINISHED)) {
        mQuestion = CARD_QUESTION_NONE;
    } else {
        bool reversed;
        switch (question) {
        case CARD_QUESTION_SAVE:
        case CARD_QUESTION_LOAD:
        case CARD_QUESTION_DELETE:
            reversed = true;
            break;
        default:
            reversed = false;
            break;
        }
        if (mTextCollection->CreateQuestion(question, reversed)) {
            mQuestion = question;
            mInputState = INPUT_ANSWER;
        }
    }
}

// Goes to the next card slot, and asks the session how much room the card has.
void cRecordCallbackDriver::NextSession() {
    ++mSessionIndex;
    if (mSessionIndex >= NUM_SESSIONS)
        mSessionIndex = 0;
    StartRequest(0, cCardRecordSessionBase::REQUEST_GET_CARD_INFO);
}

// Looks for a card, from a slot on. Before the game starts it is the first slot with a card; later
// it is the one that the player picked.
int cRecordCallbackDriver::FindCard(int slot) {
    int found = NUM_SESSIONS;
    for (found = slot; found < NUM_SESSIONS; ++found) {
        if (mSessions[found]->SupportsCardSlot(found))
            break;
    }
    if (mIsStart) {
        for (int i = slot; i < NUM_SESSIONS && found == NUM_SESSIONS; ++i) {
            if (mSessions[i]->CardExists(1))
                found = i;
        }
    } else if (mAnswer != -1) {
        found = mAnswer;
    }
    if (found >= 0 && found < NUM_SESSIONS) {
        mSessionIndex = found;
        UpdateWords();
        int exists = GetSession()->CardExists(1);
        if (exists && !GetSession()->Succeeded())
            exists = 0;
        if (!exists)
            mAnswer = -1;
        return exists;
    }
    return 0;
}

// Takes the file that the player picked, or the one with the given name. Whether there is one.
bool cRecordCallbackDriver::TakePick() {
    int pick = -1;
    if (mUnk44) {
        for (unsigned int i = 0; i < MAX_CARD_FILES; ++i) {
            if (mHasInputText) {
                int length = USTR_strlen(mInputText);
                if (USTR_strncmp(mInputText, mStoredRecords[i]->GetShortText(), length) == 0) {
                    pick = i;
                    break;
                }
            } else if (mStoredRecords[i]->MatchesKey(mSections)) {
                pick = i;
                break;
            }
        }
    } else if (mHasInputText) {
        FindFile(mInputText, &pick);
        if (pick == -1) {
            if (mAnswer != -1)
                pick = mAnswer;
            else
                mInputState = INPUT_PICK;
        }
    } else {
        if (mAnswer != -1)
            pick = mAnswer;
        else
            mInputState = INPUT_PICK;
    }
    if (pick >= 0 && pick <= NEW_FILE) {
        mPicked = pick;
        return true;
    }
    return false;
}

// Gives the picked file's name, or proposes one that no file has: four letters of a word and a
// number. Whether it is the picked file's.
bool cRecordCallbackDriver::GetFileName(unsigned short* name, int length) {
    if (mPicked < MAX_CARD_FILES &&
        USTR_strcmp(mStoredRecords[mPicked]->GetShortText(), lbl_8061977C->GetText(1616)) != 0) {
        USTR_strncpy(name, mStoredRecords[mPicked]->GetShortText(), length);
        return true;
    }

    unsigned short format[MAX_INPUT];
    unsigned short word[MAX_INPUT];
    const unsigned short* text =
        mTextCollection->GetWorkspace()->FormatRecordLabel(cTextRecordWorkspace::LABEL_NEW_NAME);
    if (USTR_strlen(text) > NEW_NAME_LETTERS) {
        USTR_strcpy(word, text);
        word[NEW_NAME_LETTERS] = 0;
    }
    USTR_frombytes(format, (const unsigned char*)"%s%.2d");
    unsigned int number = 1;
    bool isTaken;
    do {
        USTR_sprintf(name, format, word, number);
        ++number;
        isTaken = FindFile(name, 0);
    } while (number <= MAX_NEW_NAMES && isTaken);
    return false;
}

// Looks for the file that a save with this name would have. The picked one does not count.
bool cRecordCallbackDriver::FindFile(const unsigned short* name, int* slot) {
    cEncodedRecord record;
    record.SetKeyAndText(mRequestText, mSections);
    record.SetShortText(name);
    record.SetTag(mRequestTag);
    GetSession()->SetFileName(record);
    for (unsigned int i = 0; i < MAX_CARD_FILES; ++i) {
        if (mStoredRecords[i]->HasSameTag(record) && i != mPicked) {
            if (slot)
                *slot = i;
            return true;
        }
    }
    return false;
}

// Asks the question that goes with a status of the session. Whether there is one.
bool cRecordCallbackDriver::AskAboutStatus(int status) {
    int question;
    switch (status) {
    case cCardRecordSessionBase::STATUS_UNK5:
        question = CARD_QUESTION_STATUS_5;
        break;
    case cCardRecordSessionBase::STATUS_UNK6:
        question = CARD_QUESTION_STATUS_6;
        break;
    case cCardRecordSessionBase::STATUS_UNK7:
        question = CARD_QUESTION_STATUS_7;
        break;
    case cCardRecordSessionBase::STATUS_LIST_FULL:
        question = CARD_QUESTION_LIST_FULL;
        break;
    case cCardRecordSessionBase::STATUS_NO_FILES:
        question = CARD_QUESTION_NO_FILES;
        break;
    default:
        question = CARD_QUESTION_NONE;
        break;
    }
    if (question != CARD_QUESTION_NONE) {
        Ask(question, KEEP_REQUEST);
        return true;
    }
    return false;
}

// The session of the card slot in use, the first one's when there is none.
cCardRecordSession* cRecordCallbackDriver::GetSession() const {
    if (mSessionIndex < 0 || mSessionIndex >= NUM_SESSIONS)
        return mSessions[0];
    return mSessions[mSessionIndex];
}

// The first step: forgets the files of the last task.
void cRecordCallbackDriver::Start() {
    ClearStoredRecords();
    mSessionIndex = NUM_SESSIONS;
    SetPendingCallback(CARD_STEP_GET_CARD_INFO, &cRecordCallbackDriver::GetCardInfo);
}

// Asks how much room the card has.
void cRecordCallbackDriver::GetCardInfo() {
    NextSession();
    if (mRequestMode == cCardRecordSessionBase::REQUEST_SET_FILE_NAME)
        SetPendingCallback(CARD_STEP_CHECK_CARD, &cRecordCallbackDriver::CheckRoom);
    else
        SetPendingCallback(CARD_STEP_CHECK_CARD, &cRecordCallbackDriver::CheckCard);
}

// Goes on when there is a card.
void cRecordCallbackDriver::CheckCard() {
    mInputState = INPUT_PICK;
    if (FindCard(0))
        SetPendingCallback(CARD_STEP_LIST_FILES, &cRecordCallbackDriver::ListFiles);
    else if (mIsStart)
        SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
    else if (GetSession()->Succeeded())
        SetPendingCallback(CARD_STEP_LIST_FILES, &cRecordCallbackDriver::ListFiles);
    else
        SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
}

// Would tell the player when the card has too little room for the file, but Ask does not show that
// question.
void cRecordCallbackDriver::CheckRoom() {
    cEncodedRecord record;
    for (int i = cEncodedRecord::SEGMENT_DATA; i < cEncodedRecord::NUM_SEGMENTS; ++i)
        record.SetSegment(i, &mRegions[i]);
    int needed = mNeededBlocks > 0 ? mSessions[0]->GetRequestedBlocks(mNeededBlocks)
                                   : mSessions[0]->CalculateBlocks(record);
    int freeBlocks = mSessions[0]->GetFreeBlocks();
    UpdateWords();
    if (freeBlocks < needed)
        Ask(CARD_QUESTION_NO_ROOM, KEEP_REQUEST);
    SetPendingCallback(CARD_STEP_DONE, &cRecordCallbackDriver::CreateEmptySourceMode5);
}

// Asks for the list of files.
void cRecordCallbackDriver::ListFiles() {
    CreateStoredRecords();
    mPicked = NEW_FILE;
    if (!mUnk58)
        GetSession()->ListRecords(mStoredRecords, MAX_CARD_FILES, mRequestText, mSections);
    mTextCollection->CreateStepMessage(mStep);
    SetPendingCallback(CARD_STEP_PICK_FILE, &cRecordCallbackDriver::ShowFiles);
}

// Shows the files, for a save with a line for a new one. When the name is given there is no list,
// except for a save of a name that is not on the card: that one has only the line for a new file.
void cRecordCallbackDriver::ShowFiles() {
    bool hasRoom = false;
    bool isAny = false;
    unsigned int count = 0;
    unsigned int i;
    for (i = 0; i < MAX_CARD_FILES; ++i) {
        cEncodedRecord* record = mStoredRecords[i];
        if (record->IsFound()) {
            if (record->GetShortText()[0] == 0)
                record->SetShortText(lbl_8061977C->GetText(1616));
            isAny = true;
            ++count;
        } else {
            hasRoom = true;
        }
    }
    if (mRequestMode == cCardRecordSessionBase::REQUEST_SAVE && count >= MAX_CARD_FILES)
        mIsListFull = 1;
    if (mIsOptions) {
        unsigned short name[MAX_INPUT];
        GetOptionsName(name);
        if (FindFile(name, 0)) {
            hasRoom = false;
            isAny = true;
        }
    }
    if (mHasInputText) {
        isAny = FindFile(mInputText, 0);
        hasRoom = !isAny;
        if (hasRoom) {
            for (i = 0; i < MAX_CARD_FILES; ++i)
                mStoredRecords[i]->SetFound(0);
        }
    }
    if (!GetSession()->Succeeded()) {
        SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
        return;
    }

    if (mRequestMode == cCardRecordSessionBase::REQUEST_SAVE && hasRoom) {
        mTextCollection->CreateFileList(mStoredRecords, MAX_CARD_FILES, mSections, mRequestText,
                                        mStep, GetSession()->CalculateBlocks(*mStoredRecords[0]),
                                        mIsOptions || mHasInputText);
    } else if (!isAny && !mUnk44 && !mHasInputText) {
        Ask(CARD_QUESTION_NO_FILES, KEEP_REQUEST);
    } else if (!mUnk44 && !mHasInputText) {
        mTextCollection->CreateFileList(mStoredRecords, MAX_CARD_FILES, mSections, mRequestText,
                                        mStep, 0, mIsOptions || mHasInputText);
    }
    SetPendingCallback(CARD_STEP_PICK_FILE, &cRecordCallbackDriver::UsePick);
}

// Waits for the pick, then goes on to the save, the load or the delete.
void cRecordCallbackDriver::UsePick() {
    if (TakePick()) {
        switch (mRequestMode) {
        case cCardRecordSessionBase::REQUEST_SAVE:
            if (mPicked == NEW_FILE)
                SetPendingCallback(CARD_STEP_NEW_FILE, &cRecordCallbackDriver::NewFile);
            else if (mIsSeasonLoad)
                SetPendingCallback(CARD_STEP_NAME_FILE, &cRecordCallbackDriver::NameFile);
            else
                SetPendingCallback(CARD_STEP_NAME_FILE, &cRecordCallbackDriver::AskBeforeSave);
            break;
        case cCardRecordSessionBase::REQUEST_LOAD:
            if (!mUnk44 && !mIsSeasonLoad)
                SetPendingCallback(CARD_STEP_NAME_FILE, &cRecordCallbackDriver::AskBeforeLoad);
            else
                SetPendingCallback(CARD_STEP_TRANSFER, &cRecordCallbackDriver::Transfer);
            break;
        case cCardRecordSessionBase::REQUEST_DELETE:
            Ask(CARD_QUESTION_DELETE, cCardRecordSessionBase::REQUEST_SAVE);
            SetPendingCallback(CARD_STEP_NAME_FILE, &cRecordCallbackDriver::QueueTransfer);
            break;
        }
    } else if (mUnk44) {
        if (FindCard(mSessionIndex + 1)) {
            SetPendingCallback(CARD_STEP_LIST_FILES, &cRecordCallbackDriver::ListFiles);
        } else if (mIsSeasonLoad && mRequestMode == cCardRecordSessionBase::REQUEST_SAVE) {
            FindCard(0);
            SetPendingCallback(CARD_STEP_NAME_FILE, &cRecordCallbackDriver::NewFile);
        } else {
            SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
        }
    }
}

// Goes on with the picked file. The question whether to write over it is not one that Ask shows.
void cRecordCallbackDriver::AskBeforeSave() {
    Ask(CARD_QUESTION_SAVE, cCardRecordSessionBase::REQUEST_SAVE);
    SetPendingCallback(CARD_STEP_NAME_FILE, &cRecordCallbackDriver::NameFile);
}

// Asks whether what is in the game may be replaced.
void cRecordCallbackDriver::AskBeforeLoad() {
    Ask(CARD_QUESTION_LOAD, cCardRecordSessionBase::REQUEST_LOAD);
    SetPendingCallback(CARD_STEP_TRANSFER, &cRecordCallbackDriver::Transfer);
}

// Goes on with a delete.
void cRecordCallbackDriver::QueueTransfer() {
    SetPendingCallback(CARD_STEP_TRANSFER, &cRecordCallbackDriver::Transfer);
}

// Goes on with a new file. The record that is made here is not used.
void cRecordCallbackDriver::NewFile() {
    cEncodedRecord record;
    for (int i = cEncodedRecord::SEGMENT_DATA; i < cEncodedRecord::NUM_SEGMENTS; ++i)
        record.SetSegment(i, &mRegions[i]);
    SetPendingCallback(CARD_STEP_NAME_FILE, &cRecordCallbackDriver::NameFile);
}

// The options' file has a name of its own.
void cRecordCallbackDriver::GetOptionsName(unsigned short* name) {
    if (mIsOptions) {
        if (mSections == cFECardAccess::SECTIONS_SETTINGS)
            USTR_strcpy(name, lbl_8061977C->GetText(1564));
        else
            USTR_strcpy(name, mRequestText);
    }
}

// Takes the name for the file and finds its record, a free one when the name is new. Without a name
// the player is asked for one. The step runs again until there is one.
void cRecordCallbackDriver::NameFile() {
    if (mIsOptions)
        GetOptionsName(mInputText);
    if (mInputText[0] == INPUT_CANCELLED) {
        SetPendingCallback(CARD_STEP_START, &cRecordCallbackDriver::Start);
    } else if (mInputText[0]) {
        int slot = -1;
        if (FindFile(mInputText, &slot))
            mPicked = slot;
        if (mPicked == NEW_FILE) {
            for (mPicked = 0; mPicked < MAX_CARD_FILES; ++mPicked) {
                if (!mStoredRecords[mPicked]->IsFound())
                    break;
            }
            mStoredRecords[mPicked]->SetTag(mRequestTag);
            SetPendingCallback(CARD_STEP_CHECK_ROOM, &cRecordCallbackDriver::SetFileName);
        } else {
            SetPendingCallback(CARD_STEP_TRANSFER, &cRecordCallbackDriver::Transfer);
        }
        mStoredRecords[mPicked]->SetShortText(mInputText);
        mStoredRecords[mPicked]->SetKeyAndText(mRequestText, mSections);
    } else if (mInputState == INPUT_NONE) {
        unsigned short name[MAX_INPUT];
        if (GetFileName(name, MAX_INPUT)) {
            USTR_strcpy(mInputText, name);
        } else {
            mTextCollection->CreateNameRequest(name);
            mInputState = INPUT_NAME;
        }
    }
}

// Gives a new file its name on the card, unless there are as many files as the game allows.
void cRecordCallbackDriver::SetFileName() {
    if (mIsListFull) {
        int question = CARD_QUESTION_TOO_MANY_SAVES;
        if (mSections == SECTION_PROFILE_HEADERS)
            question = CARD_QUESTION_TOO_MANY_PROFILES;
        Ask(question, KEEP_REQUEST);
        SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
    } else {
        StartRequest(mStoredRecords[mPicked], cCardRecordSessionBase::REQUEST_SET_FILE_NAME);
        SetPendingCallback(CARD_STEP_TRANSFER, &cRecordCallbackDriver::Transfer);
    }
}

// Follows a load.
void cRecordCallbackDriver::FinishLoad() {
    SetPendingCallback(CARD_STEP_FINISH, &cRecordCallbackDriver::Finish);
}

// Follows a save.
void cRecordCallbackDriver::FinishSave() {
    SetPendingCallback(CARD_STEP_TRANSFERRED, &cRecordCallbackDriver::FinishLoad);
}

// Has the session save, load or delete the file.
void cRecordCallbackDriver::Transfer() {
    switch (mRequestMode) {
    case cCardRecordSessionBase::REQUEST_SAVE:
        mStoredRecords[mPicked]->SetKeyAndText(mRequestText, mSections);
        StartRequest(mStoredRecords[mPicked], cCardRecordSessionBase::REQUEST_SAVE);
        SetPendingCallback(CARD_STEP_TRANSFERRED, &cRecordCallbackDriver::FinishSave);
        break;
    case cCardRecordSessionBase::REQUEST_LOAD:
        StartRequest(mStoredRecords[mPicked], cCardRecordSessionBase::REQUEST_LOAD);
        SetPendingCallback(CARD_STEP_TRANSFERRED, &cRecordCallbackDriver::FinishLoad);
        break;
    case cCardRecordSessionBase::REQUEST_DELETE:
        StartRequest(mStoredRecords[mPicked], cCardRecordSessionBase::REQUEST_DELETE);
        SetPendingCallback(CARD_STEP_FINISH, &cRecordCallbackDriver::Finish);
        break;
    default:
        SetPendingCallback(CARD_STEP_FINISH, &cRecordCallbackDriver::Finish);
        break;
    }
    mTextCollection->CreateStepMessage(mStep);
}

// Goes on to delete the file that the last question was about. Ask does not show the question that
// belongs here.
void cRecordCallbackDriver::AskBeforeDelete() {
    Ask(CARD_QUESTION_DELETE, KEEP_REQUEST);
    SetPendingCallback(CARD_STEP_DELETE, &cRecordCallbackDriver::DeleteFile);
}

// Has the session delete that file.
void cRecordCallbackDriver::DeleteFile() {
    StartRequest(mStoredRecords[mPicked], cCardRecordSessionBase::REQUEST_DELETE);
    SetPendingCallback(CARD_STEP_FINISH, &cRecordCallbackDriver::AskWhenDeleted);
    mTextCollection->GetWorkspace()->SetAction(cCardRecordSessionBase::REQUEST_DELETE);
    mTextCollection->GetWorkspace()->SetKind(mStoredRecords[mPicked]->GetKeyText());
}

// Tells the player that the file is gone and begins the task anew.
void cRecordCallbackDriver::AskWhenDeleted() {
    Ask(CARD_QUESTION_FINISHED, cCardRecordSessionBase::REQUEST_DELETE);
    SetPendingCallback(CARD_STEP_START, &cRecordCallbackDriver::Start);
}

// Tells the player that the task is done, or stops when it failed.
void cRecordCallbackDriver::Finish() {
    if (GetSession()->Succeeded()) {
        SetPendingCallback(CARD_STEP_DONE, &cRecordCallbackDriver::CreateEmptySourceMode5);
        if (!mUnk44)
            Ask(CARD_QUESTION_FINISHED, KEEP_REQUEST);
    } else {
        SetPendingCallback(CARD_STEP_STOP, &cRecordCallbackDriver::CreateEmptySourceMode6);
    }
}

// Tells the screen that the task is done.
void cRecordCallbackDriver::CreateEmptySourceMode5() {
    mTextCollection->CreateEmptySource(cTextRecordSource::MODE_DONE);
}

// Tells the screen that the task was stopped.
void cRecordCallbackDriver::CreateEmptySourceMode6() {
    mTextCollection->CreateEmptySource(cTextRecordSource::MODE_STOPPED);
}

// Enters the next step. What was typed for the last one is forgotten, unless the name was given.
void cRecordCallbackDriver::ActivatePendingCallback() {
    mInputState = INPUT_NONE;
    mAnswer = -1;
    if (!mHasInputText)
        mInputText[0] = 0;
    mStep = mPendingStep;
    mReadyCallback = mPendingCallback;
    mPendingStep = CARD_STEP_NONE;
    mPendingCallback = 0;
}

// Chooses the next step. It is entered at the next update, once the session has nothing to do.
void cRecordCallbackDriver::SetPendingCallback(int step, Callback callback) {
    mPendingStep = step;
    mPendingCallback = callback;
    mReadyCallback = &cRecordCallbackDriver::ActivatePendingCallback;
}

// Makes the records for the files on the card. All of them share the regions.
void cRecordCallbackDriver::CreateStoredRecords() {
    ClearStoredRecords();
    mIsListFull = 0;
    for (unsigned int i = 0; i < MAX_CARD_FILES; ++i) {
        mStoredRecords[i] = new ((cMemHeap*)0x100) cEncodedRecord;
        mStoredRecords[i]->SetTag(mRequestTag);
        for (int j = cEncodedRecord::SEGMENT_DATA; j < cEncodedRecord::NUM_SEGMENTS; ++j)
            mStoredRecords[i]->SetSegment(j, &mRegions[j]);
    }
}

// Frees the sessions.
void cRecordCallbackDriver::DeleteSessions() {
    for (int i = 0; i < NUM_SESSIONS; ++i) {
        if (mSessions[i]) {
            DeleteCardRecordSession(mSessions[i]);
            mSessions[i] = 0;
        }
    }
}

// Frees the records of the files.
void cRecordCallbackDriver::ClearStoredRecords() {
    for (unsigned int slot = 0; slot < sizeof(mStoredRecords) / sizeof(mStoredRecords[0]); ++slot) {
        if (mStoredRecords[slot]) {
            delete mStoredRecords[slot];
            mStoredRecords[slot] = 0;
        }
    }
}

// Forgets where the parts of the file are.
void cRecordCallbackDriver::ClearRegions() {
    for (int i = 0; i < cEncodedRecord::NUM_SEGMENTS; ++i) {
        mRegions[i].mBytes = 0;
        mRegions[i].mLength = 0;
    }
}

// Adds one kind of save to the room that the game needs.
void cRecordCallbackDriver::AddFileSize(const unsigned short* name, int bytes, bool first) {
    GetSession()->AddFileSize(name, bytes, first);
}

// Adds up what the game saves, a file of each kind and one of each kind of season, and has the
// session look at the card. That is done once.
void cRecordCallbackDriver::StartGame() {
    cDatabaseTableManager* database = lbl_8061930C;
    DatabaseLocaleResources* texts = lbl_8061977C;
    cEncodedRecord record;
    for (int i = cEncodedRecord::SEGMENT_DATA; i < cEncodedRecord::NUM_SEGMENTS; ++i)
        record.SetSegment(i, &mRegions[i]);
    GetSession()->SetRecord(&record);

    int size = database->GetTransferSize(SECTION_LARGER_SEASON) + sizeof(cEncodedRecord::Metadata);
    int larger = (int)database->GetTransferSize(DYNASTY_SECTIONS) >
                         (int)database->GetTransferSize(OWNER_SECTIONS)
                     ? 1552
                     : 1566;
    AddFileSize(texts->GetText(larger), size, true);
    size = database->GetTransferSize(SECTION_SMALLER_SEASON) + sizeof(cEncodedRecord::Metadata);
    int smaller = (int)database->GetTransferSize(DYNASTY_SECTIONS) <
                          (int)database->GetTransferSize(OWNER_SECTIONS)
                      ? 1552
                      : 1566;
    AddFileSize(texts->GetText(smaller), size, false);
    size = database->GetTransferSize(SECTION_ROSTERS) + sizeof(cEncodedRecord::Metadata);
    AddFileSize(texts->GetText(1551), size, false);
    size = database->GetTransferSize(cFECardAccess::SECTIONS_SETTINGS) +
        sizeof(cEncodedRecord::Metadata);
    AddFileSize(texts->GetText(1550), size, false);
    size = database->GetTransferSize(SECTION_PROFILE_HEADERS) + sizeof(cEncodedRecord::Metadata);
    AddFileSize(texts->GetText(1549), size, false);

    mNeededBlocks = 0;
    mIsStart = 1;
    if (!sIsCardChecked) {
        GetSession()->Start(0, cCardRecordSessionBase::REQUEST_START_GAME);
        sIsCardChecked = 1;
        SetPendingCallback(CARD_STEP_DONE, &cRecordCallbackDriver::CreateEmptySourceMode5);
    }
}

// Looks whether the card has room for everything that the game saves.
void cRecordCallbackDriver::CheckAtStart() {
    SetPendingCallback(CARD_STEP_START_GAME, &cRecordCallbackDriver::StartGame);
}

// Whether the console may be reset and its disc drive be opened.
extern "C" int GetPlatformPollingGate() {
    return gPlatformPollingGate;
}

// Loads a file of the card library's texts.
static void* LoadTrcFile(const char* name) {
    void* locale = LoadResource(name, 0x100, 14, 0);
    if (!locale) {
        char text[128];
        sprintf(text, "Error in LoadTrcFile: file %s not found!\n", name);
    }
    LOCALE_create(locale, 1);
    LOCALE_setstate(locale, LOCALE_LANGUAGEID, 0);
    return locale;
}

// Gives the card library one of its texts.
char* GetRecordLocaleString(int stringId) {
    const unsigned short* text = LOCALE_getstr(sCardLocale, stringId);
    return const_cast<char*>(reinterpret_cast<const char*>(text));
}

// Starts the card library with the game's memory, lock, thread and texts.
static Realmc::BaseInterface* CreateCardInterface() {
    Realmc::SystemInterface system;
    MEM_clear(&system, sizeof(system));
    system.mAllocator = cRealmcAllocator::Instance();
    system.mMutex = cRealmcMutex::Instance();
    system.mThread = cRealmcThread::Instance();
    system.mGetLocaleString = GetRecordLocaleString;
    sCardLocale = LoadTrcFile("MC_ENG.loc");
    return Realmc::Interface::CreateInstance(system);
}

// Gives the texts and the card library back.
static void ReleaseCardInterface(Realmc::BaseInterface* interface) {
    if (sCardLocale) {
        MEM_free(sCardLocale);
        sCardLocale = 0;
    }
    if (interface)
        interface->Release();
}
