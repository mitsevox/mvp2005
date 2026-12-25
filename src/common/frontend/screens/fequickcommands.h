// fequickcommands.h: the choices on the pages of the quick menu (fequickmenupages.h). The names are
// ours (evidence.tsv).
#ifndef FEQUICKCOMMANDS_H
#define FEQUICKCOMMANDS_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include "realcore/realstd/ustr.h"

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

#endif
