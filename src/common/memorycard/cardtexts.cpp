// cardtexts.cpp: the questions, lists and messages that the menus show while the game uses the
// memory card. The file name is ours (docs/filemap.md).
#include "common/memorycard/cardtexts.h"

#include "common/database/databaselocale.h"
#include "common/memorycard/cardrecordsession.h"
#include "common/memorycard/encodedrecord.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"
#include "realmemcard/interfaceimp.h"

#include <stdio.h>

// The list of lines and answers.
static cTextRecordNode* sFirstRecord = 0;

// Which answers each question has.
static const int kQuestionOptions[CARD_QUESTION_NONE][NUM_CARD_OPTIONS] = {
    {1, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 1},
    {0, 1, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {1, 0, 0, 1, 0, 0},
    {1, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {1, 0, 0, 1, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {1, 0, 0, 1, 0, 0},
    {1, 0, 0, 1, 0, 0},
    {0, 1, 1, 0, 0, 0},
    {1, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0},
};

// Starts with words that fit any text.
cTextRecordWorkspace::cTextRecordWorkspace() {
    char maxFiles[8];
    sprintf(maxFiles, "%i", MAX_CARD_FILES);
    USTR_decodehex(mWords[WORD_MAX_FILES], (const unsigned char*)maxFiles);
    SetBlocks(6, 1, false);
    SetBlocks(0, 0, false);
    SetKind(GetWordText(PIECE_EMPTY));
    SetName(GetWordText(PIECE_EMPTY));
}

// Its texts are its own.
cTextRecordWorkspace::~cTextRecordWorkspace() {
}

// Writes a line for the list of files.
const unsigned short* cTextRecordWorkspace::FormatRecordLabel(int label) {
    ExpandTemplate(GetLabelText(label));
    return mExpandedText;
}

// Writes an answer to a question.
const unsigned short* cTextRecordWorkspace::FormatOptionLabel(int option) {
    ExpandTemplate(GetOptionText(option));
    return mExpandedText;
}

// Writes a question.
const unsigned short* cTextRecordWorkspace::FormatListLabel(int question) {
    ExpandTemplate(GetQuestionText(question));
    return mExpandedText;
}

// Writes what the player reads during a step.
const unsigned short* cTextRecordWorkspace::FormatPrompt(int step) {
    ExpandTemplate(GetStepText(step));
    return mExpandedText;
}

// Chooses the words for what is done with the file. The game's name gets spaces that do not break a
// line.
void cTextRecordWorkspace::SetAction(int request) {
    USTR_strcpy(mWords[WORD_ACTION], GetActionText(request, true));
    USTR_strcpy(mWords[WORD_CARD], GetWordText(PIECE_CARD));
    USTR_strcpy(mWords[WORD_SLOT], GetWordText(PIECE_UNK1));
    USTR_strcpy(mWords[WORD_TITLE], GetActionText(request, false));
    USTR_strcpy(mWords[WORD_GAME_TITLE], GetWordText(PIECE_GAME_TITLE));
    int length = USTR_strlen(mWords[WORD_GAME_TITLE]);
    for (int i = 0; i < length; ++i) {
        if (mWords[WORD_GAME_TITLE][i] == ' ')
            mWords[WORD_GAME_TITLE][i] = NON_BREAKING_SPACE;
    }
}

// Writes the name of the card slot: the console's own, or the game's word for it.
void cTextRecordWorkspace::SetSlotName(int slot, const unsigned short* name) {
    if (name) {
        USTR_strcpy(mWords[WORD_SLOT], name);
        int length = USTR_strlen(mWords[WORD_SLOT]);
        for (int i = 0; i < length; ++i) {
            if (mWords[WORD_SLOT][i] == NON_BREAKING_SPACE)
                mWords[WORD_SLOT][i] = ' ';
        }
    } else {
        USTR_strcpy(mWords[WORD_SLOT], GetWordText(PIECE_FIRST_SLOT + slot));
    }
    ExpandTemplate(GetWordText(PIECE_CARD_IN_SLOT));
    USTR_strcpy(mWords[WORD_CARD_IN_SLOT], mExpandedText);
}

// Sets the word for the kind of save.
void cTextRecordWorkspace::SetKind(const unsigned short* text) {
    if (text)
        USTR_strcpy(mWords[WORD_KIND], text);
    else
        mWords[WORD_KIND][0] = 0;
}

// Sets the word for the save's name.
void cTextRecordWorkspace::SetName(const unsigned short* text) {
    if (text)
        USTR_strcpy(mWords[WORD_NAME], text);
    else
        mWords[WORD_NAME][0] = 0;
}

// Writes how much room there is and how much is needed. Where a limit is asked for, the count of
// free blocks stops at 50,000. GetWordText has no text for either word of the free blocks, so both
// come out as the text for nothing.
void cTextRecordWorkspace::SetBlocks(int freeBlocks, int neededBlocks, bool limit) {
    if (freeBlocks >= MANY_BLOCKS && limit)
        USTR_sprintf(mWords[WORD_FREE_BLOCKS], GetWordText(PIECE_MANY_FREE_BLOCKS), MANY_BLOCKS);
    else
        USTR_sprintf(mWords[WORD_FREE_BLOCKS], GetWordText(PIECE_FREE_BLOCKS), freeBlocks);
    if (neededBlocks > 0)
        USTR_sprintf(mWords[WORD_NEEDED_BLOCKS], GetWordText(PIECE_NEEDED_BLOCKS), neededBlocks);
}

// Copies a text and puts the words in their places.
void cTextRecordWorkspace::ExpandTemplate(const unsigned short* text) {
    unsigned int position = 0;
    while (position < MAX_TEXT) {
        if (!text || *text == 0) {
            MEM_clear(&mExpandedText[position],
                      (MAX_TEXT - position) * sizeof(mExpandedText[0]));
            break;
        }
        if (*text == '%') {
            do {
                ++text;
            } while (*text == '%');
            const unsigned short* word = mWords[*text - '0'];
            int length;
            if (word[0]) {
                length = USTR_strlen(word);
                if (position + length > MAX_TEXT)
                    return;
            } else {
                length = 0;
            }
            if (length > 0)
                USTR_strcpy(&mExpandedText[position], word);
            --length;
            position += length;
        } else {
            mExpandedText[position] = *text;
        }
        ++position;
        ++text;
    }
}

// The text of a question.
const unsigned short* cTextRecordWorkspace::GetQuestionText(int question) const {
    int id;
    switch (question) {
    case CARD_QUESTION_CARD_SCREEN:
        id = 1699;
        break;
    case CARD_QUESTION_LIST_FULL:
        id = 1679;
        break;
    case CARD_QUESTION_TOO_MANY_SAVES:
        id = 1681;
        break;
    case CARD_QUESTION_TOO_MANY_PROFILES:
        id = 1682;
        break;
    case CARD_QUESTION_UNK19:
        id = 1683;
        break;
    case CARD_QUESTION_SAVE:
        id = 1688;
        break;
    case CARD_QUESTION_DELETE:
        id = 1697;
        break;
    case CARD_QUESTION_LOAD:
        id = 1690;
        break;
    case CARD_QUESTION_UNK12:
        id = 1693;
        break;
    case CARD_QUESTION_STATUS_6:
        id = 1670;
        break;
    case CARD_QUESTION_NO_FILES:
        id = 1685;
        break;
    case CARD_QUESTION_STATUS_7:
        id = 1672;
        break;
    case CARD_QUESTION_UNK18:
        id = 1703;
        break;
    case CARD_QUESTION_FINISHED:
        id = 1704;
        break;
    default:
        id = TEXT_NONE;
        break;
    }
    return lbl_8061977C->GetText(id);
}

// What the player reads during a step.
const unsigned short* cTextRecordWorkspace::GetStepText(int step) const {
    int id;
    switch (step) {
    case CARD_STEP_UNK5:
        id = 1621;
        break;
    case CARD_STEP_START_GAME:
    case CARD_STEP_LIST_FILES:
        id = 1623;
        break;
    case CARD_STEP_PICK_FILE:
        id = 1624;
        break;
    case CARD_STEP_NO_FILES:
        id = 1685;
        break;
    case CARD_STEP_NEW_FILE:
        id = 1627;
        break;
    case CARD_STEP_UNK13:
        id = 1615;
        break;
    default:
        id = TEXT_NONE;
        break;
    }
    return lbl_8061977C->GetText(id);
}

// The game's own words, and the texts that numbers are written into.
const unsigned short* cTextRecordWorkspace::GetWordText(int piece) const {
    int id;
    switch (piece) {
    case PIECE_NEEDED_BLOCKS:
        id = 1583;
        break;
    case PIECE_CARD:
        id = 1530;
        break;
    case PIECE_FIRST_SLOT:
        id = 1531;
        break;
    case PIECE_CARD_IN_SLOT:
        id = 1601;
        break;
    case PIECE_GAME_TITLE:
        id = 1540;
        break;
    default:
        id = TEXT_NONE;
        break;
    }
    return lbl_8061977C->GetText(id);
}

// What is done with the file, for the inside of a text or as a title.
const unsigned short* cTextRecordWorkspace::GetActionText(int request, bool inside) const {
    int id;
    if (inside) {
        switch (request) {
        case cCardRecordSessionBase::REQUEST_LOAD:
            id = 1541;
            break;
        case cCardRecordSessionBase::REQUEST_SAVE:
            id = 1542;
            break;
        case cCardRecordSessionBase::REQUEST_DELETE:
            id = 1543;
            break;
        case cCardRecordSessionBase::REQUEST_GET_CARD_INFO:
            id = 1544;
            break;
        default:
            id = TEXT_NONE;
            break;
        }
    } else {
        switch (request) {
        case cCardRecordSessionBase::REQUEST_LOAD:
            id = 1561;
            break;
        case cCardRecordSessionBase::REQUEST_SAVE:
            id = 1560;
            break;
        case cCardRecordSessionBase::REQUEST_DELETE:
            id = 1562;
            break;
        case cCardRecordSessionBase::REQUEST_GET_CARD_INFO:
            id = 1563;
            break;
        default:
            id = TEXT_NONE;
            break;
        }
    }
    return lbl_8061977C->GetText(id);
}

// The text of an answer.
const unsigned short* cTextRecordWorkspace::GetOptionText(int option) const {
    int id;
    switch (option) {
    case CARD_OPTION_GO_ON:
        id = 1590;
        break;
    case CARD_OPTION_STOP:
        id = 1590;
        break;
    case CARD_OPTION_FINISH:
        id = 1590;
        break;
    case CARD_OPTION_CANCEL:
        id = 1594;
        break;
    case CARD_OPTION_DELETE:
        id = 1593;
        break;
    case CARD_OPTION_CARD_SCREEN:
        id = 1595;
        break;
    default:
        id = TEXT_NONE;
        break;
    }
    return lbl_8061977C->GetText(id);
}

// The text that a line of the list is made from.
const unsigned short* cTextRecordWorkspace::GetLabelText(int label) const {
    int id;
    switch (label) {
    case LABEL_UNK3:
        id = 1628;
        break;
    case LABEL_FILE:
        id = 1626;
        break;
    case LABEL_NEW_NAME:
        id = 1612;
        break;
    case LABEL_UNK7:
        id = 1613;
        break;
    case LABEL_UNK8:
        id = 1614;
        break;
    default:
        id = TEXT_NONE;
        break;
    }
    return lbl_8061977C->GetText(id);
}

// Starts with an empty string and joins the end of the shared list.
cTextRecordNode::cTextRecordNode() {
    mNext = 0;
    mText = 0;
    AppendToList();
}

// Invokes the shared unlink operation and releases the node's owned text.
cTextRecordNode::~cTextRecordNode() {
    RemoveFromList();
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
}

// Replace the node's owned string with a copy of the supplied text.
void cTextRecordNode::SetText(const unsigned short* text) {
    int length = USTR_strlen(text);
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
    mText = new ((cMemHeap*)0x100) unsigned short[length + 1];
    USTR_strcpy(mText, text);
}

// Each node's destructor advances the head before freeing the node.
void cTextRecordNode::DeleteAll() {
    while (sFirstRecord)
        delete sFirstRecord;
}

// Walk to the zero-based position only when it is within the list.
cTextRecordNode* cTextRecordNode::GetAt(unsigned int index) {
    if (index < Count()) {
        cTextRecordNode* record = sFirstRecord;
        for (unsigned int position = 0; position < index; ++position)
            record = record->mNext;
        return record;
    }
    return 0;
}

// Count records by walking links from the shared head.
unsigned int cTextRecordNode::Count() {
    unsigned int count = 0;
    for (cTextRecordNode* record = sFirstRecord; record; record = record->mNext)
        ++count;
    return count;
}

// Append the new node to the tail, or make it the head of an empty list.
void cTextRecordNode::AppendToList() {
    cTextRecordNode* head = sFirstRecord;
    if (!head) {
        sFirstRecord = this;
        return;
    }

    cTextRecordNode* last = head;
    while (last->mNext)
        last = last->mNext;
    last->mNext = this;
}

// Takes a line out of the list. When it is not the first one, the search never moves on and does
// not end.
void cTextRecordNode::RemoveFromList() {
    if (this == sFirstRecord) {
        sFirstRecord = sFirstRecord->mNext;
    } else {
        cTextRecordNode* node = sFirstRecord;
        while (node) {
            if (node->mNext == this)
                node->mNext = mNext;
        }
    }
}

// Starts a text source without an owned string or record list.
cTextRecordSource::cTextRecordSource() {
    mMode = MODE_NONE;
    mHasText = 0;
    mNeedsAnswer = 0;
    mText = 0;
    mRecords = 0;
}

// Releases the source's owned text as the source goes out of use.
cTextRecordSource::~cTextRecordSource() {
    ReleaseText();
}

// Release the source's owned text and clear its pointer.
void cTextRecordSource::ReleaseText() {
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
}

// Copy new text, or release the current text on a null argument.
void cTextRecordSource::SetText(const unsigned short* text) {
    if (!text) {
        ReleaseText();
        return;
    }

    int length = USTR_strlen(text);
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
    mText = new ((cMemHeap*)0x100) unsigned short[length + 1];
    USTR_strcpy(mText, text);
}

// Clear the shared list if this source already refers to it.
void cTextRecordSource::SetRecords(cTextRecordNode* records) {
    if (mRecords)
        cTextRecordNode::DeleteAll();
    mRecords = records;
}

// A source without a record list has no records to count.
unsigned int cTextRecordSource::CountRecords() {
    if (mRecords)
        return cTextRecordNode::Count();
    return 0;
}

// Use the shared list's checked index lookup.
cTextRecordNode* cTextRecordSource::GetRecord(unsigned int index) {
    return cTextRecordNode::GetAt(index);
}

// Creates the workspace used to prepare text records.
cTextRecordCollection::cTextRecordCollection() {
    mWorkspace = new ((cMemHeap*)0x100) cTextRecordWorkspace;
    mSource = 0;
}

// Releases the active record source and the owned workspace.
cTextRecordCollection::~cTextRecordCollection() {
    ClearSource();
    if (mWorkspace) {
        delete mWorkspace;
        mWorkspace = 0;
    }
}

// Replaces the current source with an empty source for the requested mode.
cTextRecordSource* cTextRecordCollection::CreateEmptySource(int mode) {
    ClearSource();
    mSource = new ((cMemHeap*)0x100) cTextRecordSource;
    mSource->SetRecords(0);
    mSource->SetText(0);
    mSource->mNeedsAnswer = 0;
    mSource->mHasText = 0;
    mSource->mMode = mode;
    return mSource;
}

// Shows a message of the console's that needs no answer.
cTextRecordSource* cTextRecordCollection::CreateMessage(const unsigned short* text) {
    cTextRecordNode* record = 0;
    unsigned short empty = 0;
    ClearSource();
    record = CreateRecord(&empty, CARD_OPTION_FINISH);
    if (record)
        CreateListSource(record, text, cTextRecordSource::MODE_QUESTION);
    return mSource;
}

// Shows a message of the console's with its buttons. Each button that is not null has the number
// that the card library knows it by. Without any the message waits for a button of the pad.
cTextRecordSource* cTextRecordCollection::CreateMessage(const unsigned short* text,
                                                        const unsigned short* option1,
                                                        const unsigned short* option2,
                                                        const unsigned short* option3,
                                                        const unsigned short* option4) {
    cTextRecordNode* record = 0;
    ClearSource();
    int needsAnswer = 0;
    for (int i = 0; i < NUM_CARD_OPTIONS; ++i) {
        int tag = i + Realmc::kUserMessageOption1;
        if (option1 && tag == Realmc::kUserMessageOption1)
            record = CreateRecord(option1, Realmc::kUserMessageOption1);
        else if (option2 && tag == Realmc::kUserMessageOption2)
            record = CreateRecord(option2, Realmc::kUserMessageOption2);
        else if (option3 && tag == Realmc::kUserMessageOption3)
            record = CreateRecord(option3, Realmc::kUserMessageOption3);
        else if (option4 && tag == Realmc::kUserMessageOption4)
            record = CreateRecord(option4, Realmc::kUserMessageOption4);
    }
    if (!record) {
        unsigned short empty = 0;
        record = CreateRecord(&empty, CARD_OPTION_FINISH);
        needsAnswer = 1;
    }
    if (record)
        CreateListSource(record, text, cTextRecordSource::MODE_QUESTION);
    mSource->mNeedsAnswer = needsAnswer;
    return mSource;
}

// Shows what is done in a step. Reading and writing the card has none here.
cTextRecordSource* cTextRecordCollection::CreateStepMessage(int step) {
    if (step == CARD_STEP_TRANSFER) {
        return 0;
    } else {
        const unsigned short* text = 0;
        ClearSource();
        mSource = new ((cMemHeap*)0x100) cTextRecordSource;
        mSource->SetRecords(0);
        mSource->mHasText = 1;
        mSource->mNeedsAnswer = 0;
        mSource->mMode = cTextRecordSource::MODE_MESSAGE;
        text = mWorkspace->FormatPrompt(step);
        mSource->SetText(text);
        return mSource;
    }
}

// Asks a question, with its answers in the usual order or the other way round.
cTextRecordSource* cTextRecordCollection::CreateQuestion(int question, bool reversed) {
    cTextRecordNode* record = 0;
    bool isCleared = false;
    for (int i = 0; i < NUM_CARD_OPTIONS; ++i) {
        int option = reversed ? NUM_CARD_OPTIONS - 1 - i : i;
        if (kQuestionOptions[question][option]) {
            if (!isCleared) {
                isCleared = true;
                ClearSource();
            }
            record = CreateRecord(mWorkspace->FormatOptionLabel(option), option);
        }
    }
    if (record)
        CreateListSource(record, mWorkspace->FormatListLabel(question),
                         cTextRecordSource::MODE_QUESTION);
    return mSource;
}

// Shows the files on the card to pick from. A damaged one has no name. Behind them is a line for a
// new file when there is room for one, or only when the card has none if that is asked for.
cTextRecordSource* cTextRecordCollection::CreateFileList(cEncodedRecord** records, int count,
                                                         unsigned int key,
                                                         const unsigned short* kind, int step,
                                                         int newBlocks, bool newOnlyIfNone) {
    unsigned short line[256];
    cTextRecordNode* record = 0;
    const unsigned short* text = 0;
    const unsigned short* noName = lbl_8061977C->GetText(1616);
    bool isAny = false;
    ClearSource();
    for (int i = 0; i < count; ++i) {
        if (records[i]->MatchesKey(key) || records[i]->NeedsValidation()) {
            isAny = true;
            const cEncodedRecord::Metadata& header = records[i]->GetMetadata();
            if (USTR_strcmp(header.mShortText, noName) == 0 || records[i]->NeedsValidation()) {
                USTR_strcpy(line, noName);
            } else {
                mWorkspace->SetKind(header.mKeyText);
                mWorkspace->SetName(header.mShortText);
                mWorkspace->SetBlocks(0, header.mBlocks, false);
                USTR_strcpy(line, mWorkspace->FormatRecordLabel(cTextRecordWorkspace::LABEL_FILE));
            }
            record = CreateRecord(line, i);
        }
    }
    if (newBlocks > 0 && (!newOnlyIfNone || !isAny)) {
        mWorkspace->SetBlocks(0, newBlocks, false);
        mWorkspace->SetKind(kind);
        USTR_strcpy(line, mWorkspace->FormatPrompt(CARD_STEP_NEW_FILE));
        record = CreateRecord(line, MAX_CARD_FILES);
    }
    if (record) {
        text = mWorkspace->FormatPrompt(step);
        CreateListSource(record, text, cTextRecordSource::MODE_LIST);
    } else {
        CreateStepMessage(CARD_STEP_NO_FILES);
    }
    return mSource;
}

// Asks for a name and proposes one.
cTextRecordSource* cTextRecordCollection::CreateNameRequest(const unsigned short* name) {
    ClearSource();
    cTextRecordNode* record = CreateRecord(name, 0);
    CreateListSource(record, mWorkspace->FormatPrompt(CARD_STEP_NAME_FILE),
                     cTextRecordSource::MODE_NAME);
    return mSource;
}

// Discards the active source and any records still in the shared list.
void cTextRecordCollection::ClearSource() {
    if (mSource) {
        mSource->SetRecords(0);
        if (mSource) {
            delete mSource;
            mSource = 0;
        }
    }
    cTextRecordNode::DeleteAll();
}

// Creates a record with its own text and the supplied tag.
cTextRecordNode* cTextRecordCollection::CreateRecord(const unsigned short* text, unsigned int tag) {
    cTextRecordNode* record = new ((cMemHeap*)0x100) cTextRecordNode;
    record->SetText(text);
    record->mTag = tag;
    return record;
}

// Builds a source that refers to the current shared record list.
void cTextRecordCollection::CreateListSource(cTextRecordNode*, const unsigned short* text,
                                             int mode) {
    mSource = new ((cMemHeap*)0x100) cTextRecordSource;
    mSource->mMode = mode;
    mSource->SetRecords(sFirstRecord);
    mSource->mHasText = 1;
    mSource->SetText(text);
}
