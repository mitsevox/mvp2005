// fefrightbar.h: FRIGHTBAR, one of the menu screens. The factory (0x800BCF98) builds cFEFRightBar
// for that name.
#ifndef FEFRIGHTBAR_H
#define FEFRIGHTBAR_H

#include "common/frontend/fescreen.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// The panel at the right of the franchise's main menu: the next games, the standings, the ratings
// of the manager or the owner, and what else the user turns to. In progress.
class cFEFRightBar : public cFEMenuScreen {
public:
    cFEFRightBar(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnTopBarChange(int value, int value2);
    virtual void OnBeginFrame();

    void SetUnk144(int value) { mUnk144 = value; }
    bool IsRegularSeason();
    bool IsOwner();
    cFEGroup* GetArt();
    cFEGroup* GetOtherArt();
    cFEGroup* GetOtherTop();

    void ShowPage();
    // Finds the pictures of the panel for an owner and for a manager; the one that fits the franchise
    // comes first.
    void FindArt();
    // Finds the top of the panel for an owner and for a manager; the one that fits the franchise comes
    // first.
    void FindTop();
    void ReadMeterWidth();
    // The list whose choice says which page of the panel is on show.
    cFETextList* GetPageList() {
        return Get("INFOMODE", true)
            ->AsSpinGroup()
            ->GetType(FEELEMENT_TEXT_LIST, true)
            ->AsTextList();
    }
    void ShowTeam();
    void ShowTodaysGame();
    void ShowUpcomingGames();
    void ShowTeamInfo();
    void ShowStandings();
    void ShowOwnerMoney();
    void ShowOwnerRating();
    bool UsesBudget();
    cFEGroup* GetTop();

private:
    // The pages of the panel.
    enum ePage {
        PAGE_TODAYS_GAME,
        PAGE_UPCOMING_GAMES,
        PAGE_TEAM_INFO,   // only with a budget, and not for an owner
        PAGE_STANDINGS,   // only before the playoffs
        PAGE_OWNER_MONEY, // the last two only for an owner
        PAGE_OWNER_RATING,
        PAGE_LAST = PAGE_OWNER_RATING
    };

    int mPage;         // 0x134
    int mUnk138;       // the page that was on show when the screen closed
    float mMeterWidth; // 0x13C
    int mLevel;        // 0x140 the level of the club on show
    int mUnk144;
    cFEGroup* mArt;
    cFEGroup* mOtherArt;
    cFEGroup* mTop;
    cFEGroup* mOtherTop;
};

#endif
