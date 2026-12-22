// The stadium actor. Its class name comes from EA's stadium.cpp path and the actor's callers.
#ifndef STADIUM_H
#define STADIUM_H

#include "common/animation/animactor.h"
#include "eagl/base.h"

class cTPScene;
class cStadiumComponentFlags;
class cStadiumComponentSource;

// The file name of each ballpark, by day and by night.
enum { NUM_STADIUM_ASSETS = 87 };
extern const char* gStadiumAssetNames[NUM_STADIUM_ASSETS];
void CopyStadiumAssetName(char* output, int stadium);

// In progress: a named ballpark resource used to attach a scene position.
struct cStadiumResource {
    void* mResource;
    COORD3 mPosition;
    char mName[32];
    int mIndex;
    int mSlot;
};

// In progress: a named ballpark model element and its asset position.
struct cStadiumModelMarker {
    void* mResource;
    COORD3 mPosition;
    char mName[32];
};

// In progress: a named model element with space for its runtime transform.
struct cStadiumTransformMarker {
    COORD3 mPosition;
    char mPadC[0x60]; // 0x0C other placement and transformation data
    void* mResource;  // 0x6C
    char mName[32];   // 0x70
    char mPad90[0x10]; // 0x90 other element state
};

// The stadium's named position and rotation, with the rotation in degrees.
struct cStadiumLocation {
    COORD3 mPosition;
    float mRotation;
};

class cStadium;
// The height of the ground or the object under a point, and which way its surface faces.
extern "C" float fn_8018514C(cStadium* stadium, COORD3 point, COORD3* normal);
// The way into a side's dugout.
extern "C" COORD3 fn_801837F4(cStadium* stadium, int side);

// An animated ballpark. In progress: resource registrations and lighting state.
class cStadium : public cAnimActor {
public:
    float GetHeight(COORD3 point) {
        COORD3 normal;
        return fn_8018514C(this, point, &normal);
    }

    cStadium(cTPScene* scene);
    void ResetStadium();
    virtual void ClientSlot5();

    EAGL::Colour GetIrradianceColour();
    void SetDefaultIrradianceColour(int stadium);
    void SetIrradianceColour(EAGL::Colour colour);
    void AddNamedResource(void* resource, const char* name);
    void AddModelMarker(void* resource, const COORD3& position, const char* name);
    void AddTransformMarker(void* resource, const COORD3& position, const char* name);
    void SetResourcePosition(const char* name, const COORD3& position);
    void InitWind();
    COORD3 GetWind() const { return mWind; }

private:
    void InitStadium();
    void LoadDugoutActors();
    void LoadDugoutActors(int side);
    void LoadPositionMarkers();
    void LoadAdditionalMarkers();
    bool ReadMarkerPosition(unsigned int nameHash, COORD3& position);
    bool ReadMarkerLocation(unsigned int nameHash, cStadiumLocation& location);
    void UpdateWind();
    void SetNetScale(float scale);
    bool IsPositiveXZTriangle(const COORD3& a, const COORD3& b, const COORD3& c);
    void UpdateComponentFlag(int component, cStadiumComponentFlags* destination,
                             cStadiumComponentSource* source, bool publish);

public:
    int mStrongShadows;                             // 0x360 the light casts the shadows of a clear day
    COORD3 mShadowLight;                            // 0x364 where the light that casts them is

private:
    EAGL::Colour mIrradianceColour;                 // 0x370 stadium's lighting contribution
    char mPad374[0x4];                             // 0x374 other in-game stadium state
    float mNetScale;                               // 0x378 scale from the stadium net model
    cStadiumResource mNamedResources[8];           // 0x37C
    int mModelMarkerCount;                         // 0x53C
    int mNamedResourceCount;                       // 0x540
    cStadiumModelMarker mModelMarkers[64];         // 0x544
    int mTransformMarkerCount;                    // 0x1144
    char mPad1148[0x18];                           // 0x1148 other registration state
    cStadiumTransformMarker mTransformMarkers[16]; // 0x1160
    char mPad1B60[0x1E4];                          // 0x1B60 other placement and configuration
    COORD3 mWind;                                  // 0x1D44 the way it blows, as long as its speed
    char mPad1D50[0x1C];                           // 0x1D50 other configuration
    int mDugoutSideOrder;                          // 0x1D6C selects the first side-relative position
    char mPad1D70[0x10];                           // 0x1D70 remaining stadium allocation
};

// In progress: the animation client driving the stadium's scoreboard.
class cStadiumScoreboard : public cAnimClient {
public:
    cStadiumScoreboard(cTPScene* scene);
    virtual ~cStadiumScoreboard();
    virtual void ClientSlot5();
    virtual void Update();
    void Reset();
    void SelectGameVariant(int setting);
    void RefreshInningDisplay();

private:
    void ResetDisplay();
    void SetGameVariant(int variant);

    int mDisplayState;          // 0x24, 2 at reset
    float mDisplayTime;         // 0x28, seconds
};

void CopyStadiumAssetName(char* output, int stadium);

#endif
