// fetradeconfirm.h: TRADECONFIRM, one of the menu screens. The factory (0x800BCF98) builds
// cFETradeConfirm for that name.
#ifndef FETRADECONFIRM_H
#define FETRADECONFIRM_H

#include "common/frontend/fepopup.h"

class cFEGridGroup;
class cFEShapeList;
class cFETextList;

// The popup that shows a whole trade, up to three players from each club, and asks the user to
// agree.
class cFETradeConfirm : public cFEOverlay {
public:
    enum { MAX_PLAYERS = 3 };

    // The two sides of the picture.
    enum eSide {
        LEFT,
        RIGHT
    };

    // Whose idea the trade is.
    enum eTradeKind {
        TRADE_BY_USER,
        TRADE_BY_CPU
    };

    cFETradeConfirm(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFETradeConfirm() {}

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void Open();

    // Sets the popup up for a trade between two clubs. The callback gets 1 for yes, 0 for no and 2
    // for the third button.
    void Set(cFEMenuScreen* owner, int kind, cFEPopupCallback callback, unsigned int leftClub,
             unsigned int rightClub, int playerCount);
    // Shows a player whom one side gives away, with the team that he plays for now.
    void ShowPlayer(unsigned int player, int side, int row, unsigned int team);

private:
    void ShowClubs(unsigned int leftClub, unsigned int rightClub, int playerCount);
    bool IsUserPad(int pad);
    void Answer(int button);
    void ShowTotal(int side, unsigned short* text, float total);
    void ShowScreensBelow(bool visible);

    cFEGridGroup* mButtons; // 0x2DC
    int mKind;              // 0x2E0 an eTradeKind
    int mPad;               // 0x2E4 the controller that may answer, or -1 for any
    float mMeterWidth;      // 0x2E8 when it is full
    int mUnk2EC;
    int mUnk2F0;
    cFETextList* mLeftName; // 0x2F4
    cFETextList* mRightName;
    cFEShapeList* mLeftLogo; // 0x2FC
    cFEShapeList* mRightLogo;
    cFEGroup* mTrade; // 0x304 the arrangement for this number of players
    int mPlayerCount;
    unsigned int mLeftClub; // 0x30C
    unsigned int mRightClub;
    unsigned int mLeftTeams[MAX_PLAYERS]; // 0x314 what the players play for now
    unsigned int mRightTeams[MAX_PLAYERS];
    int mLeftSalary; // 0x32C what the players on the left earn together
    int mRightSalary;
    cFEPopupCallback mCallback; // 0x334
};

#endif
