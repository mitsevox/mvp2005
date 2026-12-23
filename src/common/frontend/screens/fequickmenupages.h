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

// Leaves the quick menu for another screen.
void GoToMenu(const char* name, int side);

// A choice on one of the pages. scene and side are the game and the club of the player who opened
// the menu.
class cQuickCommand {
public:
    // Does what the choice says.
    virtual void Run(cTPScene* scene, int side) = 0;
    // Writes the words of the choice on its row.
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) = 0;
    // Whether it is on the page at all.
    virtual bool IsShown(cTPScene* scene, int side) { return true; }
    // Whether it can be picked.
    virtual bool IsEnabled(cTPScene* scene, int side) { return true; }
    // The player the choice is about, 0 for none.
    virtual int GetPlayer(int side) { return 0; }
};

// A choice for the club in the field.
class cQuickFieldingCommand : public cQuickCommand {
public:
    virtual bool IsShown(cTPScene* scene, int side) {
        return scene->GetRoster()->mState.GetFieldingSide() == side;
    }
};

// A choice for the club at bat.
class cQuickBattingCommand : public cQuickCommand {
public:
    virtual bool IsShown(cTPScene* scene, int side) {
        return scene->GetRoster()->GetBattingSide() == side;
    }
};

// Back to the game.
class cQuickBackCommand : public cQuickCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("BACK", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(9788); }
};

// Brings in one of the two pitchers in the bullpen, or tells him to stop warming up.
class cQuickBullpenCommand : public cQuickCommand {
public:
    enum eAction { BRING_IN, STOP_WARMING_UP };

    cQuickBullpenCommand(int action, int place) : mAction(action), mPlace(place) {}

    // Brings the pitcher in or lets him stop, and closes the menu.
    virtual void Run(cTPScene* scene, int side) {
        switch (mAction) {
        case BRING_IN:
            scene->mUnk700->SubstitutePlayer(side, GetPitcher(), scene->GetPlayer(kSlotPitcher), 0);
            break;
        case STOP_WARMING_UP:
            scene->mUnk700->StopWarmingUp(GetPitcher());
            break;
        }
        GoToMenu("BACK", side);
    }
    // The words have the pitcher's name in them.
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) {
        unsigned short label[100];
        unsigned short name[100];
        FormatPlayerName(name, GetPitcher(), FENAME_INITIAL);
        int textId = mAction == BRING_IN ? 9785 : 9786;
        USTR_sprintf(label, lbl_8061977C->GetText(textId), name);
        text->SetText(label);
    }
    // Nobody can be brought in while the club bats.
    virtual bool IsShown(cTPScene* scene, int side) {
        if (!GetPitcher())
            return false;
        if (mAction == BRING_IN && scene->GetRoster()->GetBattingSide() == side)
            return false;
        return true;
    }
    // Telling him to stop is always possible.
    virtual bool IsEnabled(cTPScene* scene, int side) {
        if (mAction == BRING_IN)
            return CanReplacePitcher(scene, side);
        return true;
    }
    // The bar shows the pitcher.
    virtual int GetPlayer(int side) { return GetPitcher()->GetRosterID(); }

private:
    // The pitcher the choice is about, 0 when nobody warms up in his place.
    cPlayer* GetPitcher() { return GetBullpenPitcher(mPlace); }

    int mAction; // 0x4 an eAction
    int mPlace;  // 0x8 which of the two pitchers
};

// Goes to the screen where a pitcher is told to warm up. There is room for two.
class cQuickWarmPitchersCommand : public cQuickCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("M_WARMPITCHERS", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(1281); }
    virtual bool IsShown(cTPScene* scene, int side) {
        return scene->mUnk700->GetBullpenPitcherCount(side) <= 1;
    }
};

// Goes to the screen for a new pitcher.
class cQuickPitcherSubCommand : public cQuickFieldingCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("M_PITCHERSUB", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(9768); }
    virtual bool IsEnabled(cTPScene* scene, int side) { return CanReplacePitcher(scene, side); }
};

// Sends the manager out to talk to the pitcher.
class cQuickVisitMoundCommand : public cQuickFieldingCommand {
public:
    virtual void Run(cTPScene* scene, int side) {
        scene->mUnk700->VisitMound(0);
        GoToMenu("BACK", side);
    }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(9778); }
    virtual bool IsEnabled(cTPScene* scene, int side) { return scene->mUnk700->CanVisitMound(); }
};

// Goes to the screen for a pinch hitter.
class cQuickPinchHitCommand : public cQuickBattingCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("M_PINCHHIT", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(9765); }
    virtual bool IsEnabled(cTPScene* scene, int side) { return CanPinchHit(scene, side); }
};

// Goes to the screen for a pinch runner.
class cQuickPinchRunCommand : public cQuickBattingCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("M_PINCHRUN", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(9766); }
    virtual bool IsEnabled(cTPScene* scene, int side) { return CanPinchRun(scene, side); }
};

// Goes to the screen where the fielders trade places.
class cQuickChangeDefenseCommand : public cQuickFieldingCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("M_CHANGEDEF", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(9790); }
};

// Goes to the screen for a new fielder.
class cQuickDefensiveSubCommand : public cQuickFieldingCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("M_DEFENSIVESUB", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) {
        text->SetTextId(20356);
    }
    virtual bool IsEnabled(cTPScene* scene, int side) { return HasHittersLeft(scene, side); }
};

// Goes to the screen where two players are replaced at once.
class cQuickDoubleSwitchCommand : public cQuickCommand {
public:
    virtual void Run(cTPScene* scene, int side) { GoToMenu("M_DOUBLESWITCH", side); }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) { text->SetTextId(9771); }
    virtual bool IsEnabled(cTPScene* scene, int side) { return CanDoubleSwitch(scene, side); }
};

// Sends the manager out to argue with the umpire.
class cQuickArgueCommand : public cQuickCommand {
public:
    virtual void Run(cTPScene* scene, int side) {
        scene->mUnk700->StartArgument(side, 1);
        GoToMenu("BACK", side);
    }
    virtual void SetLabel(cFETextButton* text, cTPScene* scene, int side) {
        text->SetTextId(23504);
    }
    virtual bool IsEnabled(cTPScene* scene, int side) { return scene->mUnk700->CanArgue(side); }
};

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
};

// How deep the outfielders stand.
class cQuickOutfieldDepthPage : public cQuickAlignmentPage {
public:
    cQuickOutfieldDepthPage() {}
    virtual ~cQuickOutfieldDepthPage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    virtual void OnEnter();
    virtual void Apply();
};

// Where the infielders stand.
class cQuickInfieldPage : public cQuickAlignmentPage {
public:
    cQuickInfieldPage() {}
    virtual ~cQuickInfieldPage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    virtual void Apply();
};

// What the infielders at the corners watch for besides.
class cQuickInfieldOverridePage : public cQuickAlignmentPage {
public:
    cQuickInfieldOverridePage() {}
    virtual ~cQuickInfieldOverridePage() {}

    virtual void Init(cFEQuickMenu* menu, cFEGroup* group);
    virtual void Apply();
};

#endif
