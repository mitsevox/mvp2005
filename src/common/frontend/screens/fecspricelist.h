// fecspricelist.h: what the two screens share on which the owner sets prices. The factory
// (0x800BCF98) builds them for the name CSITEMPRICE.
#ifndef FECSPRICELIST_H
#define FECSPRICELIST_H

#include "common/frontend/fescreen.h"
#include "common/frontend/screens/fegraph.h"

class cFEGridGroup;
class cFENavBar;
class cFESpinGroup;
class cOwnerLedger;
class cOwnerPrices;
class cSeatingUpgrade;

// A list of goods with their prices. A box beside it helps to choose: it goes through six pages
// with the next opponent and with what was sold at the last games.
class cFECsPriceList : public cFEMenuScreen {
public:
    cFECsPriceList(cOwnerPrices* prices, const char* name, bool visible, bool enabled, int x, int y,
                   int width, int height, int layer);
    virtual ~cFECsPriceList() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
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

    virtual void SetUpGraph();
    virtual void FillGrid();
    virtual void UpdateNavBar();
    virtual void UpdateSelected();
    virtual void ShowPage();
    virtual void ShowNextGame();
    virtual void ShowSalesGraph(int item);
    virtual void ShowSales(int item);
    virtual void ShowMonth(int item);
    virtual void ChangePage(bool forward);
    virtual void RaisePrice(int item);
    virtual void LowerPrice(int item);
    // The key of the owner's club.
    virtual unsigned int GetTeam();
    // Turns off the rows of goods that nobody sells.
    virtual void EnableRows() = 0;
    // The account of the ledger that the goods bring money to.
    virtual int GetAccount() = 0;

protected:
    enum { COMMAND_BACK };
    enum {
        PAGE_NEXT_GAME,
        PAGE_LAST_GAMES,
        PAGE_LAST_GAMES_GRAPH,
        PAGE_OPPONENT_GAMES, // the last games against the next opponent
        PAGE_OPPONENT_GAMES_GRAPH,
        PAGE_MONTH,
        NUM_PAGES
    };
    enum { MAX_GAMES = 4 };

    // The next game of the club, or -1.
    int GetNextGame();
    // The club that comes for it, or 0, and its number.
    unsigned int GetNextOpponent();
    int GetNextOpponentID();
    int GetPercentSold(int item, int game);
    // Lists the last home games, or those against one club, and returns how many there are.
    int GetGames(int* games, unsigned int opponent, int count, bool newestFirst);

    cFEGridGroup* mGrid;
    cFEGroup* mPages;
    cFESpinGroup* mPageArrows;
    cFEGroup* mInfo;
    cFENavBar* mNavBar;
    int mPage;
    cFEBarGraph mGraph;
    cOwnerPrices* mPrices;
    cOwnerLedger* mLedger;
    cSeatingUpgrade* mSeats;
    int mSeatLevel;
};

#endif
