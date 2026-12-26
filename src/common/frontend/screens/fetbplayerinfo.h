// fetbplayerinfo.h: TBPLAYERINFO, one of the menu screens. The factory (0x800BCF98) builds
// cFETbPlayerInfo for that name.
#ifndef FETBPLAYERINFO_H
#define FETBPLAYERINFO_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShape;
class cFEShapeList;
class cFEText;

// The panel with the details of the player who is selected on a franchise screen: face, statistics
// and contract.
class cFETbPlayerInfo : public cFEMenuScreen {
public:
    cFETbPlayerInfo(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnExit();

    void Hide();
    // Shows or hides an element, if there is one.
    static void SetElementVisible(cFEElement* element, bool visible);
    void ShowPlayer(unsigned int player, bool isThisYear, int split, bool showsContract,
                    bool showsDemands, int showsOffers, bool usesMajors);

private:
    cFEText* mName;
    cFEShape* mFace;
    cFEGridGroup* mStats;
    cFEGroup* mContract;
    cFEGroup* mInfoGroup;
    cFEText* mContractInfo;
    cFEShapeList* mTeamLogo;
};

#endif
