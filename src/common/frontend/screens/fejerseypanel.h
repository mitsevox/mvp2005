// fejerseypanel.h: the panel on which a side of a two-team screen picks what its club wears. It has
// no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FEJERSEYPANEL_H
#define FEJERSEYPANEL_H

#include "common/frontend/fepanel.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"

// The pictures of the club's uniforms between two arrows. The name of a picture ends in a letter
// for the uniform. Some have to be unlocked first. In progress.
class cFEJerseyPanel : public cFEPanel {
public:
    cFEJerseyPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEJerseyPanel();

    virtual void Update();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnBeginFrame();

    virtual void Attach(cFEScreen* screen, int isHome, unsigned int team);
    virtual void CloseBack();
    virtual void CloseForward();
    virtual void Open();
    virtual void SetReady();
    virtual void ClearReady();
    virtual void Refresh();

private:
    // The picture that shows. Its fourth letter says which uniform it is.
    const char* GetPicture() {
        int index = mJersey->GetIndex();
        return mJersey->GetTextureAt(index);
    }

    // Hides a uniform that is locked, or shows how to get it. Returns 1 for a locked one.
    int UpdateLock();
    void ShowJerseyName();
    // The picture of a uniform, 0 for the first.
    void SelectUniform(int uniform);

    cFEGroup* mGroup;
    int mUnk158;
    cFESpinGroup* mSpin;
    cFEShapeList* mJersey;
    cFEShape* mOldJersey;
    cFEShapeList* mLogo;
    cFEScreenAnim* mAnim;
    int mJerseyCount; // -1 before the first club
    int mTeamID;
    int mSide; // 0 for the home side
    int mBlocksAccept; // this panel is one of those that took the button to go on from the bar
    cFEShapeList* mTeamLogo;
    cFEText* mJerseyName;
};

#endif
