#include "common/frontend/emailsubmenu.h"

#include "common/assetmanager/assetmanager.h"
#include "common/render/native_render_api.h"

#include <stdio.h>

extern bool gTestChampionMail; // the messages about champions come without a title won
extern bool gIncreaseSpam; // a letter from a fan comes with every game

// How many kinds of messages the page counts.
enum { kNumCategories = 16 };

// Draws the page and, beside its two lines, how many messages there are of each kind. The numbers
// are always 0: whatever counted the messages is gone.
void cEmailSubMenu::Update() {
    cMenuPages::Update();
    char text[100];
    int y = 110;
    int category;
    for (category = 0; category < kNumCategories / 2; ++category) {
        sprintf(text, "Cat%d: %d", category + 1, 0);
        gRenderManager->DrawTextAtPixel(150, y, text, 1, cAssetManager::kReservedFont);
        y += 20;
    }
    y = 110;
    for (; category < kNumCategories; ++category) {
        sprintf(text, "Cat%d: %d", category + 1, 0);
        gRenderManager->DrawTextAtPixel(440, y, text, 1, cAssetManager::kReservedFont);
        y += 20;
    }
    sprintf(text, "Total Emails: %d", 0);
    gRenderManager->DrawTextAtPixel(240, 350, text, 1, cAssetManager::kReservedFont);
}

// Shows the two switches as they are.
void cEmailSubMenu::Enter() {
    cMenuPages::Enter();
    mIncreaseSpam.SetValue(gIncreaseSpam);
    mTestChampionMail.SetValue(gTestChampionMail);
}

// Sets them to what the lines say.
void cEmailSubMenu::Leave() {
    gIncreaseSpam = mIncreaseSpam.GetValue();
    gTestChampionMail = mTestChampionMail.GetValue();
}

// Fills the page.
cEmailSubMenu::cEmailSubMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mIncreaseSpam("Increase Spam", false),
      mTestChampionMail("Test Champion Mail", false) {
    AddItem(&mIncreaseSpam);
    AddItem(&mTestChampionMail);
}
