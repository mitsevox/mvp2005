// fesavesys.h: SAVESYS, saving, loading and deleting on the memory card. The factory builds it
// for that name (0x800BCF98), which gives the class its name.
#ifndef FESAVESYS_H
#define FESAVESYS_H

#include "common/frontend/screens/fesavebase.h"

class cFEGridGroup;
class cFENavBar;
class cFETKeyboard;
class cFEText;

// The screen before it has said in the settings what is to be done with which data. The driver
// of the card does the work and says what to show: a question, the list of files, or a message.
class cFESaveSys : public cFESaveBase {
public:
    cFESaveSys(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFESaveSys();

    virtual void OnEnter();
    virtual void Update();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    static void OnNameTyped(const unsigned short* text);
    static void OnTypingCancelled();
    void ShowTitle();
    void Show(cTextRecordSource* source);
    void ShowMessage(cTextRecordSource* source, cFEText* text);
    void ShowFiles(cTextRecordSource* source, cFEGridGroup* grid, bool isHighlighted);
    bool PickFile();
    void Proceed();
    void AskForName(cTextRecordSource* source);
    void StopTyping();
    void SetUpDriver();
    void GoTo(const char* name);

    const char* mNextScreen;        // 0x1D8
    cFEGridGroup* mFiles;           // 0x1DC
    cFENavBar* mNavBar;             // 0x1E0
    cFETKeyboard* mKeyboard;        // 0x1E4
    int mIsTyping;                  // 0x1E8
    int mIsLeaving;                 // 0x1EC the player has gone back
    int mTags[MAX_RECORDS];         // 0x1F0 what the driver calls each file of the list
    unsigned short mPickedName[10]; // 0x240 the name of the file that was picked
};

#endif
