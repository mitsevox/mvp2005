// The stadium actor. Its class name comes from EA's stadium.cpp path and the actor's callers.
#ifndef STADIUM_H
#define STADIUM_H

#include "common/animation/animactor.h"
#include "eagl/base.h"
#include "eagl/transform.h"

class cTPScene;
class cStadiumComponentFlags;
class cStadiumComponentSource;

// The file name of each ballpark, by day and by night.
enum { NUM_STADIUM_ASSETS = 87 };
extern const char* gStadiumAssetNames[NUM_STADIUM_ASSETS];

// Some of the stadiums, by their places and names in the list of stadium files. A place that has a
// day and a night version is two stadiums.
enum eStadium {
    STADIUM_CROSDAY = 6,
    STADIUM_FORBDAY = 10,
    STADIUM_GRIFDAY = 12,
    STADIUM_SBCPDAY = 19,
    STADIUM_POLODAY = 23,
    STADIUM_SHIBDAY = 27,
    STADIUM_SPOTDAY = 29,
    STADIUM_VENUDAY = 34, // Owner mode's ballpark, by day and by night.
    STADIUM_A002DAY = 35,
    STADIUM_MIN1DAY = 37, // The batting minigame's.
    STADIUM_MIN2DAY = 38, // A minigame's too, by its name.
    STADIUM_FENCDAY = 39,
    STADIUM_SBCPNITE = 57,
    STADIUM_SAFENITE = 62,
    STADIUM_TIGRNITE = 65,
    STADIUM_ASTRDOME = 69,
    STADIUM_OLYMDOME = 71,
    STADIUM_TROPDOME = 72,
    STADIUM_VETEDAY = 73,
    STADIUM_QUALNITE = 74,
    STADIUM_CLEVDAY = 75,
    STADIUM_METPNITE = 76,
    STADIUM_HIRANITE = 77,
    STADIUM_AAA1NITE = 78,
    STADIUM_AAA2NITE = 79,
    STADIUM_AAA3NITE = 80,
    STADIUM_AA01NITE = 81,
    STADIUM_AA03NITE = 83,
    STADIUM_VENUNITE = 85,
    STADIUM_CINEDAY = 86
};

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
    cStadiumTransformMarker()
    {
        mTransform.m = kIdentityMatrix;
        mAngles.x = 0.0f;
        mAngles.y = 0.0f;
        mAngles.z = 0.0f;
    }

    COORD3 mPosition;
    char mPadC[0x14];           // 0x0C not read
    EAGL::Transform mTransform; // 0x20 the element's own turn and place
    COORD3 mAngles;             // 0x60 what it was made from, in degrees
    void* mResource;            // 0x6C
    char mName[32];   // 0x70
    char mPad90[0x10]; // 0x90 other element state
};

// The stadium's named position and rotation, with the rotation in degrees.
struct cStadiumLocation {
    COORD3 mPosition;
    float mRotation;
};

// The corners of a dugout. The back is the side away from the field. The names are EA's.
enum eDugoutCorner {
    DUGOUT_CORNER_BACK_LEFT,
    DUGOUT_CORNER_BACK_RIGHT,
    DUGOUT_CORNER_FRONT_LEFT,
    DUGOUT_CORNER_FRONT_RIGHT,
    NUM_DUGOUT_CORNERS
};

// The two mounds of a bullpen and the plates they throw to. The names are EA's.
enum eBullpenSpot {
    BULLPEN_MOUND_LEFT,
    BULLPEN_MOUND_RIGHT,
    BULLPEN_PLATE_LEFT,
    BULLPEN_PLATE_RIGHT,
    NUM_BULLPEN_SPOTS
};

class cStadium;
// The height of the ground or the object under a point, and which way its surface faces.
extern "C" float fn_8018514C(cStadium* stadium, COORD3 point, COORD3* normal);
// Draw the parts of the ballpark that one can see through, after everything else: the flat pictures
// that always face the camera, the parts that are placed at the bases, and the net.
extern "C" void fn_80182BE0(cStadium* stadium, const EAGL::Transform* facing);
extern "C" void fn_80186FD4(cStadium* stadium, const EAGL::Transform* facing);
extern "C" void fn_80182E54(cStadium* stadium);
// Sets the colour behind the scene.
extern "C" void fn_8018542C(cStadium* stadium, int);

// An animated ballpark. In progress: resource registrations and lighting state.
class cStadium : public cAnimActor {
public:
    float GetHeight(COORD3 point) {
        COORD3 normal;
        return fn_8018514C(this, point, &normal);
    }

    cStadium(cTPScene* scene);
    virtual ~cStadium() {}
    void ResetStadium();
    // Whether a side's dugout is the one on the third base side.
    bool IsDugoutAtThirdBase(int side);
    // The way into a side's dugout, and its corners.
    COORD3 GetDugoutEntrance(int side);
    COORD3 GetDugoutCorner(int side, int corner);
    // Where the players of a side's bullpen stand, an eBullpenSpot.
    COORD3 GetBullpenSpot(int side, int spot);
    // The places on a side's bench, and the way that the players there face.
    COORD3 GetBenchSpot(int side, int place);
    float GetBenchHeading(int side, int place);
    // Where a side's next batter waits, and the way they face.
    COORD3 GetOnDeckSpot(int side);
    float GetOnDeckHeading(int side);

    // A ballpark is animated, but the replays do not record it: it has no pose and no tracks.
    virtual void ClientSlot5();
    virtual int SavePose(unsigned int** stream) { return 0; }
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to,
                          float weight) {}
    virtual void ApplyTrack(int track) {}
    virtual void ClearTrack(int track) {}
    virtual void Update();
    // Its pose is its own placement.
    virtual cSceneObject* GetPose();
    virtual const cSceneObject* GetPose() const;

    EAGL::Colour GetIrradianceColour();
    void SetDefaultIrradianceColour(int stadium);
    void SetIrradianceColour(EAGL::Colour colour);
    void AddNamedResource(void* resource, const char* name);
    void AddModelMarker(void* resource, const COORD3& position, const char* name);
    void AddTransformMarker(void* resource, const COORD3& position, const char* name);
    void SetResourcePosition(const char* name, const COORD3& position);
    void InitWind();
    // Whether the ballpark's file says where the light that casts the shadows is, and where it is.
    int HasLight() const { return mHasLight; }
    const COORD3& GetLightPosition() const { return mLightPosition; }
    void SetLightPosition(const COORD3& position) { mLightPosition = position; }
    void SetNetGroup(void* group) { mNetGroup = group; }
    // Works out how far the wind carries a ball from its speed and direction.
    void UpdateWindVector();
    // How the wind blows along the field.
    COORD3 GetWind() const { return mWind; }

    // The wind at the moment, and the wind it varies about.
    void GetWind(float& speed, float& direction) const
    {
        speed = mWindSpeed;
        direction = mWindDirection;
    }
    void GetBaseWind(float& speed, float& direction) const
    {
        speed = mBaseWindSpeed;
        direction = mBaseWindDirection;
    }
    void SetWind(float speed, float direction, float baseSpeed, float baseDirection)
    {
        mWindSpeed = speed;
        mWindDirection = direction;
        mBaseWindSpeed = baseSpeed;
        mBaseWindDirection = baseDirection;
        UpdateWindVector();
    }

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

    int mHasLight;                                 // 0x360 the park's file says where the light is
    COORD3 mLightPosition;                         // 0x364 of the light that throws the shadows
    EAGL::Colour mIrradianceColour;                 // 0x370 stadium's lighting contribution
    void* mNetGroup;                               // 0x374 the group of the net's model that moves
    float mNetScale;                               // 0x378 scale from the stadium net model
    cStadiumResource mNamedResources[8];           // 0x37C
    int mModelMarkerCount;                         // 0x53C
    int mNamedResourceCount;                       // 0x540
    cStadiumModelMarker mModelMarkers[64];         // 0x544
    int mTransformMarkerCount;                    // 0x1144
    char mPad1148[0x18];                           // 0x1148 other registration state
    cStadiumTransformMarker mTransformMarkers[16]; // 0x1160
    cStadiumLocation mBenchPlaces[2][8];           // 0x1B60 each side's manager, then its players
    COORD3 mDugoutCorners[2][NUM_DUGOUT_CORNERS];  // 0x1C60
    COORD3 mBullpenSpots[2][NUM_BULLPEN_SPOTS];    // 0x1CC0
    cStadiumLocation mOnDeckCircles[2];            // 0x1D20
    cTPScene* mScene;                              // 0x1D40
    COORD3 mWind;                                  // 0x1D44
    int mWindTimer;                                // 0x1D50 frames until the wind is drawn again
    float mWindSpeed;                              // 0x1D54
    float mWindDirection;                          // 0x1D58
    float mBaseWindSpeed;                          // 0x1D5C the wind that it varies about
    float mBaseWindDirection;                      // 0x1D60
    float mNextWindSpeed;                          // 0x1D64 the wind it is changing to
    float mNextWindDirection;                      // 0x1D68
    bool mHomeAtThirdBase;                         // 0x1D6C the home side has the dugout there
    char mPad1D70[0x10];                           // 0x1D70 remaining stadium allocation
};

// In progress: the animation client driving the stadium's scoreboard.
class cStadiumScoreboard : public cAnimClient {
public:
    cStadiumScoreboard(cTPScene* scene);
    virtual ~cStadiumScoreboard();
    virtual void ClientSlot5();
    virtual void Update() {}
    void Reset();
    // Shows the home run celebration, and stops showing it.
    void StartCelebration();
    void StopCelebration();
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
