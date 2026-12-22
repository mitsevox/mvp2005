// feffreeagentsign.h: FFREEAGENTSIGN, one of the menu screens. The factory (0x800BCF98) builds
// cFEFFreeAgentSign for that name.
#ifndef FEFFREEAGENTSIGN_H
#define FEFFREEAGENTSIGN_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEText;
class cFreeAgentOffers;

// The franchise menu for the time in which free agents are signed. In progress.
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

    // Looks for what the team still needs before the season can go on.
    void CheckRequirements();
    // Goes on to the screen that the layout calls DONE.
    static void OnFinished(cFEMenuScreen* screen);
    void AskContinue();
    static void Unk8046488C(int choice, cFEMenuScreen* owner);
    void AskEndSigning();
    static void Unk80464A0C(int choice, cFEMenuScreen* owner);
    static void OnSimulationDone(int cancelled, int value);
    void PlayNextRound();
    static void WaitForNextStage();

private:
    char mPad134[0x4]; // Not read yet.
    cFEGridGroup* mCell;
    cFEText* mStatus;
    int mRound;
    cFreeAgentOffers* mOffers;
};

#endif
