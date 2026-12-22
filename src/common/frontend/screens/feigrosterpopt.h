// feigrosterpopt.h: IGROSTERPOPT, the manager's menu for the side in the field. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEIGROSTERPOPT_H
#define FEIGROSTERPOPT_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;

// Leads to a visit to the mound and the changes of the pitcher and the fielders. The game opens
// it by itself when a player in the field cannot go on, and nobody gets back to the game before
// he is replaced.
class cFEIGRosterPOpt : public cFEMenuScreen {
public:
    cFEIGRosterPOpt(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEIGRosterPOpt() {}

    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);
    virtual void OnNavBar(int command, int pad);

    // Say who was thrown out or is hurt, on the side at bat or in the field, and tell the audio.
    static void FormatEjection(unsigned short* text, int isBatting);
    static void FormatInjury(unsigned short* text, int isBatting);

private:
    void AttachNavBar();
    void EnableChoices();
    void Pick(int row);
    static void OnMessageRead(int choice, cFEMenuScreen* owner);
    static bool MayLeaveMessage();
    void ShowMessage(const unsigned short* text, const char* nextScreen);
    void CloseMessage();
    void ShowProblem();
    static bool IsLineupValid();

    enum {
        CHOICE_MOUND_VISIT = 0,
        CHOICE_PITCHER = 1,
        CHOICE_FIELDERS = 3,
        CHOICE_DOUBLE_SWITCH = 5
    };

    cFEGridGroup* mMenu;
    cFENavBar* mNavBar;
    cFEPopup* mPopup;
    int mIsLineupInvalid;
    const char* mNextScreen; // where to go once the message was read
};

#endif
