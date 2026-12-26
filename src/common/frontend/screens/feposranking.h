// feposranking.h: POSRANKING, one of the menu screens. The factory (0x800BCF98) builds
// cFEPosRanking for that name.
#ifndef FEPOSRANKING_H
#define FEPOSRANKING_H

#include "common/database/playerposition.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fescreen.h"

class cFENavBar;
class cFEPlayerInfoBar;

// A player on one of the two lists, and the level of the organization that he plays at.
class cRankedPlayer {
public:
    cRankedPlayer() { Clear(); }
    cRankedPlayer& operator=(const cRankedPlayer& other) {
        mPlayer = other.mPlayer;
        mLevel = other.mLevel;
        return *this;
    }

    bool operator==(const cRankedPlayer& other) const { return mPlayer == other.mPlayer; }

    unsigned int GetPlayer() const { return mPlayer; }
    bool IsEmpty() const { return mPlayer == 0; }
    int GetLevel() const { return mLevel; }
    void Clear() {
        mPlayer = 0;
        mLevel = kTeamLevelCount;
    }

    unsigned int mPlayer; // 0 for none
    int mLevel;           // a DatabaseTeamLevel, kTeamLevelCount for none
};

// Ranks the ten best players of the user's organization at each position. The left list is the
// ranking, the right one the players that can be put into it.
class cFEPosRanking : public cFEMenuScreen {
public:
    cFEPosRanking(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEPosRanking() {}

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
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
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    void SetActiveList(int list);
    void Refresh(int lists);
    static void OnInfoBarClosed();

    // Lights the list in use and the arrows that go with it.
    void LightActiveList();
    void ShowLists(int lists);
    int GetOtherList(int list);
    void ShowHeldPlayers();
    void DisableRankedPlayers();
    bool HasPlayer1();
    bool HasPlayer2();
    bool IsActivePlayerShown();

private:
    // The two lists, and what Refresh and ClearInfoBar take beside them.
    enum eList {
        LIST_NONE = -1,
        LIST_RANKING,
        LIST_ROSTER,
        LIST_BOTH,

        NUM_LISTS = LIST_BOTH
    };

    // What the buttons of the bar do.
    enum eCommand {
        COMMAND_HOLD,
        COMMAND_LET_GO,
        COMMAND_BACK,
        COMMAND_SWAP,
        COMMAND_CLOSE_GAP,
        COMMAND_REMOVE,
        COMMAND_ASSIGN
    };

    // What the choice over the right list shows.
    enum eRosterView {
        ROSTER_VIEW_POSITION, // the players of the position
        ROSTER_VIEW_ALL
    };

    enum {
        NUM_POSITIONS = 9,
        NUM_RANKS = 10,
        MAX_PLAYERS = 116
    };

    // What the user has chosen so far.
    struct cState {
        cState()
            : mActiveList(LIST_ROSTER), mRosterView(ROSTER_VIEW_POSITION), mHeldPlayer(-1),
              mHeldRank(-1), mPosition(POSITION_CATCHER) {}

        int mActiveList;
        int mRosterView;
        int mHeldPlayer; // the row of the right list that is held, -1 for none
        int mHeldRank;   // the same of the left list
        int mPosition;   // POSITION_CATCHER to POSITION_DESIGNATED_HITTER
    };

    // The players of the two lists.
    struct cLists {
        cLists() : mOrganization(0), mPlayerCount(0) {}

        unsigned int mOrganization;
        cRankedPlayer mRankings[NUM_POSITIONS][NUM_RANKS];
        cRankedPlayer mPlayers[MAX_PLAYERS];
        int mPlayerCount;
    };

    // The place of the position shown among the rankings.
    int GetPositionIndex() { return mState.mPosition - 1; }
    // Whether the selected and the held place of the ranking are two empty ones.
    bool AreBothEmpty() {
        return GetHeld(LIST_RANKING).IsEmpty() && GetSelected(LIST_RANKING).IsEmpty()
               && mState.mHeldRank != mGrids[LIST_RANKING]->GetRow();
    }
    // Whether the held player of the right list can go into the selected place, which is empty.
    bool CanFillSelected() {
        return GetSelected(LIST_RANKING).IsEmpty() && !GetHeld(LIST_ROSTER).IsEmpty();
    }
    // Whether there is anybody to swap in the ranking.
    bool CanSwap() {
        return !GetHeld(LIST_RANKING).IsEmpty() || !GetSelected(LIST_RANKING).IsEmpty();
    }
    // Whether the held player of the right list can take the place of the selected one.
    bool CanReplaceSelected() {
        return !GetHeld(LIST_ROSTER).IsEmpty() && !GetSelected(LIST_RANKING).IsEmpty();
    }
    // Whether the player selected in the right list is not ranked anywhere.
    bool IsSelectedPlayerFree() {
        return mGrids[LIST_ROSTER]->IsCellEnabled(mGrids[LIST_ROSTER]->GetRow(), 1);
    }
    // Whether the player selected in the right list can go into the held place, which is empty.
    bool CanFillHeld() {
        return mState.mHeldRank != -1 && GetHeld(LIST_RANKING).IsEmpty() && IsSelectedPlayerFree();
    }
    // Whether the player selected in the right list can take the place of the held one.
    bool CanReplaceHeld() {
        return !GetHeld(LIST_RANKING).IsEmpty() && !GetSelected(LIST_ROSTER).IsEmpty()
               && IsSelectedPlayerFree();
    }

    void UpdateNavBar();
    void ListPlayers();
    void SaveRankings();
    void LoadRankings();
    cRankedPlayer GetSelected(int list);
    cRankedPlayer GetHeld(int list);
    void CloseGap(int position);
    void UpdateInfoBar(int list);
    void ClearInfoBar(int lists);

    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mGrids[NUM_LISTS];
    cFESpinGroup* mSpins[NUM_LISTS];
    cState mState;
    cLists mLists;
};

#endif
