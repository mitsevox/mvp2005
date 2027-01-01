// festaffinfobar.h: the bar with the details of one or two people of the staff that menu screens
// show at the bottom. The factory builds it for "STAFFINFOBAR" (0x800BCF98), which gives the class
// its name; the rest is ours (evidence.tsv).
#ifndef FESTAFFINFOBAR_H
#define FESTAFFINFOBAR_H

#include "common/frontend/fescreen.h"

class cBackend;
class cFEShape;

// Shows people of the staff the way cFEPlayerInfoBar shows players: the name, the job, the contract,
// the club and the ratings of each.
class cFEStaffInfoBar : public cFEMenuScreen {
public:
    // Called when the bar is closed with its button.
    typedef void (*CloseFunction)();

    cFEStaffInfoBar(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEStaffInfoBar() {}

    virtual void Init();
    virtual void Update();
    virtual void OnExit();
    virtual bool OnButton3(int pad);
    virtual bool OnButton4(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    // Selects a side: 0 left, 1 right, 2 none.
    virtual void SelectSide(int side);
    virtual int GetSelectedSide();
    // The people on the two sides, 0 for none.
    virtual unsigned int GetStaff1() { return mStaff1; }
    virtual unsigned int GetStaff2() { return mStaff2; }
    // Empty: people of the staff have no arrows.
    virtual void ShowArrows(int side, bool visible);
    virtual void SetUnusedWord(int value) { mUnusedWord = value; }
    virtual void SetSideValue(void* value, int side);

    // Opens the bar with a person on each side, 0 for none, and their jobs (eStaffPosition).
    void ShowStaff(unsigned int staff1, int position1, unsigned int staff2, int position2,
                   int takesButtons, int set, CloseFunction onClose, int unused, int showArrows,
                   int keepsSide, int unk148);

private:
    bool HasSideValue() const {
        if (mSideValues[0] || mSideValues[1])
            return true;
        return false;
    }
    void ShowRatings();
    void ShowSides();
    int GetTeamSide(cFEGroup* side);
    void ShowPerson(cFEGroup* side, unsigned int staff, int position, int set);
    void EnableSides();
    void EnableSide(cFEGroup* side, unsigned int staff);
    void PauseMovie(int pause);
    bool IsPadAllowed(int pad);
    static void ShowFace(cFEShape* shape, int kind, unsigned int staff);

    int mTakesButtons; // 0x134 a side can be selected, and a button closes the bar
    int mShowArrows;   // 0x138
    int mKeepsSide;    // 0x13C the selection stays as it is
    int mKeepsMovie;   // 0x140 closing the bar leaves the movie behind it paused
    int mUnk144;
    int mUnk148;
    int mUnusedWord;
    int mUnk150;
    int mUnk154;
    int mUnk158;
    int mUnk15C;
    unsigned int mStaff1;   // 0x160
    unsigned int mStaff2;   // 0x164
    int mPosition1;         // 0x168 an eStaffPosition
    int mPosition2;         // 0x16C
    int mStatSet;           // 0x170 which statistics to show
    CloseFunction mOnClose; // 0x174
    int mUnk178;            // nothing sets it
    cBackend* mGame;        // 0x17C the game that is on, once a person is in it
    int mTeamSide1;         // 0x180 which club of the game each is with
    int mTeamSide2;         // 0x184
    int mSelectedSide;      // 0x188
    void* mSideValues[2];   // 0x18C with either set, both sides are enabled
    int mUnk194;
    int mUnk198;
    int mPad; // 0x19C the controller that can close the bar, or -1 for any
};

#endif
