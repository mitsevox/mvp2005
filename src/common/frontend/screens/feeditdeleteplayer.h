// feeditdeleteplayer.h: EDITDELETEPLAYE, one of the menu screens. The factory (0x800BCF98) builds
// cFEEditDeletePlayer for that name, which is cut off in the game.
#ifndef FEEDITDELETEPLAYER_H
#define FEEDITDELETEPLAYER_H

#include "common/frontend/screens/feplayergridscreen.h"

class cFEBatPitchStats;

// The players that the user has made. The user picks one to edit or to delete.
class cFEEditDeletePlayer : public cFEPlayerGridScreen {
public:
    cFEEditDeletePlayer(const char* name, bool visible, bool enabled, int x, int y, int width,
                        int height, int layer);
    virtual ~cFEEditDeletePlayer() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
    virtual void OnPlayerSelected();
    // Asks to wait while the editor opens.
    virtual void StartEdit();

    void ShowCreatedPlayers();
    void SayDeleted();

    static void OnDeleteAnswer(int choice, cFEMenuScreen* owner);
    static bool MayNotLeave() { return false; }
    static void IgnoreAnswer(int choice, cFEMenuScreen* owner) {}
    static void OnEditWaitOver(cFEMenuScreen* owner);
    static void OnEditWaitDone(cFEMenuScreen* owner);

private:
    char mPad10EC[0x4];       // Not read yet.
    cFEBatPitchStats* mStats; // 0x10F0 the statistics of the selected player
};

#endif
