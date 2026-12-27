// What all the listeners that make a scene's sounds share: the sounds of the bat, the ball and the
// umpire, how a hit is sorted into kinds, and the cues that wait for their time. The file's name is ours.
#include "common/audio/scenesounds.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/general/moundinfeet.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/camera/cameraview.h"
#include "common/script/scriptcommandcontext.h"
#include "gc/exception/gameloop.h"
#include "common/audio/audioaimixer.h"
#include "common/audio/crowd.h"
#include "common/audio/speechstate.h"

// How an angle in radians becomes a number from 0 to 65535 for a full turn.
#define TURN_STEPS (65535.0f / (2.0f * 3.14159265358979323846f))

// The record of cAudioAIMixer that the game uses.
static const unsigned int kAudioAINameHash = HashString("audioai", 0);

// How the crowd tells the depth of a hit.
static const int gCrowdDepths[4] = {CROWD_DEPTH_INFIELD, CROWD_DEPTH_SHALLOW, CROWD_DEPTH_SHALLOW, CROWD_DEPTH_DEEP};

// Starts with the limits of the field that the tuning record gives.
SceneSounds::SceneSounds(int mode)
{
    mMode = mode;
    mLastScene = -1;
    mTuning = 0;
    mLeftFielderDepth = 290.0f;
    mCenterFielderDepth = 290.0f;
    mRightFielderDepth = 290.0f;
    mCenterMinYaw = 30.0f;
    mCenterMaxYaw = 60.0f;
    mMiddleMinYaw = 38.0f;
    mMiddleMaxYaw = 52.0f;
    mGapMinYaw = 25.0f;
    mGapMaxYaw = 65.0f;
    mNumCues = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        mScenes[i] = 0;
    }
    ClearCues();
    mTuning = cAudioAIMixer::Find(kAudioAINameHash);
    mCenterMinYaw = (90.0f - mTuning->GetCenterFieldYawWidth()) * 0.5f;
    mCenterMaxYaw = mTuning->GetCenterFieldYawWidth() + mCenterMinYaw;
    mGapMinYaw = mCenterMinYaw - mTuning->GetGapYawWidth();
    mGapMaxYaw = mCenterMaxYaw + mTuning->GetGapYawWidth();
    mMiddleMinYaw = (90.0f - mTuning->GetUpMiddleYawWidth()) * 0.5f;
    mMiddleMaxYaw = mTuning->GetUpMiddleYawWidth() + mMiddleMinYaw;
}

// The scenes are not the listener's own.
SceneSounds::~SceneSounds()
{
}

// Drops everything that waits for its time.
void SceneSounds::ClearCues()
{
    for (int i = 0; i < NUM_SOUND_CUES; ++i) {
        mCues[i].mTicks = 0;
        mCues[i].mScene = 0;
        mCues[i].mAction = CUE_NONE;
    }
}

// The bat goes through the air.
void SceneSounds::PlayBatSwing(cTPScene* scene)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, scene->GetCurrentBatter()->GetPosition());
    SoundBankManager::Get()->Play(SOUND_bat_swing, distance, angle, 100, 0);
}

// The bat falls to the ground.
void SceneSounds::PlayBatDrop(cTPScene* scene, COORD3 position)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, position);
    SoundBankManager::Get()->Play(SOUND_bat_drop, distance, angle, 500, 0);
}

// The bat breaks in two.
void SceneSounds::PlayBatBreak(cTPScene* scene, COORD3 position)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, position);
    SoundBankManager::Get()->Play(SOUND_bat_break, distance, angle, 0, 0);
}

// The bat meets the ball, louder for a faster ball. A bunt has a sound of its own.
void SceneSounds::PlayBatHit(cTPScene* scene, int speed)
{
    int distance;
    int angle;
    cPlayer* batter = scene->GetCurrentBatter();
    if (speed > 120) {
        speed = 120;
    }
    GetDirection(scene, &distance, &angle, batter->GetPosition());
    if (scene->mUnk700->mUnk3A4->IsBatterKind()) {
        SoundBankManager::Get()->Play(SOUND_bat_bunt, distance, angle, speed, 0);
    } else {
        SoundBankManager::Get()->Play(SOUND_bat_hit, distance, angle, speed, 0);
    }
}

// The pitch hits the batter.
void SceneSounds::PlayHitByPitch(cTPScene* scene, int speed)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, scene->GetCurrentBatter()->GetPosition());
    SoundBankManager::Get()->Play(SOUND_hit_by_pitch, distance, angle, speed, 0);
}

// A glove takes the ball. The catcher's sounds different when it is a pitch.
void SceneSounds::PlayCatch(cTPScene* scene, int position, int kind, int speed)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, scene->mBall->GetPosition());
    if (position == POSITION_CATCHER && kind == 2) {
        SoundBankManager::Get()->Play(SOUND_backcatcher_catch_pitch, distance, angle, speed, 0);
    } else {
        SoundBankManager::Get()->Play(SOUND_reg_catch, distance, angle, speed, 0);
    }
}

// Someone takes a throw between the plays: in the bullpen while it is shown, or else on the field.
void SceneSounds::PlayWarmupCatch(cTPScene* scene, cPlayer* catcher)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, catcher->GetPosition());
    int slot = catcher->GetSlot();
    if (scene->IsScriptHeld() || scene->GetLayerPlayback(cTPScene::kMainLayer)->IsPlayingBullpen()) {
        if (slot == 16) {
            SoundBankManager::Get()->Play(SOUND_backcatcher_catch_pitch, 10, angle, 95, 0);
        } else if (slot == 15) {
            SoundBankManager::Get()->Play(SOUND_reg_catch, 10, angle, 85, 0);
        }
    } else {
        if (slot == 1) {
            SoundBankManager::Get()->Play(SOUND_backcatcher_catch_pitch, 10, angle, 95, 0);
        } else if (slot == 0) {
            SoundBankManager::Get()->Play(SOUND_reg_catch, 10, angle, 85, 0);
        }
    }
}

// Two players run into each other.
void SceneSounds::PlayCollision(cTPScene* scene, cPlayer* player)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, player->GetPosition());
    SoundBankManager::Get()->Play(SOUND_collision, distance, angle, 0, 0);
}

// A runner slides into a base.
void SceneSounds::PlaySlide(cTPScene* scene)
{
    SoundBankManager::Get()->Play(SOUND_slide, 100, 1, 0, 0);
}

// A ball leaves a hand. Any ball but the one in play is heard from close by.
void SceneSounds::PlayThrow(cTPScene* scene, cAnimActor* ball, int pitched, int speed)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, ball->GetPosition());
    if (ball != scene->mBall) {
        distance = 10;
    }
    if (pitched == 1) {
        SoundBankManager::Get()->Play(SOUND_pitcher_throw, distance, angle, speed, 0);
    } else {
        SoundBankManager::Get()->Play(SOUND_reg_throw, distance, angle, speed, 0);
    }
}

// The umpire calls out from where they stand.
void SceneSounds::PlayUmpireCall(cTPScene* scene, cPlayer* umpire, int call)
{
    int distance;
    int angle;
    COORD3 position = umpire->GetPosition();
    GetDirection(scene, &distance, &angle, position);
    SoundBankManager::Get()->Play(SOUND_Umpire, distance, angle, call, 0);
}

// The umpire calls out close by.
void SceneSounds::PlayUmpireCall(cTPScene* scene, int call)
{
    SoundBankManager::Get()->Play(SOUND_Umpire, 18, 0, call, 0);
}

// Finds out where a sound comes from as the camera hears it: how many feet away along the ground, and
// from which side, from 0 to 65535 for a full turn.
void SceneSounds::GetDirection(cTPScene* scene, int* distance, int* angle, COORD3 position)
{
    cCameraView* camera = scene->GetLayer(cTPScene::kMainLayer)->mCameraView;
    COORD3 up;
    COORD3 side;
    COORD3 ahead;
    camera->CopyViewAxes(&ahead, &up, &side);
    ahead = Normalize(ahead);
    up = Normalize(up);
    side = Normalize(side);
    COORD3 way = Subtract(position, camera->GetPosition());
    float x = DotProduct(way, side);
    float z = DotProduct(way, ahead);
    *distance = (int)(FlatLength(Subtract(position, camera->GetPosition())) * (1.0f / 12.0f));
    float heading = atanf(x / z);
    if (heading < 0.0f) {
        heading += 6.28318530717958647692f;
    }
    if (z < 0.0f) {
        heading += 3.14159265358979323846f;
    }
    if (heading > 6.28318530717958647692f) {
        heading -= 6.28318530717958647692f;
    }
    *angle = (int)(heading * TURN_STEPS);
}

// The depth of a hit as the crowd tells it: the infield, shallow or deep.
int SceneSounds::GetCrowdDepth(int depth)
{
    int crowdDepth = -1;
    if (depth != -1 && depth <= 3) {
        crowdDepth = gCrowdDepths[depth];
    }
    return crowdDepth;
}

// The place that a foul ball goes to as the crowd tells it, among the five of the crowd database.
int SceneSounds::GetCrowdArea(int depth, int inStands)
{
    int area = -1;
    if (depth == 0) {
        area = 0;
    } else if (depth == 1 || depth == 2) {
        area = inStands ? 1 : 2;
    } else if (depth == 3) {
        area = inStands ? 3 : 4;
    }
    return area;
}

// Sorts a hit into the kinds that the commentators tell apart.
int SceneSounds::GetHitKind(COORD3 landing, float azimuth, float elevation, float speed, float peak,
                            int hitType, int leftHanded, int depth)
{
    int kind = -1;
    float distance = FlatLength(landing);
    if (azimuth < -90.0f && azimuth > -180.0f && elevation > -30.0f && elevation < 30.0f) {
        kind = HIT_STRAIGHT_BACK;
    } else if (hitType == 1) {
        kind = HIT_LINE_DRIVE;
        if (depth == 0) {
            kind = HIT_WEAK_LINE_DRIVE;
        }
        if (depth > 0) {
            float heading = GetHeading(landing) * 57.295773f;
            float curve = Abs(heading - azimuth);
            if (curve >= mTuning->GetMaxCurveOnStrtHit()) {
                if ((heading > azimuth && leftHanded == 1) || (heading < azimuth && leftHanded == 0)) {
                    kind = HIT_SLICE;
                } else {
                    kind = HIT_HOOK;
                }
            }
        }
    } else if (hitType == 2) {
        kind = HIT_FLY_BALL;
        if (peak >= mTuning->GetMinHighFlyBallPeak()) {
            kind = HIT_HIGH_FLY_BALL;
        } else if (depth == 1 && peak > 1.0f) {
            float ratio = distance / peak;
            if (ratio >= mTuning->GetBloopMinDistPeakRatio() && ratio <= mTuning->GetBloopMaxDistPeakRatio()) {
                kind = HIT_BLOOP;
            }
        }
    } else if (hitType == 0) {
        kind = HIT_GROUNDER;
        if (elevation < 0.0f && distance <= mTuning->GetChopperMaxDistance()
            && peak >= mTuning->GetChopperMinPeak()) {
            kind = HIT_CHOPPER;
        } else if (distance <= mTuning->GetMaxDribblerDistance() && speed <= mTuning->GetDribblerMaxSpeed()) {
            kind = HIT_DRIBBLER;
        } else if (speed <= mTuning->GetRollerMaxSpeed()) {
            kind = HIT_ROLLER;
        } else if (speed <= mTuning->GetBouncerMaxSpeed() && distance <= mTuning->GetMaxBouncerDistance()) {
            kind = HIT_BOUNCER;
        }
    } else if (hitType == 4) {
        kind = HIT_BUNT;
    } else if (hitType == 3) {
        kind = HIT_POP_FLY;
    }
    return kind;
}

// How the ball flies, as the crowd database lists it: on the ground, on a line, high, straight up, or
// from a bunt.
int SceneSounds::GetHitType(COORD3 landing, int bunt, float elevation, float peak)
{
    int hitType = -1;
    float fromMound = FlatLength(Subtract(kMoundPositionInFeet, landing));
    float distance = FlatLength(landing);
    float infield = mTuning->GetInField() + mTuning->GetPopUpInfieldExtension();
    if (bunt) {
        hitType = 4;
    } else if (elevation > mTuning->GetFBMinVertical()) {
        if (elevation > mTuning->GetPFMinVertical() && (fromMound <= infield || distance <= infield)) {
            hitType = 3;
        } else {
            hitType = 1;
            if (peak > 1.0f && distance / peak < mTuning->GetFBDistPeakRatio()) {
                hitType = 2;
            }
        }
    } else if (elevation > mTuning->GetLDMinVertical() && distance > mTuning->GetGBMaxDistance()) {
        hitType = 1;
    } else if (distance < mTuning->GetGBMaxDistance()) {
        hitType = 0;
    }
    return hitType;
}

// How deep a hit goes: the infield, shallow, as far as the outfielders stand, or beyond them.
int SceneSounds::GetHitDepth(COORD3 landing, int direction)
{
    float fromMound = FlatLength(Subtract(kMoundPositionInFeet, landing));
    float distance = FlatLength(landing);
    if (fromMound <= mTuning->GetInField() || FlatLength(landing) <= mTuning->GetInField()) {
        return 0;
    }
    if (fromMound <= mTuning->GetShallow()) {
        return 1;
    }
    float deep = 0.0f;
    switch (direction) {
    case HIT_SIDE_RIGHT:
        deep = mRightFielderDepth + mTuning->GetMidDeepByondOutflder();
        break;
    case HIT_SIDE_LEFT:
        deep = mLeftFielderDepth + mTuning->GetMidDeepByondOutflder();
        break;
    case HIT_SIDE_CENTER:
        deep = mCenterFielderDepth + mTuning->GetMidDeepByondOutflder();
        break;
    case HIT_SIDE_NONE:
        deep = mCenterFielderDepth + mTuning->GetMidDeepByondOutflder();
        break;
    }
    return distance <= deep ? 2 : 3;
}

// Remembers how far out the outfielders stand.
void SceneSounds::SetOutfielders(COORD3 left, COORD3 center, COORD3 right)
{
    mLeftFielderDepth = FlatLength(left) * (1.0f / 12.0f);
    mCenterFielderDepth = FlatLength(center) * (1.0f / 12.0f);
    mRightFielderDepth = FlatLength(right) * (1.0f / 12.0f);
}

// Which field a hit goes to: right, center, left, or none of them. A line drive through the infield is
// told by the way it leaves the bat.
int SceneSounds::GetHitDirection(COORD3 landing, int onGround, float azimuth)
{
    float heading = GetHeading(landing) * 57.295773f;
    float fromMound = FlatLength(Subtract(kMoundPositionInFeet, landing));
    int direction;
    if (fromMound <= mTuning->GetInField() && onGround == 1) {
        if (azimuth <= mMiddleMinYaw && azimuth >= -55.0f) {
            direction = HIT_SIDE_RIGHT;
        } else if (azimuth > mMiddleMinYaw && azimuth <= mMiddleMaxYaw) {
            direction = HIT_SIDE_CENTER;
        } else if (azimuth > mMiddleMaxYaw && azimuth <= 145.0f) {
            direction = HIT_SIDE_LEFT;
        } else {
            direction = HIT_SIDE_NONE;
        }
    } else {
        if (heading <= mCenterMinYaw && heading >= -55.0f) {
            direction = HIT_SIDE_RIGHT;
        } else if (heading > mCenterMinYaw && heading <= mCenterMaxYaw) {
            direction = HIT_SIDE_CENTER;
        } else if (heading > mCenterMaxYaw && heading <= 145.0f) {
            direction = HIT_SIDE_LEFT;
        } else {
            direction = HIT_SIDE_NONE;
        }
    }
    return direction;
}

// The part of the ballpark that a hit comes down in, counted from the foul ground in right field to the
// foul ground in left field, and then the ground behind the plate. Foul ground counts as two areas, one for a
// ball that was foul from the start and one for a ball that could still have been fair.
int SceneSounds::GetLandingArea(int obviousFoul, COORD3 landing, int direction, int depth, float azimuth,
                                cTPScene* scene)
{
    bool fair = landing.x >= 0.0f && landing.z >= 0.0f;
    float heading = GetHeading(landing) * 57.295773f;
    float fromMound = FlatLength(Subtract(kMoundPositionInFeet, landing));
    cBallActor* ball = scene->mBall;
    float standsTime = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
    float fenceTime = ball->FindNextEventTime(FLIGHT_BALLPARK, 0.0f);
    float groundTime = ball->FindNextEventTime(FLIGHT_GROUND, 0.0f);
    COORD3 barrier = { -1.0f, -1.0f, -1.0f };
    if (depth == 3) {
        if (standsTime > 0.0f && standsTime < groundTime) {
            barrier = ball->GetPositionAfter(standsTime - ball->GetFlightTime());
        } else if (fenceTime > 0.0f && fenceTime < groundTime) {
            barrier = ball->GetPositionAfter(fenceTime - ball->GetFlightTime());
        }
    }
    int area;
    switch (direction) {
    case HIT_SIDE_RIGHT:
        if (fair == true) {
            if (landing.x <= mTuning->GetCloseToLineDist() && heading <= mTuning->GetCloseToLineYaw()) {
                return LANDING_RIGHT_LINE;
            }
            area = LANDING_RIGHT;
            if (fromMound > mTuning->GetShallow() && heading >= mGapMinYaw) {
                area = LANDING_RIGHT_GAP;
            }
        } else {
            area = obviousFoul == 0;
        }
        break;
    case HIT_SIDE_CENTER:
        area = LANDING_CENTER;
        break;
    case HIT_SIDE_LEFT:
        if (fair == true) {
            if (landing.z <= mTuning->GetCloseToLineDist() && heading >= 90.0f - mTuning->GetCloseToLineYaw()) {
                return LANDING_LEFT_LINE;
            }
            area = LANDING_LEFT;
            if (fromMound > mTuning->GetShallow() && heading <= mGapMaxYaw) {
                area = LANDING_LEFT_GAP;
            }
        } else {
            area = LANDING_LEFT_FOUL;
            if (obviousFoul) {
                area = LANDING_LEFT_OBVIOUS_FOUL;
            }
        }
        break;
    case HIT_SIDE_NONE:
        area = LANDING_BEHIND_FOUL;
        if (obviousFoul) {
            area = LANDING_BEHIND_OBVIOUS_FOUL;
        }
        break;
    default:
        area = -1;
        break;
    }
    return area;
}

// How hard a ball is hit for its type: 0 for a weak hit, 2 for a hard one.
int SceneSounds::GetHitStrength(int hitType, int speed)
{
    int strength = 1;
    switch (hitType) {
    case 0:
        if (speed >= mTuning->GetGBMinHardSpeed()) {
            strength = 2;
        } else if (speed <= mTuning->GetGBMaxWeakSpeed()) {
            strength = 0;
        }
        break;
    case 1:
        if (speed >= mTuning->GetLDMinHardSpeed()) {
            strength = 2;
        } else if (speed <= mTuning->GetLDMaxWeakSpeed()) {
            strength = 0;
        }
        break;
    case 2:
        if (speed >= mTuning->GetFlyMinHardSpeed()) {
            strength = 2;
        } else if (speed <= mTuning->GetFlyMaxWeakSpeed()) {
            strength = 0;
        }
        break;
    case 3:
        break;
    default:
        strength = -1;
        break;
    }
    return strength;
}

// Has something done after this many ticks. Returns whether there was room for it.
bool SceneSounds::AddCue(int action, int ticks, int scene)
{
    bool added = false;
    for (int i = 0; i < NUM_SOUND_CUES; ++i) {
        if (mCues[i].mTicks == 0) {
            mCues[i].mTicks = ticks;
            mCues[i].mAction = action;
            mCues[i].mScene = scene;
            added = true;
            ++mNumCues;
            break;
        }
    }
    return added;
}

// Whether something waits for its time, and how many ticks it has left.
bool SceneSounds::FindCue(int action, int unused, int* ticks)
{
    bool found = false;
    if (mNumCues) {
        for (int i = 0; i < NUM_SOUND_CUES; ++i) {
            if (action == mCues[i].mAction && mCues[i].mTicks) {
                if (ticks) {
                    *ticks = mCues[i].mTicks;
                }
                found = true;
                break;
            }
        }
    }
    return found;
}

// Calls off what waits for its time.
void SceneSounds::RemoveCue(int action, int unused)
{
    if (mNumCues) {
        for (int i = 0; i < NUM_SOUND_CUES; ++i) {
            if (action == mCues[i].mAction && mCues[i].mTicks) {
                mCues[i].mTicks = 0;
            }
        }
    }
}
