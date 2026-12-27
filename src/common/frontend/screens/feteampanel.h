// feteampanel.h: the panel on which a side of a two-team screen picks its club. It has no name in
// the game's data; ours is recorded in evidence.tsv.
#ifndef FETEAMPANEL_H
#define FETEAMPANEL_H

#include "common/frontend/fepanel.h"
#include "common/frontend/feshapelist.h"

class cFETextList;

// The logo, the name, the colours and the ratings of a club. One pair of arrows goes through the
// clubs, the other through the four levels. The new logo slides in over the old one.
class cFETeamPanel : public cFEPanel {
public:
    cFETeamPanel(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFETeamPanel() {}

    virtual void SetEnabled(bool enabled);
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
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnBeginFrame();

    virtual void Attach(cFEScreen* screen, int isHome, unsigned int team);
    virtual void CloseBack();
    virtual void CloseForward();
    virtual void Open();
    virtual void Refresh();

private:
    void AttachHome(cFEScreen* screen);
    void AttachAway(cFEScreen* screen);
    void AttachShared();
    void UpdateRatings();
    // Shows a club without the slide.
    void SelectTeam(unsigned int team);
    void SelectLeague(int league);
    void UpdateLeagueArrows();
    // The arrows next to the logo, for a side that a user has.
    void UpdateArrows();
    unsigned int GetSelectedTeam() { return mLogo->GetTeam(); }

    int mIsAttached;
    int mCanChangeTeam;
    int mCanChangeLeague;
    unsigned int mOldTeam;
    cFEGroup* mSide; // the half of the screen that belongs to the side
    cFEGroup* mLogos;
    cFEGroup* mInfo;
    cFEGroup* mNameGroup;
    cFEGroup* mRatings;
    cFEScreenAnim* mPreviousAnim;
    cFEScreenAnim* mNextAnim;
    cFEScreenAnim* mEnterAnim;
    cFEGroup* mArrows;
    cFESpinGroup* mLeagueSpin;
    cFESpinGroup* mTeamSpin;
    int mUnk190;
    cFEShapeList* mLogo;
    cFEShapeList* mOldLogo;
    cFEShapeList* mWordmark;
    cFETextList* mTeamName;
    cFEShapeList* mColorBar;
    cFEShapeList* mOldColorBar;
    cFEShapeList* mGradient;
};

#endif
