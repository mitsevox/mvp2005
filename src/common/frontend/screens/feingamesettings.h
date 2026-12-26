// feingamesettings.h: INGAMESETTINGS, the settings in the pause menu of a game. The factory builds it
// for that name (0x800BCF98), which gives the class its name.
#ifndef FEINGAMESETTINGS_H
#define FEINGAMESETTINGS_H

#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

class cFENavBar;
class cFEPopup;

// The stamp of the screen says which of four pages is shown. Only the player who paused the game
// can change anything.
class cFEIngameSettings : public cFEMenuScreen {
public:
    cFEIngameSettings(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual bool OnButton4(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnAccept(int pad);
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
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void SetEnabled(bool enabled);
    virtual bool OnClick(cFEElement* element);
    virtual void Update();

private:
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    void Restore();
    cFEGridGroup* GetPage(int page);
    void ShowPage(int page);
    void StoreGameplay();
    void StoreVisual();
    void StoreRumble();
    void StoreVolumes();
    void ShowGameplay();
    void ShowVisual();
    void ShowRumble();
    void ShowVolumes();
    void RestoreVolumes();
    void RestoreCamera();
    void Save();
    void Store();
    void ClosePopup();
    void AskAboutPoints(int toGame);
    static void OnPointsAnswerToGame(int choice, cFEMenuScreen* owner);
    static void OnPointsAnswer(int choice, cFEMenuScreen* owner);
    void StoreAndResume(cFEMenuScreen* owner);
    void StoreAndLeave();

    enum { PAGE_NONE = -1, PAGE_GAMEPLAY, PAGE_VISUAL, PAGE_CONTROLLER, PAGE_AUDIO, NUM_PAGES };

    int mPage;               // 0x134
    int mSpeechVolume;       // 0x138 how loud each group was, from 0 to 5
    int mMusicVolume;        // 0x13C
    int mSoundVolume;        // 0x140
    int mFrontendVolume;     // 0x144
    int mCrowdVolume;        // 0x148
    int mUnk14C;             // 0x14C nothing uses it
    cFEGridGroup* mGrid;     // 0x150 the lines of the page
    cFENavBar* mNavBar;      // 0x154
    int mFieldingRow;        // 0x158 the difficulty line of the team in the field, and what it said
    int mFieldingDifficulty; // 0x15C
    int mBattingRow;         // 0x160 the same for the team at bat
    int mBattingDifficulty;  // 0x164
    int mIsChanged;          // 0x168
    cFEPopup* mPopup;        // 0x16C
};

#endif
