#include "common/frontend/screens/fecreateaplayer.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/bat.h"
#include "common/animation/animationnode.h"
#include "common/calendar.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/pitches.h"
#include "common/database/playerposition.h"
#include "common/database/season.h"
#include "common/frontend/febutton.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fetkeyboard.h"
#include "common/render/actorrenderclient.h"
#include "common/render/movieplayer.h"
#include "common/render/native_render_api.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Makes three numbers that share a total add up to it.
void ScaleDatabaseParts(int* first, int* second, int* third, int total);
// What a player is worth, in steps of the lowest salary.
int GetMarketSalarySteps(cDatabaseTableManager* manager, float overall, int age, int position);

// Whether the menus say if the drawn player wears a hat.
extern bool gOverrideHatDecision;

// Whether the drawn player wears a hat then.
extern bool gWearingHat;

// The two settings for the hat as they were before the screen changed them.
static bool sOldOverrideHat = false;
static bool sOldWearingHat = true;

// What the player next to the choices does for a line of a page, and where on the field. The
// lines of a page follow each other, and a line that is not listed has the one before it.
struct cCreatePlayerScript {
    int mPage; // eScriptPage
    int mRow;
    const char* mScript;
    int mFieldSlot; // ePlayerSlot
};

// The pages as the list of scripts counts them.
enum eScriptPage {
    SCRIPTPAGE_GENERAL,
    SCRIPTPAGE_APPEARANCE,
    SCRIPTPAGE_EQUIPMENT,
    SCRIPTPAGE_BATTER,
    SCRIPTPAGE_PITCHER,
    SCRIPTPAGE_BODY,
    SCRIPTPAGE_ZONES,
    SCRIPTPAGE_TENDENCIES
};

enum { NUM_SCRIPTS = 106 };
// The scripts themselves.
static const char* sRunningScript = "cpscript_running";
static const char* sFaceBackScript = "cpscript_faceback";
static const char* sFaceFrontScript = "cpscript_facefront";
static const char* sBattingScript = "cpscript_batting";
static const char* sPitchingScript = "cpscript_pitching";
static const char* sFacialScript = "cpscript_facial";
static const char* sBuntScript = "cpscript_bunt";
static const char* sBaserunningScript = "cpscript_baserunning";

static cCreatePlayerScript sScripts[NUM_SCRIPTS] = {
    {SCRIPTPAGE_GENERAL, 0, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 1, sFaceBackScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 2, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 3, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 4, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 5, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 6, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 7, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_GENERAL, 8, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_GENERAL, 9, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_GENERAL, 10, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_APPEARANCE, 0, sFaceBackScript, kSlotFirstBaseman},
    {SCRIPTPAGE_APPEARANCE, 1, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_APPEARANCE, 2, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_APPEARANCE, 3, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_APPEARANCE, 4, sFacialScript, kSlotFirstBaseman},
    {SCRIPTPAGE_APPEARANCE, 5, sFacialScript, kSlotFirstBaseman},
    {SCRIPTPAGE_APPEARANCE, 6, sFacialScript, kSlotFirstBaseman},
    {SCRIPTPAGE_APPEARANCE, 7, sFacialScript, kSlotFirstBaseman},
    {SCRIPTPAGE_EQUIPMENT, 0, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_EQUIPMENT, 1, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_EQUIPMENT, 2, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_EQUIPMENT, 3, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_EQUIPMENT, 4, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_EQUIPMENT, 5, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_EQUIPMENT, 6, sFacialScript, kSlotCatcher},
    {SCRIPTPAGE_EQUIPMENT, 7, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 0, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 1, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 2, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 3, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 4, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 5, sBuntScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 6, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_BATTER, 7, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BATTER, 8, sRunningScript, kSlotRunnerFirst},
    {SCRIPTPAGE_BATTER, 9, sBaserunningScript, kSlotRunnerFirst},
    {SCRIPTPAGE_BATTER, 10, sBaserunningScript, kSlotRunnerFirst},
    {SCRIPTPAGE_BATTER, 11, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BATTER, 12, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BATTER, 13, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BATTER, 14, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_PITCHER, 0, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 1, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 2, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 3, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 4, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 5, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 6, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 7, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 8, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 9, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 10, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 11, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 12, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 13, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 14, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 15, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 16, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 17, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 18, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 19, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 20, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 21, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 22, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 22, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 23, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_PITCHER, 24, sPitchingScript, kSlotPitcher},
    {SCRIPTPAGE_BODY, 0, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BODY, 1, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BODY, 2, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BODY, 3, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BODY, 4, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BODY, 5, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BODY, 6, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_BODY, 7, sFaceFrontScript, kSlotFirstBaseman},
    {SCRIPTPAGE_ZONES, 0, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 1, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 2, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 3, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 4, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 5, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 6, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 7, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_ZONES, 8, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 0, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 1, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 2, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 3, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 4, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 5, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 6, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 7, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 8, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 9, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 10, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 11, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 12, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 13, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 14, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 15, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 16, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 17, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 18, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 19, sBattingScript, kSlotBatter},
    {SCRIPTPAGE_TENDENCIES, 20, sBattingScript, kSlotBatter}
};

// How thick the bones of each part of the body are when its meter is empty, and how much is added
// until it is full.
static float sSmallestScales[] = {0.815f, 0.768f, 0.752f, 0.772f, 0.828f, 0.778f, 0.759f, 0.874f};
static float sScaleRanges[] = {
    1.296f - 0.815f, 1.193f - 0.768f, 1.385f - 0.752f, 1.397f - 0.772f,
    1.189f - 0.828f, 1.296f - 0.778f, 1.398f - 0.759f, 1.191f - 0.874f
};

// The same for a player whose body may be made as odd as one likes.
static float sSmallestFreeScales[] = {0.65f, 0.5f, 0.4f, 0.3f, 0.3f, 0.5f, 0.5f, 0.1f};
static float sFreeScaleRanges[] = {
    1.5f - 0.65f, 1.5f - 0.5f, 2.3f - 0.4f, 1.8f - 0.3f,
    1.8f - 0.3f, 1.5f - 0.5f, 1.5f - 0.5f, 2.0f - 0.1f
};

// How many frames the player stays hidden after a change, for the new pose to be there.
static int sHiddenFrames = 0;

// The batting stances and the deliveries, in the order of the lists.
enum { NUM_BATTING_STANCES = 66, NUM_DELIVERIES = 59 };
static const int sBattingStances[NUM_BATTING_STANCES] = {
    0, 27, 23, 1, 6, 2, 5, 4, 3, 61, 62, 63, 39, 20, 24, 59, 36, 42, 57, 65, 58, 32, 38, 29, 25,
    47, 33, 30, 16, 54, 15, 50, 51, 46, 18, 45, 17, 12, 49, 14, 55, 22, 7, 43, 37, 40, 48, 64,
    56, 10, 26, 13, 52, 8, 35, 21, 53, 19, 41, 9, 44, 11, 34, 60, 31, 28
};
static const int sDeliveries[NUM_DELIVERIES] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 24, 53, 54, 55, 14, 57, 35, 50, 33, 36, 19, 20, 42, 56, 51,
    12, 10, 46, 16, 25, 13, 47, 15, 40, 41, 39, 22, 18, 11, 27, 58, 49, 21, 44, 29, 45, 43, 30,
    48, 32, 17, 52, 37, 28, 23, 26, 31, 34, 38
};

// The pounds that the muscles of each part of the body add when its meter is full, for each build.
static const int sThinPartWeights[cFECreateaplayer::NUM_BODYPARTS] = {30, 30, 5, 1, 0, 7, 1, 1};
static const int sAveragePartWeights[cFECreateaplayer::NUM_BODYPARTS] = {30, 30, 7, 2, 0, 10, 1, 1};
static const int sHeavyPartWeights[cFECreateaplayer::NUM_BODYPARTS] = {25, 25, 7, 2, 0, 8, 1, 1};

// The body of the game's own that each build starts from.
static const int sBodyTypeProfiles[] = {26, 31, 36};

enum {
    SHORTEST_HEIGHT = 66,    // inches, the first of the list
    FIRST_SEASON = 2005,
    FIRST_BIRTH_YEAR = 1961, // the years a player can be born in when the season is the first
    LAST_BIRTH_YEAR = 1987,
    LEFT_HANDED_STANCE = 39, // the place of the one stance that only left-handed batters have
    LOWEST_SPEED = 36,       // the drawn player runs the slowest at this rating or less
    HIGHEST_SPEED = 99,      // and the fastest at this one
    LAYER_PLAYER = 1         // the layer of the scene that the player is drawn in
};

// Notes which of the players that can be created are free, and starts with everything closed.
cFECreateaplayer::cFECreateaplayer(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPositionSpin = 0;
    mSocksSpin = 0;
    mThrowsSpin = 0;
    mKind = PLAYER_WITH_PHOTO;
    mHasFreeBody = 0;
    mScene = 0;
    cDatabaseTableManager* database = gDatabase;
    for (int i = 0; i < NUM_CREATED_PLAYERS; i++) {
        mSlots[i].mPlayer = GetCreatedPlayerKey(i);
        mSlots[i].mIsFree =
            database->ReadAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, mSlots[i].mPlayer) == 1;
        mSlots[i].mHasNoTeam = database->GetPlayerTeam(mSlots[i].mPlayer) == 0;
    }
    for (int i = 0; i < NUM_PAGES; i++)
        mPages[i] = 0;
    for (int i = 0; i < NUM_METERS; i++)
        mMeters[i] = 0;
    mMeterStepX = 50.0f / 9.0f;
    mMeterStepY = 5.0f;
    mMeterX = 160.0f - mMeterStepX * SHORTEST_HEIGHT;
    mMeterY = 190.0f - mMeterStepY * SHORTEST_HEIGHT;
    mIsSaving = 0;
    mHasPitchMessage = 0;
    mFade = FADE_NONE;
    mBodySide = SIDE_BOTH;
    mGrid = 0;
}

// Stops the player before the scene goes, frees what was loaded for this screen and brings the
// logos of the menus back.
cFECreateaplayer::~cFECreateaplayer() {
    cPlayer* player = mScene->GetSinglePlayer();
    player->SetActions(0, 0);
    player->mNodes618[0]->StartState(0, 0.0f, 0);
    player->mNodes618[0]->SetPosing(0);
    player->mNodes618[0]->mPose->OnAnimationsReplaced();
    ReleaseAnimations();
    ReleaseCreatePlayerBuffer();
    gAssetManager->ReleaseTextureCaches();
    delete mScene;
    ReloadMenuLogos();
}

// Makes the scene that shows the player, and takes the pages, their lines and the meters.
void cFECreateaplayer::Init() {
    cFEMenuScreen::Init();
    mFieldSlot = kSlotFirstBaseman;
    mSwingX = 0.5f;
    mSwingY = 0.5f;
    mIsBunting = 0;
    mShownScript = 0;
    mWantedScript = 0;
    mPlayer = 0;
    ReleaseMenuLogos();
    LoadCreatePlayerBuffer();
    gAssetManager->MountModelArchives();
    if (!mScene) {
        cBackend* game = gGameStore->mGames[0];
        mScene = new ((cMemHeap*)0x100) cTPScene(game, 1, 10240, 0);
    }
    mScene->GetLayer(LAYER_PLAYER)->mClearFlags = EAGL::CLEAR_Z | EAGL::CLEAR_STENCIL;
    cPlayer* player = mScene->GetSinglePlayer();
    player->SetFieldSlot(kSlotOnDeck);
    mScene->GetLayer(LAYER_PLAYER)->mCameraView->SetTrackedActor(player);
    mScene->GetLayerCamera(LAYER_PLAYER)->RequestNamedCamera(1, "FECreateAPlayer");
    gAssetManager->SetActorLighting(0);

    mPages[PAGE_GENERAL] = Get("GENERAL", true)->AsGridGroup();
    mPages[PAGE_APPEARANCE] = Get("APPEARANCE", true)->AsGridGroup();
    mPages[PAGE_BODY] = Get("BODYBUILD", true)->AsGridGroup();
    mPages[PAGE_EQUIPMENT] = Get("EQUIPMENT", true)->AsGridGroup();
    mPages[PAGE_BATTER] = Get("BATTER/FIELDER", true)->AsGridGroup();
    mPages[PAGE_TENDENCIES] = Get("HITTENDANCY", true)->AsGridGroup();
    mPages[PAGE_ZONES_LEFT] = Get("HOTCOLDLEFTP", true)->AsGridGroup();
    mPages[PAGE_ZONES_RIGHT] = Get("HOTCOLDRIGHTP", true)->AsGridGroup();
    mPages[PAGE_PITCHER] = Get("PITCHER RATINGS", true)->AsGridGroup();
    mNameText = Get("NAMETX", true)->AsText();
    mWeightText = Get("WEIGHTTL", true)->AsTextList();
    mFirstNameButton = Get("FNAMETB", true)->AsTextButton();
    mLastNameButton = Get("LNAMETB", true)->AsTextButton();
    mBirthDayList = Get("BIRTHDATETL", true)->AsTextList();
    mBirthMonthList = Get("BIRTHMONTHTL", true)->AsTextList();
    mBirthYearList = Get("BIRTHYEARTL", true)->AsTextList();
    mPositionSpin = Get("FIRSTSG", true)->AsSpinGroup();
    mPositionList = mPositionSpin->Get("FIRSTTL", true)->AsTextList();
    mSecondPositionList = Get("SECONDTL", true)->AsTextList();
    mThrowsList = Get("THROWSTL", true)->AsTextList();
    mBatsList = Get("BATSTL", true)->AsTextList();
    mDittyList = Get("DITTYTL", true)->AsTextList();
    mDittyList->Clear();
    mDittyList->Add(16691, 0);
    mDittyList->Add(16692, 1);
    mDittyList->Add(16693, 2);
    mDittyList->Add(16694, 3);
    mDittyList->Add(16695, 4);
    mDittyList->Add(16696, 5);
    mDittyList->Add(16697, 6);
    mJerseyNumberList = Get("JERSEYNUMTL", true)->AsTextList();
    mHeightList = Get("HEIGHTTL", true)->AsTextList();
    mBodyTypeList = Get("BODYTYPETL", true)->AsTextList();
    mFaceList = Get("FACETL", true)->AsTextList();
    mHairColorList = Get("HAIRCOLORTL", true)->AsTextList();
    mHairStyleList = Get("HAIRSTYLETL", true)->AsTextList();
    mFacialHairList = Get("FACIALHAIRTL", true)->AsTextList();
    mBatColorList = Get("BATCOLORTL", true)->AsTextList();
    mGloveColorList = Get("GLOVECOLORTL", true)->AsTextList();
    mElbowGuardList = Get("ELBOWGUARDTL", true)->AsTextList();
    mShinGuardList = Get("SHINGUARDTL", true)->AsTextList();
    mWristBandList = Get("WRISTBANDTL", true)->AsTextList();
    mSocksList = Get("SOCKSTL", true)->AsTextList();
    mCatcherMaskList = Get("CATCHERMASKTL", true)->AsTextList();
    mBatGloveList = Get("BATGLOVETL", true)->AsTextList();
    mSocksList->Clear();
    mSocksList->Add(9707, 2);
    mSocksList->Add(9710, 0);
    mSocksList->Add(9709, 1);
    mStanceList = Get("BATSTANCETL", true)->AsTextList();
    mContactVsRightList = Get("CONTVRHPTL", true)->AsTextList();
    mContactVsLeftList = Get("CONTVLHPTL", true)->AsTextList();
    mPowerVsRightList = Get("POWERVRHPTL", true)->AsTextList();
    mPowerVsLeftList = Get("POWERVLHPTL", true)->AsTextList();
    mBuntingList = Get("BUNTINGTL", true)->AsTextList();
    mPlateDisciplineList = Get("PLATEDISCIPTL", true)->AsTextList();
    mDurabilityList = Get("DURABILITYTL", true)->AsTextList();
    mSpeedList = Get("SPEEDTL", true)->AsTextList();
    mStealingList = Get("STEALINGTL", true)->AsTextList();
    mBaserunningList = Get("BASERUNNINGTL", true)->AsTextList();
    mFieldingList = Get("FIELDINGTL", true)->AsTextList();
    mRangeList = Get("RANGETL", true)->AsTextList();
    mThrowStrengthList = Get("THROWSTRENGTHTL", true)->AsTextList();
    mThrowAccuracyList = Get("THROWACCURACYTL", true)->AsTextList();
    mStars = Get("STARS", true)->AsShapeList();
    mTakeFastballVsLeftList = Get("TAKEFBVLTL", true)->AsTextList();
    mTakeFastballVsRightList = Get("TAKEFBVRTL", true)->AsTextList();
    mMissFastballVsLeftList = Get("MISSFBVLTL", true)->AsTextList();
    mMissFastballVsRightList = Get("MISSFBVRTL", true)->AsTextList();
    mChaseFastballVsLeftList = Get("CHASEFBVLTL", true)->AsTextList();
    mChaseFastballVsRightList = Get("CHASEFBVRTL", true)->AsTextList();
    mTakeCurveballVsLeftList = Get("TAKECBVLTL", true)->AsTextList();
    mTakeCurveballVsRightList = Get("TAKECBVRTL", true)->AsTextList();
    mMissCurveballVsLeftList = Get("MISSCBVLTL", true)->AsTextList();
    mMissCurveballVsRightList = Get("MISSCBVRTL", true)->AsTextList();
    mChaseCurveballVsLeftList = Get("CHASECBVLTL", true)->AsTextList();
    mChaseCurveballVsRightList = Get("CHASECBVRTL", true)->AsTextList();
    mTakeSliderVsLeftList = Get("TAKESLIDERVLTL", true)->AsTextList();
    mTakeSliderVsRightList = Get("TAKESLIDERVRTL", true)->AsTextList();
    mMissSliderVsLeftList = Get("MISSSLIDERVLTL", true)->AsTextList();
    mMissSliderVsRightList = Get("MISSSLIDERVRTL", true)->AsTextList();
    mChaseSliderVsLeftList = Get("CHASESLIDERVLTL", true)->AsTextList();
    mChaseSliderVsRightList = Get("CHASESLIDERVRTL", true)->AsTextList();
    mZoneSpinsLeft[ZONE_TOP_LEFT] = mPages[PAGE_ZONES_LEFT]->Get("TOPLEFTSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_TOP] = mPages[PAGE_ZONES_LEFT]->Get("TOPSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_TOP_RIGHT] =
        mPages[PAGE_ZONES_LEFT]->Get("TOPRIGHTSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_LEFT] = mPages[PAGE_ZONES_LEFT]->Get("LEFTSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_CENTER] = mPages[PAGE_ZONES_LEFT]->Get("CENTERSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_RIGHT] = mPages[PAGE_ZONES_LEFT]->Get("RIGHTSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_BOTTOM_LEFT] =
        mPages[PAGE_ZONES_LEFT]->Get("BOTTOMLEFTSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_BOTTOM] = mPages[PAGE_ZONES_LEFT]->Get("BOTTOMSG", true)->AsSpinGroup();
    mZoneSpinsLeft[ZONE_BOTTOM_RIGHT] =
        mPages[PAGE_ZONES_LEFT]->Get("BOTTOMRIGHTSG", true)->AsSpinGroup();
    mZoneArtLeft = mPages[PAGE_ZONES_LEFT]->Get("HOTCOLDART", true)->AsGroup();
    mZoneSpinsRight[ZONE_TOP_LEFT] =
        mPages[PAGE_ZONES_RIGHT]->Get("TOPLEFTSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_TOP] = mPages[PAGE_ZONES_RIGHT]->Get("TOPSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_TOP_RIGHT] =
        mPages[PAGE_ZONES_RIGHT]->Get("TOPRIGHTSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_LEFT] = mPages[PAGE_ZONES_RIGHT]->Get("LEFTSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_CENTER] = mPages[PAGE_ZONES_RIGHT]->Get("CENTERSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_RIGHT] = mPages[PAGE_ZONES_RIGHT]->Get("RIGHTSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_BOTTOM_LEFT] =
        mPages[PAGE_ZONES_RIGHT]->Get("BOTTOMLEFTSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_BOTTOM] = mPages[PAGE_ZONES_RIGHT]->Get("BOTTOMSG", true)->AsSpinGroup();
    mZoneSpinsRight[ZONE_BOTTOM_RIGHT] =
        mPages[PAGE_ZONES_RIGHT]->Get("BOTTOMRIGHTSG", true)->AsSpinGroup();
    mZoneArtRight = mPages[PAGE_ZONES_RIGHT]->Get("HOTCOLDART", true)->AsGroup();
    mDeliveryList = Get("PITCHDELIVERYTL", true)->AsTextList();
    mStaminaList = Get("STAMINATL", true)->AsTextList();
    mPickoffMoveList = Get("PICKOFFMOVETL", true)->AsTextList();
    mFastballControlList = Get("FASTCONTROLTL", true)->AsTextList();
    mFastballVelocityList = Get("FASTVELOCITYTL", true)->AsTextList();
    mPitch2List = Get("PITCH2TL", true)->AsTextList();
    mPitch2MovementList = Get("PITCH2MOVETL", true)->AsTextList();
    mPitch2TrajectoryList = Get("PITCH2TRAJTL", true)->AsTextList();
    mPitch2ControlList = Get("PITCH2CONTROLTL", true)->AsTextList();
    mPitch2VelocityList = Get("PITCH2VELOCTL", true)->AsTextList();
    mPitch3List = Get("PITCH3TL", true)->AsTextList();
    mPitch3MovementList = Get("PITCH3MOVETL", true)->AsTextList();
    mPitch3TrajectoryList = Get("PITCH3TRAJTL", true)->AsTextList();
    mPitch3ControlList = Get("PITCH3CONTROLTL", true)->AsTextList();
    mPitch3VelocityList = Get("PITCH3VELOCTL", true)->AsTextList();
    mPitch4List = Get("PITCH4TL", true)->AsTextList();
    mPitch4MovementList = Get("PITCH4MOVETL", true)->AsTextList();
    mPitch4TrajectoryList = Get("PITCH4TRAJTL", true)->AsTextList();
    mPitch4ControlList = Get("PITCH4CONTROLTL", true)->AsTextList();
    mPitch4VelocityList = Get("PITCH4VELOCTL", true)->AsTextList();
    mPitch5List = Get("PITCH5TL", true)->AsTextList();
    mPitch5MovementList = Get("PITCH5MOVETL", true)->AsTextList();
    mPitch5TrajectoryList = Get("PITCH5TRAJTL", true)->AsTextList();
    mPitch5ControlList = Get("PITCH5CONTROLTL", true)->AsTextList();
    mPitch5VelocityList = Get("PITCH5VELOCTL", true)->AsTextList();
    RefillTextList(mPitch2List);
    RefillTextList(mPitch3List);
    RefillTextList(mPitch4List);
    RefillTextList(mPitch5List);
    mPitch2List->RemoveValue(PITCHTYPE_NONE);
    mPitch2List->RemoveValue(PITCH_FASTBALL);
    mPitch3List->RemoveValue(PITCH_FASTBALL);
    mPitch4List->RemoveValue(PITCH_FASTBALL);
    mPitch5List->RemoveValue(PITCH_FASTBALL);
    cFEGridGroup* body = mPages[PAGE_BODY];
    mMeters[METER_UPPER_BODY] = body->GetCell(0, 0)->GetPath("UPPERBODY/METER")->AsGroup();
    mMeters[METER_LOWER_BODY] = body->GetCell(1, 0)->GetPath("LOWERBODY/METER")->AsGroup();
    mMeters[METER_L_BICEPS] = body->GetCell(2, 0)->GetPath("BICEPS/LMETER")->AsGroup();
    mMeters[METER_R_BICEPS] = body->GetCell(2, 0)->GetPath("BICEPS/RMETER")->AsGroup();
    mMeters[METER_L_FOREARM] = body->GetCell(3, 0)->GetPath("FOREARMS/LMETER")->AsGroup();
    mMeters[METER_R_FOREARM] = body->GetCell(3, 0)->GetPath("FOREARMS/RMETER")->AsGroup();
    mMeters[METER_L_WRIST] = body->GetCell(4, 0)->GetPath("WRISTS/LMETER")->AsGroup();
    mMeters[METER_R_WRIST] = body->GetCell(4, 0)->GetPath("WRISTS/RMETER")->AsGroup();
    mMeters[METER_L_THIGH] = body->GetCell(5, 0)->GetPath("THIGHS/LMETER")->AsGroup();
    mMeters[METER_R_THIGH] = body->GetCell(5, 0)->GetPath("THIGHS/RMETER")->AsGroup();
    mMeters[METER_L_SHIN] = body->GetCell(6, 0)->GetPath("SHINS/LMETER")->AsGroup();
    mMeters[METER_R_SHIN] = body->GetCell(6, 0)->GetPath("SHINS/RMETER")->AsGroup();
    mMeters[METER_L_FOOT] = body->GetCell(7, 0)->GetPath("FEET/LMETER")->AsGroup();
    mMeters[METER_R_FOOT] = body->GetCell(7, 0)->GetPath("FEET/RMETER")->AsGroup();

    for (int i = 0; i < NUM_SCALED_BONES; i++)
        mBoneScales[i] = 0.0f;
    mAttribSpin = Get("ATTRIBSG", true)->AsSpinGroup();
    mBodyTypeSpin = Get("BODYTYPESG", true)->AsSpinGroup();
    mSocksSpin = Get("SOCKSSG", true)->AsSpinGroup();
    mThrowsSpin = mPages[PAGE_GENERAL]->GetPath("X0Y7/SG1")->AsSpinGroup();
    mGrid = mPages[PAGE_GENERAL];
    mPage = PAGE_GENERAL;
    mShownPitches[0] = PITCH_CHANGEUP;
    mThrows = mThrowsList->GetIndex();
    SetUpPitch(mPitch2VelocityList, mPitch2List->GetValue(), mPitch2ControlList,
               mPitch2MovementList, &mPitches[0].mTrajectory, mPitch2TrajectoryList);
    mShownPitches[1] = PITCHTYPE_NONE;
    mShownPitches[2] = PITCHTYPE_NONE;
    mShownPitches[3] = PITCHTYPE_NONE;
    mDelivery = 0;
    mStance = 0;
}

// Lets the scene draw again, puts the settings for the hat back and frees what OnEnter loaded.
void cFECreateaplayer::OnExit() {
    mScene->GetLayer(LAYER_PLAYER)->mVisible = 1;
    gOverrideHatDecision = sOldOverrideHat;
    gWearingHat = sOldWearingHat;
    cFEMenuScreen::OnExit();
    cTunablesList::Get()->ClearSecondary();
    gAssetManager->ClearTextureCaches();
    gAssetManager->UnmountModelArchives();
}

// Fills the lists, then shows the player that is edited, or a new one that is average in everything
// and plays first base. The player wears the uniform of the club, or one of any club without one.
void cFECreateaplayer::OnEnter() {
    MEM_validateclasses();
    sOldOverrideHat = gOverrideHatDecision;
    sOldWearingHat = gWearingHat;
    MarkAnimModelsChanged();
    float firstYear = FIRST_BIRTH_YEAR;
    float lastYear = LAST_BIRTH_YEAR;
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6668);
    mNavBar->AddAt(1, 0, 14600, COMMAND_TYPE_NAME);
    mNavBar->AddAt(3, 4, 14535, COMMAND_SAVE);
    cFEManager::Get()->SetUnusedMenuFlag(false);
    cMoviePlayer::Get()->Close();
    gAssetManager->AllocateTextureCaches(1);
    cTunablesList::Get()->LoadSecondary("script_createaplayer.txt");
    mKeyboard = (cFETKeyboard*)cFEManager::Get()->FindScreen("TKEYBOARD");
    mKeyboard->SetMaxLength(MAX_FIRST_NAME);
    mKeyboard->SetDoneCallback(OnFirstNameTyped);
    mKeyboard->SetCancelCallback(OnKeyboardClosed);
    mKeyboard->SetEnabled(false);
    mKeyboard->SetVisible(false);
    SetEnabled(true);
    SetVisible(true);
    for (int i = 0; i < NUM_PAGES; i++) {
        mPages[i]->Init();
        mPages[i]->SetHighlighted(true);
        mPages[i]->SetVisible(false);
        mPages[i]->SetEnabled(false);
    }
    mPages[PAGE_GENERAL]->SetVisible(true);
    mPages[PAGE_GENERAL]->SetEnabled(true);
    if (cFESettings::Get()->IsFranchise()) {
        int year = GetDayDate(cSeason::Get()->GetCurrentDay()).year;
        if (year < FIRST_SEASON)
            year = FIRST_SEASON;
        firstYear += year - FIRST_SEASON;
        lastYear += year - FIRST_SEASON;
    }
    mBirthYearList->SetRange(firstYear, lastYear, 1.0f, "%.0f");
    mJerseyNumberList->SetRange(0.0f, 99.0f, 1.0f, "%.0f");
    mFaceList->SetRange(1.0f, 15.0f, 1.0f, "%.0f");
    mHairColorList->SetRange(1.0f, 7.0f, 1.0f, "%.0f");
    mHairStyleList->SetRange(1.0f, 10.0f, 1.0f, "%.0f");
    mFacialHairList->SetRange(1.0f, 8.0f, 1.0f, "%.0f");
    mBatColorList->SetRange(1.0f, 8.0f, 1.0f, "%.0f");
    mGloveColorList->SetRange(1.0f, 5.0f, 1.0f, "%.0f");
    mCatcherMaskList->SetRange(1.0f, 2.0f, 1.0f, "%.0f");
    FillEquipmentList(mShinGuardList, 2);
    FillEquipmentList(mElbowGuardList, 3);
    FillEquipmentList(mWristBandList, 6);
    mBatGloveList->Clear();
    mBatGloveList->Add(1003, 0);
    mBatGloveList->Add(1002, 1);
    for (int i = 0; i < mHeightList->GetCount(); i++)
        mHeightList->SetValueAt(i, i + SHORTEST_HEIGHT);
    unsigned int team = 0;
    mBodyTypeList->SetIndex(BODYTYPE_AVERAGE);
    mContactVsRightList->SetRange(0.0f, 100.0f, 1.0f, "%.0f");
    mContactVsLeftList->SetRange(0.0f, 100.0f, 1.0f, "%.0f");
    mPowerVsRightList->SetRange(0.0f, 100.0f, 1.0f, "%.0f");
    mPowerVsLeftList->SetRange(0.0f, 100.0f, 1.0f, "%.0f");
    FillTextList35C(mBuntingList);
    FillTextList35C(mPlateDisciplineList);
    FillTextList35C(mDurabilityList);
    mSpeedList->SetRange(0.0f, 99.0f, 1.0f, "%.0f");
    FillTextList35C(mStealingList);
    FillTextList35C(mBaserunningList);
    FillTextList35C(mFieldingList);
    FillTextList35C(mRangeList);
    FillTextList35C(mThrowStrengthList);
    FillTextList35C(mThrowAccuracyList);
    FillTextList35C(mTakeFastballVsLeftList);
    FillTextList35C(mTakeFastballVsRightList);
    FillTextList35C(mMissFastballVsLeftList);
    FillTextList35C(mMissFastballVsRightList);
    FillTextList35C(mChaseFastballVsLeftList);
    FillTextList35C(mChaseFastballVsRightList);
    FillTextList35C(mTakeCurveballVsLeftList);
    FillTextList35C(mTakeCurveballVsRightList);
    FillTextList35C(mMissCurveballVsLeftList);
    FillTextList35C(mMissCurveballVsRightList);
    FillTextList35C(mChaseCurveballVsLeftList);
    FillTextList35C(mChaseCurveballVsRightList);
    FillTextList35C(mTakeSliderVsLeftList);
    FillTextList35C(mTakeSliderVsRightList);
    FillTextList35C(mMissSliderVsLeftList);
    FillTextList35C(mMissSliderVsRightList);
    FillTextList35C(mChaseSliderVsLeftList);
    FillTextList35C(mChaseSliderVsRightList);
    mStaminaList->SetRange(1.0f, 99.0f, 1.0f, "%.0f");
    FillTextList35C(mPickoffMoveList);
    mFastballControlList->SetRange(0.0f, 100.0f, 1.0f, "%.0f");
    mFastballVelocityList->SetRange(77.0f, 101.0f, 1.0f, "%.0f");
    mPitch2List->SetIndex(0);
    FillTextList35C(mPitch2MovementList);
    mPitch2ControlList->SetRange(0.0f, 100.0f, 1.0f, "%.0f");
    mPitch2VelocityList->SetRange(53.0f, 86.0f, 1.0f, "%.0f");

    if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER) {
        cDatabaseTableManager* database = gDatabase;
        int player = cFESettings::Get()->mData.mEditedPlayer;
        int i = 0;
        for (i = 0; i < NUM_CREATED_PLAYERS; i++) {
            if (player == GetCreatedPlayerKey(i))
                break;
        }
        if (i < NUM_CREATED_PLAYERS)
            SetPlayer(PLAYER_CREATED, player);
        else if (database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PHOTO, player) == 1)
            SetPlayer(PLAYER_WITH_PHOTO, player);
        else
            SetPlayer(PLAYER_WITHOUT_PHOTO, player);
    } else {
        int used = 0;
        for (int i = 0; i < NUM_CREATED_PLAYERS; i++) {
            if (!mSlots[i].mIsFree)
                used++;
        }
        if (used == NUM_CREATED_PLAYERS) {
            ShowMessage(MESSAGE_NO_ROOM);
            mNavBar->Remove(4);
        }
        SetPlayer(PLAYER_CREATED, 0);
    }

    mThrows = mThrowsList->GetIndex();
    if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER) {
        cDatabaseTableManager* database = gDatabase;
        unsigned int player = cFESettings::Get()->mData.mEditedPlayer;
        char firstName[16];
        char lastName[16];
        char name[20];
        mNavBar->AddAt(3, 4, 6666, COMMAND_SAVE);
        GetPath("TITLESLIDE/CREATE")->SetVisible(false);
        GetPath("TITLESLIDE/EDIT")->SetVisible(true);
        mSalary = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player);
        database->ReadAuxiliaryTextByKey(PLAYER_FIRST_NAME, player, firstName);
        database->ReadAuxiliaryTextByKey(PLAYER_LAST_NAME, player, lastName);
        mFirstNameButton->SetText(firstName);
        name[0] = firstName[0];
        name[1] = '.';
        database->ReadAuxiliaryTextByKey(PLAYER_LAST_NAME, player, lastName);
        mLastNameButton->SetText(lastName);
        int end = 2;
        for (int i = 0; i < 15; i++)
            name[end++] = lastName[i];
        mNameText->SetText(name);
        float year = database->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_YEAR, player);
        mBirthYearList->SetNumber(year);
        int month = (int)database->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_MONTH, player) - 1;
        mBirthMonthList->SetIndex(month);
        float days = GetDaysInMonth(month, (int)year);
        mBirthDayList->SetRange(1.0f, days, 1.0f, "%.0f");
        float day = database->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_DAY, player);
        mBirthDayList->SetNumber(day);
        if (mKind == PLAYER_WITH_PHOTO) {
            mPages[PAGE_GENERAL]->Get("BIRTHDATESG", true)->SetEnabled(false);
            mPages[PAGE_GENERAL]->Get("BIRTHMONTHSG", true)->SetEnabled(false);
            mPages[PAGE_GENERAL]->Get("BIRTHYEARSG", true)->SetEnabled(false);
        }
        if (mKind == PLAYER_WITH_PHOTO) {
            mFirstNameButton->SetEnabled(false);
            mLastNameButton->SetEnabled(false);
        }
        int position = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        FillPositions(position);
        FillSecondPositions(
            position, database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player));
        int throws = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, player);
        mThrowsList->SetIndex(throws);
        mThrows = mThrowsList->GetIndex();
        int bats = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATS, player);
        mBatsList->SetIndex(bats);
        int ditty = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_DITTY, player);
        mDittyList->SelectValue(ditty);
        float jerseyNumber = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_JERSEYNUM, player);
        mJerseyNumberList->SetNumber(jerseyNumber);
        int height = (int)database->ReadAuxiliaryFloatByKey(PLAYER_HEIGHT, player);
        mHeightList->SelectValue(height);
        mWeight = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_WEIGHT, player) + 100;
        UpdateWeight();
        int bodyType = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BODYTYPE, player);
        if (mKind == PLAYER_WITH_PHOTO || mKind == PLAYER_WITHOUT_PHOTO)
            bodyType = cPlayer::GetBodyType(
                gDatabase->ReadAuxiliaryIntByKey(PLAYERATTRIB_BONEPROFILE, player));
        mBodyTypeList->SetIndex(bodyType);
        if (mKind != PLAYER_WITH_PHOTO) {
            float face = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_FACE, player);
            mFaceList->SetNumber((int)face - (GENERIC_FACE - 1));
        }
        if (mKind != PLAYER_CREATED) {
            mPages[PAGE_APPEARANCE]->Get("HEIGHTSG", true)->SetEnabled(false);
            mBodyTypeSpin->SetEnabled(false);
            if (mKind == PLAYER_WITH_PHOTO) {
                cPlayerAppearance* appearance = &mScene->GetSinglePlayer()->mAppearance;
                appearance->mFace = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_FACE, player);
                mPages[PAGE_APPEARANCE]->Get("FACESG", true)->SetEnabled(false);
            }
        }
        team = database->GetPlayerTeam(player);
        float hairColor = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_HAIRCOLOUR, player);
        mHairColorList->SetNumber(hairColor + 1.0f);
        float hairStyle = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_HAIRSTYLE, player);
        mHairStyleList->SetNumber(hairStyle + 1.0f);
        float facialHair = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_FACIALHAIR, player);
        mFacialHairList->SetNumber(facialHair + 1.0f);
        if (mKind == PLAYER_CREATED) {
            SetFreeBody(player);
            LoadBody(player);
        }
        float batColor = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATCOLOUR, player);
        mBatColorList->SetNumber(batColor + 1.0f);
        float gloveColor = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_FIELDGLOVECOLOUR, player);
        mGloveColorList->SetNumber(gloveColor + 1.0f);
        int elbowGuard = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_ELBOWGUARD, player);
        mElbowGuardList->SelectValue(elbowGuard);
        int shinGuard = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SHINGUARD, player);
        mShinGuardList->SelectValue(shinGuard);
        int wristBand = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_WRISTBAND, player);
        mWristBandList->SelectValue(wristBand);
        int socks = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SOCKS, player);
        mSocksList->SelectValue(socks);
        float catcherMask = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CATCHERMASK, player);
        mCatcherMaskList->SetNumber(catcherMask + 1.0f);
        int batGlove = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATGLOVE, player);
        mBatGloveList->SelectValue(batGlove);

        int stance = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATTINGSTANCE, player);
        int i = 0;
        int place = 0;
        for (i = 0; i < NUM_BATTING_STANCES; i++) {
            if (stance == sBattingStances[i]) {
                place = i;
                break;
            }
        }
        mStanceList->SetIndex(place);
        float contactVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_RIGHT);
        mContactVsRightList->SetNumber(contactVsRight);
        float contactVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_LEFT);
        mContactVsLeftList->SetNumber(contactVsLeft);
        float powerVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_RIGHT);
        mPowerVsRightList->SetNumber(powerVsRight);
        float powerVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_LEFT);
        mPowerVsLeftList->SetNumber(powerVsLeft);
        int bunting = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BUNTING, player);
        mBuntingList->SelectValue(bunting);
        int plateDiscipline = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PLATEDISCIPLINE, player);
        mPlateDisciplineList->SelectValue(plateDiscipline);
        int durability = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_DURABILITY, player);
        mDurabilityList->SelectValue(durability);
        float speed = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SPEED, player);
        mSpeedList->SetNumber(speed);
        int stealing = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_STEALING_AGGRESSIVE, player);
        mStealingList->SelectValue(stealing);
        int baserunning = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BASERUNNING, player);
        mBaserunningList->SelectValue(baserunning);
        int fielding = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_FIELDING, player);
        mFieldingList->SelectValue(fielding);
        int range = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_RANGE, player);
        mRangeList->SelectValue(range);
        int throwStrength = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWSTRENGTH, player);
        mThrowStrengthList->SelectValue(throwStrength);
        int throwAccuracy = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWACCURACY, player);
        mThrowAccuracyList->SelectValue(throwAccuracy);
        int starPower = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
        mStars->SetIndex(starPower);
        int takeFastballVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_TAKEFB, player, SPLIT_LEFT);
        mTakeFastballVsLeftList->SelectValue(takeFastballVsLeft);
        int takeFastballVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_TAKEFB, player, SPLIT_RIGHT);
        mTakeFastballVsRightList->SelectValue(takeFastballVsRight);
        int missFastballVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_MISSFB, player, SPLIT_LEFT);
        mMissFastballVsLeftList->SelectValue(missFastballVsLeft);
        int missFastballVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_MISSFB, player, SPLIT_RIGHT);
        mMissFastballVsRightList->SelectValue(missFastballVsRight);
        int chaseFastballVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CHASEFB, player, SPLIT_LEFT);
        mChaseFastballVsLeftList->SelectValue(chaseFastballVsLeft);
        int chaseFastballVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CHASEFB, player, SPLIT_RIGHT);
        mChaseFastballVsRightList->SelectValue(chaseFastballVsRight);
        int takeCurveballVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_TAKESLOWBREAK, player, SPLIT_LEFT);
        mTakeCurveballVsLeftList->SelectValue(takeCurveballVsLeft);
        int takeCurveballVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_TAKESLOWBREAK, player, SPLIT_RIGHT);
        mTakeCurveballVsRightList->SelectValue(takeCurveballVsRight);
        int missCurveballVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_MISSSLOWBREAK, player, SPLIT_LEFT);
        mMissCurveballVsLeftList->SelectValue(missCurveballVsLeft);
        int missCurveballVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_MISSSLOWBREAK, player, SPLIT_RIGHT);
        mMissCurveballVsRightList->SelectValue(missCurveballVsRight);
        int chaseCurveballVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CHASESLOWBREAK, player, SPLIT_LEFT);
        mChaseCurveballVsLeftList->SelectValue(chaseCurveballVsLeft);
        int chaseCurveballVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CHASESLOWBREAK, player, SPLIT_RIGHT);
        mChaseCurveballVsRightList->SelectValue(chaseCurveballVsRight);
        int takeSliderVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_TAKEHARDBREAK, player, SPLIT_LEFT);
        mTakeSliderVsLeftList->SelectValue(takeSliderVsLeft);
        int takeSliderVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_TAKEHARDBREAK, player, SPLIT_RIGHT);
        mTakeSliderVsRightList->SelectValue(takeSliderVsRight);
        int missSliderVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_MISSHARDBREAK, player, SPLIT_LEFT);
        mMissSliderVsLeftList->SelectValue(missSliderVsLeft);
        int missSliderVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_MISSHARDBREAK, player, SPLIT_RIGHT);
        mMissSliderVsRightList->SelectValue(missSliderVsRight);
        int chaseSliderVsLeft =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CHASEHARDBREAK, player, SPLIT_LEFT);
        mChaseSliderVsLeftList->SelectValue(chaseSliderVsLeft);
        int chaseSliderVsRight =
            database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CHASEHARDBREAK, player, SPLIT_RIGHT);
        mChaseSliderVsRightList->SelectValue(chaseSliderVsRight);

        int zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UL, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("TOPLEFTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UM, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("TOPC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UR, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("TOPRIGHTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CL, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("LEFTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CM, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("CENTERC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CR, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("RIGHTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LL, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("BOTTOMLEFTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LM, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("BOTTOMC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LR, player, SPLIT_LEFT);
        mZoneSpinsLeft[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtLeft->Get("BOTTOMRIGHTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UL, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("TOPLEFTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UM, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("TOPC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UR, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("TOPRIGHTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CL, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("LEFTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CM, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("CENTERC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CR, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("RIGHTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LL, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("BOTTOMLEFTC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LM, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("BOTTOMC", true)->AsShapeList()->SetIndex(zone);
        zone = database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LR, player, SPLIT_RIGHT);
        mZoneSpinsRight[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(zone);
        mZoneArtRight->Get("BOTTOMRIGHTC", true)->AsShapeList()->SetIndex(zone);

        if (mKind == PLAYER_CREATED || IsPitcherWithPhoto() || IsPitcherWithoutPhoto()) {
            int delivery = database->ReadExtendedIntByKey(PITCHATTRIB_PITCHER_DELIVERY, player);
            i = 0;
            place = 0;
            for (i = 0; i < NUM_DELIVERIES; i++) {
                if (delivery == sDeliveries[i]) {
                    place = i;
                    break;
                }
            }
            mDeliveryList->SetIndex(place);
            float stamina = database->ReadExtendedIntByKey(PITCHATTRIB_STAMINA, player);
            mStaminaList->SetNumber(stamina);
            int pickoffMove = database->ReadExtendedIntByKey(PITCHATTRIB_PICKOFF, player);
            mPickoffMoveList->SelectValue(pickoffMove);
            float fastballControl =
                database->ReadExtendedIntByKey(PITCHATTRIB_FASTBALL_CONTROL, player);
            mFastballControlList->SetNumber(fastballControl);
            float fastballVelocity =
                database->ReadExtendedIntByKey(PITCHATTRIB_FASTBALL_VELOCITY, player);
            mFastballVelocityList->SetNumber(fastballVelocity);

            int pitch2 = database->ReadExtendedIntByKey(PITCHATTRIB_PITCH2_TYPE, player);
            SetUpPitch(mPitch2VelocityList, pitch2, mPitch2ControlList, mPitch2MovementList,
                       &mPitches[0].mTrajectory, mPitch2TrajectoryList);
            mPitch2List->SelectValue(pitch2);
            int pitch2Movement =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH2_MOVEMENT, player);
            mPitch2MovementList->SelectValue(pitch2Movement);
            int pitch2Trajectory =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH2_DESCRIPTION, player);
            mPitch2TrajectoryList->SelectValue(pitch2Trajectory);
            float pitch2Control =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH2_CONTROL, player);
            mPitch2ControlList->SetNumber(pitch2Control);
            float pitch2Velocity =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH2_VELOCITY, player);
            mPitch2VelocityList->SetNumber(pitch2Velocity);

            int pitch3 = database->ReadExtendedIntByKey(PITCHATTRIB_PITCH3_TYPE, player);
            SetUpPitch(mPitch3VelocityList, pitch3, mPitch3ControlList, mPitch3MovementList,
                       &mPitches[1].mTrajectory, mPitch3TrajectoryList);
            mPitch3List->SelectValue(pitch3);
            int pitch3Movement =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH3_MOVEMENT, player);
            mPitch3MovementList->SelectValue(pitch3Movement);
            int pitch3Trajectory =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH3_DESCRIPTION, player);
            mPitch3TrajectoryList->SelectValue(pitch3Trajectory);
            float pitch3Control =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH3_CONTROL, player);
            mPitch3ControlList->SetNumber(pitch3Control);
            float pitch3Velocity =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH3_VELOCITY, player);
            mPitch3VelocityList->SetNumber(pitch3Velocity);

            int pitch4 = database->ReadExtendedIntByKey(PITCHATTRIB_PITCH4_TYPE, player);
            SetUpPitch(mPitch4VelocityList, pitch4, mPitch4ControlList, mPitch4MovementList,
                       &mPitches[2].mTrajectory, mPitch4TrajectoryList);
            mPitch4List->SelectValue(pitch4);
            int pitch4Movement =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH4_MOVEMENT, player);
            mPitch4MovementList->SelectValue(pitch4Movement);
            int pitch4Trajectory =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH4_DESCRIPTION, player);
            mPitch4TrajectoryList->SelectValue(pitch4Trajectory);
            float pitch4Control =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH4_CONTROL, player);
            mPitch4ControlList->SetNumber(pitch4Control);
            float pitch4Velocity =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH4_VELOCITY, player);
            mPitch4VelocityList->SetNumber(pitch4Velocity);

            int pitch5 = database->ReadExtendedIntByKey(PITCHATTRIB_PITCH5_TYPE, player);
            SetUpPitch(mPitch5VelocityList, pitch5, mPitch5ControlList, mPitch5MovementList,
                       &mPitches[3].mTrajectory, mPitch5TrajectoryList);
            mPitch5List->SelectValue(pitch5);
            int pitch5Movement =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH5_MOVEMENT, player);
            mPitch5MovementList->SelectValue(pitch5Movement);
            int pitch5Trajectory =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH5_DESCRIPTION, player);
            mPitch5TrajectoryList->SelectValue(pitch5Trajectory);
            float pitch5Control =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH5_CONTROL, player);
            mPitch5ControlList->SetNumber(pitch5Control);
            float pitch5Velocity =
                database->ReadExtendedIntByKey(PITCHATTRIB_PITCH5_VELOCITY, player);
            mPitch5VelocityList->SetNumber(pitch5Velocity);

            mShownPitches[0] = pitch2;
            mShownPitches[1] = pitch3;
            mShownPitches[2] = pitch4;
            mShownPitches[3] = pitch5;
        }
        mSkinTone = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SKIN_TONE, player);
    } else {
        mNameText->SetText("F.LAST");
        mSalary = 0;
        mFirstNameButton->SetText("FIRST");
        mLastNameButton->SetText("LAST");
        mBirthYearList->SetNumber(firstYear + (lastYear - firstYear) * 0.5f);
        mBirthMonthList->SetIndex(7);
        float days = GetDaysInMonth(7, 1977);
        mBirthDayList->SetRange(1.0f, days, 1.0f, "%.0f");
        mBirthDayList->SetNumber(15.0f);
        FillPositions(POSITION_FIRST_BASE);
        FillSecondPositions(POSITION_FIRST_BASE, POSITION_FIRST_BASE);
        mJerseyNumberList->SetNumber(15.0f);
        mHeightList->SetIndex(6);
        mFaceList->SetNumber(8.0f);
        mHairColorList->SetNumber(3.0f);
        mHairStyleList->SetNumber(5.0f);
        mFacialHairList->SetNumber(4.0f);
        mBatColorList->SetNumber(2.0f);
        mGloveColorList->SetNumber(2.0f);
        mElbowGuardList->SelectValue(1);
        mShinGuardList->SelectValue(1);
        mWristBandList->SelectValue(3);
        mCatcherMaskList->SetNumber(1.0f);
        mBatGloveList->SelectValue(1);
        mContactVsRightList->SetNumber(50.0f);
        mContactVsLeftList->SetNumber(50.0f);
        mPowerVsRightList->SetNumber(50.0f);
        mPowerVsLeftList->SetNumber(50.0f);
        mSpeedList->SetNumber(50.0f);
        mZoneSpinsLeft[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("TOPLEFTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("TOPC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("TOPRIGHTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("LEFTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("CENTERC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("RIGHTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("BOTTOMLEFTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("BOTTOMC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsLeft[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtLeft->Get("BOTTOMRIGHTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("TOPLEFTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("TOPC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("TOPRIGHTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("LEFTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("CENTERC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("RIGHTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("BOTTOMLEFTC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("BOTTOMC", true)->AsShapeList()->SetIndex(1);
        mZoneSpinsRight[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->SetIndex(1);
        mZoneArtRight->Get("BOTTOMRIGHTC", true)->AsShapeList()->SetIndex(1);
        FillTextList35C(mPitch3MovementList);
        mPitch3ControlList->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        mPitch3VelocityList->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        FillTextList35C(mPitch4MovementList);
        mPitch4ControlList->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        mPitch4VelocityList->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        FillTextList35C(mPitch5MovementList);
        mPitch5ControlList->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        mPitch5VelocityList->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        mPitch5VelocityList->SetNumber(0.0f);
        mStaminaList->SetNumber(50.0f);
        mFastballControlList->SetNumber(50.0f);
        mFastballVelocityList->SetNumber(84.0f);
        mPitch2ControlList->SetNumber(50.0f);
        mPitch2VelocityList->SetNumber(78.0f);
        mPitch3ControlList->SetNumber(0.0f);
        mPitch3VelocityList->SetNumber(0.0f);
        mPitch4ControlList->SetNumber(0.0f);
        mPitch4VelocityList->SetNumber(0.0f);
        mPitch5ControlList->SetNumber(0.0f);
        mPitch5VelocityList->SetNumber(0.0f);
        ResetBody();
        mSkinTone = 0;
    }

    mFade = FADE_NONE;
    if (!mPitch3List->GetValue())
        ShowNoMovement(mPitch3MovementList);
    if (!mPitch4List->GetValue())
        ShowNoMovement(mPitch4MovementList);
    if (!mPitch5List->GetValue())
        ShowNoMovement(mPitch5MovementList);
    ReadPages();

    int uniform;
    if (!team) {
        // rand() % 30 is never in the range of the first test, so only the second one ever turns
        // a uniform down.
        do {
            uniform = rand() % 30;
        } while ((uniform >= 30 && uniform <= 0x7FFFFFFF) || !ProfileLacksClassFlag08(uniform, 0));
    } else {
        uniform = cFESettings::FindTeam(team);
    }
    TextureSetSource first(uniform, 0);
    TextureSetSource second(18, 1);
    gAssetManager->BindFirstTextureSet(&first);
    gAssetManager->BindSecondTextureSet(&second);
    mDeliveryBank = -1;
    mStanceBank = -1;
    LoadAnimations();
    if (mStanceList->GetIndex() == LEFT_HANDED_STANCE)
        mPages[PAGE_GENERAL]->GetPath("X0Y8/SG1")->AsSpinGroup()->SetEnabled(false);
    MEM_validateclasses();
}

// Fills a list of ways to wear a piece of equipment: "none", then the first count of the texts for
// one side, the other and both.
void cFECreateaplayer::FillEquipmentList(cFETextList* list, int count) {
    int textIds[] = {3011, 3012, 3013, 3014, 3015, 3016, 3017, 3018, 3019};
    list->Clear();
    list->Add(1203, 0);
    for (int i = 0; i < count; i++)
        list->Add(textIds[i], i + 1);
}

// Opens one of the boxes of the screen. Always 0.
int cFECreateaplayer::ShowMessage(int message) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    switch (message) {
    case MESSAGE_NO_ROOM:
        popup->Set(this, OnMessageAnswer, MayNotLeave, 14520, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        break;
    case MESSAGE_SAVE: {
        int textId = 14960;
        if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER)
            textId = 14959;
        popup->Set(this, OnSaveAnswer, MayNotLeave, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        break;
    }
    case MESSAGE_SAME_PITCHES:
        mIsSaving = 0;
        popup->Set(this, OnMessageAnswer, MayNotLeave, 14680, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        break;
    }
    popup->Open();
    return 0;
}

// A box with nothing to choose was closed. After the one that there is no room the screen is left;
// after the one about the pitches it stays. The first case never comes up: both boxes open while
// nothing is being saved.
void cFECreateaplayer::OnMessageAnswer(int choice, cFEMenuScreen* owner) {
    cFECreateaplayer* screen = (cFECreateaplayer*)owner;
    if (screen->mIsSaving) {
        screen->SetNextScreen("DONECREATE");
        screen->SetQuiet(1);
        cFEManager::Get()->GoToNextScreen(screen);
    } else if (!screen->mHasPitchMessage) {
        screen->SetNextScreen("CREATEPLAYER");
        screen->SetQuiet(1);
        cFEManager::Get()->GoToNextScreen(screen);
    }
}

// The answer to the question whether to save: a yes looks for the cheats in the name, puts the
// settings for the hat back, saves the player and leaves.
void cFECreateaplayer::OnSaveAnswer(int choice, cFEMenuScreen* owner) {
    cFECreateaplayer* screen = (cFECreateaplayer*)owner;
    if (choice) {
        screen->CheckCheats();
        gOverrideHatDecision = sOldOverrideHat;
        gWearingHat = sOldWearingHat;
        screen->SavePlayer();
        screen->SetNextScreen("CREATEPLAYER");
        screen->SetQuiet(1);
        cFEManager::Get()->GoToNextScreen(screen);
    }
}

// Two names unlock something when a new player gets them: Katie Roy everything there is, Neverlose
// Sight the special uniform of Boston.
void cFECreateaplayer::CheckCheats() {
    if (cFESettings::Get()->GetStamp() != FE_STAMP_EDITCREATEDPLAYER) {
        const char* katie = "katie";
        const char* roy = "roy";
        char firstName[16];
        char lastName[16];
        USTR_strcpyW(firstName, mFirstNameButton->GetText());
        USTR_strcpyW(lastName, mLastNameButton->GetText());
        LowerText(firstName);
        LowerText(lastName);
        if (!strcmp(firstName, katie) && !strcmp(lastName, roy))
            UnlockEverything();
        else if (!strcmp(firstName, "neverlose") && !strcmp(lastName, "sight"))
            UnlockUniform(gDatabase->GetSelectedStoredRow(), SPECIAL_UNIFORM_TEAM);
    }
}

// Has the drawn player look like the one on the pages, swing at one place after the other, and do
// what goes with the selected line. When that changes the player fades out, gets the new script and
// fades in again.
void cFECreateaplayer::Update() {
    cFEMenuScreen::Update();
    cPlayer* player = mScene->GetSinglePlayer();
    if (player) {
        cPlayerAppearance* appearance = &player->mAppearance;
        strncpy(appearance->mLastName, mLastName, MAX_LAST_NAME);
        appearance->mLastName[MAX_LAST_NAME] = 0;
        appearance->mNameHash = HashString(appearance->mLastName, 0);
        appearance->mJerseyNumber = mJerseyNumber;
        appearance->mHeight = mHeight;
        player->SetModelScaleFromSize((unsigned int)appearance->mHeight);
        appearance->mWeight = mWeight;
        appearance->mBodyType = mBodyType;
        if (mKind != PLAYER_WITH_PHOTO)
            appearance->mFace = mFace + GENERIC_FACE - 1;
        appearance->mHairColour = mHairColor - 1;
        appearance->mHairStyle = mHairStyle - 1;
        appearance->mFacialHair = mFacialHair - 1;
        appearance->mSkinTone = mSkinTone;
        appearance->mBatColour = mBatColor - 1;
        appearance->mElbowGuard = mElbowGuard;
        appearance->mShinGuard = mShinGuard;
        appearance->mWristband = mWristBand;
        appearance->mSocks = (eSocks)mSocks;
        appearance->mCatcherMask = mCatcherMask - 1;
        appearance->mBatGlove = mBatGlove;
        appearance->mFieldGloveColour = mGloveColor;
        appearance->mBits38_0 = 0;
        ShowBody();

        float x, y;
        player->GetSwing(&x, &y);
        float distanceX = mSwingX - x;
        float distanceY = mSwingY - y;
        if (Abs(distanceX) < 0.02f && Abs(distanceY) < 0.02f) {
            mSwingX = (rand() % 100) * 0.01f;
            mSwingY = (rand() % 100) * 0.01f;
            distanceX = mSwingX - x;
            distanceY = mSwingY - y;
        }
        x += distanceX * 0.02f;
        y += distanceY * 0.02f;
        player->SetSwing(x, y, mIsBunting);

        int isChanging = 0;
        int hasNewAnimations = HasNewAnimations();
        player->SetFixedSignatures(mStanceBank, mDeliveryBank);
        int isHidden = !mShownScript;
        if (hasNewAnimations || (mWantedScript && mShownScript != mWantedScript) ||
            mFieldSlot != player->GetSlot())
            isChanging = 1;
        if (player->IsLeftHanded(mBats, mThrows) != player->IsLeftHanded()) {
            isChanging = 1;
            // Any script but the wanted one, for the player to change to it below.
            mShownScript = mWantedScript - 1;
            if (!mShownScript)
                mShownScript = mWantedScript + 1;
        }

        cFEScreenAnim* enter = FindAnim("ENTER");
        cFEScreenAnim* fadeIn = FindAnim("PLAYERFADEIN");
        cFEScreenAnim* fadeOut = FindAnim("PLAYERFADEOUT");
        if (enter && fadeIn && fadeOut) {
            if (!enter->mPlaying) {
                switch (mFade) {
                case FADE_NONE:
                    if (isChanging) {
                        fadeOut->Start();
                        mFade = FADE_OUT;
                    }
                    break;
                case FADE_OUT:
                    if (!fadeOut->mPlaying) {
                        isHidden = 1;
                        fadeIn->Start();
                        mFade = FADE_IN;
                    }
                    break;
                case FADE_IN:
                    if (!fadeIn->mPlaying)
                        mFade = FADE_NONE;
                    break;
                }
            }
        } else {
            isHidden = 1;
        }

        if (isHidden && isChanging) {
            if (mFieldSlot != player->GetSlot())
                player->SetFieldSlot(mFieldSlot);
            if (hasNewAnimations || (mWantedScript && mShownScript != mWantedScript)) {
                player->SetActions(0, 0);
                for (int i = 0; i < 3; i++) {
                    player->mNodes618[i]->StartState(0, 0.0f, 0);
                    player->mNodes618[i]->SetPosing(0);
                    player->mNodes618[i]->mPose->OnAnimationsReplaced();
                    player->mNodes618[i]->SetPosing(1);
                }
                if (hasNewAnimations) {
                    LoadAnimations();
                    player->SetFixedSignatures(mStanceBank, mDeliveryBank);
                }
                SetHands();
                appearance->ClearDirt();
                mShownScript = mWantedScript;
                if (mWantedScript == sBuntScript)
                    mIsBunting = 1;
                else
                    mIsBunting = 0;
                float swingX, swingY;
                mScene->GetSinglePlayer()->GetSwing(&swingX, &swingY);
                mScene->GetSinglePlayer()->SetSwing(swingX, swingY, mIsBunting);
                mScene->GetSinglePlayer()->SetFieldSlot(mFieldSlot);
                if (mFieldSlot == kSlotBatter) {
                    mScene->mBat->SetModelNoPose(0);
                    mScene->mBat->AttachToPlayer(mScene->GetSinglePlayer());
                } else {
                    mScene->mBat->AttachToPlayer(0);
                    mScene->mBat->SetModelNoPose(1);
                }
                cBallActor* ball = mScene->mBall;
                ball->AttachToPlayer(0);
                ball->SetModelNoPose(1);
                mScene->GetLayerPlayback(LAYER_PLAYER)
                    ->StartScript(mWantedScript, 0, 0, kNoArguments, 0);
            }
        }

        // MAX takes its second number twice, so the frames go by two at a time.
        if (sHiddenFrames) {
            sHiddenFrames = MAX(0, --sHiddenFrames);
            if (!sHiddenFrames)
                mScene->GetLayer(LAYER_PLAYER)->mVisible = 1;
        }
        if (isChanging) {
            mScene->GetLayer(LAYER_PLAYER)->mVisible = 0;
            sHiddenFrames = 10;
        }
        RefreshAnimClients();
        MarkAnimModelsChanged();
    }
}

// Draws the elements in their order, with the picture of the player in place of the one that is
// only there to say where it goes.
void cFECreateaplayer::Draw() {
    if (mVisible) {
        for (cFEElement* element = mFirstChild; element; element = element->mNextSibling) {
            if (!strcmp(element->mName, "CRPLAYERLAYER")) {
                COORD4 area;
                cFloatColor color;
                cRenderManager::Get()->DrawScene(mScene, &area, element->mLayer, color, 0.0f, 0.0f,
                                                 0.0f, 0.0f, 0.0f);
            } else if (element->IsVisible()) {
                element->Draw();
            }
        }
    }
}

// Sets the lists of a pitch up for another kind of pitch: how fast it can be, the ways it can break
// and the usual one of them for the hand that throws it. "None" leaves nothing to choose.
void cFECreateaplayer::SetUpPitch(cFETextList* velocity, int pitch, cFETextList* control,
                                  cFETextList* movement, int* trajectory,
                                  cFETextList* trajectories) {
    control->SetRange(0.0f, 100.0f, 1.0f, "%.0f");
    control->SetNumber(50.0f);
    FillTextList35C(movement);
    switch (pitch) {
    case PITCHTYPE_NONE:
        velocity->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        velocity->SetNumber(0.0f);
        trajectories->Clear();
        trajectories->Add(23223, 0);
        trajectories->SetIndex(0);
        control->SetRange(0.0f, 0.0f, 1.0f, "%.0f");
        control->SetNumber(0.0f);
        ShowNoMovement(movement);
        *trajectory = TRAJECTORY_NONE;
        break;
    case PITCH_CHANGEUP:
        velocity->SetRange(53.0f, 86.0f, 1.0f, "%.0f");
        velocity->SetNumber(78.0f);
        FillTrajectories(trajectories, pitch);
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_CURVE:
        velocity->SetRange(50.0f, 84.0f, 1.0f, "%.0f");
        velocity->SetNumber(76.0f);
        FillTrajectories(trajectories, pitch);
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_DOWN_LEFT;
        else
            *trajectory = TRAJECTORY_DOWN_RIGHT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_KNUCKLE:
        velocity->SetRange(47.0f, 73.0f, 1.0f, "%.0f");
        velocity->SetNumber(67.0f);
        FillTrajectories(trajectories, pitch);
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SCREWBALL:
        velocity->SetRange(68.0f, 84.0f, 1.0f, "%.0f");
        velocity->SetNumber(79.0f);
        FillTrajectories(trajectories, pitch);
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_DOWN_RIGHT;
        else
            *trajectory = TRAJECTORY_DOWN_LEFT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SINKER:
        velocity->SetRange(80.0f, 95.0f, 1.0f, "%.0f");
        velocity->SetNumber(88.0f);
        FillTrajectories(trajectories, pitch);
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SLIDER:
        velocity->SetRange(79.0f, 93.0f, 1.0f, "%.0f");
        velocity->SetNumber(86.0f);
        FillTrajectories(trajectories, pitch);
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_LEFT_DOWN;
        else
            *trajectory = TRAJECTORY_RIGHT_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SPLITFINGER:
        velocity->SetRange(78.0f, 91.0f, 1.0f, "%.0f");
        velocity->SetNumber(85.0f);
        FillTrajectories(trajectories, pitch);
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_TWOSEAM:
        velocity->SetRange(77.0f, 97.0f, 1.0f, "%.0f");
        velocity->SetNumber(91.0f);
        FillTrajectories(trajectories, pitch);
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_RIGHT_DOWN;
        else
            *trajectory = TRAJECTORY_LEFT_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_CUTTER:
        velocity->SetRange(81.0f, 96.0f, 1.0f, "%.0f");
        velocity->SetNumber(89.0f);
        FillTrajectories(trajectories, pitch);
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_LEFT;
        else
            *trajectory = TRAJECTORY_RIGHT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_CIRCLECHANGE:
        velocity->SetRange(56.0f, 85.0f, 1.0f, "%.0f");
        velocity->SetNumber(77.0f);
        FillTrajectories(trajectories, pitch);
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_DOWN_LEFT;
        else
            *trajectory = TRAJECTORY_DOWN_RIGHT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_FORKBALL:
        velocity->SetRange(70.0f, 88.0f, 1.0f, "%.0f");
        velocity->SetNumber(81.0f);
        FillTrajectories(trajectories, pitch);
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_KNUCKLECURVE:
        velocity->SetRange(58.0f, 82.0f, 1.0f, "%.0f");
        velocity->SetNumber(67.0f);
        FillTrajectories(trajectories, pitch);
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_PALMBALL:
        velocity->SetRange(60.0f, 80.0f, 1.0f, "%.0f");
        velocity->SetNumber(72.0f);
        FillTrajectories(trajectories, pitch);
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SLURVE:
        velocity->SetRange(68.0f, 86.0f, 1.0f, "%.0f");
        velocity->SetNumber(79.0f);
        FillTrajectories(trajectories, pitch);
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_LEFT_DOWN;
        else
            *trajectory = TRAJECTORY_RIGHT_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    }
}

// The player throws with another hand now: a pitch that breaks to one side breaks to the other.
// Every pitch goes back to the way its kind usually breaks.
void cFECreateaplayer::ResetTrajectory(cFETextList* trajectories, int pitch, int* trajectory) {
    FillTrajectories(trajectories, pitch);
    switch (pitch) {
    case PITCHTYPE_NONE:
        *trajectory = TRAJECTORY_NONE;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_CHANGEUP:
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_CURVE:
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_DOWN_LEFT;
        else
            *trajectory = TRAJECTORY_DOWN_RIGHT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_KNUCKLE:
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SCREWBALL:
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_DOWN_RIGHT;
        else
            *trajectory = TRAJECTORY_DOWN_LEFT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SINKER:
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SLIDER:
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_LEFT_DOWN;
        else
            *trajectory = TRAJECTORY_RIGHT_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SPLITFINGER:
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_TWOSEAM:
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_RIGHT_DOWN;
        else
            *trajectory = TRAJECTORY_LEFT_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_CUTTER:
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_LEFT;
        else
            *trajectory = TRAJECTORY_RIGHT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_CIRCLECHANGE:
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_DOWN_LEFT;
        else
            *trajectory = TRAJECTORY_DOWN_RIGHT;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_FORKBALL:
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_KNUCKLECURVE:
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_PALMBALL:
        *trajectory = TRAJECTORY_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    case PITCH_SLURVE:
        if (mThrows == HAND_RIGHT)
            *trajectory = TRAJECTORY_LEFT_DOWN;
        else
            *trajectory = TRAJECTORY_RIGHT_DOWN;
        trajectories->SelectValue(*trajectory);
        break;
    }
}

// Leaves only the text that there is no movement.
void cFECreateaplayer::ShowNoMovement(cFETextList* movement) {
    movement->Clear();
    movement->Add(860, 0);
    movement->SetIndex(0);
}

// What the player on the pages is worth this season, in steps of the lowest salary.
int cFECreateaplayer::GetSalary() {
    cDatabaseTableManager* database = gDatabase;
    PlayerOverall player;
    player.mContact[SPLIT_RIGHT] =
        (float)mContactVsRight / database->GetAuxiliarySecondaryFieldMaximum(LRATTRIB_CONTACT);
    player.mContact[SPLIT_LEFT] =
        (float)mContactVsLeft / database->GetAuxiliarySecondaryFieldMaximum(LRATTRIB_CONTACT);
    player.mPower[SPLIT_RIGHT] =
        (float)mPowerVsRight / database->GetAuxiliarySecondaryFieldMaximum(LRATTRIB_POWER);
    player.mPower[SPLIT_LEFT] =
        (float)mPowerVsLeft / database->GetAuxiliarySecondaryFieldMaximum(LRATTRIB_POWER);
    player.mSpeed = (float)mSpeed / database->GetAuxiliaryFieldMaximum(PLAYERATTRIB_SPEED);
    player.mFielding = (float)mFielding / database->GetAuxiliaryFieldMaximum(PLAYERATTRIB_FIELDING);
    player.mArmStrength =
        (float)mThrowStrength / database->GetAuxiliaryFieldMaximum(PLAYERATTRIB_THROWSTRENGTH);
    player.mArmAccuracy =
        (float)mThrowAccuracy / database->GetAuxiliaryFieldMaximum(PLAYERATTRIB_THROWACCURACY);
    player.mStamina = (float)mStamina / database->GetExtendedFieldMaximum(PITCHATTRIB_STAMINA);
    player.mFastballVelocity =
        (float)mFastballVelocity / database->GetExtendedFieldMaximum(PITCHATTRIB_FASTBALL_VELOCITY);
    player.mFastballControl =
        (float)mFastballControl / database->GetExtendedFieldMaximum(PITCHATTRIB_FASTBALL_CONTROL);
    player.mPitchTypes[0] = mPitches[0].mType;
    player.mPitchControl[0] =
        (float)mPitches[0].mControl / database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH2_CONTROL);
    player.mPitchMovement[0] = (float)mPitches[0].mMovement /
                               database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH2_MOVEMENT);
    player.mPitchTypes[1] = mPitches[1].mType;
    player.mPitchControl[1] =
        (float)mPitches[1].mControl / database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH3_CONTROL);
    player.mPitchMovement[1] = (float)mPitches[1].mMovement /
                               database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH3_MOVEMENT);
    player.mPitchTypes[2] = mPitches[2].mType;
    player.mPitchControl[2] =
        (float)mPitches[2].mControl / database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH4_CONTROL);
    player.mPitchMovement[2] = (float)mPitches[2].mMovement /
                               database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH4_MOVEMENT);
    player.mPitchTypes[3] = mPitches[3].mType;
    player.mPitchControl[3] =
        (float)mPitches[3].mControl / database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH5_CONTROL);
    player.mPitchMovement[3] = (float)mPitches[3].mMovement /
                               database->GetExtendedFieldMaximum(PITCHATTRIB_PITCH5_MOVEMENT);
    int position = mPosition;
    player.mPosition = position;
    player.mStarPower = mStarPower;
    float overall = CalculateOverall(&player);
    int age = GetDayDate(cSeason::Get()->GetCurrentDay()).year - mBirthYear;
    return GetMarketSalarySteps(gDatabase, overall, age, position);
}

// A line of a page was turned, or the pages were. A new page starts with its first line. A player
// of the game has no page for the body, and only a pitcher has the one for the pitches. One with a
// photo also keeps the name, the date of birth and the looks; one without keeps the height and the
// build. The one stance that is only for left-handers makes the player bat on that side.
void cFECreateaplayer::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mAttribSpin) {
        ClearZones();
        cFETextList* pages = mAttribSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
        int page = pages->GetIndex();
        for (int i = 0; i < NUM_PAGES; i++) {
            mPages[i]->SetVisible(false);
            mPages[i]->SetEnabled(false);
        }
        if (mPage == PAGE_BODY)
            mNavBar->Remove(3);
        if (mKind != PLAYER_CREATED &&
            (page == PAGE_BODY ||
             (!IsPitcherWithPhoto() && !IsPitcherWithoutPhoto() && page == PAGE_PITCHER))) {
            if (!next)
                pages->Previous();
            else
                pages->Next();
            page = pages->GetIndex();
        }
        mGrid = mPages[page];
        mGrid->SetVisible(true);
        mGrid->SetEnabled(true);
        mGrid->SetHighlighted(true);
        mGrid->SetRow(0);
        if (mPage == PAGE_BATTER && mStanceList->GetIndex() == LEFT_HANDED_STANCE)
            mBatsList->SetIndex(HAND_LEFT);
        mPage = page;
        switch (page) {
        case PAGE_GENERAL:
            if (mStanceList->GetIndex() == LEFT_HANDED_STANCE) {
                cFESpinGroup* bats = mPages[PAGE_GENERAL]->GetPath("X0Y8/SG1")->AsSpinGroup();
                mBatsList->SetIndex(HAND_LEFT);
                bats->SetEnabled(false);
            } else {
                mPages[PAGE_GENERAL]->GetPath("X0Y8/SG1")->AsSpinGroup()->SetEnabled(true);
            }
            if (mKind == PLAYER_WITH_PHOTO) {
                mPages[PAGE_GENERAL]->Get("BIRTHDATESG", true)->SetEnabled(false);
                mPages[PAGE_GENERAL]->Get("BIRTHMONTHSG", true)->SetEnabled(false);
                mPages[PAGE_GENERAL]->Get("BIRTHYEARSG", true)->SetEnabled(false);
                mFirstNameButton->SetEnabled(false);
                mLastNameButton->SetEnabled(false);
            }
            break;
        case PAGE_APPEARANCE:
            if (mKind == PLAYER_WITH_PHOTO) {
                mPages[PAGE_APPEARANCE]->Get("FACESG", true)->SetEnabled(false);
                mPages[PAGE_APPEARANCE]->Get("HAIRCOLORSG", true)->SetEnabled(false);
                mPages[PAGE_APPEARANCE]->Get("HAIRSTYLESG", true)->SetEnabled(false);
                mPages[PAGE_APPEARANCE]->Get("FACIALHAIRSG", true)->SetEnabled(false);
                mPages[PAGE_APPEARANCE]->Get("HEIGHTSG", true)->SetEnabled(false);
                mPages[PAGE_APPEARANCE]->Get("WEIGHTTL", true)->SetEnabled(false);
                mBodyTypeSpin->SetEnabled(false);
            } else if (mKind == PLAYER_WITHOUT_PHOTO) {
                mPages[PAGE_APPEARANCE]->Get("HEIGHTSG", true)->SetEnabled(false);
                mBodyTypeSpin->SetEnabled(false);
            }
            break;
        case PAGE_EQUIPMENT:
            if (mBodyTypeList->GetIndex() == BODYTYPE_HEAVY &&
                mSocksList->GetValue() == SOCKS_LONG_TROUSERS)
                mPages[PAGE_EQUIPMENT]->Get("SHINGUARDSG", true)->SetEnabled(false);
            else
                mPages[PAGE_EQUIPMENT]->Get("SHINGUARDSG", true)->SetEnabled(true);
            break;
        case PAGE_BATTER:
            break;
        case PAGE_ZONES_LEFT:
        case PAGE_ZONES_RIGHT:
            LightZone();
            break;
        case PAGE_PITCHER:
            if (mPositionList->GetValue() != POSITION_PITCHER &&
                mPositionList->GetValue() != POSITION_RELIEVER) {
                mPages[PAGE_PITCHER]->SetEnabled(false);
                mPages[PAGE_PITCHER]->SetHighlighted(false);
            } else {
                mPages[PAGE_PITCHER]->SetEnabled(true);
                mPages[PAGE_PITCHER]->SetHighlighted(true);
            }
            break;
        case PAGE_BODY:
            // The command puts it forward again: only the meters are lit anew.
            mBodySide--;
            OnNavBar(COMMAND_NEXT_SIDE, 0);
            break;
        }
    } else if (spin == mPositionSpin) {
        FillPositions(mPositionList->GetValue());
        FillSecondPositions(mPositionList->GetValue(), mSecondPositionList->GetValue());
    } else if (spin == mBodyTypeSpin) {
        ResetBody();
    } else if (spin == mSocksSpin) {
        if (mBodyTypeList->GetIndex() == BODYTYPE_HEAVY &&
            mSocksList->GetValue() == SOCKS_LONG_TROUSERS)
            mPages[PAGE_EQUIPMENT]->Get("SHINGUARDSG", true)->SetEnabled(false);
        else
            mPages[PAGE_EQUIPMENT]->Get("SHINGUARDSG", true)->SetEnabled(true);
    } else if (spin == mThrowsSpin) {
        mThrows = mThrowsList->GetIndex();
        ResetTrajectory(mPitch2TrajectoryList, mPitch2List->GetValue(), &mPitches[0].mTrajectory);
        ResetTrajectory(mPitch3TrajectoryList, mPitch3List->GetValue(), &mPitches[1].mTrajectory);
        ResetTrajectory(mPitch4TrajectoryList, mPitch4List->GetValue(), &mPitches[2].mTrajectory);
        ResetTrajectory(mPitch5TrajectoryList, mPitch5List->GetValue(), &mPitches[3].mTrajectory);
    } else if (IsZoneSpin(spin)) {
        ShowZone(spin);
    }
    UpdateWeight();
}

// Reads the page that shows, decides which lines and commands may be used, and picks what the
// player does for the selected line. The hat comes off while the hair is chosen. A heavy player in
// long trousers has no shin guards, and a catcher throws with the right hand. A pitch that was
// changed gets the numbers its kind usually has. The speed of the run on the screen follows the
// speed that is set.
void cFECreateaplayer::OnEndFrame() {
    int row = mGrid->GetRow();
    gOverrideHatDecision = sOldOverrideHat;
    gWearingHat = sOldWearingHat;
    switch (mPage) {
    case PAGE_GENERAL:
        if (row == ROW_FIRST_NAME || row == ROW_LAST_NAME)
            mNavBar->AddAt(1, 0, 14600, COMMAND_TYPE_NAME);
        else
            mNavBar->Remove(0);
        ReadPage(PAGE_GENERAL, row);
        if (mPositionList->GetValue() != POSITION_PITCHER &&
            mPositionList->GetValue() != POSITION_RELIEVER) {
            mPages[PAGE_PITCHER]->SetEnabled(false);
            mPages[PAGE_PITCHER]->SetHighlighted(false);
            if (mPositionList->GetValue() == POSITION_CATCHER ||
                mSecondPositionList->GetValue() == POSITION_CATCHER) {
                mThrowsSpin->SetIndex(HAND_RIGHT);
                mThrowsSpin->SetEnabled(false);
            } else {
                mThrowsSpin->SetEnabled(true);
            }
        } else {
            mThrowsSpin->SetEnabled(true);
            mPages[PAGE_PITCHER]->SetEnabled(true);
            mPages[PAGE_PITCHER]->SetHighlighted(true);
        }
        mWantedScript = FindScript(SCRIPTPAGE_GENERAL, row, &mFieldSlot);
        FillSecondPositions(mPositionList->GetValue(), mSecondPositionList->GetValue());
        break;
    case PAGE_APPEARANCE:
        if (mBodyTypeList->GetIndex() == BODYTYPE_HEAVY &&
            mSocksList->GetValue() == SOCKS_LONG_TROUSERS) {
            mShinGuardList->SetIndex(0);
            mShinGuard = 0;
        }
        mNavBar->Remove(0);
        ReadPage(PAGE_APPEARANCE, row);
        mWantedScript = FindScript(SCRIPTPAGE_APPEARANCE, row, &mFieldSlot);
        if (mPages[PAGE_APPEARANCE]->Get("HAIRSTYLESG", true)->IsHighlighted() ||
            mPages[PAGE_APPEARANCE]->Get("HAIRCOLORSG", true)->IsHighlighted()) {
            gOverrideHatDecision = true;
            gWearingHat = false;
        }
        break;
    case PAGE_EQUIPMENT:
        if (mBodyTypeList->GetIndex() == BODYTYPE_HEAVY &&
            mSocksList->GetValue() == SOCKS_LONG_TROUSERS)
            mShinGuardList->SetIndex(0);
        mNavBar->Remove(0);
        ReadPage(PAGE_EQUIPMENT, row);
        mWantedScript = FindScript(SCRIPTPAGE_EQUIPMENT, row, &mFieldSlot);
        break;
    case PAGE_BATTER:
        mNavBar->Remove(0);
        ReadPage(PAGE_BATTER, row);
        mWantedScript = FindScript(SCRIPTPAGE_BATTER, row, &mFieldSlot);
        break;
    case PAGE_PITCHER:
        mNavBar->Remove(0);
        ReadPage(PAGE_PITCHER, row);
        mWantedScript = FindScript(SCRIPTPAGE_PITCHER, row, &mFieldSlot);
        if (row == ROW_PITCH2) {
            if (mShownPitches[0] != mPitch2List->GetValue()) {
                SetUpPitch(mPitch2VelocityList, mPitch2List->GetValue(), mPitch2ControlList,
                           mPitch2MovementList, &mPitches[0].mTrajectory, mPitch2TrajectoryList);
                mShownPitches[0] = mPitch2List->GetValue();
            }
        } else if (row == ROW_PITCH3) {
            if (mShownPitches[1] != mPitch3List->GetValue()) {
                SetUpPitch(mPitch3VelocityList, mPitch3List->GetValue(), mPitch3ControlList,
                           mPitch3MovementList, &mPitches[1].mTrajectory, mPitch3TrajectoryList);
                mShownPitches[1] = mPitch3List->GetValue();
            }
        } else if (row == ROW_PITCH4) {
            if (mShownPitches[2] != mPitch4List->GetValue()) {
                SetUpPitch(mPitch4VelocityList, mPitch4List->GetValue(), mPitch4ControlList,
                           mPitch4MovementList, &mPitches[2].mTrajectory, mPitch4TrajectoryList);
                mShownPitches[2] = mPitch4List->GetValue();
            }
        } else if (row == ROW_PITCH5) {
            if (mShownPitches[3] != mPitch5List->GetValue()) {
                SetUpPitch(mPitch5VelocityList, mPitch5List->GetValue(), mPitch5ControlList,
                           mPitch5MovementList, &mPitches[3].mTrajectory, mPitch5TrajectoryList);
                mShownPitches[3] = mPitch5List->GetValue();
            }
        }
        UpdatePitchRows();
        break;
    case PAGE_BODY: {
        mNavBar->Add(3, 9640, COMMAND_RESET_PART);
        if (row > BODYPART_LOWER_BODY && mHasFreeBody)
            mNavBar->AddAt(1, 0, 9641, COMMAND_NEXT_SIDE);
        else
            mNavBar->Remove(0);
        int selected = mPages[PAGE_BODY]->GetRow();
        int count = mPages[PAGE_BODY]->GetRowCount();
        for (int i = BODYPART_BICEPS; i < count; i++) {
            cFEGroup* cell = mPages[PAGE_BODY]->GetCell(i, 0);
            if (i == selected && mHasFreeBody)
                cell->Get("SIDE", true)->SetVisible(true);
            else
                cell->Get("SIDE", true)->SetVisible(false);
        }
        ReadPage(PAGE_BODY, row);
        mWantedScript = FindScript(SCRIPTPAGE_BODY, row, &mFieldSlot);
        break;
    }
    case PAGE_ZONES_LEFT:
        ReadPage(PAGE_ZONES_LEFT, row);
        mWantedScript = FindScript(SCRIPTPAGE_ZONES, row, &mFieldSlot);
        break;
    case PAGE_ZONES_RIGHT:
        ReadPage(PAGE_ZONES_RIGHT, row);
        mWantedScript = FindScript(SCRIPTPAGE_ZONES, row, &mFieldSlot);
        break;
    case PAGE_TENDENCIES:
        ReadPage(PAGE_TENDENCIES, row);
        mWantedScript = FindScript(SCRIPTPAGE_TENDENCIES, row, &mFieldSlot);
        break;
    }

    cPlayer* player = mScene->GetSinglePlayer();
    float speed = (mSpeed - (float)LOWEST_SPEED) / (HIGHEST_SPEED - LOWEST_SPEED);
    speed = CLAMP(speed, 0.0f, 1.0f);
    player->SetRunScale(1.0f);
    float slowest = player->mFloat728;
    float fastest = player->mFloat72C;
    float runSpeed = Interpolate(slowest, speed, fastest);
    player->SetRunSpeed(runSpeed);
}

// Reads all pages. The body comes last: it needs the height and the build.
void cFECreateaplayer::ReadPages() {
    ReadPage(PAGE_GENERAL, 0);
    ReadPage(PAGE_APPEARANCE, 0);
    ReadPage(PAGE_EQUIPMENT, 0);
    ReadPage(PAGE_BATTER, 0);
    ReadPage(PAGE_TENDENCIES, 0);
    ReadPage(PAGE_ZONES_LEFT, 0);
    ReadPage(PAGE_ZONES_RIGHT, 0);
    ReadPage(PAGE_PITCHER, 0);
    ReadPage(PAGE_BODY, 0);
}

// Takes what the lines of a page say. On the first page it also puts the name together that is
// shown over the pages, and keeps the day of birth inside the month. The page of the pitches only
// counts for a pitcher or a player that is made here, the body only for the latter.
void cFECreateaplayer::ReadPage(int page, int row) {
    float day = 0.0f;
    float days = 0.0f;
    switch (page) {
    case PAGE_GENERAL: {
        char name[400];
        USTR_strcpyW(mLastName, mLastNameButton->GetText());
        USTR_strcpyW(mFirstName, mFirstNameButton->GetText());
        name[0] = mFirstName[0];
        name[1] = '.';
        // EA's slip: this copies 15 letters out of 14, which does no harm as the name has ended.
        for (int i = 0; i < 15; i++)
            name[i + 2] = mLastName[i];
        mNameText->SetText(name);
        mBirthYear = (int)mBirthYearList->GetNumber();
        mBirthMonth = mBirthMonthList->GetIndex();
        day = mBirthDayList->GetNumber();
        days = GetDaysInMonth(mBirthMonth, mBirthYear);
        mBirthDayList->SetRange(1.0f, days, 1.0f, "%.0f");
        if (days < day)
            mBirthDayList->SetNumber(days);
        else
            mBirthDayList->SetNumber(day);
        mBirthDay = (int)mBirthDayList->GetNumber();
        mPosition = mPositionList->GetValue();
        mSecondPosition = mSecondPositionList->GetValue();
        mThrows = mThrowsList->GetIndex();
        mBats = mBatsList->GetIndex();
        mStarPower = mStars->GetIndex();
        mDitty = mDittyList->GetValue();
        break;
    }
    case PAGE_APPEARANCE:
        mJerseyNumber = (int)mJerseyNumberList->GetNumber();
        mHeight = mHeightList->GetValue();
        mBodyType = mBodyTypeList->GetIndex();
        mFace = (int)mFaceList->GetNumber();
        mHairColor = (int)mHairColorList->GetNumber();
        mHairStyle = (int)mHairStyleList->GetNumber();
        mFacialHair = (int)mFacialHairList->GetNumber();
        break;
    case PAGE_EQUIPMENT:
        mBatColor = (int)mBatColorList->GetNumber();
        mGloveColor = (int)mGloveColorList->GetNumber();
        mElbowGuard = mElbowGuardList->GetValue();
        mShinGuard = mShinGuardList->GetValue();
        mWristBand = mWristBandList->GetValue();
        mSocks = mSocksList->GetValue();
        mCatcherMask = (int)mCatcherMaskList->GetNumber();
        mBatGlove = mBatGloveList->GetValue();
        break;
    case PAGE_BATTER:
        mStance = mStanceList->GetIndex();
        mContactVsRight = (int)mContactVsRightList->GetNumber();
        mContactVsLeft = (int)mContactVsLeftList->GetNumber();
        mPowerVsRight = (int)mPowerVsRightList->GetNumber();
        mPowerVsLeft = (int)mPowerVsLeftList->GetNumber();
        mBunting = mBuntingList->GetValue();
        mPlateDiscipline = mPlateDisciplineList->GetValue();
        mDurability = mDurabilityList->GetValue();
        mSpeed = (int)mSpeedList->GetNumber();
        mStealing = mStealingList->GetValue();
        mBaserunning = mBaserunningList->GetValue();
        mFielding = mFieldingList->GetValue();
        mRange = mRangeList->GetValue();
        mThrowStrength = mThrowStrengthList->GetValue();
        mThrowAccuracy = mThrowAccuracyList->GetValue();
        break;
    case PAGE_TENDENCIES:
        mTakeFastballVsLeft = mTakeFastballVsLeftList->GetValue();
        mTakeFastballVsRight = mTakeFastballVsRightList->GetValue();
        mMissFastballVsLeft = mMissFastballVsLeftList->GetValue();
        mMissFastballVsRight = mMissFastballVsRightList->GetValue();
        mChaseFastballVsLeft = mChaseFastballVsLeftList->GetValue();
        mChaseFastballVsRight = mChaseFastballVsRightList->GetValue();
        mTakeCurveballVsLeft = mTakeCurveballVsLeftList->GetValue();
        mTakeCurveballVsRight = mTakeCurveballVsRightList->GetValue();
        mMissCurveballVsLeft = mMissCurveballVsLeftList->GetValue();
        mMissCurveballVsRight = mMissCurveballVsRightList->GetValue();
        mChaseCurveballVsLeft = mChaseCurveballVsLeftList->GetValue();
        mChaseCurveballVsRight = mChaseCurveballVsRightList->GetValue();
        mTakeSliderVsLeft = mTakeSliderVsLeftList->GetValue();
        mTakeSliderVsRight = mTakeSliderVsRightList->GetValue();
        mMissSliderVsLeft = mMissSliderVsLeftList->GetValue();
        mMissSliderVsRight = mMissSliderVsRightList->GetValue();
        mChaseSliderVsLeft = mChaseSliderVsLeftList->GetValue();
        mChaseSliderVsRight = mChaseSliderVsRightList->GetValue();
        break;
    case PAGE_ZONES_LEFT:
        mZonesVsLeft[ZONE_TOP_LEFT] =
            mZoneSpinsLeft[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_TOP] =
            mZoneSpinsLeft[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_TOP_RIGHT] =
            mZoneSpinsLeft[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_LEFT] =
            mZoneSpinsLeft[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_CENTER] =
            mZoneSpinsLeft[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_RIGHT] =
            mZoneSpinsLeft[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_BOTTOM_LEFT] =
            mZoneSpinsLeft[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_BOTTOM] =
            mZoneSpinsLeft[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsLeft[ZONE_BOTTOM_RIGHT] =
            mZoneSpinsLeft[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        break;
    case PAGE_ZONES_RIGHT:
        mZonesVsRight[ZONE_TOP_LEFT] =
            mZoneSpinsRight[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_TOP] =
            mZoneSpinsRight[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_TOP_RIGHT] =
            mZoneSpinsRight[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_LEFT] =
            mZoneSpinsRight[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_CENTER] =
            mZoneSpinsRight[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_RIGHT] =
            mZoneSpinsRight[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_BOTTOM_LEFT] =
            mZoneSpinsRight[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_BOTTOM] =
            mZoneSpinsRight[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        mZonesVsRight[ZONE_BOTTOM_RIGHT] =
            mZoneSpinsRight[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex();
        break;
    case PAGE_PITCHER:
        if (mKind == PLAYER_CREATED || IsPitcherWithPhoto() || IsPitcherWithoutPhoto()) {
            mDelivery = mDeliveryList->GetIndex();
            mStamina = (int)mStaminaList->GetNumber();
            mPickoffMove = mPickoffMoveList->GetValue();
            mFastballControl = (int)mFastballControlList->GetNumber();
            mFastballVelocity = (int)mFastballVelocityList->GetNumber();
            mPitches[0].mType = mPitch2List->GetValue();
            mPitches[0].mMovement = mPitch2MovementList->GetValue();
            mPitches[0].mTrajectory = mPitch2TrajectoryList->GetValue();
            mPitches[0].mControl = (int)mPitch2ControlList->GetNumber();
            mPitches[0].mVelocity = (int)mPitch2VelocityList->GetNumber();
            mPitches[1].mType = mPitch3List->GetValue();
            mPitches[1].mMovement = mPitch3MovementList->GetValue();
            mPitches[1].mTrajectory = mPitch3TrajectoryList->GetValue();
            mPitches[1].mControl = (int)mPitch3ControlList->GetNumber();
            mPitches[1].mVelocity = (int)mPitch3VelocityList->GetNumber();
            mPitches[2].mType = mPitch4List->GetValue();
            mPitches[2].mMovement = mPitch4MovementList->GetValue();
            mPitches[2].mTrajectory = mPitch4TrajectoryList->GetValue();
            mPitches[2].mControl = (int)mPitch4ControlList->GetNumber();
            mPitches[2].mVelocity = (int)mPitch4VelocityList->GetNumber();
            mPitches[3].mType = mPitch5List->GetValue();
            mPitches[3].mMovement = mPitch5MovementList->GetValue();
            mPitches[3].mTrajectory = mPitch5TrajectoryList->GetValue();
            mPitches[3].mControl = (int)mPitch5ControlList->GetNumber();
            mPitches[3].mVelocity = (int)mPitch5VelocityList->GetNumber();
        }
        break;
    case PAGE_BODY:
        if (mKind == PLAYER_CREATED)
            SaveBody(0, 0);
        break;
    }
}

// The answer to the question whether to leave.
void cFECreateaplayer::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice) {
        owner->SetQuiet(1);
        cFEManager::Get()->GoToNextScreen(owner);
    }
}

// Puts the two settings for the hat back and asks whether to leave, in other words for a player
// that is made here than for one of the game.
bool cFECreateaplayer::OnBack(int pad) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    gOverrideHatDecision = sOldOverrideHat;
    gWearingHat = sOldWearingHat;
    int textId = mKind != PLAYER_CREATED ? 14958 : 14999;
    popup->Set(this, OnLeaveAnswer, MayNotLeave, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
    return true;
}

// Turns to the page before.
bool cFECreateaplayer::OnPrevious(int pad) {
    mAttribSpin->OnPrevious(true);
    return true;
}

// Stops turning to the page before.
bool cFECreateaplayer::OnPreviousReleased(int pad) {
    mAttribSpin->OnPreviousReleased();
    return true;
}

// Turns to the next page.
bool cFECreateaplayer::OnNext(int pad) {
    mAttribSpin->OnNext(true);
    return true;
}

// Stops turning to the next page.
bool cFECreateaplayer::OnNextReleased(int pad) {
    mAttribSpin->OnNextReleased();
    return true;
}

// Moves up on the page. On the two pages with the strike zones the zone that is now selected lights
// up.
bool cFECreateaplayer::OnUp(int pad) {
    ClearZones();
    if (mGrid)
        mGrid->OnUp();
    int page = mAttribSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    if (page == PAGE_ZONES_LEFT || page == PAGE_ZONES_RIGHT)
        LightZone();
    return true;
}

// Up was let go: the page stops scrolling.
bool cFECreateaplayer::OnUpReleased(int pad) {
    if (mGrid)
        mGrid->OnUpReleased();
    return true;
}

// Moves down on the page, like OnUp.
bool cFECreateaplayer::OnDown(int pad) {
    ClearZones();
    if (mGrid)
        mGrid->OnDown();
    int page = mAttribSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    if (page == PAGE_ZONES_LEFT || page == PAGE_ZONES_RIGHT)
        LightZone();
    return true;
}

// Down was let go: the page stops scrolling.
bool cFECreateaplayer::OnDownReleased(int pad) {
    if (mGrid)
        mGrid->OnDownReleased();
    return true;
}

// Moves left on the page.
bool cFECreateaplayer::OnLeft(int pad) {
    if (mGrid)
        mGrid->OnLeft();
    return true;
}

// Left was let go: the page stops turning.
bool cFECreateaplayer::OnLeftReleased(int pad) {
    if (mGrid)
        mGrid->OnLeftReleased();
    return true;
}

// Moves right on the page.
bool cFECreateaplayer::OnRight(int pad) {
    if (mGrid)
        mGrid->OnRight();
    return true;
}

// Right was let go: the page stops turning.
bool cFECreateaplayer::OnRightReleased(int pad) {
    if (mGrid)
        mGrid->OnRightReleased();
    return true;
}

// The keyboard gives the first name back: the screen comes back and takes it.
void cFECreateaplayer::OnFirstNameTyped(const unsigned short* text) {
    cFECreateaplayer* screen = (cFECreateaplayer*)cFEManager::Get()->FindScreen("CREATEAPLAYER");
    screen->SetEnabled(true);
    screen->SetVisible(true);
    if (USTR_strlen(text) > 0) {
        screen->Get("FNAMETB", true)->AsText()->SetText(text);
        screen->CheckBodyCheat();
    }
}

// The same for the last name.
void cFECreateaplayer::OnLastNameTyped(const unsigned short* text) {
    cFECreateaplayer* screen = (cFECreateaplayer*)cFEManager::Get()->FindScreen("CREATEAPLAYER");
    screen->SetEnabled(true);
    screen->SetVisible(true);
    if (USTR_strlen(text) > 0) {
        screen->Get("LNAMETB", true)->AsText()->SetText(text);
        screen->CheckBodyCheat();
    }
}

// Tells the user when the name of a new player has freed the meters of the body.
void cFECreateaplayer::CheckBodyCheat() {
    if (mKind == PLAYER_CREATED && SetFreeBody(0)) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->Set(this, OnBodyCheatAnswer, 0, 14990, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        popup->Open();
    }
}

// The keyboard was closed without a name: the screen comes back.
void cFECreateaplayer::OnKeyboardClosed() {
    cFEScreen* screen = cFEManager::Get()->FindScreen("CREATEAPLAYER");
    screen->SetVisible(true);
    screen->SetEnabled(true);
}

// Opens the keyboard with the first or the last name in it, whichever row is selected.
void cFECreateaplayer::OpenKeyboard() {
    if (mGrid) {
        int field = 1;
        SetEnabled(false);
        if (!mGrid->GetRow()) {
            mKeyboard->SetText(Get("FNAMETB", true)->AsText()->GetText());
        } else {
            mKeyboard->SetText(Get("LNAMETB", true)->AsText()->GetText());
            field = 2;
        }
        mKeyboard->Start(cFETKeyboard::ALLOW_LETTERS, true, field);
    }
}

// What the player does while a line of a page is selected, and where on the field. EA's slip: the
// lines of the last page in the list are read on past its end, until a page has another number.
const char* cFECreateaplayer::FindScript(int page, int row, int* fieldSlot) {
    int best = 0;
    int count = NUM_SCRIPTS;
    int i = 0;
    while (i < count && sScripts[i].mPage != page)
        i++;
    if (i != count) {
        best = i;
        while (sScripts[i].mPage == page) {
            if (sScripts[i].mRow <= row)
                best = i++;
            else
                i++;
        }
    }
    *fieldSlot = sScripts[best].mFieldSlot;
    return sScripts[best].mScript;
}

// The drawn player uses the hands of the page.
void cFECreateaplayer::SetHands() {
    cPlayer* player = mScene->GetSinglePlayer();
    player->mAppearance.mBats = mBats;
    player->mAppearance.mThrows = mThrows;
}

// Names the way out: one for a changed player, one for a new one.
void cFECreateaplayer::GetNextScreen(char* name) {
    name[0] = 0;
    if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER)
        strcpy(name, "DONEEDIT");
    else
        strcpy(name, "DONECREATE");
}

// Whether two of the pitches are the same. The third to the fifth may all be none.
int cFECreateaplayer::HasSamePitches() {
    if (mPitches[0].mType == mPitches[1].mType || mPitches[0].mType == mPitches[2].mType ||
        mPitches[0].mType == mPitches[3].mType)
        return 1;
    if ((mPitches[1].mType == mPitches[2].mType || mPitches[1].mType == mPitches[3].mType) &&
        mPitches[1].mType != PITCHTYPE_NONE)
        return 1;
    if (mPitches[2].mType == mPitches[3].mType && mPitches[2].mType != PITCHTYPE_NONE)
        return 1;
    return 0;
}

// Whether another batting stance or delivery is picked than the one that is loaded.
int cFECreateaplayer::HasNewAnimations() {
    if (mStanceBank != sBattingStances[mStance])
        return 1;
    if ((mKind == PLAYER_CREATED || IsPitcherWithPhoto() || IsPitcherWithoutPhoto()) &&
        mDeliveryBank != sDeliveries[mDelivery])
        return 1;
    return 0;
}

// Loads the animations of the delivery and the batting stance that are picked, in place of those
// that were.
void cFECreateaplayer::LoadAnimations() {
    cAssetManager* assets = gAssetManager;
    char name[64];
    if ((mKind == PLAYER_CREATED || IsPitcherWithPhoto() || IsPitcherWithoutPhoto()) &&
        mDeliveryBank != sDeliveries[mDelivery]) {
        if (mDeliveryBank >= 0) {
            sprintf(name, "SIGP%04d", mDeliveryBank);
            assets->ReleaseAnimationBank(name);
        }
        mDeliveryBank = sDeliveries[mDelivery];
        if (mDeliveryBank >= 0) {
            sprintf(name, "SIGP%04d", mDeliveryBank);
            assets->LoadAnimationBank(name);
        }
    }
    if (mStanceBank != sBattingStances[mStance]) {
        if (mStanceBank >= 0) {
            sprintf(name, "SIGB%04d", mStanceBank);
            assets->ReleaseAnimationBank(name);
        }
        mStanceBank = sBattingStances[mStance];
        if (mStanceBank >= 0) {
            sprintf(name, "SIGB%04d", mStanceBank);
            assets->LoadAnimationBank(name);
        }
    }
}

// Frees the animations of the delivery and the batting stance.
void cFECreateaplayer::ReleaseAnimations() {
    cAssetManager* assets = gAssetManager;
    char name[64];
    if (mDeliveryBank >= 0) {
        sprintf(name, "SIGP%04d", mDeliveryBank);
        assets->ReleaseAnimationBank(name);
    }
    if (mStanceBank >= 0) {
        sprintf(name, "SIGB%04d", mStanceBank);
        assets->ReleaseAnimationBank(name);
    }
}

// The page that shows is lit while the screen is on.
void cFECreateaplayer::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    int page = mAttribSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    if (mPages[page])
        mPages[page]->SetHighlighted(enabled);
}

// Finds a created player that is not used yet; 0 when all are.
int cFECreateaplayer::FindFreeSlot(int* slot) {
    for (int i = 0; i < NUM_CREATED_PLAYERS; i++) {
        if (mSlots[i].mIsFree) {
            *slot = i;
            return 1;
        }
    }
    *slot = 0;
    return 0;
}

// Saves the player in the database: a new one in the place of the first created player that is
// free, with no contract and no injury. A player who is changed in a franchise keeps the salary.
// How often the ball goes where follows from the hand and the contact.
void cFECreateaplayer::SavePlayer() {
    cDatabaseTableManager* database = gDatabase;
    unsigned int player = 0;
    if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER) {
        player = mPlayer;
    } else {
        int slot;
        FindFreeSlot(&slot);
        mSlots[slot].mIsFree = 0;
        player = mSlots[slot].mPlayer;
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player, 0);
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_OFFERCOUNT, player, 0);
        database->WriteAuxiliaryIntByKey(
            PLAYERATTRIB_ENERGYLEVEL, player,
            database->GetAuxiliaryFieldMaximum(PLAYERATTRIB_ENERGYLEVEL));
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player, 0);
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player, 0);
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_SWINGTYPE, player, rand() % 2);
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player, rand() % 4);
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_SKIN_TONE, player, 0);
    }
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, player, 0);
    if (!cFESettings::Get()->IsFranchise() ||
        cFESettings::Get()->GetStamp() != FE_STAMP_EDITCREATEDPLAYER) {
        mSalary = GetSalary();
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player, mSalary);
    }
    database->WriteAuxiliaryTextByKey(PLAYER_FIRST_NAME, player, mFirstName);
    database->WriteAuxiliaryTextByKey(PLAYER_LAST_NAME, player, mLastName);
    if (mKind != PLAYER_WITH_PHOTO) {
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_PHOTO, player, 2);
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_AUDIOID, player,
                                         cSeason::Get()->GetAudioID(mLastName));
    }
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player, mPosition);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player, mSecondPosition);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_THROWS, player, mThrows);
    if (mStance == LEFT_HANDED_STANCE)
        mBats = HAND_LEFT;
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATS, player, mBats);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_DITTY, player, mDitty);
    PackedCalendarDate birthday;
    birthday.day = mBirthDay;
    birthday.month = mBirthMonth + 1;
    birthday.year = mBirthYear;
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, player, GetDayNumber(birthday));
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_JERSEYNUM, player, mJerseyNumber);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_HEIGHT, player, mHeight - 48);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_WEIGHT, player, mWeight - 100);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BODYTYPE, player, mBodyTypeList->GetIndex());
    if (mKind != PLAYER_WITH_PHOTO)
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_FACE, player, mFace + GENERIC_FACE - 1);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_HAIRCOLOUR, player, mHairColor - 1);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_HAIRSTYLE, player, mHairStyle - 1);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_FACIALHAIR, player, mFacialHair - 1);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATCOLOUR, player, mBatColor - 1);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_FIELDGLOVECOLOUR, player, mGloveColor - 1);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATGLOVE, player, mBatGlove);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_ELBOWGUARD, player, mElbowGuard);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_SHINGUARD, player, mShinGuard);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_WRISTBAND, player, mWristBand);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_SOCKS, player, mSocks);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_CATCHERMASK, player, mCatcherMask - 1);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATTINGSTANCE, player, sBattingStances[mStance]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_RIGHT,
                                              mContactVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_LEFT, mContactVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_RIGHT, mPowerVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_LEFT, mPowerVsLeft);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BUNTING, player, mBunting);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_PLATEDISCIPLINE, player, mPlateDiscipline);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKEFB, player, SPLIT_LEFT,
                                              mTakeFastballVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKEFB, player, SPLIT_RIGHT,
                                              mTakeFastballVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSFB, player, SPLIT_LEFT,
                                              mMissFastballVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSFB, player, SPLIT_RIGHT,
                                              mMissFastballVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASEFB, player, SPLIT_LEFT,
                                              mChaseFastballVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASEFB, player, SPLIT_RIGHT,
                                              mChaseFastballVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKESLOWBREAK, player, SPLIT_LEFT,
                                              mTakeCurveballVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKESLOWBREAK, player, SPLIT_RIGHT,
                                              mTakeCurveballVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSSLOWBREAK, player, SPLIT_LEFT,
                                              mMissCurveballVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSSLOWBREAK, player, SPLIT_RIGHT,
                                              mMissCurveballVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASESLOWBREAK, player, SPLIT_LEFT,
                                              mChaseCurveballVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASESLOWBREAK, player, SPLIT_RIGHT,
                                              mChaseCurveballVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKEHARDBREAK, player, SPLIT_LEFT,
                                              mTakeSliderVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKEHARDBREAK, player, SPLIT_RIGHT,
                                              mTakeSliderVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSHARDBREAK, player, SPLIT_LEFT,
                                              mMissSliderVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSHARDBREAK, player, SPLIT_RIGHT,
                                              mMissSliderVsRight);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASEHARDBREAK, player, SPLIT_LEFT,
                                              mChaseSliderVsLeft);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASEHARDBREAK, player, SPLIT_RIGHT,
                                              mChaseSliderVsRight);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_DURABILITY, player, mDurability);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_SPEED, player, mSpeed);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_STEALING_AGGRESSIVE, player, mStealing);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_BASERUNNING, player, mBaserunning);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_FIELDING, player, mFielding);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_RANGE, player, mRange);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_THROWSTRENGTH, player, mThrowStrength);
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_THROWACCURACY, player, mThrowAccuracy);
    if (mKind == PLAYER_CREATED || IsPitcherWithPhoto() || IsPitcherWithoutPhoto()) {
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCHER_DELIVERY, player,
                                        sDeliveries[mDelivery]);
        database->WriteExtendedIntByKey(PITCHATTRIB_STAMINA, player, mStamina);
        database->WriteExtendedIntByKey(PITCHATTRIB_CURRENT_STAMINA_NL, player, mStamina);
        database->WriteExtendedIntByKey(PITCHATTRIB_PICKOFF, player, mPickoffMove);
        database->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_MOVEMENT, player, 0);
        database->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_CONTROL, player, mFastballControl);
        database->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_VELOCITY, player, mFastballVelocity);
        database->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_DESCRIPTION, player, 0);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_TYPE, player, mPitches[0].mType);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_MOVEMENT, player, mPitches[0].mMovement);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_CONTROL, player, mPitches[0].mControl);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_VELOCITY, player, mPitches[0].mVelocity);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_DESCRIPTION, player,
                                        mPitches[0].mTrajectory);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_TYPE, player, mPitches[1].mType);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_MOVEMENT, player, mPitches[1].mMovement);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_CONTROL, player, mPitches[1].mControl);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_VELOCITY, player, mPitches[1].mVelocity);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_DESCRIPTION, player,
                                        mPitches[1].mTrajectory);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_TYPE, player, mPitches[2].mType);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_MOVEMENT, player, mPitches[2].mMovement);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_CONTROL, player, mPitches[2].mControl);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_VELOCITY, player, mPitches[2].mVelocity);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_DESCRIPTION, player,
                                        mPitches[2].mTrajectory);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_TYPE, player, mPitches[3].mType);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_MOVEMENT, player, mPitches[3].mMovement);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_CONTROL, player, mPitches[3].mControl);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_VELOCITY, player, mPitches[3].mVelocity);
        database->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_DESCRIPTION, player,
                                        mPitches[3].mTrajectory);
    }

    cPlayerGenTables* tables = new ((cMemHeap*)0x100) cPlayerGenTables;
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UL, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_TOP_LEFT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UM, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_TOP]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UR, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_TOP_RIGHT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CL, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_LEFT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CM, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_CENTER]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CR, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_RIGHT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LL, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_BOTTOM_LEFT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LM, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_BOTTOM]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LR, player, SPLIT_LEFT,
                                              mZonesVsLeft[ZONE_BOTTOM_RIGHT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UL, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_TOP_LEFT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UM, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_TOP]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_UR, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_TOP_RIGHT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CL, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_LEFT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CM, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_CENTER]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_CR, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_RIGHT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LL, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_BOTTOM_LEFT]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LM, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_BOTTOM]);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HIT_LR, player, SPLIT_RIGHT,
                                              mZonesVsRight[ZONE_BOTTOM_RIGHT]);

    int left;
    int right;
    int center;
    int flyBalls;
    int lineDrives;
    int groundBalls;
    int homeRuns;
    homeRuns = tables->mHotColdZones.GetHomeRunPercent(SPLIT_RIGHT, mBats, mContactVsRight);
    center = tables->mHotColdZones.GetCenterFieldPercent(SPLIT_RIGHT, mBats, mContactVsRight);
    left = tables->mHotColdZones.GetLeftFieldPercent(SPLIT_RIGHT, mBats, mContactVsRight);
    right = tables->mHotColdZones.GetRightFieldPercent(SPLIT_RIGHT, mBats, mContactVsRight);
    ScaleDatabaseParts(&left, &right, &center, 100);
    flyBalls = tables->mHotColdZones.GetFlyBallPercent(SPLIT_RIGHT, mBats, mContactVsRight);
    lineDrives = tables->mHotColdZones.GetLineDrivePercent(SPLIT_RIGHT, mBats, mContactVsRight);
    groundBalls = tables->mHotColdZones.GetGroundBallPercent(SPLIT_RIGHT, mBats, mContactVsRight);
    ScaleDatabaseParts(&flyBalls, &lineDrives, &groundBalls, 100);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_LF_PCT, player, SPLIT_RIGHT, left);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CF_PCT, player, SPLIT_RIGHT, center);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_RF_PCT, player, SPLIT_RIGHT, right);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HR_PCT, player, SPLIT_RIGHT, homeRuns);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_FB_PCT, player, SPLIT_RIGHT, flyBalls);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_LD_PCT, player, SPLIT_RIGHT, lineDrives);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_GB_PCT, player, SPLIT_RIGHT, groundBalls);
    homeRuns = tables->mHotColdZones.GetHomeRunPercent(SPLIT_LEFT, mBats, mContactVsLeft);
    center = tables->mHotColdZones.GetCenterFieldPercent(SPLIT_LEFT, mBats, mContactVsLeft);
    left = tables->mHotColdZones.GetLeftFieldPercent(SPLIT_LEFT, mBats, mContactVsLeft);
    right = tables->mHotColdZones.GetRightFieldPercent(SPLIT_LEFT, mBats, mContactVsLeft);
    ScaleDatabaseParts(&left, &right, &center, 100);
    flyBalls = tables->mHotColdZones.GetFlyBallPercent(SPLIT_LEFT, mBats, mContactVsLeft);
    lineDrives = tables->mHotColdZones.GetLineDrivePercent(SPLIT_LEFT, mBats, mContactVsLeft);
    groundBalls = tables->mHotColdZones.GetGroundBallPercent(SPLIT_LEFT, mBats, mContactVsLeft);
    ScaleDatabaseParts(&flyBalls, &lineDrives, &groundBalls, 100);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_LF_PCT, player, SPLIT_LEFT, left);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CF_PCT, player, SPLIT_LEFT, center);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_RF_PCT, player, SPLIT_LEFT, right);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HR_PCT, player, SPLIT_LEFT, homeRuns);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_FB_PCT, player, SPLIT_LEFT, flyBalls);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_LD_PCT, player, SPLIT_LEFT, lineDrives);
    database->WriteAuxiliarySecondaryIntByKey(LRATTRIB_GB_PCT, player, SPLIT_LEFT, groundBalls);
    delete tables;
    database->WriteAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player, mStarPower);
    if (mKind == PLAYER_CREATED)
        SaveBody(1, player);
}

// The boxes of the first and the last name open the keyboard.
bool cFECreateaplayer::OnClick(cFEElement* element) {
    if (!strcmp(element->mName, "FNAMETB") || !strcmp(element->mName, "LNAMETB"))
        OpenKeyboard();
    return false;
}

// What a player of this build and height weighs without muscles, in pounds. Every inch over the
// shortest height adds seven.
int cFECreateaplayer::GetBaseWeight(int bodyType, int height) {
    int weights[] = {110, 110, 140};
    int poundsPerInch[] = {7, 7, 7};
    int weight = weights[bodyType];
    int pounds = poundsPerInch[bodyType];
    int inches = height - SHORTEST_HEIGHT;
    if (inches > 0)
        weight += pounds * inches;
    return weight;
}

// Works out the weight of a created player from the body, and shows the weight. The weight of any
// other player stays as it is.
int cFECreateaplayer::UpdateWeight() {
    char text[100];
    int weight;
    if (mKind == PLAYER_CREATED) {
        int height = mHeightList->GetValue();
        weight = GetBaseWeight(mBodyTypeList->GetIndex(), height);
        weight += GetMuscleWeight();
        mWeight = weight;
    } else {
        weight = mWeight;
    }
    sprintf(text, "%d", weight);
    mWeightText->SetText(text);
    return weight;
}

// The bone that a meter of the body page scales. The meters up to the right biceps scale more than
// one, which TransferMeter knows itself; for them the answer means nothing.
int cFECreateaplayer::GetBone(int meter) {
    int bone = SCALED_L_FOREARM;
    switch (meter) {
    case METER_L_FOREARM:
        break;
    case METER_R_FOREARM:
        bone = SCALED_R_FOREARM;
        break;
    case METER_L_WRIST:
        bone = SCALED_L_FOREARM_TWIST;
        break;
    case METER_R_WRIST:
        bone = SCALED_R_FOREARM_TWIST;
        break;
    case METER_L_THIGH:
        bone = SCALED_L_LEG;
        break;
    case METER_R_THIGH:
        bone = SCALED_R_LEG;
        break;
    case METER_L_SHIN:
        bone = SCALED_L_SHIN;
        break;
    case METER_R_SHIN:
        bone = SCALED_R_SHIN;
        break;
    case METER_L_FOOT:
        bone = SCALED_L_FOOT;
        break;
    case METER_R_FOOT:
        bone = SCALED_R_FOOT;
        break;
    }
    return bone;
}

// Lets the meters go further than the game's own players do, for someone called Kenny, Benny or
// Teddy Lee, or for a created player who is edited and is already further than that. Says whether
// it did; false when the meters could go that far before.
int cFECreateaplayer::SetFreeBody(int player) {
    if (!mHasFreeBody) {
        if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER && player) {
            cDatabaseTableManager* database = gDatabase;
            int profile = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BONEPROFILE, player);
            float scale;
            const float margin = 0.1f;
            for (int meter = METER_L_BICEPS; meter < NUM_METERS; meter++) {
                // EA's slip: the test of the right biceps looks at the left arm.
                int bone;
                if (meter == METER_L_BICEPS || meter == METER_R_BICEPS)
                    bone = SCALED_L_ARM;
                else
                    bone = GetBone(meter);
                int part = GetBodyPart(meter);
                scale = database->GetBankValue(profile, bone);
                if (scale < sSmallestScales[part] - margin ||
                    scale > sSmallestScales[part] + sScaleRanges[part] + margin) {
                    mHasFreeBody = 1;
                    UpdateWeight();
                    return 1;
                }
            }
        }
        const char* benny = "benny";
        const char* kenny = "kenny";
        const char* teddy = "teddy";
        const char* lee = "lee";
        char firstName[16];
        char lastName[16];
        USTR_strcpyW(firstName, mFirstNameButton->GetText());
        USTR_strcpyW(lastName, mLastNameButton->GetText());
        LowerText(firstName);
        LowerText(lastName);
        if ((!strcmp(firstName, benny) || !strcmp(firstName, kenny) || !strcmp(firstName, teddy)) &&
            !strcmp(lastName, lee)) {
            mHasFreeBody = 1;
            UpdateWeight();
            return 1;
        }
    }
    return 0;
}

// Reads the body of a created player.
void cFECreateaplayer::LoadBody(int player) {
    TransferMeters(METERS_FROM_DATABASE, player);
    cDatabaseTableManager* database = gDatabase;
    int profile = FindCreatedPlayer(player);
    for (int i = 0; i < NUM_SCALED_BONES; i++)
        mBoneScales[i] = database->GetBankValue(profile, i);
    UpdateWeight();
}

// Saves what the meters say with the player, or only has the player on the screen follow them.
void cFECreateaplayer::SaveBody(int toDatabase, int player) {
    if (toDatabase)
        TransferMeters(METERS_TO_DATABASE, player);
    else
        TransferMeters(METERS_TO_SCREEN, 0);
}

// Gives the drawn player the body that is being made. It takes the place of the first created
// player's, where the drawing looks for whoever is being made.
void cFECreateaplayer::ShowBody() {
    if (mKind == PLAYER_CREATED) {
        for (int i = 0; i < NUM_SCALED_BONES; i++) {
            gAssetManager->SetBoneScale(1, i, cAssetSkeletonCache::kScaleY, mBoneScales[i]);
            gAssetManager->SetBoneScale(1, i, cAssetSkeletonCache::kScaleZ, mBoneScales[i]);
        }
    }
}

// How thick a meter, from 0 to 1, makes the bones of a part of the body.
float cFECreateaplayer::GetScale(int part, float meter) {
    float scale = 0.0f;
    if (mHasFreeBody)
        scale = sSmallestFreeScales[part] + sFreeScaleRanges[part] * meter;
    else
        scale = sSmallestScales[part] + sScaleRanges[part] * meter;
    return scale;
}

// How full the meter is for bones of this thickness, from 0 to 1. isLimited takes the usual range
// even when the meters go further.
float cFECreateaplayer::GetMeter(int part, int isLimited, float scale) {
    float meter = 0.0f;
    if (mHasFreeBody && !isLimited)
        meter = (scale - sSmallestFreeScales[part]) / sFreeScaleRanges[part];
    else
        meter = (scale - sSmallestScales[part]) / sScaleRanges[part];
    if (meter < 0.0f)
        meter = 0.0f;
    else if (meter > 1.0f)
        meter = 1.0f;
    return meter;
}

// Moves all the meters one way or the other. When there is a player, the body is theirs; else it
// can only be the one of the build that is picked.
void cFECreateaplayer::TransferMeters(int transfer, int player) {
    int profile = -1;
    if (player) {
        profile = FindCreatedPlayer(player);
        if (transfer == METERS_TO_DATABASE)
            gDatabase->WriteAuxiliaryIntByKey(PLAYERATTRIB_BONEPROFILE, player, profile);
    } else if (transfer == METERS_FROM_BODY_TYPE) {
        int bodyType = mBodyTypeList->GetIndex();
        profile = sBodyTypeProfiles[bodyType];
    }
    for (int meter = 0; meter < NUM_METERS; meter++)
        TransferMeter(meter, GetBodyPart(meter), transfer, player, profile);
}

// The part of the body that a meter is for: the left and the right one share it.
int cFECreateaplayer::GetBodyPart(int meter) {
    switch (meter) {
    case METER_UPPER_BODY:
        return BODYPART_UPPER_BODY;
    case METER_LOWER_BODY:
        return BODYPART_LOWER_BODY;
    case METER_L_BICEPS:
    case METER_R_BICEPS:
        return BODYPART_BICEPS;
    case METER_L_FOREARM:
    case METER_R_FOREARM:
        return BODYPART_FOREARMS;
    case METER_L_WRIST:
    case METER_R_WRIST:
        return BODYPART_WRISTS;
    case METER_L_THIGH:
    case METER_R_THIGH:
        return BODYPART_THIGHS;
    case METER_L_SHIN:
    case METER_R_SHIN:
        return BODYPART_SHINS;
    case METER_L_FOOT:
    case METER_R_FOOT:
        return BODYPART_FEET;
    default:
        return BODYPART_FEET;
    }
}

// Which of the created players this is; -1 for anyone else.
int cFECreateaplayer::FindCreatedPlayer(int player) {
    for (int i = 0; i < NUM_CREATED_PLAYERS; i++) {
        if (player == GetCreatedPlayerKey(i))
            return i;
    }
    return -1;
}

// Moves one meter: to the bones that are drawn, to a body of the database, or from there or from
// one of the game's bodies.
void cFECreateaplayer::TransferMeter(int meter, int part, int transfer, int player, int profile) {
    int toDatabase = transfer == METERS_TO_DATABASE;
    int toScreen = transfer == METERS_TO_SCREEN;
    float value = GetMeterValue(mMeters[meter]);
    cDatabaseTableManager* database = gDatabase;
    float scale = GetScale(part, value);
    int bone = SCALED_L_COLLER_BONE;
    int hasOneBone = 1;
    switch (meter) {
    case METER_UPPER_BODY:
        hasOneBone = 0;
        if (toDatabase) {
            database->SetBankValue(profile, SCALED_NECK, scale);
            database->SetBankValue(profile, SCALED_MIDDLE_SPINE, scale);
            database->SetBankValue(profile, SCALED_UPPER_SPINE, scale);
            database->SetBankValue(profile, SCALED_R_COLLER_BONE, scale);
            database->SetBankValue(profile, SCALED_L_COLLER_BONE, scale);
        } else if (toScreen) {
            mBoneScales[SCALED_NECK] = scale;
            mBoneScales[SCALED_MIDDLE_SPINE] = scale;
            mBoneScales[SCALED_UPPER_SPINE] = scale;
            mBoneScales[SCALED_R_COLLER_BONE] = scale;
            mBoneScales[SCALED_L_COLLER_BONE] = scale;
        } else {
            float old = 0.0f;
            if (transfer == METERS_FROM_BODY_TYPE)
                old = GetBoneScale(gAssetManager->GetSkeletonCache()->GetBoneProfile(profile),
                                   SCALED_L_COLLER_BONE);
            else
                old = database->GetBankValue(profile, SCALED_L_COLLER_BONE);
            ShowScale(meter, old);
        }
        break;
    case METER_LOWER_BODY:
        hasOneBone = 0;
        if (toDatabase) {
            database->SetBankValue(profile, SCALED_HIPS, scale);
            database->SetBankValue(profile, SCALED_LOWER_SPINE, scale);
        } else if (toScreen) {
            mBoneScales[SCALED_HIPS] = scale;
            mBoneScales[SCALED_LOWER_SPINE] = scale;
        } else {
            float old = 0.0f;
            if (transfer == METERS_FROM_BODY_TYPE)
                old = GetBoneScale(gAssetManager->GetSkeletonCache()->GetBoneProfile(profile),
                                   SCALED_HIPS);
            else
                old = database->GetBankValue(profile, SCALED_HIPS);
            ShowScale(meter, old);
        }
        break;
    case METER_L_BICEPS:
        hasOneBone = 0;
        if (toDatabase) {
            database->SetBankValue(profile, SCALED_L_ARM, scale);
            database->SetBankValue(profile, SCALED_L_ARM_TWIST, scale);
        } else if (toScreen) {
            mBoneScales[SCALED_L_ARM] = scale;
            mBoneScales[SCALED_L_ARM_TWIST] = scale;
        } else {
            float old = 0.0f;
            if (transfer == METERS_FROM_BODY_TYPE)
                old = GetBoneScale(gAssetManager->GetSkeletonCache()->GetBoneProfile(profile),
                                   SCALED_L_ARM);
            else
                old = database->GetBankValue(profile, SCALED_L_ARM);
            ShowScale(meter, old);
        }
        break;
    case METER_R_BICEPS:
        hasOneBone = 0;
        if (toDatabase) {
            database->SetBankValue(profile, SCALED_R_ARM, scale);
            database->SetBankValue(profile, SCALED_R_ARM_TWIST, scale);
        } else if (toScreen) {
            mBoneScales[SCALED_R_ARM] = scale;
            mBoneScales[SCALED_R_ARM_TWIST] = scale;
        } else {
            float old = 0.0f;
            if (transfer == METERS_FROM_BODY_TYPE)
                old = GetBoneScale(gAssetManager->GetSkeletonCache()->GetBoneProfile(profile),
                                   SCALED_R_ARM);
            else
                old = database->GetBankValue(profile, SCALED_R_ARM);
            ShowScale(meter, old);
        }
        break;
    default:
        bone = GetBone(meter);
        break;
    }
    if (hasOneBone) {
        if (toDatabase) {
            database->SetBankValue(profile, bone, scale);
        } else if (toScreen) {
            mBoneScales[bone] = scale;
        } else {
            float old = 0.0f;
            if (transfer == METERS_FROM_BODY_TYPE)
                old = GetBoneScale(gAssetManager->GetSkeletonCache()->GetBoneProfile(profile), bone);
            else
                old = database->GetBankValue(profile, bone);
            ShowScale(meter, old);
        }
    }
}

// The scale as the database would keep it: it goes in and out of the last created player's body,
// which is put back.
float cFECreateaplayer::RoundScale(float scale) {
    cDatabaseTableManager* database = gDatabase;
    float old = database->GetBankValue(NUM_CREATED_PLAYERS - 1, SCALED_L_FOREARM_TWIST);
    database->SetBankValue(NUM_CREATED_PLAYERS - 1, SCALED_L_FOREARM_TWIST, scale);
    float rounded = database->GetBankValue(NUM_CREATED_PLAYERS - 1, SCALED_L_FOREARM_TWIST);
    database->SetBankValue(NUM_CREATED_PLAYERS - 1, SCALED_L_FOREARM_TWIST, old);
    return rounded;
}

// The meter in the usual range, as it would be after saving.
float cFECreateaplayer::RoundMeter(int part, float meter) {
    float scale = GetScale(part, meter);
    if (scale < sSmallestScales[part])
        scale = sSmallestScales[part];
    else if (scale > sSmallestScales[part] + sScaleRanges[part])
        scale = sSmallestScales[part] + sScaleRanges[part];
    scale = RoundScale(scale);
    float rounded = GetMeter(part, 1, scale);
    return rounded;
}

// Shows how thick the bones are on their meter.
void cFECreateaplayer::ShowScale(int meter, float scale) {
    float value = GetMeter(GetBodyPart(meter), 0, scale);
    SetMeterValue(mMeters[meter], value);
}

// What the muscles of all the parts weigh, in pounds. The weight of a part counts for the left and
// for the right one.
int cFECreateaplayer::GetMuscleWeight() {
    int weight = 0;
    float value = 0.0f;
    int bodyType = mBodyTypeList->GetIndex();
    for (int meter = 0; meter < NUM_METERS; meter++) {
        int part = GetBodyPart(meter);
        value = GetMeterValue(mMeters[meter]);
        weight += GetPartWeight(part, bodyType, value);
    }
    return weight;
}

// What the muscles of one part weigh: its share of the most that the build has there.
int cFECreateaplayer::GetPartWeight(int part, int bodyType, float meter) {
    float share = RoundMeter(part, meter);
    int most = 0;
    switch (bodyType) {
    case BODYTYPE_THIN:
        most = sThinPartWeights[part];
        break;
    case BODYTYPE_AVERAGE:
        most = sAveragePartWeights[part];
        break;
    case BODYTYPE_HEAVY:
        most = sHeavyPartWeights[part];
        break;
    }
    return (int)(most * share);
}

// Gives the player the body that goes with the build that is picked.
void cFECreateaplayer::ResetBody() {
    int bodyType = mBodyTypeList->GetIndex();
    cAssetSkeletonCache::BoneProfile* profile =
        gAssetManager->GetSkeletonCache()->GetBoneProfile(sBodyTypeProfiles[bodyType]);
    TransferMeters(METERS_FROM_BODY_TYPE, 0);
    for (int i = 0; i < NUM_SCALED_BONES; i++)
        mBoneScales[i] = GetBoneScale(profile, i);
    UpdateWeight();
}

// How thick one of the game's bodies has a bone: halfway between its two directions.
float cFECreateaplayer::GetBoneScale(cAssetSkeletonCache::BoneProfile* profile, int bone) {
    float y = profile->mScales[bone * 2];
    float z = profile->mScales[bone * 2 + 1];
    return (y + z) * 0.5f;
}

// Fills the list of the second positions with "none", which counts as the first position, and all
// others a fielder can have. A pitcher only has "none", which counts as the other kind of pitcher.
void cFECreateaplayer::FillSecondPositions(int position, int second) {
    mSecondPositionList->Clear();
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
        second = position == POSITION_PITCHER ? POSITION_RELIEVER : POSITION_PITCHER;
        mSecondPositionList->Add(9735, second);
        mPages[PAGE_GENERAL]->Get("SECONDSG", true)->SetEnabled(false);
    } else {
        mPages[PAGE_GENERAL]->Get("SECONDSG", true)->SetEnabled(true);
        if (second == POSITION_PITCHER || second == POSITION_RELIEVER)
            second = position;
        mSecondPositionList->Add(9735, position);
        if (position != POSITION_CATCHER)
            mSecondPositionList->Add(9663, POSITION_CATCHER);
        if (position != POSITION_FIRST_BASE)
            mSecondPositionList->Add(9656, POSITION_FIRST_BASE);
        if (position != POSITION_SECOND_BASE)
            mSecondPositionList->Add(9657, POSITION_SECOND_BASE);
        if (position != POSITION_THIRD_BASE)
            mSecondPositionList->Add(9659, POSITION_THIRD_BASE);
        if (position != POSITION_SHORTSTOP)
            mSecondPositionList->Add(9658, POSITION_SHORTSTOP);
        if (position != POSITION_LEFT_FIELD)
            mSecondPositionList->Add(9660, POSITION_LEFT_FIELD);
        if (position != POSITION_CENTER_FIELD)
            mSecondPositionList->Add(9661, POSITION_CENTER_FIELD);
        if (position != POSITION_RIGHT_FIELD)
            mSecondPositionList->Add(9662, POSITION_RIGHT_FIELD);
        if (position != POSITION_OUTFIELD)
            mSecondPositionList->Add(9674, POSITION_OUTFIELD);
        if (position != POSITION_INFIELD)
            mSecondPositionList->Add(9672, POSITION_INFIELD);
        if (position != POSITION_UTILITY)
            mSecondPositionList->Add(9675, POSITION_UTILITY);
    }
    mSecondPositionList->SelectValue(second);
}

// Fills the list of the positions. Someone who plays for a club stays a pitcher or a fielder, a new
// player or a created one without a club can become any.
void cFECreateaplayer::FillPositions(int position) {
    mPositionList->Clear();
    if (mKind != PLAYER_CREATED || (mPlayer && gDatabase->GetPlayerTeam(mPlayer))) {
        int player = cFESettings::Get()->mData.mEditedPlayer;
        if (gDatabase->IsPitcher(player)) {
            mPositionList->Add(9665, POSITION_PITCHER);
            mPositionList->Add(14400, POSITION_RELIEVER);
        } else {
            mPositionList->Add(9663, POSITION_CATCHER);
            mPositionList->Add(9656, POSITION_FIRST_BASE);
            mPositionList->Add(9657, POSITION_SECOND_BASE);
            mPositionList->Add(9659, POSITION_THIRD_BASE);
            mPositionList->Add(9658, POSITION_SHORTSTOP);
            mPositionList->Add(9660, POSITION_LEFT_FIELD);
            mPositionList->Add(9661, POSITION_CENTER_FIELD);
            mPositionList->Add(9662, POSITION_RIGHT_FIELD);
        }
    } else {
        mPositionList->Add(9665, POSITION_PITCHER);
        mPositionList->Add(9663, POSITION_CATCHER);
        mPositionList->Add(9656, POSITION_FIRST_BASE);
        mPositionList->Add(9657, POSITION_SECOND_BASE);
        mPositionList->Add(9659, POSITION_THIRD_BASE);
        mPositionList->Add(9658, POSITION_SHORTSTOP);
        mPositionList->Add(9660, POSITION_LEFT_FIELD);
        mPositionList->Add(9661, POSITION_CENTER_FIELD);
        mPositionList->Add(9662, POSITION_RIGHT_FIELD);
        mPositionList->Add(14400, POSITION_RELIEVER);
    }
    mPositionList->SelectValue(position);
}

// Does what a button says: turns to the meters of the other side of the body, puts the selected
// part back to what the build has, saves, or opens the keyboard for the selected name. A pitcher
// with the same pitch twice can't be saved.
void cFECreateaplayer::OnNavBar(int command, int pad) {
    int left = 0;
    int right = 0;
    int bone = SCALED_L_COLLER_BONE;
    int row = mPages[PAGE_BODY]->GetRow();
    switch (row) {
    case BODYPART_LOWER_BODY:
        left = METER_LOWER_BODY;
        bone = SCALED_HIPS;
        break;
    case BODYPART_BICEPS:
        left = METER_L_BICEPS;
        right = METER_R_BICEPS;
        bone = SCALED_L_ARM;
        break;
    case BODYPART_FOREARMS:
        left = METER_L_FOREARM;
        right = METER_R_FOREARM;
        bone = SCALED_L_FOREARM;
        break;
    case BODYPART_WRISTS:
        left = METER_L_WRIST;
        right = METER_R_WRIST;
        bone = SCALED_L_FOREARM_TWIST;
        break;
    case BODYPART_THIGHS:
        left = METER_L_THIGH;
        right = METER_R_THIGH;
        bone = SCALED_L_LEG;
        break;
    case BODYPART_SHINS:
        left = METER_L_SHIN;
        right = METER_R_SHIN;
        bone = SCALED_L_SHIN;
        break;
    case BODYPART_FEET:
        left = METER_L_FOOT;
        right = METER_R_FOOT;
        bone = SCALED_L_FOOT;
        break;
    }

    switch (command) {
    case COMMAND_NEXT_SIDE: {
        mBodySide = (mBodySide + 1) % NUM_SIDES;
        int count = mPages[PAGE_BODY]->GetRowCount();
        for (int i = BODYPART_BICEPS; i < count; i++) { // never the first two parts
            mPages[PAGE_BODY]
                ->GetCell(i, 0)
                ->Get("SIDE", true)
                ->AsTextList()
                ->SetIndex(mBodySide);
            switch (i) {
            case BODYPART_UPPER_BODY:
                left = METER_UPPER_BODY;
                break;
            case BODYPART_LOWER_BODY:
                left = METER_LOWER_BODY;
                break;
            case BODYPART_BICEPS:
                left = METER_L_BICEPS;
                right = METER_R_BICEPS;
                break;
            case BODYPART_FOREARMS:
                left = METER_L_FOREARM;
                right = METER_R_FOREARM;
                break;
            case BODYPART_WRISTS:
                left = METER_L_WRIST;
                right = METER_R_WRIST;
                break;
            case BODYPART_THIGHS:
                left = METER_L_THIGH;
                right = METER_R_THIGH;
                break;
            case BODYPART_SHINS:
                left = METER_L_SHIN;
                right = METER_R_SHIN;
                break;
            case BODYPART_FEET:
                left = METER_L_FOOT;
                right = METER_R_FOOT;
                break;
            }
            if (mBodySide == SIDE_RIGHT) {
                mMeters[left]->SetEnabled(false);
                mMeters[right]->SetEnabled(true);
            } else if (mBodySide == SIDE_LEFT) {
                mMeters[left]->SetEnabled(true);
                mMeters[right]->SetEnabled(false);
            } else {
                mMeters[left]->SetEnabled(true);
                mMeters[right]->SetEnabled(true);
            }
        }
        break;
    }
    case COMMAND_RESET_PART: {
        int bodyType = mBodyTypeList->GetIndex();
        float scale = GetBoneScale(
            gAssetManager->GetSkeletonCache()->GetBoneProfile(sBodyTypeProfiles[bodyType]), bone);
        ShowScale(left, scale);
        if (row > BODYPART_LOWER_BODY)
            ShowScale(right, scale);
        UpdateWeight();
        break;
    }
    case COMMAND_SAVE:
        if (!HasSamePitches() || (mPositionList->GetValue() != POSITION_PITCHER &&
                                  mPositionList->GetValue() != POSITION_RELIEVER)) {
            ShowMessage(MESSAGE_SAVE);
            mIsSaving = 1;
        } else {
            ShowMessage(MESSAGE_SAME_PITCHES);
            mHasPitchMessage = 1;
        }
        break;
    case COMMAND_TYPE_NAME:
        if (mGrid && mPage == PAGE_GENERAL) {
            int line = mGrid->GetRow();
            if (line == ROW_FIRST_NAME && mFirstNameButton->IsEnabled()) {
                mKeyboard->SetText(0);
                mKeyboard->SetMaxLength(MAX_FIRST_NAME);
                mKeyboard->SetDoneCallback(OnFirstNameTyped);
                OpenKeyboard();
            } else if (line == ROW_LAST_NAME && mLastNameButton->IsEnabled()) {
                mKeyboard->SetText(0);
                mKeyboard->SetMaxLength(MAX_LAST_NAME);
                mKeyboard->SetDoneCallback(OnLastNameTyped);
                OpenKeyboard();
            }
        }
        break;
    }
}

// Whether the player is a pitcher of the game with a face of their own.
bool cFECreateaplayer::IsPitcherWithPhoto() {
    if (mKind == PLAYER_WITH_PHOTO) {
        int position = gDatabase->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, mPlayer);
        if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
            return true;
    }
    return false;
}

// Whether the player is a pitcher of the game without one.
bool cFECreateaplayer::IsPitcherWithoutPhoto() {
    if (mKind == PLAYER_WITHOUT_PHOTO) {
        int position = gDatabase->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, mPlayer);
        if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
            return true;
    }
    return false;
}

// Notes who is changed, and tells the drawing of the player.
void cFECreateaplayer::SetPlayer(int kind, int player) {
    mKind = kind;
    mPlayer = player;
    if (kind == PLAYER_CREATED)
        SetMenuPlayer(1, player);
    else
        SetMenuPlayer(0, player);
}

// Whether the spin is one of the eighteen zones of the two pages.
int cFECreateaplayer::IsZoneSpin(cFESpinGroup* spin) {
    if (spin == mZoneSpinsLeft[ZONE_TOP_LEFT] || spin == mZoneSpinsLeft[ZONE_TOP] ||
        spin == mZoneSpinsLeft[ZONE_TOP_RIGHT] || spin == mZoneSpinsLeft[ZONE_LEFT] ||
        spin == mZoneSpinsLeft[ZONE_CENTER] || spin == mZoneSpinsLeft[ZONE_RIGHT] ||
        spin == mZoneSpinsLeft[ZONE_BOTTOM_LEFT] || spin == mZoneSpinsLeft[ZONE_BOTTOM] ||
        spin == mZoneSpinsLeft[ZONE_BOTTOM_RIGHT] || spin == mZoneSpinsRight[ZONE_TOP_LEFT] ||
        spin == mZoneSpinsRight[ZONE_TOP] || spin == mZoneSpinsRight[ZONE_TOP_RIGHT] ||
        spin == mZoneSpinsRight[ZONE_LEFT] || spin == mZoneSpinsRight[ZONE_CENTER] ||
        spin == mZoneSpinsRight[ZONE_RIGHT] || spin == mZoneSpinsRight[ZONE_BOTTOM_LEFT] ||
        spin == mZoneSpinsRight[ZONE_BOTTOM] || spin == mZoneSpinsRight[ZONE_BOTTOM_RIGHT])
        return 1;
    return 0;
}

// Colours a zone in the picture as its line says: cold, normal or hot.
void cFECreateaplayer::ShowZone(cFESpinGroup* spin) {
    if (spin == mZoneSpinsLeft[ZONE_TOP_LEFT]) {
        cFEShapeList* square = mZoneArtLeft->Get("TOPLEFTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsLeft[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_TOP]) {
        cFEShapeList* square = mZoneArtLeft->Get("TOPC", true)->AsShapeList();
        square->SetIndex(mZoneSpinsLeft[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_TOP_RIGHT]) {
        cFEShapeList* square = mZoneArtLeft->Get("TOPRIGHTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsLeft[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_LEFT]) {
        cFEShapeList* square = mZoneArtLeft->Get("LEFTC", true)->AsShapeList();
        square->SetIndex(mZoneSpinsLeft[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_CENTER]) {
        cFEShapeList* square = mZoneArtLeft->Get("CENTERC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsLeft[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_RIGHT]) {
        cFEShapeList* square = mZoneArtLeft->Get("RIGHTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsLeft[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_BOTTOM_LEFT]) {
        cFEShapeList* square = mZoneArtLeft->Get("BOTTOMLEFTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsLeft[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_BOTTOM]) {
        cFEShapeList* square = mZoneArtLeft->Get("BOTTOMC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsLeft[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsLeft[ZONE_BOTTOM_RIGHT]) {
        cFEShapeList* square = mZoneArtLeft->Get("BOTTOMRIGHTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsLeft[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_TOP_LEFT]) {
        cFEShapeList* square = mZoneArtRight->Get("TOPLEFTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_TOP_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_TOP]) {
        cFEShapeList* square = mZoneArtRight->Get("TOPC", true)->AsShapeList();
        square->SetIndex(mZoneSpinsRight[ZONE_TOP]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_TOP_RIGHT]) {
        cFEShapeList* square = mZoneArtRight->Get("TOPRIGHTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_TOP_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_LEFT]) {
        cFEShapeList* square = mZoneArtRight->Get("LEFTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_CENTER]) {
        cFEShapeList* square = mZoneArtRight->Get("CENTERC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_CENTER]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_RIGHT]) {
        cFEShapeList* square = mZoneArtRight->Get("RIGHTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_BOTTOM_LEFT]) {
        cFEShapeList* square = mZoneArtRight->Get("BOTTOMLEFTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_BOTTOM_LEFT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_BOTTOM]) {
        cFEShapeList* square = mZoneArtRight->Get("BOTTOMC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_BOTTOM]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    } else if (spin == mZoneSpinsRight[ZONE_BOTTOM_RIGHT]) {
        cFEShapeList* square = mZoneArtRight->Get("BOTTOMRIGHTC", true)->AsShapeList();
        square->SetIndex(
            mZoneSpinsRight[ZONE_BOTTOM_RIGHT]->Get("HOTCOLD", true)->AsTextList()->GetIndex());
    }
}

// Lights the square of the selected zone up in the picture of the page that shows.
void cFECreateaplayer::LightZone() {
    cFEButton* square = 0;
    if (mPages[PAGE_ZONES_LEFT]->IsVisible()) {
        if (mZoneSpinsLeft[ZONE_TOP_LEFT]->IsHighlighted())
            square = mZoneArtLeft->Get("TOPLEFTSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_TOP]->IsHighlighted())
            square = mZoneArtLeft->Get("TOPSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_TOP_RIGHT]->IsHighlighted())
            square = mZoneArtLeft->Get("TOPRIGHTSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_LEFT]->IsHighlighted())
            square = mZoneArtLeft->Get("LEFTSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_CENTER]->IsHighlighted())
            square = mZoneArtLeft->Get("CENTERSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_RIGHT]->IsHighlighted())
            square = mZoneArtLeft->Get("RIGHTSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_BOTTOM_LEFT]->IsHighlighted())
            square = mZoneArtLeft->Get("BOTTOMLSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_BOTTOM]->IsHighlighted())
            square = mZoneArtLeft->Get("BOTTOMSQUARE", true)->AsButton();
        else if (mZoneSpinsLeft[ZONE_BOTTOM_RIGHT]->IsHighlighted())
            square = mZoneArtLeft->Get("BOTTOMRSQUARE", true)->AsButton();
    } else if (mPages[PAGE_ZONES_RIGHT]->IsVisible()) {
        if (mZoneSpinsRight[ZONE_TOP_LEFT]->IsHighlighted())
            square = mZoneArtRight->Get("TOPLEFTSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_TOP]->IsHighlighted())
            square = mZoneArtRight->Get("TOPSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_TOP_RIGHT]->IsHighlighted())
            square = mZoneArtRight->Get("TOPRIGHTSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_LEFT]->IsHighlighted())
            square = mZoneArtRight->Get("LEFTSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_CENTER]->IsHighlighted())
            square = mZoneArtRight->Get("CENTERSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_RIGHT]->IsHighlighted())
            square = mZoneArtRight->Get("RIGHTSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_BOTTOM_LEFT]->IsHighlighted())
            square = mZoneArtRight->Get("BOTTOMLSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_BOTTOM]->IsHighlighted())
            square = mZoneArtRight->Get("BOTTOMSQUARE", true)->AsButton();
        else if (mZoneSpinsRight[ZONE_BOTTOM_RIGHT]->IsHighlighted())
            square = mZoneArtRight->Get("BOTTOMRSQUARE", true)->AsButton();
    }
    if (square) {
        square->SetVisible(true);
        square->SetEnabled(true);
        square->SetHighlighted(true);
        square->SetFollowsPointer(false);
    }
}

// Puts the lights of all squares of both pictures out.
void cFECreateaplayer::ClearZones() {
    cFEButton* square = mZoneArtLeft->Get("TOPLEFTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("TOPSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("TOPRIGHTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("LEFTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("CENTERSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("RIGHTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("BOTTOMLSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("BOTTOMSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtLeft->Get("BOTTOMRSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("TOPLEFTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("TOPSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("TOPRIGHTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("LEFTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("CENTERSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("RIGHTSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("BOTTOMLSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("BOTTOMSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
    square = mZoneArtRight->Get("BOTTOMRSQUARE", true)->AsButton();
    square->SetHighlighted(false);
    square->SetEnabled(false);
    square->SetVisible(false);
}

// Fills the list with the ways a pitch can break. Six kinds only break to one side, and some of
// them straight down; the side depends on the hand that throws.
void cFECreateaplayer::FillTrajectories(cFETextList* trajectories, int pitch) {
    int texts[] = {23223, 23224, 23225, 23226, 23227, 23228, 23229, 23230};
    int throws = mThrows;
    trajectories->Clear();
    switch (pitch) {
    case PITCH_CHANGEUP:
        trajectories->Add(texts[TRAJECTORY_NONE], TRAJECTORY_NONE);
        trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
        break;
    case PITCH_CURVE:
        switch (throws) {
        case HAND_LEFT:
            trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
            trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
            break;
        case HAND_RIGHT:
            trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
            trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
            break;
        }
        break;
    case PITCH_KNUCKLE:
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        break;
    case PITCH_SCREWBALL:
        switch (throws) {
        case HAND_LEFT:
            trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
            trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
            break;
        case HAND_RIGHT:
            trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
            break;
        }
        break;
    case PITCH_SINKER:
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        break;
    case PITCH_SLIDER:
        switch (throws) {
        case HAND_LEFT:
            trajectories->Add(texts[TRAJECTORY_RIGHT], TRAJECTORY_RIGHT);
            trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
            trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
            break;
        case HAND_RIGHT:
            trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
            trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
            trajectories->Add(texts[TRAJECTORY_LEFT], TRAJECTORY_LEFT);
            break;
        }
        break;
    case PITCH_SPLITFINGER:
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        break;
    case PITCH_TWOSEAM:
        switch (throws) {
        case HAND_LEFT:
            trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
            trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
            break;
        case HAND_RIGHT:
            trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
            break;
        }
        break;
    case PITCH_CUTTER:
        switch (throws) {
        case HAND_LEFT:
            trajectories->Add(texts[TRAJECTORY_RIGHT], TRAJECTORY_RIGHT);
            trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
            break;
        case HAND_RIGHT:
            trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
            trajectories->Add(texts[TRAJECTORY_LEFT], TRAJECTORY_LEFT);
            break;
        }
        break;
    case PITCH_CIRCLECHANGE:
        trajectories->Add(texts[TRAJECTORY_NONE], TRAJECTORY_NONE);
        trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
        break;
    case PITCH_FORKBALL:
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        break;
    case PITCH_KNUCKLECURVE:
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        break;
    case PITCH_PALMBALL:
        trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
        trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
        trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
        trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
        break;
    case PITCH_SLURVE:
        switch (throws) {
        case HAND_LEFT:
            trajectories->Add(texts[TRAJECTORY_RIGHT], TRAJECTORY_RIGHT);
            trajectories->Add(texts[TRAJECTORY_RIGHT_DOWN], TRAJECTORY_RIGHT_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_RIGHT], TRAJECTORY_DOWN_RIGHT);
            trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
            break;
        case HAND_RIGHT:
            trajectories->Add(texts[TRAJECTORY_DOWN], TRAJECTORY_DOWN);
            trajectories->Add(texts[TRAJECTORY_DOWN_LEFT], TRAJECTORY_DOWN_LEFT);
            trajectories->Add(texts[TRAJECTORY_LEFT_DOWN], TRAJECTORY_LEFT_DOWN);
            trajectories->Add(texts[TRAJECTORY_LEFT], TRAJECTORY_LEFT);
            break;
        }
        break;
    case PITCHTYPE_NONE:
        trajectories->Add(texts[TRAJECTORY_NONE], TRAJECTORY_NONE);
        break;
    }
}

// The pointer lights up the zone it is on.
bool cFECreateaplayer::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mPages[PAGE_ZONES_LEFT] || element == mPages[PAGE_ZONES_RIGHT]) {
        ClearZones();
        LightZone();
    }
    return false;
}

// The third, fourth and fifth pitch can only be set up when the player throws one.
void cFECreateaplayer::UpdatePitchRows() {
    if (!mPitch3List->GetValue()) {
        Get("PITCH3MOVESG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH3TRAJSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH3CONTROLSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH3VELOCSG", true)->AsSpinGroup()->SetEnabled(false);
    } else {
        Get("PITCH3MOVESG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH3TRAJSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH3CONTROLSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH3VELOCSG", true)->AsSpinGroup()->SetEnabled(true);
    }
    if (!mPitch4List->GetValue()) {
        Get("PITCH4MOVESG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH4TRAJSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH4CONTROLSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH4VELOCSG", true)->AsSpinGroup()->SetEnabled(false);
    } else {
        Get("PITCH4MOVESG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH4TRAJSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH4CONTROLSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH4VELOCSG", true)->AsSpinGroup()->SetEnabled(true);
    }
    if (!mPitch5List->GetValue()) {
        Get("PITCH5MOVESG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH5TRAJSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH5CONTROLSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH5VELOCSG", true)->AsSpinGroup()->SetEnabled(false);
    } else {
        Get("PITCH5MOVESG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH5TRAJSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH5CONTROLSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH5VELOCSG", true)->AsSpinGroup()->SetEnabled(true);
    }
}
