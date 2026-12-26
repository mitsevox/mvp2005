// fefsimperatbat.h: FSIMPERATBAT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFsimperatbat for that name.
#ifndef FEFSIMPERATBAT_H
#define FEFSIMPERATBAT_H

#include "common/database/ingamedata/ingamestate.h"
#include "common/frontend/fescreen.h"

class cBackend;
class cFEPlayerInfoBar;
class cFEScreenAnim;
class cFEVScroll;
class cGameSettings;

// Simulates a game of the franchise one at bat after the other: the field, the batter against the
// pitcher, and the orders the user gives.
class cFEFsimperatbat : public cFEMenuScreen {
public:
    cFEFsimperatbat(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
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
    virtual void OnNavBar(int command, int pad);
    virtual void OnBeginFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    void SetMode(int mode);
    void PlayAtBat(int isPlayed, int offensePlay, int defensePlay);
    static void OnPopupClosed(int choice, cFEMenuScreen* owner);
    static void OnMessageClosed(int choice, cFEMenuScreen* owner);
    static void OnQuitAnswer(int choice, cFEMenuScreen* owner);
    static void OnUnavailableAnswer(int choice, cFEMenuScreen* owner);
    // The messages have to be answered.
    static bool MayNotLeave() { return false; }

private:
    enum {
        NUM_LINES_IN_VIEW = 10,
        NUM_SMALL_LINES = 3,
        MAX_TEXT = 9999, // letters of the text that is kept
        NUM_PIECES = 8,
        NUM_PLAYER_PIECES = 5
    };

    // What the user is doing.
    enum eMode { MODE_ORDERS, MODE_SUB_PITCHER, MODE_STEAL, MODE_GAME_OVER };

    // What is shown between the menus.
    enum eView { VIEW_STATISTICS, VIEW_RATINGS, VIEW_TEXT, NUM_VIEWS };

    // The runner that the user has told to steal, and the rows of that menu.
    enum eStealOrder { STEAL_NONE = -1, STEAL_SECOND, STEAL_THIRD, STEAL_HOME, STEAL_DOUBLE };

    enum eCommand { COMMAND_ACCEPT, COMMAND_BACK, COMMAND_PLAYER_INFO, COMMAND_VIEW };

    // What moves across the screen, and what is updated once it is there.
    enum ePieceKind { PIECE_FREE = -1, PIECE_GROUP, PIECE_TEXT, PIECE_PLAYER };
    enum { PIECE_NONE = -1, PIECE_SCORE, PIECE_OUTS };

    // The rows of the user's two menus.
    enum eBattingRow {
        BATTING_ROW_SWING_AWAY,
        BATTING_ROW_SACRIFICE_BUNT,
        BATTING_ROW_BUNT_FOR_HIT,
        BATTING_ROW_HIT_AND_RUN,
        BATTING_ROW_RUN_AND_HIT,
        BATTING_ROW_STEAL,
        BATTING_ROW_PINCH_HIT,
        BATTING_ROW_PINCH_RUN,
        BATTING_ROW_DEFENSIVE_SUB
    };
    enum ePitchingRow {
        PITCHING_ROW_PITCH,
        PITCHING_ROW_PITCH_AROUND,
        PITCHING_ROW_WALK,
        PITCHING_ROW_HIT,
        PITCHING_ROW_SUB_PITCHER,
        PITCHING_ROW_DEFENSIVE_SUB
    };

    // The runs, hits and errors of a club before the half inning that is on.
    struct Totals {
        int mRuns;
        int mHits;
        int mErrors;
    };

    struct Place {
        int mX;
        int mY;
    };

    // Who was on a base before the last at bat, and the runs they had scored in the game.
    struct Runner {
        int mPlayer;
        unsigned char mRosterIndex;
        int mRuns;
    };

    // A name, a cap or a player that moves from one place to another. A player goes from base to
    // base.
    struct Piece {
        int mKind; // an ePieceKind
        bool mIsActive;
        bool mFades;
        bool mHasUniform; // a player, in the cap and the jersey of a club
        bool mMakesSound;
        Place mFrom;
        Place mTo;
        int mFromBase;
        int mToBase;
        int mPlayer;
        float mTime; // seconds that are left
        cFEElement* mElement;
        cFEShapeList* mCap;
        cFEShapeList* mJersey;
        int mUpdates; // what changes once it is there
    };

    void ShowPitcher();
    void UpdateNavBar();

    // The text of what has happened.
    void AddText(unsigned short* text);
    void ShowText();
    void AddInningHeader();
    void AddInningTotals();
    void AddHalfInning();
    void AddRun(int player, int fromBase);
    void AddAdvance(int player, int fromBase, int toBase);
    void AddSteal(int player, int base);
    void AddRunnerOut(int player);
    void AddCaughtStealing(int player, int base);
    void AddSubstitution(int oldPlayer, int player);
    void AddAtBat();
    void AddSteals();
    void AddUnavailable(int status, int rosterIndex, int side);

    // What the last at bat came to.
    void ShowResult();
    void ShowBatter(int isNewInning);
    void RemoveRunners();
    void KeepTotals();
    void ShowScore();
    void ShowOuts();
    void MoveRunners(int isUnplayed);

    void UpdateStealMenu();
    void UpdateBattingMenu();
    void UpdatePitchingMenu();
    void UpdateCrowd();
    void CheerPlay();
    void ShowSides();
    void CheckLineup();
    void PinchHitForPitcher();

    // The moving pieces.
    void MovePlayer(int player, int fromBase, int toBase);
    void MoveElement(int fromX, int fromY, int toX, int toY, cFEElement* element, bool fades,
                     bool hasUniform, int updates);
    void UpdatePlayers();
    void UpdateElements();
    bool IsStill();
    void ShowRunner(int player, int base);
    void ResetPiece(int piece);
    void UpdateAfterMove(int updates);

    void ShowResults();
    void TellUnavailable(int isQuiet);
    void TellInjury(int rosterIndex);
    void TellEjection(int rosterIndex);
    void TellLineup();
    void Unk804983A8();
    void TakeText();
    void FreeText();
    int GetSelectedPitcher();
    void Unk80498580();
    void ReadManagerModeOptions();

    int mMode;         // 0x134 an eMode
    int mPreviousMode; // 0x138
    int mIsGameOver;   // 0x13C
    int mSidesChanged; // 0x140 the last at bat ended the half inning
    int mShowsResult;  // 0x144 what the last at bat came to is on the field
    int mIsResultOver; // 0x148 the scoreboard is gone again
    int mIsScoreShown; // 0x14C the line score of the whole game
    int mHasRunnerArrived; // 0x150
    int mIsQuiet;      // 0x154 the next move makes no sound
    int mIsBunt;       // 0x158 the user has ordered one
    unsigned int mTeam; // 0x15C the user's club
    int mEnergyWidth;  // 0x160 of a full bar in the table of pitchers
    int mRuns;         // 0x164 of the club at bat
    int mOuts;         // 0x168
    int mBatter;       // 0x16C
    int mHomeRuns;     // 0x170 the home club's runs
    int mAwayRuns;     // 0x174
    float mResultTime; // 0x178 seconds that the result stays
    float mCrowdIntensity; // 0x17C
    int mExcitement;   // 0x180 how loud the crowd cheers and sighs, 0 to 2
    int mBattingSide;  // 0x184 a TeamSide
    int mUserSide;     // 0x188
    int mView;         // 0x18C an eView
    int mStealOrder;   // 0x190 an eStealOrder
    int mBatterBase;   // 0x194 the base the batter reached on an error, or -1
    cFEPlayerInfoBar* mPlayerInfoBar; // 0x198
    cBackend* mGame;          // 0x19C
    cGameSettings* mSettings; // 0x1A0
    cInGameState* mState;     // 0x1A4
    cInGameTeam* mTeams[NUM_TEAM_SIDES]; // 0x1A8 by TeamSide
    Totals mTotals[NUM_TEAM_SIDES]; // 0x1B0
    cFEText* mResult;         // 0x1C8
    cFEText* mPlayByPlay;     // 0x1CC
    cFEText* mSmallPlayByPlay; // 0x1D0
    cFEText* mSizeCheck;      // 0x1D4 has the font of the text
    cFEGroup* mPitchingMenu;  // 0x1D8
    cFEGroup* mBattingMenu;   // 0x1DC
    cFEGroup* mStealMenu;     // 0x1E0
    cFEGroup* mPitcherGroup;  // 0x1E4
    cFEGroup* mMainGroup;     // 0x1E8
    cFEGroup* mBases;         // 0x1EC
    cFEGroup* mScoreGroup;    // 0x1F0
    cFEGroup* mLineScore;     // 0x1F4
    cFEGroup* mField;         // 0x1F8
    cFEGroup* mScoreboard;    // 0x1FC lights up for a home run
    cFEScreenAnim* mEnterAnim;     // 0x200
    cFEScreenAnim* mLeftInAnim;    // 0x204
    cFEScreenAnim* mLeftOutAnim;   // 0x208
    cFEScreenAnim* mRightInAnim;   // 0x20C
    cFEScreenAnim* mRightOutAnim;  // 0x210
    cFEScreenAnim* mNextInningAnim; // 0x214
    cFEScreenAnim* mGameOverAnim;  // 0x218
    cFEGridGroup* mPitcherGrid;    // 0x21C
    cFEShapeList* mHomeLogo;       // 0x220
    cFEShapeList* mAwayLogo;       // 0x224
    cFEShapeList* mRightTeam;      // 0x228
    cFEShapeList* mLeftTeam;       // 0x22C
    cFEText* mTitle;               // 0x230
    cFEShape* mTitlePlate;         // 0x234
    cFEText* mScores[NUM_TEAM_SIDES];  // 0x238 by TeamSide, like the next
    cFEGroup* mPlayers[NUM_TEAM_SIDES]; // 0x240
    cFEVScroll* mPlayScroll;       // 0x248
    int mPitchers[NUM_TEAM_SIDES]; // 0x24C who is shown
    Place mBattingPlace;           // 0x254 where the score says who bats and who pitches when the
    Place mPitchingPlace;          // 0x25C home club bats
    int mWasTold[NUM_TEAM_SIDES][MAX_ROSTER_PLAYERS]; // 0x264 the user knows that a player is out
    unsigned short* mText;         // 0x32C
    int mLineCount;                // 0x330
    int mInfoSide;                 // 0x334 the side of the bar that was in use last
    Runner mRunners[NUM_BASES];    // 0x338 by FieldBase
    Place mBasePlaces[NUM_BASES];  // 0x368 by FieldBase
    Piece mPieces[NUM_PIECES];     // 0x388
    cFEShapeList* mCaps[NUM_BASES]; // 0x5A8 of the players on the bases
    cFEShapeList* mJerseys[NUM_BASES]; // 0x5B8
};

#endif
