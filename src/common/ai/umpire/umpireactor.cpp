// On-field umpire signals. The actor constructor at 0x801B6604 and its motion helper
// distinguish this group from the decision and game-event code beginning at 0x801B9800.
// The inner filename and edges remain provisional within ai_all.
#include "common/ai/umpire/umpireactor.h"

#include "common/ai/fielder/fielderslotrules.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/collider.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/presentationcamera.h"
#include "unk/debugtext.h"

extern "C" void InstallOwnedAction(cPlayerAction* action);
extern "C" void fn_803295F0();

static inline bool IsSamePoint(const COORD3& a, const COORD3& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// The heading from one point to another, in radians.
static inline float GetHeadingTo(const COORD3& from, const COORD3& to) {
    return atan2f(to.x - from.x, to.z - from.z);
}

// The square of a vector's length along the ground.
static inline float GetFlatSquare(const COORD3& v) {
    return v.x * v.x + v.z * v.z;
}

// The same vector along the ground.
static inline COORD3 MakeFlat(const COORD3& v) {
    COORD3 flat = { 0.0f };
    flat.x = v.x;
    flat.z = v.z;
    return flat;
}

// How a ball with this velocity moves along the ground.
static inline COORD3 GetGroundVelocity(const COORD3& velocity) {
    COORD3 ground = MakeFlat(velocity);
    return ground;
}

// The direction to follow a ball in, not yet at length 1.
static inline COORD3 GetGroundPath(const COORD3& velocity) {
    COORD3 path = GetGroundVelocity(velocity);
    return path;
}

// Prepares the player that shows the umpire and the helper that moves them.
cUmpire::cUmpire(cTPScene* scene, int umpireIndex) : cPlayer(scene, 0, 2, umpireIndex) {
    mMotion = new (0) cUmpireMotion(this);
    Init();
}

// The helper goes with its umpire.
cUmpire::~cUmpire() {
    delete mMotion;
    mMotion = 0;
}

// Gives the umpire a heavy build, and the plate umpire a mask. Nobody is watched yet.
void cUmpire::Init() {
    cPlayer::Init();
    mMotion->Reset();
    if (GetUmpireIndex() == kUmpirePlate)
        mAppearance.mCatcherMask = 1;
    else
        mAppearance.mCatcherMask = 0;
    mAppearance.mBodyType = 2;
    mTrackingDelay = 30.0f;
    mBallOffset = gZeroCoord3;
    mWatchedSlot = kSlotPitcher;
    mPositionInWay = -1;
    mCallDelay = 0.0f;
}

// An umpire has no name on the back and nobody's face, and wears nothing that a player can choose.
void cUmpire::FillTextureKey(AssetTextureKey* key, int slot) {
    key->mLastName[0] = '\0';
    key->mNameHash = HashString(key->mLastName, 0);
    key->mFieldGloveColour = 0;
    key->mJerseyNumber = mAppearance.mJerseyNumber;
    key->mSeries = GENERIC_FACE;
    if (gOverrideHead)
        key->mSeries = gOverrideHeadIndex;
    key->mFace2004Style = mAppearance.mFace2004Style;
    key->mCategory = 0;
    if (gOverrideHead)
        key->mCategory = 1;
    key->mFirstVariant = mAppearance.mHairColour;
    key->mThirdVariant = 0;
    key->mSecondVariant = 2;
    if (gDebugEnabled && gOverrideHead) {
        key->mSkinTone = GetHeadSkinTone(gOverrideHeadIndex);
        key->mFace2004Style = GetHeadFace2004Style(gOverrideHeadIndex) == 1;
    } else {
        key->mSkinTone = GetGenericFaceSkinTone(key->mSeries - GENERIC_FACE);
    }
    key->mUnk48 = 0;
    key->mSocks = 0;
    key->mBatGlove = 0;
    key->mGloveKind = 1;
    key->mUnk5C = 0;
    key->mTextureSetSlot = mInt708;
    int shownSlot = slot;
    if (shownSlot == -1)
        shownSlot = mSlot;
    key->mBankCode = shownSlot;
    key->mNoJacket = 0;
    key->mLayerOverride[1].mOn = mAppearance.mDirtLeftButt ^ 1;
    key->mLayerOverride[2].mOn = mAppearance.mDirtRightButt ^ 1;
    key->mLayerOverride[3].mOn = mAppearance.mDirtChest ^ 1;
    key->mLayerOverride[4].mOn = mAppearance.mDirtLeftShin ^ 1;
    key->mLayerOverride[5].mOn = mAppearance.mDirtRightShin ^ 1;
    key->mLayerOverride[6].mOn = mAppearance.mDirtLeftQuad ^ 1;
    key->mLayerOverride[7].mOn = mAppearance.mDirtRightQuad ^ 1;
    key->mLayerOverride[8].mOn = mAppearance.mRipFrontLeft ^ 1;
    key->mLayerOverride[9].mOn = mAppearance.mRipFrontRight ^ 1;
    key->mLayerOverride[10].mOn = mAppearance.mRipBackLeft ^ 1;
    key->mLayerOverride[11].mOn = mAppearance.mRipBackRight ^ 1;
    key->mPackedGroup = 1;
    key->mLayerOverride[12].mOn = 0;
    key->mLeftHanded = 0;
    key->mBoneProfile = 0;
    key->mForceOverride = 0;
    key->mShinGuard = 0;
    key->mElbowGuard = 0;
}

// Another game starts the umpire over.
void cUmpire::ResetPlayer() {
    Init();
}

// The scene creates the umpires in field order and passes each one's index to cPlayer.
unsigned char cUmpire::GetUmpireIndex() {
    return mByte70C;
}

// The helper runs once a frame, after the umpire has moved.
void cUmpire::ClientSlot5() {
    cPlayer::ClientSlot5();
    mMotion->Update();
}

// The game begins with the umpire in place for a right-handed batter and watching the ball.
void cUmpire::EnterGame() {
    TakePlace(0);
    LookAtBall(0.2f, 0);
}

// Every half second the umpire looks at the ball again, and turns to it when it has gone more than
// 4 feet from where it was.
void cUmpire::TrackBattedBall() {
    if (mMotion->mTracksPlay && mCallDelay <= 0.0f && mScene->mUnk700->mUnk8.mUnkC) {
        cBallActor* ball = mScene->mBall;
        if (ball) {
            mTrackingDelay -= 1.0f;
            if (mTrackingDelay <= 0.0f) {
                mTrackingDelay = 30.0f;
                LookAtBall(0.2f, 0);
                if (ball->IsPlayable()) {
                    COORD3 position = mPosition;
                    COORD3 offset = Subtract(ball->GetPositionAfter(0.0f), position);
                    if (FlatLengthSquared(Subtract(offset, mBallOffset)) >= FEET_SQUARED(4.0f)) {
                        mBallOffset = offset;
                        MoveTo(offset, position, 0);
                    }
                }
            }
        }
    }
}

// Steps aside when the ball is about to pass within 6 feet of the umpire: 8 feet away from its
// path, still facing it.
void cUmpire::TrackFieldUmpireBall() {
    if (mMotion->mTracksPlay && mCallDelay <= 0.0f && mScene->mUnk700->mUnk8.mUnkC) {
        cBallActor* ball;
        if (!mScene->GetLayerCamera(cTPScene::kMainLayer)->mDebugCameraOn ||
            !(ball = mScene->GetSelectedBall()))
            ball = mScene->mBall;
        if (ball) {
            int state = ball->GetPoseState();
            if (state != 0 && state != BALL_IN_HAND && state != BALL_CAUGHT_UP &&
                state != BALL_STOPPED) {
                const float range = FEET_SQUARED(6.0f);
                COORD3 start;
                COORD3 end;
                COORD3 from = ball->mPosition;
                FielderSlotRules rules;
                COORD3 position = mPosition;
                if (from.y > 120.0f)
                    return;
                float ahead = 2.0f;
                float now = ball->GetFlightTime();
                float last = now + ahead;
                float hit = ball->FindNextEventTime(now, FLIGHT_BALLPARK);
                if (hit > 0.0f && hit < last)
                    ahead = hit - now;
                start = from;
                end = ball->GetPositionAfter(ahead);
                if (!IsSamePoint(start, end)) {
                    COORD3 nearest = rules.Unk8020D028(this, start, end);
                    COORD3 offset = Subtract(position, nearest);
                    if (GetFlatSquare(offset) < range) {
                        COORD3 direction = Normalize(offset);
                        float length = GetFlatSquare(direction);
                        start.y = 0.0f;
                        end.y = 0.0f;
                        if (length <= 0.0f || IsSamePoint(nearest, start) ||
                            IsSamePoint(nearest, end)) {
                            COORD3 path = Subtract(end, start);
                            direction.x = path.z;
                            direction.y = 0.0f;
                            direction.z = -path.x;
                            direction = Normalize(direction);
                        }
                        COORD3 destination = Add(position, Scale(direction, 96.0f));
                        COORD3 facing = Subtract(ball->GetPositionAfter(0.1f), position);
                        MoveTo(facing, destination, 3);
                        mCallDelay = 60.0f;
                        mTrackingDelay = 1.0f;
                    }
                }
            }
        }
    }
}

// Looks at one player a frame. When one within 30 feet is running at the umpire for the second
// time in a row, the umpire hurries 8 feet out of the way.
void cUmpire::TrackLivePlayActors() {
    if (mMotion->mTracksPlay && mScene->mUnk700->mUnk8.mUnkC && mCallDelay <= 0.0f) {
        cPlayer* player = mScene->GetPlayer((int)mWatchedSlot);
        ++mWatchedSlot;
        if (mWatchedSlot > kSlotRunnerThird)
            mWatchedSlot = kSlotPitcher;
        if (player && player->mInt460 != -1) {
            COORD3 playerPosition = player->mPosition;
            COORD3 position = mPosition;
            cBallActor* ball = mScene->mBall;
            if (ball) {
                float distance = FlatDistanceSquared(playerPosition, position);
                if (distance <= FEET_SQUARED(30.0f)) {
                    COORD3 start = playerPosition;
                    COORD3 end = gZeroCoord3;
                    FielderSlotRules rules;
                    if (!player->IsPrimaryFielder() && !player->IsSecondaryFielder()) {
                        cPlayerAction* action = player->mActions;
                        if (!action || action->mSkip)
                            return;
                        if (action->mKind == 4 && action->GetMovement4()->mHasDestination)
                            end = action->GetMovement4()->GetDestination();
                        else if (action->mKind == 10 && action->GetMoveGoal()->mHasDestination)
                            end = action->GetMoveGoal()->GetDestination();
                        else if (action->mKind == 6 && action->GetCatch()->mHasDestination)
                            end = action->GetCatch()->GetCatchPoint();
                        else
                            return;
                    } else {
                        COORD3 step = Scale(player->GetHeadingVector(), 480.0f);
                        step.y = 0.0f;
                        end = Add(start, step);
                    }
                    if (!IsSamePoint(start, end)) {
                        COORD3 nearest = rules.Unk8020D028(this, start, end);
                        COORD3 offset = Subtract(position, nearest);
                        if (GetFlatSquare(offset) < FEET_SQUARED(6.0f)) {
                            if (mPositionInWay == -1) {
                                mPositionInWay = player->mInt460;
                                --mWatchedSlot;
                                if (mWatchedSlot < kSlotPitcher)
                                    mWatchedSlot = kSlotRunnerThird;
                            } else if (mPositionInWay == player->mInt460) {
                                COORD3 direction = Normalize(offset);
                                if (GetFlatSquare(direction) <= 0.0f) {
                                    COORD3 path = Subtract(end, start);
                                    direction.x = path.z;
                                    direction.y = 0.0f;
                                    direction.z = -path.x;
                                    direction = Normalize(direction);
                                }
                                COORD3 destination = Add(position, Scale(direction, 96.0f));
                                COORD3 facing = Subtract(ball->GetPositionAfter(0.1f), position);
                                MoveTo(facing, destination, 1);
                                mCallDelay = 60.0f;
                                mPositionInWay = -1;
                                mTrackingDelay = 1.0f;
                                return;
                            }
                        } else if (mPositionInWay == player->mInt460) {
                            mPositionInWay = -1;
                        }
                    }
                }
            }
        }
    }
}

// Has the umpire go somewhere, unless they are still busy with a call, and then stand there.
void cUmpire::MoveTo(COORD3 facing, COORD3 destination, int pace) {
    if (mCallDelay <= 0.0f) {
        cPlayerAction* action;
        cPlayerAction* first = action = TakePooledActions(2);
        cMoveGoal* goal = first->StartMove();
        goal->SetDestination(destination);
        goal->SetDirection(facing);
        if (pace == 1) {
            first->SetUnk38(3);
            first->SetUnk34(3);
            first->SetUnk40(10);
        } else {
            first->SetUnk38(2);
            first->SetUnk34(2);
            first->SetUnk40(5);
        }
        action = action->mNext;
        fn_80287DB8(action->StartStand(), kUmpirePoseStand);
        InstallOwnedAction(first);
    }
}

// Turns to the runner who is closest to second base, if there is one.
void cUmpire::FaceRunnerNearSecond() {
    cPlayer* runner = mScene->mUnk700->mRunnerAI->FindClosestRunnerToBase(BASE_SECOND);
    if (runner) {
        float heading = GetHeadingTo(mPosition, runner->mPosition);
        float target = mNodes618[0]->GetHeading() +
                       AngleBetween(heading, mNodes618[0]->GetHeading());
        Unk80244858(target);
        cPlayerAction* action = TakePooledActions(1);
        cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), kUmpirePoseStand);
        goal->StoreHeading(target);
        action->SetUnk38(2);
        action->SetUnk34(2);
        action->SetUnk40(5);
        InstallOwnedAction(action);
    }
}

// The second base umpire stands elsewhere for a left-handed batter.
void cUmpire::OnBatterChange(cPlayer* batter) {
    if (batter)
        TakePlace(batter->Unk80256AF8());
}

// Between innings the umpire goes back to their place, the one for a right-handed batter.
void cUmpire::EndHalfInning() {
    TakePlace(0);
}

// Back in place for the pitch, the umpire follows the play from here on.
void cUmpire::StartPlay(cPlayer* batter) {
    if (batter)
        TakePlace(batter->Unk80256AF8());
    mMotion->mTracksPlay = 1;
}

// The next play may bring a call on the same runner.
void cUmpire::FinishPlay() {
    mMotion->ClearTrackedRunner();
}

// The plate umpire reacts when the pitcher starts the windup.
void cUmpire::StartPitchSignal() {
    mMotion->StartPitchSignal();
}

// The transition to a live batted ball uses the other position-based signal.
void cUmpire::StartLiveBallSignal() {
    mMotion->StartLiveBallSignal();
}

// A strike that the batter swung at has another signal than one that they let go by.
void cUmpire::SignalStrike(int swung) {
    if (swung == 1) {
        mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_STRIKE);
    } else {
        mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_STRIKE_LOOKING);
    }
}

// A taken pitch below the walk limit gets the regular ball cue.
void cUmpire::SignalBall() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_BALL);
}

// A dropped third strike with a possible batter advance has its own umpire cue.
void cUmpire::SignalDroppedThirdStrike() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_DROPPED_THIRD_STRIKE);
}

// Both strikeout variants keep the signal at home plate.
void cUmpire::SignalStrikeout(int swung) {
    if (swung == 1) {
        mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_OUT);
    } else {
        mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING);
    }
}

// A foul that is also the third strike puts the batter out.
void cUmpire::SignalFoulOut() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_OUT);
}

// A ball that puts the batter on first gets the walk cue.
void cUmpire::SignalWalk() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_WALK);
}

// The hit-by-pitch path gives this cue before awarding the batter first base.
void cUmpire::SignalHitByPitch() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_HIT_BY_PITCH);
}

// An out at the ball's position leaves one frame before the next tracking update.
void cUmpire::SignalOutAtBall(COORD3 position) {
    mMotion->Signal(position, UMPIRE_SIGNAL_OUT);
    mTrackingDelay = 1.0f;
}

// Calls a runner out. A debug text says so when the call was wrong.
void cUmpire::SignalOut(COORD3 position, cPlayer* runner, int isClose) {
    cPlayerPart58C& part = *runner;
    if (part.mLateSafeTime != 0.0f)
        ShowDebugText(4.0f, 0.1f, 0.8f, "Blown Safe Call at %d", part.mLateSafeBase + 1);
    if (isClose == 1)
        mMotion->Signal(position, UMPIRE_SIGNAL_OUT_CLOSE);
    else
        mMotion->Signal(position, UMPIRE_SIGNAL_OUT);
    fn_803295F0();
}

// Calls a runner safe, once for each runner. There is no signal while the batter walks.
void cUmpire::SignalSafe(COORD3 position, cPlayer* runner, int isClose) {
    if (runner->mLateTagTime != 0.0f)
        ShowDebugText(4.0f, 0.1f, 0.8f, "Blown Tag Call");
    if (mMotion->mTrackedRunner != runner) {
        if (mScene->mBackend->mGame.mState->GetBalls() <= 3) {
            if (isClose == 1)
                mMotion->Signal(position, UMPIRE_SIGNAL_SAFE_CLOSE);
            else
                mMotion->Signal(position, UMPIRE_SIGNAL_SAFE);
        }
        mMotion->TrackRunner(runner);
    }
}

// The plate umpire and the umpire nearest to the ball both signal a home run.
void cUmpire::SignalHomeRun() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_HOME_RUN);
}

// They both show that a ball that bounced over the wall is worth two bases.
void cUmpire::SignalGroundRuleDouble() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_GROUND_RULE_DOUBLE);
}

// A throw that left the field is worth two bases too, and has the same signal.
void cUmpire::SignalThrownAway() {
    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_GROUND_RULE_DOUBLE);
}

// Points a foul ball down the first base line foul when it was close: a ball that lands short of
// the base while it heads for it, one that is within 5 feet of the line, or one that went over the
// wall near a pole.
void cUmpire::SignalFoulLeft() {
    cBallActor* ball = mScene->mBall;
    float time = ball->FindNextEventTime(0.0f, FLIGHT_GROUND);
    if (time != -1.0f) {
        COORD3 landing = ball->FindNextEvent(time)->mPosition;
        if (landing.z < GetBasePosition(BASE_FIRST).z) {
            FielderSlotRules rules;
            COORD3 direction =
                Normalize(GetGroundPath(ball->GetVelocityAfter(time - ball->GetFlightTime())));
            float distance;
            float cosine;
            if (rules.IsHeadedFor(landing, direction, GetBasePosition(BASE_FIRST), &distance,
                                  &cosine) == true) {
                if (cosine > 0.99)
                    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_FOUL_LEFT);
            }
            return;
        }
    } else {
        if (IsBallNearFoulPole())
            mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_FOUL_LEFT);
        return;
    }
    COORD3 position = ball->mPosition;
    float offset = Abs(position.x);
    if (offset < 60.0f)
        mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_FOUL_LEFT);
}

// The same for the third base line.
void cUmpire::SignalFoulRight() {
    cBallActor* ball = mScene->mBall;
    float time = ball->FindNextEventTime(0.0f, FLIGHT_GROUND);
    if (time != -1.0f) {
        COORD3 landing = ball->FindNextEvent(time)->mPosition;
        if (landing.x < GetBasePosition(BASE_THIRD).x) {
            FielderSlotRules rules;
            COORD3 direction =
                Normalize(GetGroundPath(ball->GetVelocityAfter(time - ball->GetFlightTime())));
            float distance;
            float cosine;
            if (rules.IsHeadedFor(landing, direction, GetBasePosition(BASE_THIRD), &distance,
                                  &cosine) == true) {
                if (cosine > 0.99)
                    mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_FOUL_RIGHT);
            }
            return;
        }
    } else {
        if (IsBallNearFoulPole())
            mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_FOUL_RIGHT);
        return;
    }
    COORD3 position = ball->mPosition;
    float offset = Abs(position.z);
    if (offset < 60.0f)
        mMotion->Signal(GetBasePosition(BASE_HOME), UMPIRE_SIGNAL_FOUL_RIGHT);
}

// Whether a ball that went over the wall is close to one of the foul poles. The square of the
// distance is turned from inches to feet only once, so this is 87 feet and not 300.
int cUmpire::IsBallNearFoulPole() {
    cBallActor* ball = mScene->mBall;
    float time = ball->GetOverWallTime();
    if (time != -1.0f) {
        COORD3 position = ball->mPosition;
        const float margin = 25.0f;
        float left = FlatLengthSquared(Subtract(position, *mScene->mCollider->GetLeftFoulPole()));
        float right = FlatLengthSquared(Subtract(position, *mScene->mCollider->GetRightFoulPole()));
        if (left * (1.0f / 12.0f) < 90000.0f || right * (1.0f / 12.0f) < 90000.0f)
            return 1;
    }
    return 0;
}

// Behind the plate, near first or near third.
void cUmpire::TakePlace(int leftHanded) {
    int index = GetUmpireIndex();
    if (index == kUmpireSecond) {
        TakePlaceAtSecond(leftHanded);
    } else {
        COORD3 places[2][kUmpires] = {
            { { -72.0f, 0.0f, -72.0f }, { -24.0f, 0.0f, 1620.0f }, { 1128.0f, 0.0f, 1320.0f },
              { 1620.0f, 0.0f, -24.0f } },
            { { -72.0f, 0.0f, -72.0f }, { -24.0f, 0.0f, 1620.0f }, { 1320.0f, 0.0f, 1128.0f },
              { 1620.0f, 0.0f, -24.0f } }
        };
        mMotion->Place(places[leftHanded][index], 1);
    }
}

// The second base umpire stands behind the infield when nobody is on base, and otherwise where the
// runners and the throws to the bases are in view.
void cUmpire::TakePlaceAtSecond(int leftHanded) {
    COORD3 places[2] = { { 1284.0f, 0.0f, 1476.0f }, { 1476.0f, 0.0f, 1284.0f } };
    bool onFirst = mScene->GetPlayer(kSlotRunnerFirst) != 0;
    bool onSecond = mScene->GetPlayer(kSlotRunnerSecond) != 0;
    bool onThird = mScene->GetPlayer(kSlotRunnerThird) != 0;
    if ((onFirst && !onSecond && !onThird) || (onFirst && !onSecond && onThird)) {
        places[0].x = 756.0f;
        places[0].z = 936.0f;
        places[1] = places[0];
    } else if (!onFirst && onSecond && !onThird) {
        places[0].x = 840.0f;
        places[0].z = 1044.0f;
        places[1] = places[0];
    } else if (!onFirst && !onSecond && onThird) {
        places[0].x = 1404.0f;
        places[0].z = 1128.0f;
        places[1] = places[0];
    } else if ((!onFirst && onSecond && onThird) || (onFirst && onSecond && !onThird) ||
               (onFirst && onSecond && onThird)) {
        places[0].x = 792.0f;
        places[0].z = 924.0f;
        places[1].x = 912.0f;
        places[1].z = 732.0f;
    }
    mMotion->Place(places[leftHanded], 0);
}

// The AI stops updating this umpire's tracked play.
void cUmpire::StopTrackingPlay() {
    mMotion->mTracksPlay = 0;
}

// The motion helper uses its actor to reach the scene and the umpire's current pose.
cUmpireMotion::cUmpireMotion(cUmpire* umpire) {
    mUmpire = umpire;
}

// Actor initialization starts without any runner already selected for a call.
void cUmpireMotion::Reset() {
    mTrackedRunner = 0;
    mRunnerStartTime = 0.0f;
}

// The umpire owns the helper, which has no resources of its own.
cUmpireMotion::~cUmpireMotion() {
}

// Release a remembered runner once their state clears or five seconds have passed.
void cUmpireMotion::Update() {
    if (mTrackedRunner) {
        if (mTrackedRunner->cPlayerPart58C::mInt3C == -1) {
            ClearTrackedRunner();
        } else if (mUmpire->mScene->mFrameCount * (1.0f / 60.0f) - mRunnerStartTime > 5.0f) {
            ClearTrackedRunner();
        }
    }

    if (mUmpire->mCallDelay > 0.0f) {
        mUmpire->mCallDelay -= 1.0f;
        if (mUmpire->mCallDelay == 0.0f) {
            mUmpire->mTrackingDelay = 1.0f;
        }
    }
}

// The umpire is there at once and stands with their face to home plate.
void cUmpireMotion::Place(COORD3 position, int) {
    float heading = GetHeadingTo(position, gZeroCoord3);
    PlacePlayer(mUmpire, position, &heading);
    cPlayerAction* action = mUmpire->TakePooledActions(1);
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), kUmpirePoseStand);
    goal->SetDirection(Subtract(gZeroCoord3, position));
    action->SetUnk38(2);
    action->SetUnk34(2);
    action->SetUnk40(10);
    InstallOwnedAction(action);
}

// The umpire bends down for the pitch, with their face to home plate.
void cUmpireMotion::StartPitchSignal() {
    cPlayerAction* action = mUmpire->TakePooledActions(1);
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), kUmpirePoseCrouch);
    goal->SetDirection(Subtract(gZeroCoord3, mUmpire->mPosition));
    action->SetUnk38(2);
    action->SetUnk34(2);
    action->SetUnk40(10);
    InstallOwnedAction(action);
}

// The umpire stands up again once the ball is hit.
void cUmpireMotion::StartLiveBallSignal() {
    cPlayerAction* action = mUmpire->TakePooledActions(1);
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), kUmpirePoseStand);
    goal->SetDirection(Subtract(gZeroCoord3, mUmpire->mPosition));
    action->SetUnk38(2);
    action->SetUnk34(2);
    action->SetUnk40(10);
    InstallOwnedAction(action);
}

// The umpire turns to the point at once, gives the signal and then stands there. Scripts use it
// too.
cPlayerAction* CreateUmpireSignal(cPlayer* umpire, int signal, COORD3 facing) {
    float heading = GetHeadingTo(umpire->mPosition, facing);
    float target = umpire->mNodes618[0]->GetHeading() +
                   AngleBetween(heading, umpire->mNodes618[0]->GetHeading());
    umpire->Unk80244858(target);
    cPlayerAction* first = umpire->TakePooledActions(2);
    COORD3 position = umpire->mPosition;
    COORD3 direction = Subtract(facing, position);
    cActionGoal15* goal = first->StartUmpireSignal();
    goal->SetSignal(signal);
    goal->SetDirection(direction);
    cPlayerAction* action = first->mNext;
    fn_80287DB8(action->StartStand(), kUmpirePoseStand);
    action->SetUnk38(2);
    action->SetUnk34(2);
    action->SetUnk40(10);
    return first;
}

// Has the umpire give a signal in a game. For a hit ball in the outfield they then stay put for two
// seconds. The signals that have an event of their own raise none here.
void cUmpireMotion::Signal(COORD3 position, int cue) {
    if (mUmpire->mScene->mMode == 0) {
        InstallOwnedAction(CreateUmpireSignal(mUmpire, cue, position));
        COORD3 ball = mUmpire->mScene->mBall->mPosition;
        COORD3 catcher = mUmpire->mScene->mPlayers[kSlotCatcher]->mPosition;
        if (ball.x > catcher.x && ball.z > catcher.z)
            mUmpire->mCallDelay = 120.0f;
        switch (cue) {
        case UMPIRE_SIGNAL_NONE:
        case UMPIRE_SIGNAL_BALL:
        case UMPIRE_SIGNAL_STRIKE:
        case UMPIRE_SIGNAL_STRIKE_LOOKING:
        case UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING:
        case UMPIRE_SIGNAL_HIT_BY_PITCH:
        case UMPIRE_SIGNAL_WALK:
        case UMPIRE_SIGNAL_SAFE:
        case UMPIRE_SIGNAL_SAFE_CLOSE:
        case UMPIRE_SIGNAL_OUT:
        case UMPIRE_SIGNAL_OUT_CLOSE:
        case UMPIRE_SIGNAL_HOME_RUN:
        case UMPIRE_SIGNAL_FOUL_LEFT:
        case UMPIRE_SIGNAL_FOUL_RIGHT:
            break;
        default: {
            cUmpireSignalEvent event;
            event.Set(mUmpire, cue);
            RaiseEvent(&mUmpire->mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            break;
        }
        }
    }
}

// A tag call remembers its runner and scene time to suppress repeat signals.
void cUmpireMotion::TrackRunner(cPlayer* runner) {
    mTrackedRunner = runner;
    mRunnerStartTime = mUmpire->mScene->mFrameCount * (1.0f / 60.0f);
}

// The runner can be selected for another call after the current one is cleared.
void cUmpireMotion::ClearTrackedRunner() {
    mTrackedRunner = 0;
    mRunnerStartTime = 0.0f;
}
