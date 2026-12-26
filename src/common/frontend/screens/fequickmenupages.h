// fequickmenupages.h: the pages of the quick menu (fequickmenu.h) and the choices on them. The names
// are ours (evidence.tsv).
#ifndef FEQUICKMENUPAGES_H
#define FEQUICKMENUPAGES_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include "realcore/realstd/ustr.h"

class cDefStrategyMgr;
class cFEQuickMenu;
class cQuickCommand;

// All the choices there are, as indexes into the ones the menu keeps.
enum eQuickCommand {
    QUICKCOMMAND_BACK,
    QUICKCOMMAND_BRING_IN_PITCHER_1,
    QUICKCOMMAND_BRING_IN_PITCHER_2,
    QUICKCOMMAND_STOP_PITCHER_1,
    QUICKCOMMAND_STOP_PITCHER_2,
    QUICKCOMMAND_WARM_PITCHERS,
    QUICKCOMMAND_PITCHER_SUB,
    QUICKCOMMAND_VISIT_MOUND,
    QUICKCOMMAND_PINCH_HIT,
    QUICKCOMMAND_PINCH_RUN,
    QUICKCOMMAND_CHANGE_DEFENSE,
    QUICKCOMMAND_DEFENSIVE_SUB,
    QUICKCOMMAND_DOUBLE_SWITCH,
    QUICKCOMMAND_ARGUE,
    NUM_QUICKCOMMANDS
};

// One page of the menu. By itself it is a page to look at: accept leaves the menu.
class cQuickMenuPage {
public:
    cQuickMenuPage();
    virtual ~cQuickMenuPage() {}

    // Takes the group of the layout that shows the page.
    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    // The player has turned to the page.
    virtual void OnEnter() = 0;
    virtual void OnUp();
    virtual void OnDown();
    virtual void OnAccept(cTPScene* scene, int side);
    // The club and the player whom the bar at the bottom shows for the selected row, 0 for nobody.
    virtual void GetShownPlayer(int* side, int* player) { *player = 0; }
    // Another row is selected.
    virtual void OnGridMove(cFEGridGroup* grid) {}
    // The pointer picks an element. Returns whether the page has used it.
    virtual bool OnPointer(cFEElement* element) { return false; }
    // Shows or hides the page.
    virtual void SetShown(bool shown) { mGroup->SetVisible(shown); }
    // Takes the rows.
    virtual void SetGrid(cFEGridGroup* grid) { mGrid = grid; }
    // Whether the rows light up under the pointer. This page has no use for it.
    virtual void SetFollowsPointer(int follows) {}

protected:
    cFEQuickMenu* mMenu; // 0x0
    cFEGroup* mGroup;    // 0x4
    cFEGridGroup* mGrid; // 0x8 the rows, 0 when the page has none
};

// A page with choices.
class cQuickCommandPage : public cQuickMenuPage {
public:
    cQuickCommandPage();

    virtual void OnAccept(cTPScene* scene, int side);
    virtual void GetShownPlayer(int* side, int* player);
    virtual bool OnPointer(cFEElement* element);
    virtual void SetGrid(cFEGridGroup* grid);
    // Whether the rows light up under the pointer.
    virtual void SetFollowsPointer(int follows) { mFollowsPointer = follows; }

protected:
    void Clear();
    // Puts a choice under the others when it is one for now.
    void AddCommand(int command);

private:
    enum { MAX_ROWS = 7 };

    int mCommands[MAX_ROWS]; // 0x10 an eQuickCommand for each row
    int mCount;              // 0x2C
    int mFollowsPointer;     // 0x30 rows light up under the pointer
};

// The batting order of a club.
class cQuickLineupPage : public cQuickMenuPage {
public:
    cQuickLineupPage() : mNextBatter(0) {}
    virtual ~cQuickLineupPage() {}

    virtual void OnEnter();
    virtual void GetShownPlayer(int* side, int* player);
    virtual void SetShown(bool shown);
    // The club on the page.
    virtual int GetSide();

private:
    void ShowColors();

    cPlayer* mNextBatter; // 0x10 stands on deck while the page is up; only for the club at bat
};

// The lineup of the player's own club.
class cQuickOwnLineupPage : public cQuickLineupPage {
public:
    // The same club as the menu's.
    virtual int GetSide() { return cQuickLineupPage::GetSide(); }
};

// The lineup of the other club.
class cQuickOtherLineupPage : public cQuickLineupPage {
public:
    // The club that the menu does not belong to.
    virtual int GetSide() { return !cQuickLineupPage::GetSide(); }
};

// The bullpen of the player's own club.
class cQuickBullpenPage : public cQuickCommandPage {
public:
    cQuickBullpenPage() {}
    virtual ~cQuickBullpenPage() {}

    virtual void OnEnter();
    virtual void SetShown(bool shown);
};

// The bullpen of the other club, only to look at.
class cQuickOtherBullpenPage : public cQuickMenuPage {
public:
    cQuickOtherBullpenPage() {}
    virtual ~cQuickOtherBullpenPage() {}

    virtual void OnEnter();
    virtual void SetShown(bool shown);
};

// The dugout of the player's own club: the changes that the manager can make.
class cQuickDugoutPage : public cQuickCommandPage {
public:
    cQuickDugoutPage() {}
    virtual ~cQuickDugoutPage() {}

    virtual void OnEnter();
    virtual void SetShown(bool shown);
};

// The dugout of the other club, only to look at.
class cQuickOtherDugoutPage : public cQuickMenuPage {
public:
    cQuickOtherDugoutPage() {}
    virtual ~cQuickOtherDugoutPage() {}

    virtual void OnEnter();
    virtual void SetShown(bool shown);
};

// A picture of the field with a button for each of the seven fielders whom the manager can move.
class cQuickDiamond {
public:
    cQuickDiamond()
        : mScaleX(0.0f), mScaleY(0.0f), mInfieldAlignment(0), mInfieldOverride(0),
          mOutfieldAlignment(0), mOutfieldDepth(0), mGroup(0) {}
    virtual ~cQuickDiamond() {}

    // Measures the picture.
    void Init(cFEGroup* group);
    // Each moves the buttons to where the fielders would stand.
    void SetOutfieldAlignment(int alignment);
    void SetOutfieldDepth(int depth);
    void SetInfieldAlignment(int alignment);
    void SetInfieldOverride(int override);
    // Takes what a club has chosen, and gives it what was chosen on the pages.
    void LoadAlignments(int side);
    void SaveAlignments(int side);
    void SetVisible(bool visible);

    int GetOutfieldAlignment() const { return mOutfieldAlignment; }

private:
    void PlaceFielders();

    enum { NUM_BUTTONS = 7 };

    float mX;               // 0x00 the picture
    float mY;               // 0x04
    float mWidth;           // 0x08
    float mHeight;          // 0x0C
    float mButtonWidth;     // 0x10
    float mButtonHeight;    // 0x14
    float mScaleX;          // 0x18 from inches on the field to the picture
    float mScaleY;          // 0x1C
    int mInfieldAlignment;  // 0x20 an eInfieldAlignment
    int mInfieldOverride;   // 0x24 an eInfieldOverride
    int mOutfieldAlignment; // 0x28 an eOutfieldAlignment
    int mOutfieldDepth;     // 0x2C an eOutfieldDepth
    cFEGroup* mGroup;       // 0x30

    static const int sFielderPositions[];
};

// A page that changes where the fielders stand, as soon as another row is selected.
class cQuickAlignmentPage : public cQuickMenuPage {
public:
    cQuickAlignmentPage() {}
    virtual ~cQuickAlignmentPage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    // Nothing changes until another row is selected.
    virtual void OnEnter() {}
    // Shows the choice of the row that is now selected.
    virtual void OnGridMove(cFEGridGroup* grid) {
        if (grid == mGrid)
            Apply();
    }
    virtual void SetShown(bool shown);
    // Shows the choice of the selected row on the picture.
    virtual void Apply() = 0;

protected:
    cDefStrategyMgr* mStrategy; // 0x10
    int mIsBatterRightHanded;   // 0x14 picks between the two alignments of a kind
};

// Where the outfielders stand from left to right.
class cQuickOutfieldPage : public cQuickAlignmentPage {
public:
    cQuickOutfieldPage() {}
    virtual ~cQuickOutfieldPage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    virtual void Apply();

private:
    static const int sOutfieldAlignments[][2];
};

// How deep the outfielders stand.
class cQuickOutfieldDepthPage : public cQuickAlignmentPage {
public:
    cQuickOutfieldDepthPage() {}
    virtual ~cQuickOutfieldDepthPage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    virtual void OnEnter();
    virtual void Apply();

private:
    static const int sOutfieldDepths[];
};

// Where the infielders stand.
class cQuickInfieldPage : public cQuickAlignmentPage {
public:
    cQuickInfieldPage() {}
    virtual ~cQuickInfieldPage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    virtual void Apply();

private:
    static const int sInfieldAlignments[][2];
};

// What the infielders at the corners watch for besides.
class cQuickInfieldOverridePage : public cQuickAlignmentPage {
public:
    cQuickInfieldOverridePage() {}
    virtual ~cQuickInfieldOverridePage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    virtual void Apply();

private:
    static const int sInfieldOverrides[][2];
};

#endif
