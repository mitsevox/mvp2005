// febatpitchinfo.h: BATPITCHINFO, the card of a player beside the lineups. The factory builds it
// for that name (0x800BCF98), which gives the class its name.
#ifndef FEBATPITCHINFO_H
#define FEBATPITCHINFO_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEGroup;
class cFEShape;
class cFEShapeList;
class cFEText;

// Shows a player's face and club, and what the player can do: a pitcher's pitches and record, or a
// batter's hot zones, ratings and average.
class cFEBatPitchInfo : public cFEMenuScreen {
public:
    cFEBatPitchInfo(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();

    void Show(unsigned int player, int showFullName, int set, int isMajors, int asBatter);
    void Hide();

private:
    void Show(unsigned int player, int showFullName, int set, int isCareer, int isMajors,
              int asBatter);

    cFEText* mName;
    cFEShape* mFace;
    cFEShapeList* mLogo;
    cFEGridGroup* mPitcherInfo; // 0x140 how fresh the pitcher is, and the pitches
    cFEGridGroup* mPitcherStats;
    cFEGridGroup* mBatterInfo; // 0x148 the batter's ratings and hot zones
    cFEGridGroup* mBatterStats;
    cFEGroup* mZonesLeft; // 0x150 against a left-handed pitcher
    cFEGroup* mZonesRight;
    cFEGroup* mBatter;
    cFEGroup* mPitcher;
};

#endif
