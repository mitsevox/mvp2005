// feffreeagentsign.h: FFREEAGENTSIGN, one of the menu screens. The factory (0x800BCF98) builds
// cFEFFreeAgentSign for that name.
#ifndef FEFFREEAGENTSIGN_H
#define FEFFREEAGENTSIGN_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEText;
class cFreeAgentOffers;

// The franchise menu for the time in which free agents are signed.
class cFEFFreeAgentSign : public cFEMenuScreen {
public:
    cFEFFreeAgentSign(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    static void AskToFinish(cFEMenuScreen* screen);
    static void OnFreeAgentsDone(int cancelled, int value);

    // Shows which round it is, and which rows can be picked.
    void UpdateMenu();
    // Looks for what the team still needs before the season can go on.
    void CheckRequirements();
    // Goes on to the screen that the layout calls DONE.
    static void OnFinished(cFEMenuScreen* screen);
    void AskContinue();
    static void OnContinueAnswer(int choice, cFEMenuScreen* owner);
    void AskEndSigning();
    static void OnEndSigningAnswer(int choice, cFEMenuScreen* owner);
    static void OnSimulationDone(int cancelled, int value);
    void PlayNextRound();
    void WaitForNextStage();

private:
    cFENavBar* mNavBar;
    cFEGridGroup* mCell;
    cFEText* mStatus;
    int mRound;
    cFreeAgentOffers* mOffers;
};

#endif
