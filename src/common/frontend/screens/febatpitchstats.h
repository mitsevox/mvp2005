// febatpitchstats.h: BATPITCHSTATS, a player's numbers in a small window. The factory builds it for
// that name (0x800BCF98), which gives the class its name.
#ifndef FEBATPITCHSTATS_H
#define FEBATPITCHSTATS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEGroup;
class cFEShape;
class cFEShapeList;
class cFEText;

// Shows a player's face and club above a column of a pitcher's or a batter's statistics.
class cFEBatPitchStats : public cFEMenuScreen {
public:
    cFEBatPitchStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void Init();

    void Show(unsigned int player, int showFullName, int set, int split, int asBatter);
    void ShowCareer(unsigned int player, int showFullName);
    void Hide();

private:
    void AddRow(cFEGridGroup* grid, int* row, int value);
    void Show(unsigned int player, int showFullName, int set, int split, int isCareer,
              int asBatter);

    cFEText* mName;
    cFEShape* mFace;
    cFEGridGroup* mPitcherStats;
    cFEGridGroup* mBatterStats;
    cFEGroup* mBatter;
    cFEGroup* mPitcher;
    cFEShapeList* mLogo;
};

#endif
