// feigminisettings.h: IGMINISETTINGS, the settings in the pause menu of a minigame. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEIGMINISETTINGS_H
#define FEIGMINISETTINGS_H

#include "common/database/gamesettings.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

class cFENavBar;
class cFEPopup;

// The list of choices on a line of the page.
inline cFETextList* GetChoices(cFEGridGroup* grid, int row) {
    return grid->GetCell(row, 0)->Get("SG1", true)->AsSpinGroup()->Get("TL1", true)->AsTextList();
}

// The stamp of the screen says which of four pages is shown. Only the player who paused the game
// can change anything.
class cFEIGMiniSettings : public cFEMenuScreen, public cFECardAccess {
public:
    cFEIGMiniSettings(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);
    virtual ~cFEIGMiniSettings() {}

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
    virtual bool Unk248(int value);

private:
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    void Restore();
    cFEGridGroup* GetPage(int page);
    void ShowPage(int page);
    void StoreGameplay();
    void StoreVisual();
    void StoreRumble();
    void StoreVolumes();
    bool HasPlayer(int player);
    void ShowGameplay();
    void ShowVisual();
    void ShowRumble();
    void ShowVolumes();
    void RestoreVolumes();
    void RestoreCamera();
    void Save();
    void Store();
    void ClosePopup();
    void AskAboutScore(int toGame);
    static void OnScoreAnswerToGame(int choice, cFEMenuScreen* owner);
    static void OnScoreAnswer(int choice, cFEMenuScreen* owner);
    void StoreAndResume(cFEMenuScreen* owner);
    void StoreAndLeave();

    enum { PAGE_NONE = -1, PAGE_GAMEPLAY, PAGE_VISUAL, PAGE_CONTROLLER, PAGE_AUDIO };

    eSceneType mSceneType;         // 0x180 the minigame
    int mPage;                     // 0x184
    int mMusicVolume;              // 0x188 how loud each group was, from 0 to 5
    int mSoundVolume;              // 0x18C
    int mFrontendVolume;           // 0x190
    int mCrowdVolume;              // 0x194
    cFEGridGroup* mGrid;           // 0x198 the lines of the page
    cFENavBar* mNavBar;            // 0x19C
    cGameSettings* mSettings;      // 0x1A0
    cGameSettings* mOtherSettings; // 0x1A4 those of the other player's game, or 0
    int mHomeRow;        // 0x1A8 the two lines for how hard the minigame is, and what they said
    int mHomeDifficulty; // 0x1AC
    int mAwayRow;        // 0x1B0
    int mAwayDifficulty; // 0x1B4
    int mIsChanged;      // 0x1B8
    cFEPopup* mPopup;    // 0x1BC
};

#endif
