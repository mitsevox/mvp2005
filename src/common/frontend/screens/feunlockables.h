// feunlockables.h: UNLOCKABLES, one of the menu screens. The factory (0x800BCF98) builds
// cFEUnlockables for that name.
#ifndef FEUNLOCKABLES_H
#define FEUNLOCKABLES_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The shop where a profile spends its MVP Points on classic players, uniforms, teams and
// stadiums. The stamp says which of the four is on sale.
class cFEUnlockables : public cFEMenuScreen {
public:
    cFEUnlockables(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    static int FindStadium(int stadium);

private:
    enum eReward { REWARD_PLAYERS, REWARD_UNIFORMS, REWARD_TEAMS, REWARD_STADIUMS };

    void FillGrid();
    void UpdateNavBar();
    void ShowCredits();
    void ShowPictures();
    void ShowTooExpensive();
    // The box can only be left with its button.
    static bool MayNotLeave() { return false; }
    static void OnWarningRead(int choice, cFEMenuScreen* screen);
    bool HasWholeTeam(unsigned int team);

    int mReward;            // 0x134 an eReward
    cFEGroup* mUser;        // 0x138 who is shopping
    cFEText* mTitle;        // 0x13C
    cFEGroup* mUnlockTypes; // 0x140 the two layouts
    cFEGroup* mStadiums;    // 0x144 the layout for stadiums, with one large picture
    cFEGroup* mTheRest;     // 0x148 the layout for the others, with three pictures
    cFEGridGroup* mGrid;    // 0x14C the rewards
    int mProfile;           // 0x150
    int mUnk154;            // 0x154 unused

    // What the shop sells, one entry for each row of a list.
    static const int sUniformNames[];
    static const int sUniformTexts[];
    static const int sUniformKnown[];
    static const int sStadiumNames[];
    static const int sStadiumTexts[];
    static const int sStadiumNumbers[];
    static const int sStadiumKnown[];
    static const int sPlayerNames[];
    static const int sPlayerTexts[];
    static const int sUnusedPlayerTexts1[];
    static const int sUnusedPlayerTexts2[];
    static const int sPlayerKnown[];
    static const int sLegendNames[];
    static const int sLegendTexts[];
    static const int sLegendKnown[];
};

#endif
