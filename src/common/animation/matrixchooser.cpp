// matrixchooser.cpp: cMatrixChooser (matrixchooser.h). Its code runs from the constructor
// (0x8026EC68) to GetRunSpeedRatio (0x8026FDB0); the destructor, GetName and GetTypeId follow at
// the end of the object (0x802AC7E8). EA's file for it is not known.
#include "common/animation/matrixchooser.h"
#include "common/ai/batter/batterai.h"
#include "gamelib/animlib/animgraph.h"
#include "gamelib/animlib/animinfo.h"
#include "realcore/realmath.h"
#include <stdlib.h>

// In progress: cMatrixChooser::sName ("cMatrixChooser", 0x8061E640) belongs here; the object's
// .data is not split yet, so its definition waits for that split.

extern signed char lbl_806EF9C7;    // the hips node
extern signed char lbl_806EF9CB;    // the right foot node

// The class hashes of two events an animation can hold.
enum {
    kCatchBallEvent = 0x971949A6,
    kTouchBaseEvent = 0x8BF0ACA6
};

#define CLAMP(value, low, high) ((value) > (high) ? (high) : (value) < (low) ? (low) : (value))

// Where one node is at a time in the animation.
static inline void GetNodePosition(cAnimation* animation, cChooseContext* context, int node,
                                   COORD3* position, float time) {
    animation->GetNodePositions(context, 1, &node, position, 0, 1, time);
}

static inline int GetSwing(cPlayer* batter, float* x, float* y) {
    *x = batter->mFloatB40;
    *y = batter->mFloatB44;
    return batter->mIntB48;
}

cMatrixChooser::cMatrixChooser() : cChooser(sName) {
    mState = 0;
    mType = kSwing;
    mRepositionCatchesX = false;
    mRepositionCatchesY = false;
    mCatchesRepositioned = 0;
}

void cMatrixChooser::Register() {
    AddEnum("type", &mType, "-,-,-,Swing,DirectionalCatch,Run,PopFlyCatch,Catch,BackCatch");
    AddParsable("matrix2d", "positions", &mList, 0);
    AddBool("RepositionCatches_X", &mRepositionCatchesX, "", "0");
    AddBool("RepositionCatches_Y", &mRepositionCatchesY, "", "0");
}

int cMatrixChooser::ChooserSlot13(cChoice* choice, cChooseContext* context) {
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

int cMatrixChooser::ChooserSlot14(cChoice* choice, cChooseContext* context) {
    if (mState == 2)
        return Choose(choice, context, 1, 0, 0, 0);
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

cTunables* cMatrixChooser::Create() {
    return new (gMainHeap) cMatrixChooser;
}

// Reads the pair of numbers the type names, mostly from the player's record, and lets the list
// blend. Both numbers go from 0 to 1; the first is mirrored for a player whose animations are. A
// catch is placed by where the ball will be, 120 inches being the full reach.
int cMatrixChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    mState = -1;
    float x = 0.0f;
    float y = 0.0f;
    int useParsedX = 0;
    int useParsedY = 0;
    int nearestOnly;
    cPlayer* player = context->GetPlayer();

    RepositionCatches(player);
    switch (mType) {
    case kSwing:
        if (player->mScene->mMode == 1) {
            cPlayer* batter = player->mScene->GetSinglePlayer();
            if (GetSwing(batter, &x, &y))
                mState = 0;
            else
                mState = 1;
        } else {
            cBatterAI* ai = player->mScene->mUnk700->mUnk3A4;
            mState = 0;
            ai->GetSwingChooserCoordinates(&x, &y);
        }
        nearestOnly = 0;
        x = (x - 0.5f) / player->mModelScaleFactor + 0.5f;
        break;
    case kRun: {
        float offset = player->BlendCounter8E0(player->mRecord734.Get(kValue00));
        x = offset + 0.5f;
        y = GetRunSpeedRatio(player);
        nearestOnly = 0;
        mState = 0;
        break;
    }
    case kCatch: {
        float fixedX = player->mRecord734.Get(kValue46);
        float fixedY = player->mRecord734.Get(kValue47);
        if (fixedX != -1000.0f) {
            x = fixedX;
            useParsedX = 1;
        } else {
            float side = player->mRecord734.Get(kValue07);
            x = side * 0.5f / (player->mModelScaleFactor * 120.0f) + 0.5f;
            x = CLAMP(x, 0.0f, 1.0f);
        }
        if (fixedY != -1000.0f) {
            y = fixedY;
            useParsedY = 1;
        } else {
            float height = player->mRecord734.Get(kValue06);
            y = height / (player->mModelScaleFactor * 120.0f);
            y = CLAMP(y, 0.0f, 1.0f);
        }
        mState = 2;
        nearestOnly = 1;
        break;
    }
    case kDirectionalCatch: {
        float fixedX = player->mRecord734.Get(kValue46);
        float fixedY = player->mRecord734.Get(kValue47);
        if (fixedX >= 0.0f) {
            x = fixedX;
            useParsedX = 1;
        } else {
            float direction = player->mRecord734.Get(kValueCatchDirection);
            direction = CLAMP(direction, -3.1415927f, 3.1415927f);
            x = direction * 0.15915494f + 0.5f;
            x = CLAMP(x, 0.0f, 1.0f);
        }
        if (fixedY >= 0.0f) {
            y = fixedY;
            useParsedY = 1;
        } else {
            float height = player->mRecord734.Get(kValue06);
            y = height / (player->mModelScaleFactor * 120.0f);
            y = CLAMP(y, 0.0f, 1.0f);
        }
        mState = 1;
        nearestOnly = 1;
        break;
    }
    case kBackCatch: {
        float height = player->mRecord734.Get(kValue06);
        float side = player->mRecord734.Get(kValue07);
        x = side * 0.5f / (player->mModelScaleFactor * 120.0f) + 0.5f;
        x = CLAMP(x, 0.0f, 1.0f);
        y = height / (player->mModelScaleFactor * 120.0f);
        y = CLAMP(y, 0.0f, 1.0f);
        mState = 1;
        nearestOnly = 0;
        break;
    }
    case kPopFlyCatch: {
        float forward = player->mRecord734.Get(kValue38);
        float side = player->mRecord734.Get(kValue07);
        x = side * 0.5f / (player->mModelScaleFactor * 120.0f) + 0.5f;
        x = CLAMP(x, 0.0f, 1.0f);
        y = forward * 0.5f / (player->mModelScaleFactor * 120.0f) + 0.5f;
        y = CLAMP(y, 0.0f, 1.0f);
        mState = 1;
        nearestOnly = 1;
        break;
    }
    case kUnused0:
    case kUnused1:
    case kUnused2:
    default:
        y = x = 0.5f;
        mState = 1;
        nearestOnly = 1;
        break;
    }
    if (player->SceneSlot4())
        x = 1.0f - x;
    cChoiceValueList* list = &mList;
    list->mNearestOnly = nearestOnly;
    list->Choose(player, x, y, choice, useParsedX, useParsedY);
    return Finish(choice, player, a, b, c, d);
}

// Works the catch positions out from the animations once, when the record asks for it.
void cMatrixChooser::RepositionCatches(cChooseContext* context) {
    if (!mCatchesRepositioned) {
        if (mRepositionCatchesX || mRepositionCatchesY)
            FindCatchPoints(context, 0);
        mCatchesRepositioned = 1;
    }
}

// Goes through the list's animations for the ones that catch a ball, and finds where the glove is
// at the catch: from the player, or from the foot on the base when the animation also touches one.
// That moves the entry when the record repositions catches, and is written to points when it is not
// 0. Returns the number of points written.
int cMatrixChooser::FindCatchPoints(cChooseContext* context, cCatchPoint* points) {
    int count = 0;
    for (int i = 0; i < mList.GetCount(); i++) {
        COORD3 position;
        COORD3 foot;
        COORD3 scaled;
        float x;
        float y;
        float frames;
        float seconds;
        float frame;
        float touchFrame;
        cAnimAsset* asset;

        mList.GetEntry(i, &asset, &x, &y);
        cAnimation* animation = asset->GetAnimation();
        if (!animation) {
            cSubContainer* container = asset->GetSubContainer();
            if (container) {
                cChooser* chooser =
                    (cChooser*)cTunablesList::Get()->FindValue(container->GetChooserListName());
                cChoice choice;
                chooser->Choose(&choice, context, 1, 0);
                if (choice.mAssetCount > 0) {
                    asset = choice.mAssets[0]->GetAsset();
                    animation = asset->GetAnimation();
                }
            }
        }
        if (animation) {
            cAnimInfo* info = animation->GetAnimInfo();
            cAnimationEventList* events = &info->GetEvents();
            int event = events->FindEventType(kCatchBallEvent);
            if (event >= 0) {
                frame = events->GetEventTime(event);
                GetNodePosition(animation, context, context->GetLeftConstraintNodeIndex(), &position,
                                frame);
                frames = animation->GetFrameCount();
                seconds = frame / info->GetDataRate();
                event = events->FindEventType(kTouchBaseEvent);
                if (event >= 0) {
                    touchFrame = events->GetEventTime(event);
                    GetNodePosition(animation, context, lbl_806EF9CB, &foot, touchFrame);
                    position.x -= foot.x;
                    position.z -= foot.z;
                }
                if (points) {
                    scaled = Scale(position, 0.5f);
                    points[count].mX = (signed char)CLAMP(scaled.x, -127.0f, 127.0f);
                    points[count].mY = (signed char)CLAMP(scaled.y, -127.0f, 127.0f);
                    points[count].mZ = (signed char)CLAMP(scaled.z, -127.0f, 127.0f);
                    points[count].mTime = (unsigned char)CLAMP(seconds * 60.0f, 0.0f, 255.0f);
                    float listX = mList.GetX(i) * 255.0f;
                    float listY = mList.GetY(i) * 255.0f;
                    points[count].mListX = (unsigned char)CLAMP(listX, 0.0f, 255.0f);
                    points[count].mListY = (unsigned char)CLAMP(listY, 0.0f, 255.0f);
                    count++;
                }
                if (mRepositionCatchesX) {
                    x = (120.0f - position.x) * (1.0f / 240.0f);
                    mList.SetX(i, x);
                    mCatchesRepositioned = 1;
                }
                if (mRepositionCatchesY) {
                    y = position.y * (1.0f / 120.0f);
                    mList.SetY(i, y);
                    mCatchesRepositioned = 1;
                }
            }
        }
    }
    return count;
}

// The speed a kRun list's second number of 1 stands for: 10 metres per second, in inches.
static const float kFullRunSpeed = 393.70081f;

// Compares two floats for qsort, the smaller first.
static int CompareFloats(const void* a, const void* b) {
    if (*(const float*)a < *(const float*)b)
        return -1;
    return *(const float*)a > *(const float*)b;
}

// Sets each entry's second number to the speed its animation runs at, then writes the speeds of the
// ones whose first number is in the middle (close to 0.5) to speeds, slowest first. Returns how many
// that is.
int cMatrixChooser::FindRunSpeeds(cChooseContext* context, float* speeds) {
    struct cRun {
        float mSpeed;
        cAnimation* mAnimation;
        int mEntry;
    };
    COORD3 hips;
    float distance;
    float speed;
    float x;
    float y;
    float frames;
    float seconds;
    cRun runs[6];
    int count = 0;
    int i;

    for (i = 0; i < mList.GetCount(); i++) {
        cAnimAsset* asset;
        mList.GetEntry(i, &asset, &x, &y);
        cAnimation* animation = asset->GetAnimation();
        GetNodePosition(animation, context, lbl_806EF9C7, &hips, 9999.0f);
        distance = FlatLength(hips);
        frames = animation->GetFrameCount();
        seconds = (frames - 1.0f) / animation->GetAnimInfo()->GetDataRate();
        speed = distance / seconds;
        y = speed * (1.0f / kFullRunSpeed);
        mList.SetY(i, y);
        if (x > 0.48 && x < 0.52) {
            runs[count].mAnimation = animation;
            runs[count].mSpeed = speed;
            runs[count].mEntry = i;
            count++;
        }
    }
    qsort(runs, count, sizeof(cRun), CompareFloats);
    for (i = 0; i < count; i++)
        speeds[i] = runs[i].mSpeed;
    return count;
}

extern "C" float fn_8028F220(cPlayer* player, int index, int);

float GetRunSpeedRatio(cChooseContext* context) {
    cPlayer* player = context->GetPlayer();
    float full = fn_8028F220(player, 4, 0);
    float top = player->Unk80249070();
    if (top < 39.370083f)
        top = kFullRunSpeed;
    float speed = player->BlendCounter8D4(player->mRecord734.Get(kValue01));
    float ratio = speed / top;
    ratio = CLAMP(ratio, 0.0f, 1.0f);
    ratio *= (1.0f / kFullRunSpeed) * full;
    return ratio;
}
