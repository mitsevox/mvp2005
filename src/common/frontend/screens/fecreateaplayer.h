// fecreateaplayer.h: CREATEAPLAYER, one of the menu screens. The factory (0x800BCF98) builds
// cFECreateaplayer for that name.
#ifndef FECREATEAPLAYER_H
#define FECREATEAPLAYER_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFETKeyboard;
class cFETextList;

// Makes a new player or changes one: the name, the looks, the skills, the pitches and the zones a
// batter hits well in. In progress.
class cFECreateaplayer : public cFEMenuScreen {
public:
    cFECreateaplayer(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual ~cFECreateaplayer();
    virtual void Draw();
    virtual void Init();
    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk240();
    virtual bool Unk248(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    static void OnKeyboardClosed(int unused1, int unused2);
    void OpenKeyboard();
    bool IsPitcherInMode0();
    bool IsPitcherInMode2();
    void SetPlayer(int mode, int player);
    void Unk804FBF58();
    void Unk804FC260();
    void UpdatePitchRows();
    // The question of OnBack has to be answered.
    static bool MayNotLeave() { return false; }
    int GetHeightRow(int size);

private:
    cFETKeyboard* mKeyboard;
    char mPad138[0x4cc]; // Not read yet.
    cFESpinGroup* mAttribSpin;
    char mPad608[0x10]; // Not read yet.
    cFEGridGroup* mGrid;
    char mPad61C[0x14];  // Not read yet.
    int mMode;           // 1 for a player that is made here, 0 or 2 for one of the game
    char mPad634[0x184]; // Not read yet.
    cFETextList* mPitch3List;
    char mPad7BC[0x10]; // Not read yet.
    cFETextList* mPitch4List;
    char mPad7D0[0x10]; // Not read yet.
    cFETextList* mPitch5List;
    char mPad7E4[0x60]; // Not read yet.
    cFEGridGroup* mHotColdLeft;
    cFEGridGroup* mHotColdRight;
    char mPad84C[0x20]; // Not read yet.
    int mPlayer;
    char mPad870[0x4]; // Not read yet.
};

#endif
