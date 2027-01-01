// recordcallbackdriver.h: what the menus' save and load screens use to work with the memory card.
#ifndef RECORDCALLBACKDRIVER_H
#define RECORDCALLBACKDRIVER_H

#include "common/memorycard/encodedrecord.h"
#include "common/memorycard/cardtexts.h"

class cCardRecordSession;

namespace Realmc {
class BaseInterface;
}

// Takes a save, a load or a delete through its steps: looks for the card, lists its files, lets the
// player pick one or name a new one, asks before anything is lost, and hands the file to the
// session. The screen shows what RebuildTextSource gives and brings the player's answers.
class cRecordCallbackDriver {
public:
    typedef void (cRecordCallbackDriver::*Callback)();

    cRecordCallbackDriver();          // 0x80172120
    virtual ~cRecordCallbackDriver(); // 0x801721F0

    // Says where a part of the file is in memory, or goes to when it is loaded.
    void SetRegion(void* bytes, int length, unsigned int region);
    void SetRequestText(int sections, const unsigned short* text);
    // Begins the work anew.
    void Restart();
    void QueueTextRequest(int mode, int sections, const unsigned short* text, const char* tag);
    // Goes on with the work and gives what is to be shown.
    cTextRecordSource* RebuildTextSource();
    // Takes the player's answer: the tag of the line or of the button. Whether it was expected.
    bool Answer(int tag); // 0x801723F8
    int QueueEmptySourceIfDue();
    void SetInputText(const unsigned short* text);
    bool SubmitInputText(const unsigned short* text);
    // Looks whether the card has room for everything that the game saves.
    void CheckAtStart();
    int NeedsRestart() const { return mNeedsRestart; }
    void SetIsStart(int isStart) { mIsStart = isStart; }
    void SetPicksOptionsFile(int value) { mPicksOptionsFile = value; }
    void SetIsOptions(int isOptions) { mIsOptions = isOptions; }
    void SetIsSeasonLoad(int isSeasonLoad) { mIsSeasonLoad = isSeasonLoad; }

private:
    enum { NUM_SESSIONS = 1 };
    enum { NEW_FILE = MAX_CARD_FILES }; // in mPicked: a file that is not on the card yet
    enum { MAX_INPUT = 27 };
    enum { NEW_NAME_LETTERS = 4, MAX_NEW_NAMES = 98 }; // for the names that are proposed
    // In place of a request: the question is about the one that is under way.
    enum { KEEP_REQUEST = 8 };
    // The one letter of the text when the player closes the keyboard.
    enum { INPUT_CANCELLED = 0xFFFF };

    // What the driver waits for.
    enum { INPUT_NONE, INPUT_PICK, INPUT_NAME, INPUT_ANSWER };

    void CreateSessions();
    void Reset();
    void Update();
    void StartRequest(cEncodedRecord* record, int request);
    void UpdateWords();
    void Ask(int question, int request);
    void NextSession();
    int FindCard(int slot);
    bool TakePick();
    bool GetFileName(unsigned short* name, int length);
    bool FindFile(const unsigned short* name, int* slot);
    bool AskAboutStatus(int status);
    cCardRecordSession* GetSession() const;

    void Start();
    void GetCardInfo();
    void CheckCard();
    void CheckRoom();
    void ListFiles();
    void ShowFiles();
    void UsePick();
    void AskBeforeSave();
    void AskBeforeLoad();
    void QueueTransfer();
    void NewFile();
    void GetOptionsName(unsigned short* name);
    void NameFile();
    void SetFileName();
    void FinishSave();
    void FinishLoad();
    void Transfer();
    void AskBeforeDelete();
    void DeleteFile();
    void AskWhenDeleted();
    void Finish();
    void CreateEmptySourceMode5();
    void CreateEmptySourceMode6();
    void ActivatePendingCallback();
    void SetPendingCallback(int step, Callback callback);
    void CreateStoredRecords();
    void DeleteSessions();
    void ClearStoredRecords();
    void ClearRegions();
    void AddFileSize(const unsigned short* name, int bytes, bool first);
    void StartGame();

    cCardRecordSession* mSessions[NUM_SESSIONS];
    int mSessionIndex;
    cEncodedRecord* mStoredRecords[MAX_CARD_FILES]; // the files on the card
    unsigned int mPicked; // Which of them.
    cEncodedRecord::Segment mRegions[cEncodedRecord::NUM_SEGMENTS]; // the first is not used
    cTextRecordCollection* mTextCollection;
    int mIsStart; // Set by the look at the card before the game starts, and by the title screen.
    int mPicksOptionsFile; // Set by the title screen: the driver picks the options' file itself.
    int mIsOptions; // Set when the options are handled. They have one file.
    int mIsSeasonLoad;
    int mNeededBlocks; // Only cleared. Above 0 it would take the place of the file's own size.
    int mHasInputText;
    int mUnk58; // Set, the files would not be listed. Only cleared.
    int mIsListFull;
    int mInputState;
    int mSections; // Which parts of the database are handled (DatabaseSection).
    int mRequestMode;
    Realmc::BaseInterface* mInterface;
    int mStep;
    Callback mReadyCallback; // Does the work of the step.
    int mPendingStep;
    Callback mPendingCallback;
    char mRequestTag[28];
    unsigned short mInputText[MAX_INPUT]; // The name of the file, typed or given.
    unsigned short mRequestText[MAX_INPUT]; // The kind of save.
    int mRequest; // What the session was asked for last.
    int mAnswer; // 0x114 the tag of the line that was picked, -1 for none
    int mNeedsRestart; // Only cleared.
    int mQuestion;
};

#endif
