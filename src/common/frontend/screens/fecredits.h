// fecredits.h: CREDITS, one of the menu screens. The factory (0x800BCF98) builds cFECredits for
// that name.
#ifndef FECREDITS_H
#define FECREDITS_H

#include "common/frontend/fecreditsfile.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEText;

// The people who made the game, and its songs, page by page with a film behind them. A second way to
// show them, lines that scroll up, is never switched on.
class cFECredits : public cFEMenuScreen {
public:
    cFECredits(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFECredits();

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
    virtual bool OnButton3(int pad);

    void SetTextIndex(int value);
    void NextRecord();
    void ShowNextPage();
    static void PlayFilm();

private:
    enum { MAX_LINES = 25 };

    // A record of the file with the credits.
    cFECreditsRecord* GetRecord(int index) {
        static const int kFirstRecord = 0;
        return mFile->GetRecord(kFirstRecord + index);
    }
    void ShowCategory(cFECreditsRecord* record);
    void ShowPeople(cFECreditsRecord* record);
    void ShowSongs(cFECreditsRecord* record);
    bool ShowSong(cFECreditsRecord* record, cFEGridGroup* grid, int* row);
    void ShowRecord(cFECreditsRecord* record);
    void AddLines();
    cFEText* AddLine(cFECreditsRecord* record);
    void DropFirstLine();

    cFECreditsFile* mFile;
    cFECreditsRecord* mHeading; // of the group that is being shown
    cFENavBar* mNavBar;
    cFEGridGroup* mPersonCell;
    cFEGridGroup* mSongCell;
    cFEText* mCategory1Text1;
    cFEText* mCategory1Text2;
    cFEText* mCategory2Text3;
    cFEText* mCategory2Text4;
    int mRecord; // the next one in the file
    int mTextIndex; // the first text of it that is not shown yet
    int mLineCount; // lines on the screen
    int mNextFrame; // when the page turns
    int mScrolls; // always 0
    int mStopped;
    int mUnk170; // nothing reads it
    int mUnk174; // nothing reads it
    int mCanSkip;
    cFEText* mLines[MAX_LINES];
    cFECreditsRecord* mLineRecords[MAX_LINES]; // what each line belongs to
};

#endif
