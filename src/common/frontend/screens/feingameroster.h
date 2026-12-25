// feingameroster.h: INGAMEROSTER, the screen where the manager changes players during a game. The
// factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEINGAMEROSTER_H
#define FEINGAMEROSTER_H

#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFEPopup;
class cFEShape;
class cFEText;

// Two tables: on the left the players who are in the game, on the right those who can come in. The
// manager picks a man on the left and then one on the right, and the change is made at once. The
// stamp says which change it is, and with it who is in the tables.
class cFEIngameRoster : public cFEMenuScreen {
public:
    cFEIngameRoster(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
    virtual bool OnButton4(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void Unk238();
    virtual void Unk240();
    virtual bool Unk248(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool Unk258(cFEElement* element, int cell, int row, int column);
    virtual void GetNextScreen(char* name);

private:
    // The change that the screen is for, in the order of the stamps.
    enum eKind {
        KIND_PINCH_HITTER,
        KIND_PINCH_RUNNER,
        KIND_BULLPEN,          // who warms up
        KIND_PITCHER,
        KIND_SWITCH_POSITIONS, // two men who are in the game
        KIND_FIELDER,          // anybody who bats, but no pitcher
        KIND_DOUBLE_SWITCH_1,  // a pitcher comes in for a batter
        KIND_DOUBLE_SWITCH_2,  // and a batter for the pitcher
        NUM_KINDS
    };

    // What the manager picks next.
    enum eStep {
        STEP_OUT,   // the man on the left
        STEP_IN,    // the man on the right
        STEP_SWITCH // the second man on the left, who switches with the first
    };

    enum { NUM_COLUMNS = 5 };

    // The parts that show the selected player.
    struct cParts {
        cFEText* mName;
        cFEShape* mFace;
        cFEGroup* mInfo;
    };

    static const unsigned short* GetHandText(int hand);

    // The tables.
    void SetUpTables();
    void SetName(cFEGridGroup* grid, int row, cPlayer* player);
    void SetSteals(cFEGridGroup* grid, int row, cPlayer* player);
    void SetSpeed(cFEGridGroup* grid, int row, cPlayer* player);
    void SetPosition(cFEGridGroup* grid, int row, cPlayer* player);
    void SetPitcherRole(cFEGridGroup* grid, int row, cPlayer* player);
    void SetLineupPosition(cFEGridGroup* grid, int row, cPlayer* player, cInGameTeam* team);
    void SetThrows(cFEGridGroup* grid, int row, cPlayer* player);
    void SetBats(cFEGridGroup* grid, int row, cPlayer* player);
    void SetBattingAverage(cFEGridGroup* grid, int row, cPlayer* player);
    void SetEarnedRunAverage(cFEGridGroup* grid, int row, cPlayer* player);
    void SetEmptyRow(cFEGridGroup* grid, int row, int textId);
    void ClearRows(cFEGridGroup* grid, int first, int end, int columnCount);
    void EnableRow(cFEGridGroup* grid, int row);
    void DisableRow(cFEGridGroup* grid, int row);
    // Whether a player of the club that is shown can play, or why not.
    int GetStatus(int playerID) {
        cInGameTeam* team = GetSceneAt(0)->mBackend->GetTeam(mSide);
        return team->GetPlayerStatus(team->FindRosterIndex(playerID, 1));
    }
    void FillLineup();
    void FillBench();

    // The boxes over the screen, and the buttons at the bottom.
    void ShowMessage();
    static bool MayLeaveMessage();
    static void OnMessageRead(int choice, cFEMenuScreen* owner);
    void CloseInfoBar();
    static void OnInfoBarClosed();
    void UpdateNavBar(bool infoBarOpen);

    // The change.
    bool CanChange();
    void MakeChange();
    void KeepFits(cPlayer* first, cPlayer* second);
    void AdjustRatings();
    void AdjustRating(cPlayer* player, int index);

    void SwitchSide();
    void FillTables();
    void StartOver();
    void PlaySound(int sound);

    // What is shown of the selected player.
    static int GetInfoPage(int side, int kind);
    void SetInfoPages();
    void ShowPitcherStats(cFEGridGroup* grid, cPlayer* player);
    void ShowBatterStats(cFEGridGroup* grid, cPlayer* player);
    void ShowPlayer(int playerID);

    cFEPopup* mPopup;               // 0x134
    cFENavBar* mNavBar;             // 0x138
    cFEPlayerInfoBar* mInfoBar;     // 0x13C
    int mStep;                      // 0x140 an eStep
    int mKind;                      // 0x144 an eKind
    cFEGridGroup* mLineup;          // 0x148 the table on the left
    cFEGridGroup* mBench;           // 0x14C the table on the right
    int mNoneCanLeave;              // 0x150 nobody on the left can be picked
    int mNoneCanEnter;              // 0x154 nobody on the right can be picked
    int mOut;                       // 0x158 who was picked on the left, 0 for nobody yet
    int mIn;                        // 0x15C and who comes for him
    int mFirstOut;                  // 0x160 the same for the first half of a double switch
    int mFirstIn;                   // 0x164
    int mSide;                      // 0x168 the club that is shown
    int mLineupPlayers[MAX_ROSTER_PLAYERS]; // 0x16C who is in each row, 0 for nobody
    int mBenchPlayers[MAX_ROSTER_PLAYERS];  // 0x1D0
    int mPlaysSounds;               // 0x234 always set
    cParts mParts;                  // 0x238
    cFEShape* mEarnedRunHeading;    // 0x244 for the bullpen and a new pitcher
};

#endif
