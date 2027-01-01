// scenerenderer.cpp: draws the scenes, layer by layer, and chooses how detailed the model of each
// player is. See scenerenderer.h. Built inside render_all.cpp; the file name is ours.
#include "common/render/scenerenderer.h"

#include "common/ai/bench/benchai.h"
#include "common/ai/general/basedirections.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/collider.h"
#include "common/ai/physics/collidermanager.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/animation/animclientregistry.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/cameraview.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/database/gamesettings.h"
#include "common/interface/animationpreview.h"
#include "common/render/beastlight.h"
#include "common/render/debugtext.h"
#include "common/render/gputimer.h"
#include "common/render/native_render_api.h"
#include "common/render/screeneffects.h"
#include "common/render/sharedrenderclient.h"
#include "common/script/scriptcommandcontext.h"
#include "eagl/spheremapmanager.h"
#include "gc/exception/framerategraph.h"
#include "gc/exception/gameloop.h"
#include "common/debug/debugsettings.h"
#include "gc/exception/gameglobals.h"

#include <stdlib.h>

// The level of detail of the player in a field slot.
struct SlotLevel {
    int mSlot;
    int mLevel;
};

// Lines of the debug menu.
bool gShowGPUTimer = false;
bool gDrawFlashes = false;
bool gDrawFrameRateGraph = false;
float gFlashIntensity = 0.0f;

int gDrawReflections = 1;

const int gDrawnAnimKindCount = 18;
int gDrawnAnimKinds[gDrawnAnimKindCount] = {13, 16, 15, 14, 1, 5, 2, 3, 6, 7, 9, 18, 19, 8, 17, 10, 11, 12};

// The kinds of object that the pictures of the bases show, and the kind that the players are.
enum { kPiPAnimKindCount = 2, kPlayerAnimKindCount = 1 };
int gPiPAnimKinds[kPiPAnimKindCount] = {15, 3};
int gPlayerAnimKinds[kPlayerAnimKindCount] = {3};

bool gDrawPRSUmpires = false; // lets ListShowdownPlayers draw the umpires in its table
bool gBallJustHit = false;    // the players are listed by the hit's table
bool gLivePlayShown = false;  // nothing reads it
bool gFarPlayersTakeTurns = false;

// Up to which measure of distance a player has each level on the screen.
float gLevelLimits[kModelLevelCount] = {
    48.0f * 48.0f, 96.0f * 96.0f, 192.0f * 192.0f, 60000.0f * 60000.0f
};
// How long after the hit the players are not measured, in seconds, by how many pictures of the
// bases are open.
float gJustHitTimes[4] = {0.3f, 0.4f, 0.5f, 0.7f};

// Which level each of these players has, in each kind of picture. The others are not drawn or are
// on the least detailed level.
enum { kSlotLevelCount = 4 };
SlotLevel gDuelLevels[kSlotLevelCount] = {
    {kSlotCatcher, 2}, {kSlotBatter, 0}, {kSlotPitcher, 0}, {kSlotUmpire, 2}
};
SlotLevel gPitcherShowdownLevels[3] = {{kSlotCatcher, 3}, {kSlotBatter, 0}, {kSlotPitcher, 0}};
SlotLevel gBattingViewLevels[3] = {{kSlotCatcher, 0}, {kSlotBatter, 0}, {kSlotPitcher, 0}};
SlotLevel gJustHitLevels[3] = {{kSlotCatcher, 0}, {kSlotBatter, 0}, {kSlotPitcher, 0}};
SlotLevel gPitcherViewLevels[kSlotLevelCount] = {
    {kSlotCatcher, 2}, {kSlotBatter, 0}, {kSlotPitcher, 0}, {kSlotUmpire, 0}
};

// Up to which measure of distance a player has each level in a texture.
float gTextureLevelLimits[kModelLevelCount] = {
    12.0f * 12.0f, 24.0f * 24.0f, 48.0f * 48.0f, 192.0f * 192.0f
};

// Switches of the debug menu, and of how much of the ballpark is drawn.
bool gDrawSeats = true;
int gDrawMoundShadow = 1;
extern bool gDrawCameraMen;
extern bool gUseCheapField;
extern bool gUseSuperCheapField;

extern bool gOrbitCamera;
extern int gPlayerLODMax;
extern int gModelsPrepared; // the models made ready so far

// The shadow map belongs to the ballpark's assets.
cStadiumShadow::cStadiumShadow(cTPScene* scene)
{
    mScene = scene;
    mShadowMap = gAssetManager->GetStadiumShadowMap();
}

cStadiumShadow::~cStadiumShadow()
{
    mShadowMap = 0;
}

cSceneRenderer::cSceneRenderer()
{
}

cSceneRenderer::~cSceneRenderer()
{
}

// Puts the most detailed players first, and of the same level the nearest.
int cSceneRenderer::CompareChoices(const void* left, const void* right)
{
    const LevelChoice* a = (const LevelChoice*)left;
    const LevelChoice* b = (const LevelChoice*)right;
    if (a->mLevel < b->mLevel)
        return -1;
    if (a->mLevel > b->mLevel)
        return 1;
    if (a->mDistance < b->mDistance)
        return -1;
    return a->mDistance > b->mDistance;
}

// The two scenes share the room there is on each level. The debug menu's "Player LOD Max" can rule
// out the most detailed levels. Nothing reads whether the ball was just hit, nor the list of far
// players.
void cSceneRenderer::ChooseLevels()
{
    int i = 0;
    LevelChoice choices[kMaxChoices];
    FarPlayer farPlayers[kMaxChoices];
    int count = 0;
    bool isBallHit = false;
    gLivePlayShown = false;
    gBallJustHit = false;
    for (int slot = 1; slot <= 2; ++slot) {
        cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
        if (scene)
            ListPlayers(scene, slot, choices, &count, &isBallHit);
    }
    qsort(choices, count, sizeof(LevelChoice), CompareChoices);
    for (i = 0; i < count; ++i) {
        if (choices[i].mLevel < gPlayerLODMax)
            choices[i].mLevel = gPlayerLODMax;
    }
    LimitLevels(&count, choices, farPlayers);
    for (i = 0; i < count; ++i) {
        LevelChoice* choice = &choices[i];
        choice->mPlayer->ShowModel(choice->mTrack, choice->mLevel);
        choice->mPlayer->SetHasShadow(choice->mTrack, choice->mHasShadow);
    }
}

// Nothing makes a layer for the big screen in this game, so this never runs.
// The big screen shows the player that its camera follows on level 2, and the others on the least
// detailed one. They come after the players of every other layer on their level, and the nearer one
// is to the middle of the picture, the earlier.
void cSceneRenderer::ListJumboPlayers(int slot, LevelChoice* choices, int* count,
                                      cPresentationView* view, int track)
{
    cPresentationCamera* camera = view->mCamera;
    bool isBattingView = camera->IsBattingView();
    bool isPitcherView = camera->IsPitcherView();
    cCameraView* cameraView = view->mCameraView;
    COORD3 eye = cameraView->GetPosition();
    COORD3 forward;
    COORD3 side;
    COORD3 up;
    cameraView->CopyViewAxes(&forward, &up, &side);
    int targetSlot = cameraView->GetTargetSlot();
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                int playerSlot = player->GetTrack(track)->mFrame;
                if (playerSlot != kSlotDugout && playerSlot != kSlotBench
                    && playerSlot != kSlotBullpenPitcher && playerSlot != kSlotBullpenCatcher
                    && player->IsVisible(track, view, isBattingView, isPitcherView)) {
                    COORD3 direction = Normalize(Subtract(player->GetTrackPosition(track), eye));
                    float cosine = DotProduct(direction, forward);
                    if (cosine > 0.0f) {
                        float distance = 1.0f - cosine;
                        distance = CLAMP(distance, 0.0f, 1.0f);
                        LevelChoice* choice = &choices[*count];
                        int level = playerSlot == targetSlot ? 2 : kFarthestModelLevel;
                        choice->mPlayer = player;
                        choice->mLookedTime = player->mLookedTime;
                        choice->mLevel = level;
                        choice->mTrack = track;
                        choice->mDistance = gLevelLimits[level] + 20000.0f + distance * 20000.0f;
                        choice->mHasShadow = 1;
                        ++*count;
                    }
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// In a pitcher showdown and in a duel only the players in the table are drawn. No umpire is: the
// showdown's table has none, and in a duel, whose table has them, SetLayerDetail turns their switch
// off.
// EA's slips: the showdown's table has three lines and four are read. The fourth is the first line
// of the next table, for the catcher, whom the first line has already found. And for a player who
// is not drawn the distance is read from past the end of the limits.
void cSceneRenderer::ListShowdownPlayers(int slot, LevelChoice* choices, int* count,
                                         cPresentationView* view, int track)
{
    cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
    cPresentationCamera* camera = view->mCamera;
    bool isBattingView = camera->IsBattingView();
    bool isPitcherView = camera->IsPitcherView();
    int levelCount = kSlotLevelCount;
    SlotLevel* levels;
    if (scene->mMode == kSceneTypeDuel)
        levels = gDuelLevels;
    else
        levels = gPitcherShowdownLevels;
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                int playerSlot = player->GetTrack(track)->mFrame;
                if (playerSlot != kSlotDugout && playerSlot != kSlotBench
                    && player->IsVisible(track, view, isBattingView, isPitcherView)) {
                    int level = kModelLevelCount;
                    for (int j = 0; j < levelCount; ++j) {
                        if (playerSlot == levels[j].mSlot) {
                            if (playerSlot == kSlotUmpire && !gDrawPRSUmpires)
                                level = kModelLevelCount;
                            else
                                level = levels[j].mLevel;
                            break;
                        }
                    }
                    LevelChoice* choice = &choices[*count];
                    choice->mPlayer = player;
                    choice->mLookedTime = player->mLookedTime;
                    choice->mLevel = level;
                    choice->mTrack = track;
                    choice->mDistance = gLevelLimits[level];
                    if (level != kModelLevelCount)
                        choice->mHasShadow = 1;
                    else
                        choice->mHasShadow = 0;
                    ++*count;
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// A small picture shows the runner and the players near him, but no umpires. They come after the
// players of the other layers, except those on the big screen.
void cSceneRenderer::ListPiPPlayers(int slot, LevelChoice* choices, int* count,
                                    cPresentationView* view, int track)
{
    if (view->mClientsOnly) {
        cAnimClient** clients = view->mClients;
        int clientCount = view->mClientCount;
        for (int i = view->mFixedClientCount; i < clientCount; ++i) {
            cPlayer* player = static_cast<cPlayer*>(clients[i]);
            if (player->GetTrack(track)->mFrame != kSlotUmpire) {
                LevelChoice* choice = &choices[*count];
                choice->mPlayer = player;
                choice->mLookedTime = player->mLookedTime;
                choice->mLevel = kFarthestModelLevel;
                choice->mTrack = track;
                choice->mDistance = gLevelLimits[kFarthestModelLevel] + 10000.0f;
                choice->mHasShadow = 1;
                ++*count;
            }
        }
    }
}

// The bullpen menu's inset shows the pitcher who warms up and his catcher.
void cSceneRenderer::ListBullpenPlayers(int slot, LevelChoice* choices, int* count,
                                        cPresentationView* view, int track)
{
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                int playerSlot = player->GetTrack(track)->mFrame;
                int level = kModelLevelCount;
                if (playerSlot == kSlotBullpenPitcher)
                    level = 1;
                else if (playerSlot == kSlotBullpenCatcher)
                    level = 2;
                if (level != kModelLevelCount) {
                    LevelChoice* choice = &choices[*count];
                    choice->mPlayer = player;
                    choice->mLookedTime = player->mLookedTime;
                    choice->mLevel = level;
                    choice->mTrack = track;
                    choice->mDistance = 0.0f;
                    choice->mHasShadow = 1;
                    ++*count;
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// The bench menu's inset shows the players who sit on the bench.
void cSceneRenderer::ListBenchPlayers(int slot, LevelChoice* choices, int* count,
                                      cPresentationView* view, int track)
{
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                if (player->GetTrack(track)->mFrame == kSlotBench) {
                    LevelChoice* choice = &choices[*count];
                    choice->mPlayer = player;
                    choice->mLookedTime = player->mLookedTime;
                    choice->mLevel = 0;
                    choice->mTrack = track;
                    choice->mDistance = 0.0f;
                    choice->mHasShadow = 1;
                    ++*count;
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// The pinch-hit menu's inset shows only the batter who waits on deck.
void cSceneRenderer::ListPinchHitter(int slot, LevelChoice* choices, int* count,
                                     cPresentationView* view, int track)
{
    cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
    cPlayer* pinchHitter = scene->mUnk700->mBenchAI->GetOnDeckBatter();
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                if (pinchHitter == player) {
                    LevelChoice* choice = &choices[*count];
                    choice->mPlayer = player;
                    choice->mLookedTime = player->mLookedTime;
                    choice->mLevel = 0;
                    choice->mTrack = track;
                    choice->mDistance = 0.0f;
                    choice->mHasShadow = 1;
                    ++*count;
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// Before the pitch. The batter comes first of all. From behind the pitcher only the first umpire is
// drawn, in full detail. Players who are not in the table are on the least detailed level and have
// no shadow.
// EA's slip: the table for the view from behind the plate has three lines and four are read. The
// fourth is the first line of the next table, for the catcher, whom the first line has already
// found.
void cSceneRenderer::ListPitchPlayers(int slot, LevelChoice* choices, int* count,
                                      cPresentationView* view, int track)
{
    cPresentationCamera* camera = view->mCamera;
    SlotLevel* levels = 0;
    int levelCount = 0;
    bool isOneUmpire = false;
    cPlayer* umpire = 0;
    bool isBattingView = camera->IsBattingView();
    if (isBattingView) {
        gDrawSoftBatterShadow = true;
        levels = gBattingViewLevels;
        levelCount = kSlotLevelCount;
    }
    bool isPitcherView = camera->IsPitcherView();
    if (isPitcherView) {
        levels = gPitcherViewLevels;
        levelCount = kSlotLevelCount;
        cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
        isOneUmpire = true;
        umpire = scene->GetUmpire(0);
        gDrawSoftBatterShadow = false;
    }
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                int playerSlot = player->GetTrack(track)->mFrame;
                if (playerSlot != kSlotDugout && playerSlot != kSlotBench
                    && playerSlot != kSlotBullpenPitcher && playerSlot != kSlotBullpenCatcher
                    && player->IsVisible(track, view, isBattingView, isPitcherView)) {
                    int level = kFarthestModelLevel;
                    for (int j = 0; j < levelCount; ++j) {
                        if (playerSlot == levels[j].mSlot) {
                            level = levels[j].mLevel;
                            break;
                        }
                    }
                    if (isOneUmpire && playerSlot == kSlotUmpire && player != umpire)
                        level = kModelLevelCount;
                    if (level != kModelLevelCount) {
                        LevelChoice* choice = &choices[*count];
                        choice->mPlayer = player;
                        choice->mLookedTime = player->mLookedTime;
                        choice->mLevel = level;
                        choice->mTrack = track;
                        choice->mDistance = gLevelLimits[level];
                        if (playerSlot == kSlotBatter)
                            choice->mDistance = 0.0f;
                        if (level != kFarthestModelLevel)
                            choice->mHasShadow = 1;
                        else
                            choice->mHasShadow = 0;
                        ++*count;
                    }
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// Just after the ball is hit nobody is measured. The first umpire is on level 2, and the players
// who are not in the table are on the least detailed level and have no shadow. The table is one
// line short here too, with no effect.
void cSceneRenderer::ListHitPlayers(int slot, LevelChoice* choices, int* count,
                                    cPresentationView* view, int track)
{
    SlotLevel* levels = gJustHitLevels;
    int levelCount = kSlotLevelCount;
    cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
    cPlayer* umpire = scene->GetUmpire(0);
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                int playerSlot = player->GetTrack(track)->mFrame;
                if (playerSlot != kSlotDugout && playerSlot != kSlotBench
                    && playerSlot != kSlotBullpenPitcher && playerSlot != kSlotBullpenCatcher
                    && player->IsVisible(track, view, 0, 0)) {
                    int level = kFarthestModelLevel;
                    for (int j = 0; j < levelCount; ++j) {
                        if (playerSlot == levels[j].mSlot) {
                            level = levels[j].mLevel;
                            break;
                        }
                    }
                    if (playerSlot == kSlotUmpire && player == umpire)
                        level = 2;
                    if (level != kModelLevelCount) {
                        LevelChoice* choice = &choices[*count];
                        choice->mPlayer = player;
                        choice->mLookedTime = player->mLookedTime;
                        choice->mLevel = level;
                        choice->mTrack = track;
                        choice->mDistance = gLevelLimits[level];
                        if (level != kFarthestModelLevel)
                            choice->mHasShadow = 1;
                        else
                            choice->mHasShadow = 0;
                        ++*count;
                    }
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// Chooses by a measure that is small for a player near the camera and for one near the middle of
// the picture: the square of how far away he is, times one less the cosine of the angle to the
// camera's direction. It is taken at the point within three feet of him that is nearest to that
// direction. A player outside the picture is not drawn. The measure stays as it was until it has
// changed by 576, so that a player does not go back and forth between two levels.
// In a play the bullpens, the dugout and the bench are left out, and the catcher and the umpires
// cannot have the most detailed levels. No layer is drawn into a texture, so those limits are not
// used.
void cSceneRenderer::ListPlayersByDistance(int slot, LevelChoice* choices, int* count,
                                           cPresentationView* view, int track, bool isPlay)
{
    float* limits = view->mKind == cPresentationView::kTextureView ? gTextureLevelLimits
                                                                   : gLevelLimits;
    COORD3 eye;
    view->GetCameraPosition(&eye);
    cPresentationCamera* camera = view->mCamera;
    bool isBattingView = camera->IsBattingView();
    bool isPitcherView = camera->IsPitcherView();
    cCameraView* cameraView = view->mCameraView;
    COORD3 forward;
    COORD3 up;
    COORD3 side;
    cameraView->CopyViewAxes(&forward, &up, &side);
    float fieldOfView = cameraView->GetProjectionScale();
    fieldOfView *= GetRenderAspectScale();
    fieldOfView = CLAMP(fieldOfView, 2.0f, 89.0f);
    float edgeCosine = cosf(fieldOfView * (M_PI / 180.0f));
    cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot)); // not used
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kPlayerAnimKindCount; ++i) {
        int index = heads[gPlayerAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                cPlayer* player = static_cast<cPlayer*>(client);
                bool isShown = true;
                bool hasFixedLevel = false;
                int fixedLevel = kModelLevelCount;
                int nearestLevel = 0;
                int farthestLevel = kModelLevelCount;
                int playerSlot = player->GetTrack(track)->mFrame;
                if (isPlay) {
                    switch (playerSlot) {
                    case kSlotBullpenPitcher:
                    case kSlotBullpenCatcher:
                        isShown = false;
                        break;
                    case kSlotDugout:
                    case kSlotBench:
                        // He is not drawn, so the fixed level has no effect.
                        isShown = false;
                        hasFixedLevel = true;
                        fixedLevel = 2;
                        break;
                    case kSlotUmpire:
                        nearestLevel = 1;
                        break;
                    case kSlotCatcher:
                        nearestLevel = 2;
                        break;
                    }
                } else if (playerSlot == kSlotBench) {
                    farthestLevel = 2;
                }
                if (isShown && player->IsVisible(track, view, isBattingView, isPitcherView)) {
                    float distance = 0.0f;
                    int level = kModelLevelCount;
                    if (hasFixedLevel) {
                        level = fixedLevel;
                        distance = gLevelLimits[level];
                    } else {
                        COORD3 position = player->GetTrack(track)->mPosition;
                        position.y += player->mFloat350;
                        COORD3 toPlayer = Subtract(position, eye);
                        float ahead = DotProduct(toPlayer, forward);
                        if (ahead >= 0.0f) {
                            COORD3 nearest = Scale(forward, ahead);
                            COORD3 inward = Subtract(Add(eye, nearest), position);
                            float offset = Length(inward);
                            DivideBy(inward, offset);
                            offset = MIN(offset, 36.0f);
                            nearest = Add(position, Scale(inward, offset));
                            toPlayer = Subtract(nearest, eye);
                            float length = Length(toPlayer);
                            float depth = DotProduct(forward, toPlayer);
                            float cosine = depth / length;
                            if (cosine > edgeCosine) {
                                float lengthSquared = length * length;
                                distance = lengthSquared * (1.0f - cosine);
                                float lastDistance = player->GetLevelDistance(track);
                                if (Abs(distance - lastDistance) < 576.0f)
                                    distance = lastDistance;
                                for (int j = 0; j < kModelLevelCount; ++j) {
                                    if (distance < limits[j]) {
                                        level = j;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    if (level != kModelLevelCount) {
                        level = Clamp(level, nearestLevel, farthestLevel);
                        LevelChoice* choice = &choices[*count];
                        choice->mPlayer = player;
                        choice->mLookedTime = player->mLookedTime;
                        choice->mLevel = level;
                        choice->mTrack = track;
                        choice->mDistance = distance;
                        choice->mHasShadow = !gBallJustHit;
                        ++*count;
                        player->SetLevelDistance(track, distance);
                    } else {
                        player->SetLevelDistance(track, 1e13f);
                    }
                }
                next = entry->next;
            }
            index = next;
        }
    }
}

// Moves a layer's camera on, once for each tick of the frame but at most three times. The view is
// not used.
void cSceneRenderer::UpdateCamera(cPresentationView* view, cPresentationCamera* camera, int track)
{
    if (camera) {
        int i = 0;
        int most = 3;
        do {
            camera->Update(track);
            ++i;
        } while (i < gFrameTicks && i < most);
    }
}

// Moves the camera of each visible layer on and lists who the layer shows. The main layer's camera
// waits while the picture fades out.
// Which way the main layer's players are chosen: in a duel or a pitcher showdown by its table,
// unless a script runs; before the pitch by the table for that camera; for a moment after the hit
// by the hit's table, a longer one the more pictures of the bases are open; and otherwise by
// distance.
void cSceneRenderer::ListPlayers(cTPScene* scene, int slot, LevelChoice* choices, int* count,
                                 bool* isBallHit)
{
    int i = 0;
    while (i < cSceneBase::kLayerCount) {
        int track = i;
        // There is no such layer, so this never runs.
        if (i > cSceneBase::kInsetLayer)
            track = 0;
        cPresentationView* view = scene->GetLayer(track);
        ++i;
        if (view && view->mVisible) {
            cPresentationCamera* camera = view->mCamera;
            if (!cPresentationTransition::Get()->IsFadingOut() || track != cSceneBase::kMainLayer)
                UpdateCamera(view, camera, track);
            switch (track) {
            case cSceneBase::kJumboLayer:
                ListJumboPlayers(slot, choices, count, view, cSceneBase::kJumboLayer);
                break;
            case cSceneBase::kMainLayer: {
                bool isJustHit = false;
                int pictures = 0;
                for (int j = cSceneBase::kFirstPiPLayer; j <= cSceneBase::kLastPiPLayer; ++j) {
                    cPresentationView* picture = scene->GetLayer(j);
                    if (picture && picture->mVisible)
                        ++pictures;
                }
                float time = gJustHitTimes[pictures];
                if (scene->mBall->IsHit() && scene->mBall->mFlightTime < time)
                    isJustHit = true;
                if ((scene->GetMode() == kSceneTypeDuel
                     || scene->GetMode() == kSceneTypePitcherShowdown)
                    && !scene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive()) {
                    ListShowdownPlayers(slot, choices, count, view, track);
                } else if (camera && !scene->mManagerMenuOpen && !scene->mReplay->IsActive()
                           && !view->mReplay && camera->IsBattingView() && !camera->mDebugCameraOn
                           && !gOrbitCamera && !gAnimationPreviewOn) {
                    ListPitchPlayers(slot, choices, count, view, track);
                } else {
                    bool isPlay = true;
                    bool isMeasured = true;
                    if (scene->mManagerMenuOpen || scene->mReplay->IsActive() || view->mReplay
                        || scene->GetLayerCamera(cSceneBase::kMainLayer)->mDebugCameraOn
                        || scene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive()
                        || gOrbitCamera || gAnimationPreviewOn) {
                        isPlay = false;
                    } else {
                        if (isJustHit) {
                            isMeasured = false;
                            gBallJustHit = true;
                            *isBallHit = true;
                        }
                        gLivePlayShown = true;
                    }
                    if (isMeasured)
                        ListPlayersByDistance(slot, choices, count, view, track, isPlay);
                    else
                        ListHitPlayers(slot, choices, count, view, track);
                }
                break;
            }
            case cSceneBase::kInsetLayer:
                if (scene->mBullpenMenuOpen)
                    ListBullpenPlayers(slot, choices, count, view, cSceneBase::kInsetLayer);
                else if (scene->mBenchMenuOpen)
                    ListBenchPlayers(slot, choices, count, view, cSceneBase::kInsetLayer);
                else if (scene->mPinchHitMenuOpen)
                    ListPinchHitter(slot, choices, count, view, cSceneBase::kInsetLayer);
                else
                    ListPlayersByDistance(slot, choices, count, view, cSceneBase::kInsetLayer,
                                          false);
                break;
            case cSceneBase::kFirstPiPLayer:
            case cSceneBase::kFirstPiPLayer + 1:
            case cSceneBase::kLastPiPLayer:
                ListPiPPlayers(slot, choices, count, view, track);
                break;
            }
        }
    }
}

// The most players that each level has room for. Level 1 has none.
static const int kLevelCapacities[kModelLevelCount] = { 6, 0, 20, 25 };

// Goes through the sorted list. When a level is full its other players go to the next one, where
// they come before that level's own. Past the least detailed level the list ends, and the rest are
// not drawn.
// EA's slip: a level is full only when it holds exactly its number. When more come from the level
// above than there is room for, it is never full. So the players of level 1 go to level 2 only
// while level 0 has room for its own.
void cSceneRenderer::LimitLevels(int* count, LevelChoice* choices, FarPlayer* farPlayers)
{
    int farCount = 0;
    int level = 0;
    int used = 0;
    int moved = 0;
    for (int i = 0; i < *count; ++i) {
        LevelChoice* choice = &choices[i];
        if (choice->mLevel == kModelLevelCount) {
            *count = i;
            break;
        }
        if (choice->mLevel != level) {
            used = moved;
            level = choice->mLevel;
            moved = 0;
        }
        if (used == kLevelCapacities[level]) {
            if (++choice->mLevel == kModelLevelCount) {
                *count = i;
                break;
            }
            ++moved;
        } else {
            ++used;
        }
        if (level == kFarthestModelLevel) {
            FarPlayer* farPlayer = &farPlayers[farCount++];
            farPlayer->mPlayer = choice->mPlayer;
            farPlayer->mLookedTime = choice->mLookedTime;
            farPlayer->mTrack = choice->mTrack;
        }
    }
}

// Called while the picture for the screen is being drawn, so the view of the whole screen is put
// aside for it.
void cSceneRenderer::DrawScene(cTPScene* scene)
{
    cPresentationView* screen = gRenderManager->GetDefaultView();
    screen->mViewPort->EndView();
    cPresentationView* view = scene->GetLayer(cSceneBase::kMainLayer);
    int slot = FindAnimOwnerSlot(scene);
    cBeastLight::Get()->UpdateFieldLight(cSceneBase::kMainLayer, view);
    scene->mDrawnLayer = view;
    scene->mDrawnTrack = cSceneBase::kMainLayer;
    view->SetUpPerspective();
    view->mViewPort->BeginView();
    view->Clear();
    view->UseCamera();
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < gDrawnAnimKindCount; ++i) {
        int index = heads[gDrawnAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                client->Update();
                next = entry->next;
            }
            index = next;
        }
    }
    view->mViewPort->EndView();
    screen->mViewPort->BeginView();
}

// The big screen is not drawn while the main camera looks away from it, back past home plate. But
// nothing makes that layer in this game.
// Every object is moved to where it is on the layer and then draws itself. A small picture gets a
// frame first, and its list of objects may be only the ones near the runner. Every layer is of the
// kind for the screen, so the whole picture is never begun or ended here.
void cSceneRenderer::DrawLayer(float* unused, int slot, int track, bool isPiP)
{
    cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
    if (track == cSceneBase::kJumboLayer) {
        cPresentationView* mainView = scene->GetLayer(cSceneBase::kMainLayer);
        COORD3 forward;
        COORD3 side;
        COORD3 up;
        COORD3 eye = mainView->mCameraView->GetPosition();
        mainView->mCameraView->CopyViewAxes(&forward, &up, &side);
        COORD3 direction =
            Subtract(Subtract(kBasePositions[3], MakeCoords(240.0f, 0.0f, 240.0f)), eye);
        direction.y = 0.0f;
        forward.y = 0.0f;
        float cosine = DotProduct(Normalize(direction), Normalize(forward));
        if (cosine > 0.70710677f) {
            gRenderManager->SetUnusedState(1);
            return;
        }
    }
    cPresentationView* view = scene->GetLayer(track);
    int kind = view->mKind;
    scene->mDrawnLayer = view;
    // Both arms are the same, so the test changes nothing.
    if (isPiP)
        scene->mDrawnTrack = track;
    else
        scene->mDrawnTrack = track;
    cBeastLight::Get()->UpdateFieldLight(track, view);
    bool isBattingView = false;
    cPresentationCamera* camera = view->mCamera;
    if (camera && !scene->mManagerMenuOpen && !scene->mReplay->IsActive() && !view->mReplay
        && camera->IsBattingView() && !camera->mDebugCameraOn && !gOrbitCamera)
        isBattingView = true;
    SetLayerDetail(view, track, scene->mMode == kSceneTypeDuel,
                   scene->mMode == kSceneTypePitcherShowdown, isBattingView);
    if (isPiP) {
        float width = 1.0f;
        view->SetUpOrthographic();
        view->mViewPort->BeginView();
        view->Clear();
        gRenderManager->DrawPiPDiamond(width, view->GetNearPlane(), view->GetFarPlane());
        view->mViewPort->EndView();
    }
    if (kind != cPresentationView::kScreenView)
        gRenderManager->BeginPicture(kind);
    view->SetUpPerspective();
    view->mViewPort->BeginView();
    if (!isPiP) {
        if (!view->HasFog())
            gRenderManager->SetFog(0);
        view->Clear();
        view->UseCamera();
        gRenderManager->UpdateViewVolume(1.0f);
    } else {
        view->UseCamera();
    }
    if (isPiP) {
        if (view->mClientsOnly) {
            cAnimClient** clients = view->mClients;
            int clientCount = view->mClientCount;
            for (int i = 0; i < clientCount; ++i) {
                cAnimClient* client = clients[i];
                client->CopyTrack(track);
                client->Update();
            }
        } else {
            int* heads = cAnimClientRegistry::sHeads[slot];
            for (int i = 0; i < kPiPAnimKindCount; ++i) {
                int index = heads[gPiPAnimKinds[i]];
                while (index > 0) {
                    AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                    int next = 0;
                    cAnimClient* client = entry->client;
                    if (client) {
                        client->Update();
                        next = entry->next;
                    }
                    index = next;
                }
            }
        }
    } else {
        int* heads = cAnimClientRegistry::sHeads[slot];
        for (int i = 0; i < gDrawnAnimKindCount; ++i) {
            int index = heads[gDrawnAnimKinds[i]];
            while (index > 0) {
                AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                int next = 0;
                cAnimClient* client = entry->client;
                if (client) {
                    client->ApplyTrack(track);
                    client->Update();
                    next = entry->next;
                }
                index = next;
            }
        }
    }
    if (!isPiP) {
        GetDebugLines()->Draw(scene);
        if (track == cSceneBase::kMainLayer && gSharedRenderClient) {
            gRenderManager->SetFog(0);
            gSharedRenderClient->Draw(scene);
            gRenderManager->SetFog(1);
        }
    }
    view->mViewPort->EndView();
    if (kind != cPresentationView::kScreenView)
        gRenderManager->EndPicture(kind);
}

// Chooses the models, then draws in this order: the reflections, the scenes' full layers, the
// objects that belong to no scene, the small pictures, and what the debug menu shows. The small
// pictures are left out while the game is paused. The numbers given to DrawLayer are not used.
void cSceneRenderer::Draw(int prepareModels)
{
    PoseAnimClients();
    ChooseLevels();
    if (prepareModels)
        PrepareAnimModels();
    gModelsPrepared = 0;
    FillPiPLayers();
    if (gDrawReflections) {
        for (int slot = 1; slot <= 2; ++slot) {
            cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
            if (scene && !scene->mIsDisabled)
                scene->UpdateSphereMap(cSceneBase::kMainLayer);
        }
    }
    cRenderManager* manager = gRenderManager;
    cPresentationView* screen = manager->GetDefaultView();
    manager->BeginPicture(cPresentationView::kScreenView);
    manager->mLoadingBar = 0;
    screen->mViewPort->BeginView();
    if (gShowGPUTimer)
        gGPUTimer->Start();
    screen->Clear();
    screen->mViewPort->EndView();
    manager->SetFog(1);
    float unused[3];
    for (int slot = 1; slot <= 2; ++slot) {
        if (gDrawReflections) {
            cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
            if (scene) {
                EAGL::TAR& sphereMap = SphereMap;
                sphereMap.SwapShape(scene->mSphereMaps->GetSphereMap()->GetShape());
            }
        }
        unused[slot] = -1.0f;
        cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
        if (scene && !scene->mIsDisabled) {
            CheckFarPlayers(scene);
            for (int i = 0; i < cSceneBase::kLayerCount; ++i) {
                cPresentationView* view = scene->GetLayer(i);
                if (view && i != cSceneBase::kJumboLayer && view->mVisible && !view->mIsPiP)
                    DrawLayer(&unused[slot], slot, i, false);
            }
        }
    }
    manager->SetFog(0);
    screen->mViewPort->SetOrthographicScreenSpace(0.0f, 200.0f);
    screen->mViewPort->BeginView();
    int* heads = cAnimClientRegistry::sHeads[0];
    for (int i = 0; i < gDrawnAnimKindCount; ++i) {
        int index = heads[gDrawnAnimKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                client->Update();
                next = entry->next;
            }
            index = next;
        }
    }
    screen->mViewPort->EndView();
    for (int slot = 1; slot <= 2; ++slot) {
        cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(slot));
        if (scene && !scene->mIsDisabled && !gFirstGameLoop->IsPaused()) {
            for (int i = 0; i < cSceneBase::kLayerCount; ++i) {
                cPresentationView* view = scene->GetLayer(i);
                if (view && view->mVisible && view->mIsPiP && gDrawPiPWindows)
                    DrawLayer(&unused[slot], slot, i, true);
            }
        }
    }
    screen->mViewPort->SetOrthographicScreenSpace(0.0f, 200.0f);
    screen->mViewPort->BeginView();
    manager->GetClientPool()->SetKeepPrimary(1);
    manager->GetClientPool()->Update();
    manager->GetClientPool()->SetKeepPrimary(0);
    if (gShowGPUTimer)
        gGPUTimer->Stop();
    if (gShowGPUTimer)
        gGPUTimer->Draw();
    if (gDrawFrameRateGraph)
        cFrameRateGraph::Get()->Draw();
    screen->mViewPort->EndView();
    if (gDrawXboxSafeZone)
        manager->DrawXboxSafeZone();
    manager->EndPicture(cPresentationView::kScreenView);
}

// Sets the switches that decide what of the ballpark is drawn, and how.
void cSceneRenderer::SetDetail(bool cameraMen, bool softBatterShadow, bool cheapField,
                               bool superCheapField, bool seats, bool particles, bool moundShadow)
{
    gDrawCameraMen = cameraMen;
    gDrawSoftBatterShadow = softBatterShadow;
    gUseCheapField = cheapField;
    gUseSuperCheapField = superCheapField;
    gDrawSeats = seats;
    gShowParticles = particles;
    gDrawMoundShadow = moundShadow;
}

// While the ball is less than 50 feet out along both baselines, the players far out in the field
// are not all moved every frame. They are in the home run showdown, at the start of a play and
// while a replay or a script is shown.
void cSceneRenderer::CheckFarPlayers(cTPScene* scene)
{
    gFarPlayersTakeTurns = false;
    if (scene->mMode == kSceneTypeHomeRunShowdown)
        return;
    cPresentationView* view = scene->GetLayer(cSceneBase::kMainLayer);
    if (scene->GetCurrentID() != kStateStartOfPlay && !scene->mReplay->IsActive() && !view->mReplay
        && !scene->IsScriptHeld() && !view->mPlayback->GetPlaybackActive() && scene->mBall) {
        COORD3 position = scene->mBall->GetPosition();
        if (position.x < 600.0f && position.z < 600.0f)
            gFarPlayersTakeTurns = true;
    }
}

// The ballpark is drawn with less on the small pictures and on the big screen, just after the ball
// is hit, and in a duel from behind the pitcher.
void cSceneRenderer::SetLayerDetail(cPresentationView* view, int track, bool isDuel,
                                    bool isPitcherShowdown, bool isBattingView)
{
    if (view) {
        cPresentationCamera* camera = view->mCamera;
        if (camera) {
            bool isCheap = gBallJustHit;
            switch (track) {
            case cSceneBase::kJumboLayer:
                SetDetail(false, false, true, true, true, false, false);
                break;
            case cSceneBase::kMainLayer:
                if (isDuel) {
                    bool isPitcherView = camera->IsPitcherView();
                    gDrawPRSUmpires = false;
                    SetDetail(false, false, isPitcherView, isPitcherView, !isPitcherView, false,
                              true);
                } else if (isPitcherShowdown) {
                    gDrawPRSUmpires = true;
                    SetDetail(false, true, false, false, true, false, true);
                } else if (isBattingView) {
                    SetDetail(false, !isCheap, isCheap, false, true, true, true);
                } else {
                    SetDetail(true, !isCheap, isCheap, false, true, true, !isCheap);
                }
                break;
            case cSceneBase::kInsetLayer:
                SetDetail(true, true, false, false, true, false, true);
                break;
            case cSceneBase::kFirstPiPLayer:
            case cSceneBase::kFirstPiPLayer + 1:
            case cSceneBase::kLastPiPLayer:
                SetDetail(false, false, true, true, false, false, false);
                break;
            }
        }
    }
}

// A small picture whose camera follows a runner draws the ballpark, the runner and, outside of live
// play, the players within 20 feet of him. The list of players is in order of their distance from
// home plate, so the search ends in each direction at the first one 20 feet nearer or farther than
// the runner. In live play the loop goes on after the runner is found, to no effect.
void cSceneRenderer::FillPiPLayers()
{
    int i;
    int count = 0;
    cPresentationView* views[3];
    cTPScene* scene = static_cast<cTPScene*>(GetRegisteredAnimOwner(1));
    if (!scene)
        return;
    for (i = cSceneBase::kFirstPiPLayer; i <= cSceneBase::kLastPiPLayer; ++i) {
        cPresentationView* view = scene->GetLayer(i);
        if (view && view->mIsPiP && view->mVisible) {
            views[count] = view;
            ++count;
            view->mClientsOnly = 0;
        }
    }
    cColliderManager* colliders = scene->mColliderManager;
    int entryCount = colliders->GetCount();
    cColliderManager::cEntryList entries = colliders->GetEntries();
    for (i = 0; i < count; ++i) {
        cPresentationView* view = views[i];
        cPlayer* runner = (cPlayer*)view->mCameraView->GetTrackedActor();
        if (runner) {
            view->mClientsOnly = 1;
            view->mClientCount = 0;
            view->AddClient(scene->mStadium);
            view->mFixedClientCount = view->mClientCount;
            COORD3 position = runner->GetTrackPosition(cSceneBase::kMainLayer);
            for (int j = 0; j < entryCount; ++j) {
                if (entries.GetPlayer(j) == runner) {
                    float distance = entries.GetDistance(j);
                    const float kRange = 240.0f;
                    const float kRangeSquared = 57600.0f;
                    view->AddClient(runner);
                    if (!scene->IsLivePlayShown()) {
                        int k;
                        for (k = j - 1; k >= 0; --k) {
                            cPlayer* player = entries.GetPlayer(k);
                            float playerDistance = entries.GetDistance(k);
                            if (Abs(playerDistance - distance) < kRange) {
                                COORD3 place = player->GetTrackPosition(cSceneBase::kMainLayer);
                                if (DistanceSquared(position, place) < kRangeSquared)
                                    view->AddClient(player);
                            } else {
                                break;
                            }
                        }
                        for (k = j + 1; k < entryCount; ++k) {
                            cPlayer* player = entries.GetPlayer(k);
                            float playerDistance = entries.GetDistance(k);
                            if (Abs(playerDistance - distance) < kRange) {
                                COORD3 place = player->GetTrackPosition(cSceneBase::kMainLayer);
                                if (DistanceSquared(position, place) < kRangeSquared)
                                    view->AddClient(player);
                            } else {
                                break;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
}
