// linearchooser.cpp: cLinearList and cLinearChooser (linearchooser.h). Their code runs from the
// list's constructor (0x80272B20) to cLinearChooser::Choose (0x802735F4); the chooser's
// destructor, GetName and GetTypeId follow at the end of the object (0x802ACA94).
#include "common/animation/linearchooser.h"
#include "common/ai/physics/ball.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderslotrules.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/scenes/presentationview.h"
#include "common/camera/cameraview.h"
#include "common/render/debugtext.h"
#include <stdlib.h>

// In progress: cLinearChooser::sName ("cLinearChooser", 0x8061E670) belongs here; the object's
// .data is not split yet, so its definition waits for that split.

cLinearList::cLinearList() {
    mCount = 0;
    mResolved = 0;
    mFixedValue = 0.0f;
    mEntries = 0;
}

cLinearList::~cLinearList() {
    if (mCount) {
        mCount = 0;
        delete[] mEntries;
        mEntries = 0;
    }
}

// "count#name,min,unused,max#...#fixed value#". An entry missing its name or min ends the reading.
void cLinearList::Parse(const char* text, int size) {
    mResolved = 0;
    if (size) {
        const char* str = text;
        int len = size;
        const char* token;
        int tokenLen;
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mCount = atoi(token);
        if (mEntries) {
            delete[] mEntries;
            mEntries = 0;
        }
        mEntries = new ((cMemHeap*)((unsigned int)gMainHeap | 0x100)) cLinearEntry[mCount];
        int bad = 0;
        for (int i = 0; i < mCount && !bad; i++) {
            const char* name;
            int nameLen;
            const char* min;
            int minLen;
            const char* unused;
            int unusedLen;
            const char* max;
            int maxLen;
            SplitToken(&str, &len, ',', &name, &nameLen);
            SplitToken(&str, &len, ',', &min, &minLen);
            SplitToken(&str, &len, ',', &unused, &unusedLen);
            SplitToken(&str, &len, '#', &max, &maxLen);
            if (nameLen && minLen) {
                mEntries[i].mName = HashString(name, nameLen);
                mEntries[i].mMin = atof(min);
                mEntries[i].mMax = atof(max);
            } else
                bad = 1;
        }
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mFixedValue = atof(token);
    }
}

void cLinearList::Resolve() {
    if (!mResolved) {
        for (int i = 0; i < mCount; i++)
            mEntries[i].mAsset = cAnimAsset::Find(mEntries[i].mName);
        mResolved = 1;
    }
}

int cLinearList::Choose(cPlayer* player, float value, cChoice* choice, int place) {
    Resolve();
    int found = -1;
    if (player->mAnimFixed) {
        value = mFixedValue;
        if (place) {
            const COORD3& position = player->mPosition;
            const float distance = 1080.0f;
            float heading = (value + value - 1.0f) * 3.1415927f;
            float turn = AngleBetween(player->mNodes618[0]->GetHeading(), heading);
            COORD3 point = Add(position, Scale(HeadingDirection(turn), distance));
            player->Unk8024D178(player);
            player->Unk8024D1A4(point);
        }
    }
    if (mCount == 0)
        return 0;
    for (int i = 0; i < mCount; i++) {
        if (mEntries[i].mMin > value) {
            found = i;
            break;
        }
    }
    int pick;
    if (found != -1)
        pick = found;
    else
        pick = mCount - 1;
    if (mCount > 1 && found != 0 && found != -1) {
        int prev = found - 1;
        float above = mEntries[found].mMin - value;
        float below = value - mEntries[found - 1].mMin;
        if (mNoBlend) {
            pick = found;
            if (value < mEntries[prev].mMax)
                pick = prev;
        } else {
            pick = found;
            if (above > below)
                pick = prev;
            if (above > 0.001f && below > 0.001f) {
                float prevMax = mEntries[prev].mMax;
                if (value < prevMax) {
                    float min = mEntries[prev].mMin;
                    float span = prevMax - min;
                    choice->mWeights[1] = below / span * 0.5f;
                    choice->mWeights[0] = 1.0f - choice->mWeights[1];
                } else if (value > prevMax) {
                    float next = mEntries[found].mMin;
                    float span = next - prevMax;
                    choice->mWeights[0] = above / span * 0.5f;
                    choice->mWeights[1] = 1.0f - choice->mWeights[0];
                } else {
                    choice->mWeights[0] = 0.5f;
                    choice->mWeights[1] = 1.0f - choice->mWeights[0];
                }
                choice->mAssetCount = 2;
                choice->mAssets[0] = mEntries[prev].mAsset;
                choice->mAssets[1] = mEntries[found].mAsset;
                return 1;
            }
        }
    }
    choice->mAssetCount = 1;
    choice->mAssets[0] = mEntries[pick].mAsset;
    choice->mWeights[0] = 1.0f;
    return 1;
}

cLinearChooser::cLinearChooser() : cChooser(0xF8EB0036) {
    mState = 0;
    mType = kThrowAngle;
}

void cLinearChooser::Register() {
    AddEnum("type", &mType,
            "SharpTurn,ThrowAngle,ThrowDist,StartAngle,StartSpeed,AnimStyle,BareHandStyle,"
            "FielderCallBall,LeadOffDist,TeamMomentum,StartAngleSnap,DroppedBall,"
            "StrafeType,IdleIntensity,ByTheWallType,IsBaseHome,ReadyToThrow,"
            "OnPlaceRotation,UmpireSignal,StopAngle,StopSpeed,RunnerReachStyle,"
            "RunnerSlideStyle,StopAngleSnap,HitByBall,OnPlaceRotationIntensity,"
            "LeadRetreatStyle,ShortReachDistance,ThrowAngleSnap,RunnerReachIntensity,"
            "DodgePitchType,BullpenPitcherCatchType,ObviousHomeRun,ManualActionStick,"
            "CatchPerformance,CatchExtension,ThrowAngleSpecial,LeftRightStickDifference,"
            "RightStick,IsBaserunner,UseStartToStrafe,ManualWallClimbRunning,"
            "ManualRunStretch,ManualStandStretch,PitcherWalkbackStyle,BattedBallSpeed,"
            "ManualRunSlide,TagBaseStyle,UseOBStretchTag,SwingClassification,"
            "CatcherUrgentPlay,DoublePlaySide,ManualWallClimbStanding");
    AddParsable("matrix1dx", "scale", &mList, 0);
}

int cLinearChooser::ChooserSlot13(cChoice* choice, cChooseContext* context) {
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

int cLinearChooser::ChooserSlot14(cChoice* choice, cChooseContext* context) {
    if (mState == 2)
        return Choose(choice, context, 1, 0, 0, 0);
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

cTunables* cLinearChooser::Create() {
    return new (gMainHeap) cLinearChooser;
}

// Moves a value strictly inside (min, max) to the nearer end of the range.
static float SnapToRange(float value, float min, float max) {
    if (value > min && value < max) {
        float middle = (min + max) * 0.5f;
        value = value < middle ? min : max;
    }
    return value;
}

// True when the ball is farther than the player from the camera of the layer being drawn.
int cLinearChooser::IsPlayerCloser(cChooseContext* context) {
    cPlayer* player = context->GetPlayer();
    cTPScene* scene = player->mScene;
    cCameraView* camera = scene->mDrawnLayer->mCameraView;
    COORD3 from = scene->mBall->mPosition;
    float ballDistance = Length(Subtract(from, camera->mPosition));
    float playerDistance = Length(Subtract(player->mPosition, camera->mPosition));
    return ballDistance > playerDistance;
}

// Where value lies between min and max, as 0 to 1 when the range is not empty; 0 otherwise.
static inline float Fraction(float min, float value, float max) {
    float range = max - min;
    if (range > 0.0f)
        return (value - min) / range;
    return 0.0f;
}

// The cross product's y of two flat vectors: which side of a the point b is.
static inline float Side(COORD3 a, COORD3 b) {
    return a.x * b.z - a.z * b.x;
}

// The ground heading from from to to, in radians (atan2 of the x and z differences).
static inline float HeadingTo(const COORD3& from, const COORD3& to) {
    return atan2f(to.x - from.x, to.z - from.z);
}

// True when two points differ in any coordinate.
static inline bool Differs(const COORD3& a, const COORD3& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

// Works out the number mType names for the context's player (a turn, a throw's angle or
// distance, a speed, a style from the player's record, the stick, where the ball is), held to
// 0..1, and has the list pick or blend the animation for it. A type with no number of its own
// uses 0.5. c is the choice's target for the turning types.
int cLinearChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    mState = -1;
    float value = 0.0f;
    cPlayer* player = context->GetPlayer();
    int noBlend;
    int place = 0;
    switch (mType) {
    case kSharpTurn: {
        noBlend = 1;
        float direction = player->mRecord734.Get(kValue22);
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        float diff = AngleBetween(heading, direction);
        mState = 2;
        value = (diff + 3.1415927f) * 0.15915494f;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kDroppedBall:
        if (player->mScene->mBall->IsLooseInHand())
            value = 1.0f;
        else
            value = 0.0f;
        mState = 2;
        noBlend = 1;
        break;
    case kThrowAngle: {
        value = 0.5f;
        noBlend = 0;
        place = 1;
        float direction = player->mRecord734.Get(kValue04);
        float diff;
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        diff = AngleBetween(heading, direction);
        value = (diff + 3.1415927f) * 0.15915494f;
        value = SnapToRange(value, 0.49f, 0.51f);
        mState = 2;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kThrowAngleSpecial: {
        value = 0.5f;
        float direction = player->mRecord734.Get(kValue04);
        float diff;
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        diff = AngleBetween(heading, direction);
        if (player->SceneSlot4()) {
            value = (diff + 3.1415927f - 0.7853982f) * 0.15915494f;
            value = 1.0f - value;
        } else
            value = (diff + 3.1415927f + 0.7853982f) * 0.15915494f;
        if (value > 1.0f)
            value -= 1.0f;
        mState = 2;
        noBlend = 0;
        place = 1;
        break;
    }
    case kThrowDist: {
        float distance = player->mRecord734.Get(kValue05);
        int slot = player->mSlot;
        if (!player->mFlag71C_4000 && (slot >= 6 && slot <= 8))
            distance += 240.0f;
        value = distance * 0.00027777778f;
        value = value > 1.0f ? 1.0f : value < 0.0f ? 0.0f : value;
        mState = 2;
        noBlend = 1;
        break;
    }
    case kStartAngle: {
        noBlend = 0;
        float direction = player->mRecord734.Get(kValue02);
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        float diff = AngleBetween(heading, direction);
        value = (diff + 3.1415927f) * 0.15915494f;
        value = SnapToRange(value, 0.49f, 0.51f);
        mState = 2;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kStartSpeed:
        value = 0.05f;
        value = player->mRecord734.GetInt(kValue03) * 0.1f;
        mState = 2;
        noBlend = 1;
        break;
    case kCatchPerformance:
        value = player->mRecord734.GetInt(kValue37) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kCatchExtension:
        value = player->mRecord734.GetInt(kValue39) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kLeadOffDist:
        value = 0.05f;
        value = player->mRecord734.GetInt(kValue11) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kTeamMomentum:
        value = 0.0f;
        mState = 1;
        noBlend = 1;
        value += 1.0f;
        value *= 0.5f;
        break;
    case kStartAngleSnap: {
        noBlend = 1;
        float direction = player->mRecord734.Get(kValue02);
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        float diff = AngleBetween(heading, direction);
        mState = 2;
        value = (diff + 3.1415927f) * 0.15915494f;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kStrafeType:
        value = player->mRecord734.GetInt(kValue13) * 0.1f;
        mState = 0;
        noBlend = 1;
        break;
    case kIdleIntensity:
        value = player->mRecord734.Get(kValue12);
        mState = 1;
        noBlend = 1;
        break;
    case kIsBaseHome:
        value = (unsigned int)player->mRecord734.GetInt(kValue30);
        mState = 1;
        noBlend = 1;
        break;
    case kReadyToThrow:
        value = player->mRecord734.GetInt(kValue15) ? 1.0f : 0.0f;
        mState = 2;
        noBlend = 1;
        break;
    case kOnPlaceRotation: {
        value = 0.5f;
        float rotation = player->mRecord734.Get(kValue16);
        if (rotation != 0.0f)
            value = (rotation + 3.1415927f) * 0.15915494f;
        mState = 2;
        noBlend = 1;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kUmpireSignal:
        switch (player->mRecord734.GetInt(kValue18)) {
        case 0: value = 0.0f; break;
        case 1: value = 0.05f; break;
        case 2: value = 0.1f; break;
        case 9:
        case 10: value = 0.15f; break;
        case 7:
        case 12: value = 0.2f; break;
        case 3: value = 0.25f; break;
        case 4: value = 0.3f; break;
        case 6: value = 0.35f; break;
        case 5: value = 0.4f; break;
        case 14: value = 0.45f; break;
        case 8:
        case 13: value = 0.5f; break;
        case 11: value = 0.55f; break;
        case 16: value = 0.6f; break;
        case 17: value = 0.65f; break;
        default: value = 0.0f; break;
        }
        mState = 1;
        noBlend = 1;
        break;
    case kManualActionStick: {
        int stick = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0);
        COORD3 ball = player->mScene->mBall->GetPositionAfter(0.5f);
        value = 0.35f;
        if (ball.y <= 36.0f) {
            if (stick == 1)
                stick = 2;
            else if (stick == 7)
                stick = 6;
        }
        if (stick != 0) {
            if (stick == 1) {
                value = 0.05f;
            } else if (stick == 7) {
                value = 0.15f;
            } else {
                int right = player->GetThrowHand() == 0;
                if (ball.y >= 60.0f) {
                    switch (stick) {
                    case 2:
                    case 3: value = right == 1 ? 0.55f : 0.4f; break;
                    case 5:
                    case 6: value = right == 1 ? 0.4f : 0.55f; break;
                    }
                } else if (ball.y >= 36.0f) {
                    switch (stick) {
                    case 2:
                    case 3: value = right == 1 ? 0.3f : 0.6f; break;
                    case 5:
                    case 6: value = right == 1 ? 0.6f : 0.3f; break;
                    }
                } else {
                    switch (stick) {
                    case 2:
                    case 3: value = right == 1 ? 0.2f : 0.5f; break;
                    case 5:
                    case 6: value = right == 1 ? 0.5f : 0.2f; break;
                    }
                }
            }
        }
        mState = 1;
        noBlend = 1;
        break;
    }
    case kManualRunStretch: {
        int stick = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0);
        value = 0.151f;
        COORD3 ball = player->mScene->mBall->GetPositionAfter(0.5f);
        if (ball.y >= 60.0f) {
            if (stick == 2)
                value = 0.151f;
            else if (stick == 6)
                value = 0.302f;
            else if (stick == 7 || stick == 3)
                value = 0.75f;
            else if (stick == 0 || stick == 4)
                value = 0.802f;
            else if (stick == 1 || stick == 5)
                value = 0.852f;
        } else if (ball.y >= 36.0f) {
            if (stick == 2)
                value = 0.102f;
            else if (stick == 6)
                value = 0.25f;
            else if (stick == 7 || stick == 3)
                value = 0.75f;
            else if (stick == 0 || stick == 4)
                value = 0.802f;
            else if (stick == 1 || stick == 5)
                value = 0.852f;
        } else {
            if (stick == 2)
                value = 0.0495f;
            else if (stick == 6)
                value = 0.2f;
            else if (stick == 7 || stick == 3)
                value = 0.602f;
            else if (stick == 0 || stick == 4)
                value = 0.651f;
            else if (stick == 1 || stick == 5)
                value = 0.701f;
        }
        mState = 1;
        noBlend = 1;
        break;
    }
    case kManualStandStretch: {
        int stick = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0);
        COORD3 ball = player->mScene->mBall->GetPositionAfter(0.5f);
        int nearer = IsPlayerCloser(player);
        int right = player->GetThrowHand() == 0;
        value = 0.1f;
        if (nearer) {
            if (!right) {
                if (stick >= 1 && stick <= 3)
                    value = 0.4f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.1f;
            } else {
                if (stick >= 1 && stick <= 3)
                    value = 0.1f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.4f;
            }
        } else {
            if (right) {
                if (stick >= 1 && stick <= 3)
                    value = 0.4f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.1f;
            } else {
                if (stick >= 1 && stick <= 3)
                    value = 0.1f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.4f;
            }
        }
        if (ball.y > 72.0f)
            value = value == 0.1f ? 0.8f : 0.9f;
        else if (ball.y <= 36.0f)
            value = value == 0.1f ? 0.6f : 0.7f;
        mState = 1;
        noBlend = 1;
        break;
    }
    case kManualRunSlide: {
        cBallActor* ball = player->mScene->mBall;
        COORD3 spot = gZeroCoord3;
        if (!player->mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&spot, 0)) {
            spot = ball->GetPositionAfter(0.5f);
            spot.y = 0.0f;
        }
        COORD3 position = player->mPosition;
        int side = Side(position, spot) < 0.0f;
        FielderSlotRules rules;
        COORD3 from = spot;
        COORD3 land = ball->GetPositionAfter(ball->GetRemainingTime());
        if (Differs(from, land)) {
            COORD3 closest = rules.Unk8020D028(player, from, land);
            const float range = 1296.0f;
            if (FlatLengthSquared(Subtract(position, closest)) < range)
                side = 2;
        }
        value = 0.5f;
        if (side == 0) {
            if (player->SceneSlot4())
                value = 0.901f;
            else
                value = 0.102f;
        } else if (side == 1) {
            if (player->SceneSlot4())
                value = 0.102f;
            else
                value = 0.901f;
        } else {
            value = 0.5f;
        }
        mState = 1;
        noBlend = 1;
        break;
    }
    case kManualWallClimbRunning: {
        int wall = player->mRecord734.GetInt(kValue35);
        COORD3 corner0 = { 90.0f, 1.0f, -2.0f };
        COORD3 corner1 = { 90.0f, 1.0f, 25.0f };
        COORD3 corner2 = { 90.0f, 1.0f, 90.0f };
        COORD3 corner3 = { 25.0f, 1.0f, 90.0f };
        COORD3 corner4 = { -2.0f, 1.0f, 90.0f };
        COORD3 position = player->mPosition;
        int zone;
        if (Side(corner0, position) < 0.0f)
            zone = 1;
        else if (Side(corner1, position) < 0.0f)
            zone = 1;
        else if (Side(corner2, position) < 0.0f)
            zone = 1;
        else if (Side(corner3, position) < 0.0f)
            zone = 0;
        else if (Side(corner4, position) < 0.0f)
            zone = 0;
        else
            zone = 0;
        int stick = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0);
        if (wall == 0) {
            if (stick >= 6 && stick <= 7)
                value = 0.651f;
            else if (stick >= 1 && stick <= 2)
                value = 0.75f;
            else
                value = 0.063f;
        } else if (wall == 2) {
            if (zone == 0)
                value = !player->SceneSlot4() ? 0.302f : 0.368f;
            else
                value = !player->SceneSlot4() ? 0.368f : 0.302f;
        } else
            value = 0.36f;
        mState = 1;
        noBlend = 1;
        break;
    }
    case kManualWallClimbStanding: {
        int wall = player->mRecord734.GetInt(kValue35);
        COORD3 corner0 = { 90.0f, 1.0f, -2.0f };
        COORD3 corner1 = { 90.0f, 1.0f, 25.0f };
        COORD3 corner2 = { 90.0f, 1.0f, 90.0f };
        COORD3 corner3 = { 25.0f, 1.0f, 90.0f };
        COORD3 corner4 = { -2.0f, 1.0f, 90.0f };
        COORD3 position = player->mPosition;
        int zone;
        if (Side(corner0, position) < 0.0f)
            zone = 1;
        else if (Side(corner1, position) < 0.0f)
            zone = 1;
        else if (Side(corner2, position) < 0.0f)
            zone = 1;
        else if (Side(corner3, position) < 0.0f)
            zone = 0;
        else if (Side(corner4, position) < 0.0f)
            zone = 0;
        else
            zone = 0;
        int stick = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0);
        if (wall == 1) {
            float angle = HeadingTo(player->mPosition, GetBasePosition(1));
            float turn = player->mNodes618[0]->GetHeading() +
                         AngleBetween(angle, player->mNodes618[0]->GetHeading());
            player->Unk80244858(turn);
            if (stick >= 6 && stick <= 7)
                value = 0.563f;
            else if (stick >= 1 && stick <= 2)
                value = 0.951f;
            else
                value = 0.78f;
        } else if (wall == 3) {
            if (zone == 0)
                value = !player->SceneSlot4() ? 0.057f : 0.162f;
            else
                value = !player->SceneSlot4() ? 0.162f : 0.057f;
        } else
            value = 0.36f;
        mState = 1;
        noBlend = 1;
        break;
    }
    case kStopAngle: {
        value = 0.5f;
        float angle = player->mRecord734.Get(kValue19);
        if (angle != 0.0f)
            value = (angle + 3.1415927f) * 0.15915494f;
        mState = 1;
        noBlend = 0;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kStopSpeed: {
        float run = player->mFloat728;
        float jog = player->mFloat724;
        float walk = player->mFloat720;
        float slow = walk * 0.5f;
        float medium = (walk + jog) * 0.5f;
        float fast = (jog + run) * 0.5f;
        float speed = player->mRecord734.Get(kValue23);
        value = 0.0f;
        if (speed > slow)
            value = 0.2f;
        if (speed > medium)
            value = 0.5f;
        if (speed > fast)
            value = 0.8f;
        mState = 2;
        noBlend = 1;
        break;
    }
    case kRunnerReachStyle:
        value = player->mRecord734.GetInt(kValue20) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kRunnerSlideStyle:
        value = player->mRecord734.GetInt(kValue21) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kShortReachDistance:
        value = player->mRecord734.GetInt(kValue25) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kStopAngleSnap: {
        value = 0.5f;
        float angle = player->mRecord734.Get(kValue19);
        if (angle != 0.0f)
            value = (angle + 3.1415927f) * 0.15915494f;
        mState = 1;
        noBlend = 1;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kHitByBall:
        value = 0.25f;
        switch (player->mHitBodyPart) {
        case BODYPART_NONE:
            value = 0.0f;
            break;
        case BODYPART_HEAD:
        case BODYPART_HELMET:
            value = 0.2f;
            break;
        case BODYPART_RIGHT_UPPER_ARM:
        case BODYPART_LEFT_UPPER_ARM:
        case BODYPART_TORSO:
        case BODYPART_BELLY:
        case BODYPART_SKELETON:
            value = 0.4f;
            break;
        case BODYPART_RIGHT_FOREARM:
        case BODYPART_LEFT_FOREARM:
            value = 0.6f;
            break;
        case BODYPART_RIGHT_FOOT:
        case BODYPART_LEFT_FOOT:
        case BODYPART_RIGHT_SHIN:
        case BODYPART_LEFT_SHIN:
            value = 0.8f;
            break;
        case BODYPART_RIGHT_UPPER_LEG:
        case BODYPART_LEFT_UPPER_LEG:
            value = 1.0f;
            break;
        }
        mState = 1;
        noBlend = 1;
        break;
    case kOnPlaceRotationIntensity:
        value = player->mRecord734.Get(kValue17);
        mState = 0;
        noBlend = 1;
        break;
    case kLeadRetreatStyle:
        value = player->mRecord734.Get(kValue24);
        mState = 1;
        noBlend = 1;
        break;
    case kThrowAngleSnap: {
        value = 0.5f;
        noBlend = 1;
        place = 1;
        float direction = player->mRecord734.Get(kValue04);
        float diff;
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        diff = AngleBetween(heading, direction);
        mState = 2;
        value = (diff + 3.1415927f) * 0.15915494f;
        if (player->SceneSlot4())
            value = 1.0f - value;
        break;
    }
    case kRunnerReachIntensity:
        value = player->mRecord734.Get(kValue26);
        mState = 1;
        noBlend = 1;
        break;
    case kDodgePitchType:
        switch (player->mDodgeRegion) {
        case BODYREGION_LOWER_LEGS:
            value = 0.0f;
            break;
        case BODYREGION_UPPER_LEGS:
            value = 0.25f;
            break;
        case BODYREGION_TRUNK:
            value = 0.5f;
            break;
        case BODYREGION_ARMS:
            value = 0.75f;
            break;
        case BODYREGION_HEAD:
            value = 1.0f;
            break;
        default:
            value = 0.0f;
            break;
        }
        mState = 1;
        noBlend = 1;
        break;
    case kBullpenPitcherCatchType:
        value = player->mRecord734.Get(kValue31);
        mState = 1;
        noBlend = 1;
        break;
    case kByTheWallType:
        value = player->mRecord734.GetInt(kValue35) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kFielderCallBall:
        value = 0.0f;
        if (player->mRecord734.GetInt(kValue36))
            value = 1.0f;
        mState = 1;
        noBlend = 1;
        break;
    case kBareHandStyle:
        value = player->mRecord734.GetInt(kValue41) * 0.1f;
        mState = 1;
        noBlend = 1;
        break;
    case kLeftRightStickDifference:
        value = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0) * 0.125f;
        mState = 1;
        noBlend = 1;
        break;
    case kRightStick: {
        int stick = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0);
        COORD3 ball = player->mScene->mBall->GetPositionAfter(0.5f);
        int nearer = IsPlayerCloser(player);
        int right = player->GetThrowHand() == 0;
        if (IsControllerControlActive(player->mScene->GetControllerSlot(4), 0xBE)) {
            if (stick >= 1 && stick <= 3)
                value = 0.7f;
            else if (stick >= 5 && stick <= 7)
                value = 0.61f;
        } else if (ball.y >= 36.0f) {
            if (nearer) {
                if (stick >= 1 && stick <= 3)
                    value = 0.35f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.05f;
            } else {
                if (stick >= 1 && stick <= 3)
                    value = 0.05f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.35f;
            }
        } else if (nearer) {
            if (right) {
                if (stick >= 1 && stick <= 3)
                    value = 0.15f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.25f;
            } else {
                if (stick >= 1 && stick <= 3)
                    value = 0.25f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.15f;
            }
        } else {
            if (right) {
                if (stick >= 1 && stick <= 3)
                    value = 0.25f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.15f;
            } else {
                if (stick >= 1 && stick <= 3)
                    value = 0.15f;
                else if (stick >= 5 && stick <= 7)
                    value = 0.25f;
            }
        }
        mState = 1;
        noBlend = 1;
        break;
    }
    case kIsBaserunner:
        value = 0.0f;
        if (player->mRecord734.GetInt(kValue42))
            value = 1.0f;
        mState = 2;
        noBlend = 1;
        break;
    case kUseStartToStrafe:
        value = 0.0f;
        if (player->mRecord734.GetInt(kValue43))
            value = 1.0f;
        mState = 2;
        noBlend = 1;
        break;
    case kPitcherWalkbackStyle:
        value = 0.1f;
        if (!player->mScene->mBall->IsPlayable())
            value = 0.2f;
        mState = 2;
        noBlend = 1;
        break;
    case kObviousHomeRun: {
        cBallActor* ball = player->mScene->mBall;
        int obvious = 0;
        value = 0.0f;
        if (player->mScene->mUnk700->mUnk3A4->mSwing.mSwingClass == 0) {
            int signature;
            if (player->GetSpecialSignature(&signature))
                obvious = 1;
            else {
                float rating =
                    player->mBattingRatings.GetPower(1, player->mScene, player->mInt708, 1) >
                            player->mBattingRatings.GetPower(0, player->mScene, player->mInt708, 1)
                        ? player->mBattingRatings.GetPower(1, player->mScene, player->mInt708, 1)
                        : player->mBattingRatings.GetPower(0, player->mScene, player->mInt708, 1);
                if (rating > 0.8f)
                    obvious = 1;
            }
        }
        if (obvious && ball->IsHomeRun()) {
            ShowDebugText(4.0f, 0.3f, 0.5f, "OBVIOUS HOME RUN");
            ShowDebugText(4.0f, 0.3f, 0.55f, "  CELEBRATION   ");
            value = 1.0f;
        }
        mState = 1;
        noBlend = 1;
        break;
    }
    case kBattedBallSpeed: {
        value = 0.0f;
        cBallActor* ball = player->mScene->mBall;
        if (ball && ball->mAction == BALL_HIT) {
            float speed = Length(ball->GetVelocityAfter(0.0f));
            float fraction = Fraction(0.0f, speed, 2640.0f);
            value = fraction;
        }
        mState = 1;
        noBlend = 1;
        break;
    }
    case kTagBaseStyle:
        value = player->mRecord734.GetInt(kValue44) * 0.1f;
        mState = 2;
        noBlend = 1;
        break;
    case kUseOBStretchTag:
        value = 0.0f;
        if (player->mRecord734.GetInt(kValue45))
            value = 1.0f;
        mState = 2;
        noBlend = 1;
        break;
    case kSwingClassification: {
        int swing = 0;
        if (player->mScene->mUnk700)
            swing = player->mScene->mUnk700->mUnk3A4->mSwing.mSwingClass;
        value = 0.0f;
        switch (swing) {
        case 0:
        case 5:
            value = 0.0f;
            break;
        case 1:
            value = 0.1f;
            break;
        case 2:
            value = 0.2f;
            break;
        case 3:
            value = 0.3f;
            break;
        case 4:
            value = 0.4f;
            break;
        }
        mState = 0;
        noBlend = 1;
        break;
    }
    case kCatcherUrgentPlay:
        value = (unsigned int)player->mRecord734.GetInt(kValue48);
        mState = 1;
        noBlend = 1;
        break;
    case kDoublePlaySide:
        switch (player->mRecord734.GetInt(kValue49)) {
        case 2: value = 0.2f; break;
        case 1: value = 0.1f; break;
        case 0: value = 0.0f; break;
        default: value = 0.0f; break;
        }
        mState = 1;
        noBlend = 1;
        break;
    default:
        value = 0.5f;
        mState = 1;
        noBlend = 1;
        break;
    }
    cLinearList* list = &mList;
    list->mNoBlend = noBlend;
    value = value > 1.0f ? 1.0f : value < 0.0f ? 0.0f : value;
    list->Choose(player, value, choice, place);
    return Finish(choice, player, a, b, c, d);
}
