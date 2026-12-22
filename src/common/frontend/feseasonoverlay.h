// feseasonoverlay.h: what the popups that play days of the season share. EA's name of the class is
// not known; the names are ours (evidence.tsv).
#ifndef FESEASONOVERLAY_H
#define FESEASONOVERLAY_H

#include "common/frontend/fepopup.h"

typedef void (*cFESeasonLeaveCallback)();

// Asks the user what to do when the season stops: a player is hurt or healthy again, another club
// offers a trade, the rosters are not good enough. The methods named by their slot each deal with
// one of the reasons. In progress.
class cFESeasonOverlay : public cFEOverlay {
public:
    cFESeasonOverlay(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
        : cFEOverlay(name, visible, enabled, x, y, width, height, layer) {
        mUnk2DC = 0;
        mPopup = 0;
        mUnk2E4 = 0;
        mUnk2E8 = 1;
        mUnk2EC = 0;
        mLeaveCallback = 0;
        mLastDays[0] = 0;
        mLastDays[1] = 0;
        mLastDays[2] = 0;
        mLastDays[3] = 0;
    }

    virtual ~cFESeasonOverlay() {}

    virtual void Init();

    virtual void Unk2E0();
    virtual void Unk2E8();
    virtual void Unk2F0();
    virtual void Unk2F8();
    virtual void Unk300();
    virtual void Unk308();
    virtual void Unk310();
    virtual void Unk318();
    virtual void Unk320();
    virtual void Unk328();
    virtual void Unk330();
    virtual void Unk338();
    virtual void Unk340();
    virtual void Unk348();
    virtual void Unk350();
    virtual void Unk358();
    virtual void Unk360();
    virtual void Unk368();
    virtual void Unk370();
    virtual void Unk378();
    virtual void Unk380(int stop);
    virtual void Unk388(int stop);
    virtual void Unk390(int stop);

    // Called when a part of the season is over, to go on to the screen that comes after it.
    void SetLeaveCallback(cFESeasonLeaveCallback callback) { mLeaveCallback = callback; }
    // Leaves for the screen REVIEWTRADE with the trade that another club offers.
    void ReviewTrade();
    int Unk800E8C3C(bool unk);
    int Unk800E8E18(bool unk);

protected:
    int mUnk2DC;
    cFEPopup* mPopup;
    int mUnk2E4;
    int mUnk2E8;
    int mUnk2EC;
    cFESeasonLeaveCallback mLeaveCallback; // 0x2F0
    int mLastDays[4]; // the last day of the season of each level
    int mUnk304;
    int mUnk308;
};

#endif
