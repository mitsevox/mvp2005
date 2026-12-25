// cardtexts.h: the questions, lists and messages that the menus show while the game uses the memory
// card.
#ifndef CARDTEXTS_H
#define CARDTEXTS_H

class cEncodedRecord;

// The most files of one kind that the list shows. The number behind them stands for a new file.
enum { MAX_CARD_FILES = 4 };

// The space that does not break a line.
enum { NON_BREAKING_SPACE = 0xA0 };

// How far the driver has come with what the player asked for (cRecordCallbackDriver). Some have a
// text of their own. The names are ours.
enum CardStep {
    CARD_STEP_START = 0,
    CARD_STEP_STOP = 1,
    CARD_STEP_GET_CARD_INFO = 3,
    CARD_STEP_CHECK_CARD = 4,
    CARD_STEP_UNK5 = 5, // has a text, but nothing sets it
    CARD_STEP_START_GAME = 6,
    CARD_STEP_LIST_FILES = 7,
    CARD_STEP_UNK8 = 8,
    CARD_STEP_PICK_FILE = 10,
    CARD_STEP_NO_FILES = 11, // only the text for an empty list
    CARD_STEP_NEW_FILE = 12, // its text is also the line for a new file in the list
    CARD_STEP_UNK13 = 13,    // has a text, but nothing sets it
    CARD_STEP_DELETE_BAD_FILE = 14,
    CARD_STEP_NAME_FILE = 15, // also stands for the question in front of it
    CARD_STEP_CHECK_ROOM = 16,
    CARD_STEP_TRANSFER = 17,
    CARD_STEP_TRANSFERRED = 18,
    CARD_STEP_DELETE = 19,
    CARD_STEP_DONE = 20,
    CARD_STEP_FINISH = 21,
    CARD_STEP_NONE = 25
};

// The questions for the player. The names are ours, from where the driver asks them. The driver
// only shows 8, 9, 10, 13, 15 and 20 (cRecordCallbackDriver::Ask).
enum CardQuestion {
    CARD_QUESTION_NO_ROOM = 1,
    CARD_QUESTION_CARD_SCREEN = 2, // its answers are to go on or to leave for the card screen
    CARD_QUESTION_STATUS_5 = 5,
    CARD_QUESTION_SAVE = 7,
    CARD_QUESTION_TOO_MANY_SAVES = 8,
    CARD_QUESTION_TOO_MANY_PROFILES = 9,
    CARD_QUESTION_LIST_FULL = 10,
    CARD_QUESTION_STATUS_6 = 11,
    CARD_QUESTION_UNK12 = 12, // has a text, but nothing asks it
    CARD_QUESTION_NO_FILES = 13,
    CARD_QUESTION_LOAD = 15,
    CARD_QUESTION_DELETE = 16,
    CARD_QUESTION_STATUS_7 = 17,
    CARD_QUESTION_UNK18 = 18, // has a text, but nothing asks it
    CARD_QUESTION_UNK19 = 19, // has a text, but nothing asks it
    CARD_QUESTION_FINISHED = 20,
    CARD_QUESTION_NONE = 21
};

// The answers to a question. The first two have the same text.
enum CardOption {
    CARD_OPTION_GO_ON,
    CARD_OPTION_STOP,
    CARD_OPTION_DELETE,
    CARD_OPTION_CANCEL,
    CARD_OPTION_FINISH,
    CARD_OPTION_CARD_SCREEN,
    NUM_CARD_OPTIONS
};

// Writes the texts. A text can have places for words, % and a digit, and the workspace has the
// words.
class cTextRecordWorkspace {
public:
    cTextRecordWorkspace();
    virtual ~cTextRecordWorkspace();

    // What a line of the list, or a new file's first name, is made from.
    enum { LABEL_NEW_NAME = 2, LABEL_UNK3, LABEL_FILE, LABEL_UNK7 = 7, LABEL_UNK8 };

    const unsigned short* FormatRecordLabel(int label);
    const unsigned short* FormatOptionLabel(int option);
    const unsigned short* FormatListLabel(int question);
    const unsigned short* FormatPrompt(int step);

    void SetAction(int request);
    void SetSlotName(int slot, const unsigned short* name);
    void SetKind(const unsigned short* text);
    void SetName(const unsigned short* text);
    void SetBlocks(int freeBlocks, int neededBlocks, bool limit);

private:
    enum { MAX_TEXT = 256, MAX_WORD = 45 };
    enum { MANY_BLOCKS = 50000 };
    enum { TEXT_NONE = 1599 }; // the number for what has no text

    // The words that the texts have places for. A place's digit is the number here; the last one's
    // is the colon, which follows 9.
    enum {
        WORD_ACTION,       // what is done, for the inside of a text
        WORD_CARD,         // the game's word for a memory card
        WORD_SLOT,         // the slot's name
        WORD_CARD_IN_SLOT, // both
        WORD_TITLE,        // what is done, as in the screen's title
        WORD_KIND,         // the kind of save
        WORD_FREE_BLOCKS,
        WORD_NEEDED_BLOCKS,
        WORD_GAME_TITLE,
        WORD_NAME,         // the save's name
        WORD_MAX_FILES,    // how many files there can be of a kind
        NUM_WORDS
    };

    // The pieces of text that GetWordText gives. Only six have a text, the others have a blank one.
    enum {
        PIECE_CARD,
        PIECE_UNK1,
        PIECE_FIRST_SLOT,
        PIECE_GAME_TITLE = 12,
        PIECE_NEEDED_BLOCKS,
        PIECE_FREE_BLOCKS,
        PIECE_MANY_FREE_BLOCKS,
        PIECE_CARD_IN_SLOT,
        PIECE_EMPTY
    };

    void ExpandTemplate(const unsigned short* text);
    const unsigned short* GetQuestionText(int question) const;
    const unsigned short* GetStepText(int step) const;
    const unsigned short* GetWordText(int piece) const;
    const unsigned short* GetActionText(int request, bool inside) const;
    const unsigned short* GetOptionText(int option) const;
    const unsigned short* GetLabelText(int label) const;

    unsigned short mExpandedText[MAX_TEXT];
    unsigned short mWords[NUM_WORDS][MAX_WORD];
};

// A line of the list, or an answer to a question. All of them are in one list.
class cTextRecordNode {
public:
    cTextRecordNode();
    virtual ~cTextRecordNode();
    void SetText(const unsigned short* text);
    static void DeleteAll();
    static cTextRecordNode* GetAt(unsigned int index);
    static unsigned int Count();
    void AppendToList();
    void RemoveFromList();
    const unsigned short* GetText() const { return mText; }
    int GetTag() const { return mTag; }

private:
    friend class cTextRecordCollection;

    cTextRecordNode* mNext;
    unsigned short* mText;
    unsigned int mTag; // What the driver is told when the player picks it.
};

// What is to be shown: a text, and the list that goes with it.
class cTextRecordSource {
public:
    cTextRecordSource();
    virtual ~cTextRecordSource();
    virtual void ReleaseText();
    void SetText(const unsigned short* text);
    void SetRecords(cTextRecordNode* records);
    unsigned int CountRecords();
    cTextRecordNode* GetRecord(unsigned int index);
    // What the text is for. DONE and STOPPED have none.
    enum {
        MODE_MESSAGE = 0,
        MODE_QUESTION = 1,
        MODE_NAME = 2,
        MODE_LIST = 4,
        MODE_DONE = 5,
        MODE_STOPPED = 6,
        MODE_NONE = 9
    };
    int GetMode() const { return mMode; }
    int HasText() const { return mHasText; }
    int NeedsAnswer() const { return mNeedsAnswer; }
    const unsigned short* GetText() const { return mText; }

private:
    friend class cTextRecordCollection;

    int mMode;
    int mHasText;
    int mNeedsAnswer; // Set for a message without answers that waits for a button all the same.
    unsigned short* mText;
    cTextRecordNode* mRecords;
};

// Makes what is to be shown, one at a time.
class cTextRecordCollection {
public:
    cTextRecordCollection();
    virtual ~cTextRecordCollection();
    cTextRecordSource* CreateEmptySource(int mode);
    cTextRecordSource* CreateMessage(const unsigned short* text);
    cTextRecordSource* CreateMessage(const unsigned short* text, const unsigned short* option1,
                                     const unsigned short* option2, const unsigned short* option3,
                                     const unsigned short* option4);
    cTextRecordSource* CreateStepMessage(int step);
    cTextRecordSource* CreateQuestion(int question, bool reversed);
    cTextRecordSource* CreateFileList(cEncodedRecord** records, int count, unsigned int key,
                                      const unsigned short* kind, int step, int newBlocks,
                                      bool newOnlyIfNone);
    cTextRecordSource* CreateNameRequest(const unsigned short* name);
    void ClearSource();
    cTextRecordWorkspace* GetWorkspace() const { return mWorkspace; }
    cTextRecordSource* GetSource() const { return mSource; }

private:
    cTextRecordNode* CreateRecord(const unsigned short* text, unsigned int tag);
    void CreateListSource(cTextRecordNode* record, const unsigned short* text, int mode);

    cTextRecordWorkspace* mWorkspace;
    cTextRecordSource* mSource;
};

#endif
