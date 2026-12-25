// fesmartoptions.h: what the options menus are built on. The factory (0x800BCF98) builds a class of
// its own for each stamp of SMARTOPTIONS; the names of the classes are ours (evidence.tsv).
#ifndef FESMARTOPTIONS_H
#define FESMARTOPTIONS_H

#include "common/frontend/feoptionrow.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;

// How many options a table has.
#define NUM_OPTIONS(options) (sizeof(options) / sizeof((options)[0]))

// Set once the player has kept options of their own. Until then they follow the difficulty.
extern int gOptionsKept;
inline int AreOptionsKept() { return gOptionsKept; }
inline void SetOptionsKept(int kept) { gOptionsKept = kept; }

// A menu of options, one in each row (feoptionrow.h). The screens derived from it say which.
class cFESmartOptions : public cFEMenuScreen {
public:
    // askBeforeLeaving has the screen ask popupText when changes would be lost.
    cFESmartOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer, bool askBeforeLeaving, int popupText, int rowCount,
                    const eFEOption* options);
    virtual ~cFESmartOptions();

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual void SetEnabled(bool enabled);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);

    // The player leaves without keeping the changes.
    virtual void OnDiscard() {}
    // Something else was picked in a row.
    virtual void OnRowChanged(int row) {}
    // The question about lost changes has to be answered.
    static bool CanBackOut() { return false; }
    // Whether a controller may change the selected row: a rumble row is only for its own.
    virtual bool MayChangeRow(int pad);
    // Grays out the rumble rows of the controllers that are not there or cannot shake.
    virtual void UpdateRumbleRows();
    // The slow part of what the screen does, while the player is asked to wait.
    virtual void DoWork() {}

    // Calls DoWork once the player has been asked to wait for a while.
    static void OnWaitFrame(cFEMenuScreen* screen);

protected:
    cFEGridGroup* GetGrid();
    cFENavBar* GetNavBar();
    cFEPopup* GetPopup();

    void SetTitle(int textId);

    cFEOptionRow* GetRow(int row);
    // The row that changes an option, or 0.
    cFEOptionRow* FindRow(eFEOption option);

    // Takes the values of all rows from the settings, or puts them there.
    void LoadRows();
    void StoreRows();
    // The same with the settings that are saved with the user's data.
    void LoadSavedRows();
    void StoreSavedRows();
    // Tells the rows where they are and has them write their texts.
    void RefreshRows();

    bool IsPadAllowed(int pad);
    bool MayChange(int pad);
    // Has the screen obey only the controllers that play the game.
    void SetPlayersOnly(bool playersOnly);

    static void OnPopup(int choice, cFEMenuScreen* screen);

    bool mAskBeforeLeaving;
    int mPopupText;
    bool mCheckRows; // Whether MayChangeRow is asked.
    bool mChanged;
    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
    cFEPopup* mPopup;
    const int mMaxRows;
    int mRowCount;
    const eFEOption* mOptions;
    cFEOptionRow** mRows;
    bool mPlayersOnly;
    int mPads[2]; // The controllers that play the game, 5 for none.
    int mWaitFrames;
    bool mWorkDone;
};

#endif
