// The stadium actor. Its class name comes from EA's stadium.cpp path and the actor's callers.
#ifndef STADIUM_H
#define STADIUM_H

#include "common/animation/animactor.h"
#include "eagl/base.h"
#include "eagl/model.h"
#include "eagl/transform.h"

class cTPScene;
class cActorRenderClient;
class cCrowdRender;
struct RenderModelGroupSlots;

// The file name of each ballpark, by day and by night.
enum { NUM_STADIUM_ASSETS = 87 };
extern const char* gStadiumAssetNames[NUM_STADIUM_ASSETS];

// Some of the stadiums, by their places and names in the list of stadium files. A place that has a
// day and a night version is two stadiums.
enum eStadium {
    STADIUM_ARLIDAY = 0,
    STADIUM_BANKDAY = 1,
    STADIUM_BUSHDAY = 2,
    STADIUM_COMEDAY = 3,
    STADIUM_USCEDAY = 4,
    STADIUM_COORDAY = 5,
    STADIUM_CROSDAY = 6,
    STADIUM_DODGDAY = 7,
    STADIUM_ANAHDAY = 8,
    STADIUM_FENWDAY = 9,
    STADIUM_FORBDAY = 10,
    STADIUM_GABADAY = 11,
    STADIUM_GRIFDAY = 12,
    STADIUM_JACODAY = 13,
    STADIUM_KAUFDAY = 14,
    STADIUM_MILLDAY = 15,
    STADIUM_MINUDAY = 16, // There is a hill in centre field.
    STADIUM_NETWDAY = 17,
    STADIUM_ORIODAY = 18,
    STADIUM_SBCPDAY = 19,
    STADIUM_PETODAY = 20,
    STADIUM_CITIDAY = 21,
    STADIUM_PNCPDAY = 22,
    STADIUM_POLODAY = 23,
    STADIUM_PROPDAY = 24,
    STADIUM_SAFEDAY = 25,
    STADIUM_SHEADAY = 26,
    STADIUM_SHIBDAY = 27,
    STADIUM_SKYDDAY = 28,
    STADIUM_SPOTDAY = 29,
    STADIUM_TURNDAY = 30,
    STADIUM_WRIGDAY = 31,
    STADIUM_YANKDAY = 32,
    STADIUM_A001DAY = 33,
    STADIUM_VENUDAY = 34, // Owner mode's ballpark, by day and by night.
    STADIUM_A002DAY = 35,
    STADIUM_A003DAY = 36,
    STADIUM_MIN1DAY = 37, // The batting minigame's.
    STADIUM_MIN2DAY = 38, // A minigame's too, by its name.
    STADIUM_FENCDAY = 39,
    STADIUM_RFKSDAY = 40,
    STADIUM_ARLINITE = 41,
    STADIUM_BANKNITE = 42,
    STADIUM_BUSHNITE = 43,
    STADIUM_COMENITE = 44,
    STADIUM_USCENITE = 45,
    STADIUM_COORNITE = 46,
    STADIUM_DODGNITE = 47,
    STADIUM_ANAHNITE = 48,
    STADIUM_FENWNITE = 49,
    STADIUM_GABANITE = 50,
    STADIUM_JACONITE = 51,
    STADIUM_KAUFNITE = 52,
    STADIUM_MILLNITE = 53,
    STADIUM_MINUNITE = 54,
    STADIUM_NETWNITE = 55,
    STADIUM_ORIONITE = 56,
    STADIUM_SBCPNITE = 57,
    STADIUM_PETONITE = 58,
    STADIUM_CITINITE = 59,
    STADIUM_PNCPNITE = 60,
    STADIUM_PROPNITE = 61,
    STADIUM_SAFENITE = 62,
    STADIUM_SHEANITE = 63,
    STADIUM_SKYDNITE = 64,
    STADIUM_TIGRNITE = 65,
    STADIUM_TURNNITE = 66,
    STADIUM_WRIGNITE = 67,
    STADIUM_YANKNITE = 68,
    STADIUM_ASTRDOME = 69,
    STADIUM_METRDOME = 70,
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
    STADIUM_AA02NITE = 82,
    STADIUM_AA03NITE = 83,
    STADIUM_RFKSNITE = 84,
    STADIUM_VENUNITE = 85,
    STADIUM_CINEDAY = 86
};

void CopyStadiumAssetName(char* output, int stadium);

// The parts of the ballpark's model, each with its own client that draws it.
enum eStadiumPart {
    STADIUM_PART_SKY,
    STADIUM_PART_JUMBOTRON,
    STADIUM_PART_FIELD,
    STADIUM_PART_MOUND,          // what the players' shadows on the mound are drawn on
    STADIUM_PART_STADIUM,
    STADIUM_PART_CROWD,
    STADIUM_PART_CROWD_SECTION0, // The other seats of owner mode's ballpark.
    STADIUM_PART_CROWD_SECTION1,
    STADIUM_PART_CROWD_SECTION2,
    STADIUM_PART_CROWD_SECTION3,
    STADIUM_PART_CROWD_SECTION4,
    STADIUM_PART_CROWD_SECTION5,
    STADIUM_PART_NET,
    STADIUM_PART_CAMERAMEN,
    STADIUM_PART_CAM_ALIGNED,
    STADIUM_PART_REMOVABLE,
    STADIUM_PART_TRACK,
    STADIUM_PART_ALPHA_BLEND,
    STADIUM_PART_COLOUR_ADD,
    STADIUM_PART_BACKGROUND0,    // What lies behind owner mode's ballpark.
    STADIUM_PART_BACKGROUND1,
    STADIUM_PART_BACKGROUND2,
    STADIUM_PART_USER_ALIGNED
};

// How many of each the ballpark has room for, and the length of their names.
enum {
    MAX_CAMERA_MEN = 8,
    MAX_CAM_ALIGNED = 64,
    MAX_USER_ALIGNED = 16,
    STADIUM_NAME_LENGTH = 32
};

// The manager and seven players sit on a bench.
enum { NUM_BENCH_PLACES = 8 };

// The stands and their crowd are cut into 16 squares, four by four, which are drawn only when the
// camera can see them. The names are those of the model's groups.
enum { NUM_STADIUM_SECTIONS = 16 };
extern const char* gStadiumSectionNames[NUM_STADIUM_SECTIONS];

// The groups of the field's model.
enum eFieldGroup {
    FIELD_GROUP_LOD, // the whole field with little detail
    FIELD_GROUP_LINE_CURVE,
    FIELD_GROUP_NOISE,
    FIELD_GROUP_GLOW,
    FIELD_GROUP_SMUDGE,
    FIELD_GROUP_GRASS_LINE,
    FIELD_GROUP_TRACK,
    FIELD_GROUP_WARNING_TRACK,
    FIELD_GROUP_LOD1,
    NUM_FIELD_GROUPS
};
extern const char* gFieldGroupNames[NUM_FIELD_GROUPS];

// Who a camera man of the ballpark films.
enum eCameraManTarget {
    CAMERA_MAN_BATTER,
    CAMERA_MAN_BALL,
    CAMERA_MAN_PITCHER
};

// A camera man beside the field, a group of the model of them.
struct cStadiumCameraMan {
    EAGL::Model::Group* mGroup;
    COORD3 mPosition;
    char mName[STADIUM_NAME_LENGTH];
    int mIndex;
    int mTarget; // 0x34 an eCameraManTarget
};

// A flat picture that always faces the camera, such as a tree.
struct cStadiumCamAligned {
    EAGL::Model::Group* mGroup;
    COORD3 mPosition;
    char mName[STADIUM_NAME_LENGTH];
};

// A part of the ballpark that the game turns by itself, such as the marks over the bases.
struct cStadiumUserAligned {
    cStadiumUserAligned()
    {
        mTransform.m = kIdentityMatrix;
        mAngles.x = 0.0f;
        mAngles.y = 0.0f;
        mAngles.z = 0.0f;
    }

    void SetVisible(int isVisible) { mGroup->mIsVisible = isVisible; }

    COORD3 mPosition;
    EAGL::Transform mTransform __attribute__((aligned(32))); // 0x20 the element's turn and place
    COORD3 mAngles;             // 0x60 what it was made from, in degrees
    EAGL::Model::Group* mGroup; // 0x6C
    char mName[STADIUM_NAME_LENGTH]; // 0x70
};

// A place in the ballpark and the way to face there: in radians on the bench, and in degrees as the
// ballpark's file has it on deck.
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

// An animated ballpark. In progress: resource registrations and lighting state.
class cStadium : public cAnimActor {
public:
    cStadium(cTPScene* scene);
    virtual ~cStadium() {}
    void ResetStadium();

    // Draw the parts that one can see through, after everything else: the flat pictures that face
    // the camera, the parts that the game turns by itself, and the net.
    void DrawCamAligned(const EAGL::Transform& facing);
    void DrawUserAligned(const EAGL::Transform& facing);
    void DrawNet();

    // The height of the ground or the object under a point, and which way its surface faces.
    float GetHeight(COORD3 point, COORD3* normal);
    float GetHeight(COORD3 point) {
        COORD3 normal;
        return GetHeight(point, &normal);
    }
    // Whether a line from one point to another goes through the ground: where, which way the ground
    // faces there, and how much of the line is above it.
    bool FindGround(COORD3 from, COORD3 to, COORD3* point, COORD3* normal, float* share);
    // Whether a point near the ground is in a side's dugout, and the height of the floor there.
    bool GetDugoutHeight(COORD3 point, int side, float* height);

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
    virtual void UpdateFrame();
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
    // Take over what the loader found: the groups of three of the models, and where they are.
    void AddCameraMan(EAGL::Model::Group* group, const char* name);
    void SetCameraManPosition(const char* name, const COORD3& position);
    void AddCamAligned(EAGL::Model::Group* group, const COORD3& position, const char* name);
    void AddUserAligned(EAGL::Model::Group* group, const COORD3& position, const char* name);
    void InitWind();
    // Whether the ballpark's file says where the light that casts the shadows is, and where it is.
    int HasLight() const { return mHasLight; }
    void SetHasLight(int hasLight);
    const COORD3& GetLightPosition() const { return mLightPosition; }
    void SetLightPosition(const COORD3& position) { mLightPosition = position; }
    void SetNetGroup(EAGL::Model::Group* group) { mNetGroup = group; }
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
    void SelectFieldGroups(bool lowDetail);
    bool CullSection(RenderModelGroupSlots* groups, int section);
    void CullSection(int section, cCrowdRender* crowd, RenderModelGroupSlots* groups,
                     bool cullCrowd);
    void CullSections(cCrowdRender* crowd, RenderModelGroupSlots* groups, bool cullCrowd);
    void CullSeats(cActorRenderClient* seats, cCrowdRender* crowd);
    void CullSections();
    void DrawMemoryQuota();
    bool IsInDugout(const COORD3& point, int side);
    void DrawCameraMen(const COORD3& ball, const COORD3& batter, const COORD3& pitcher);
    void SetUserAlignedAngles(const char* name, const COORD3& angles);

    int mHasLight;                                 // 0x360 the park's file says where the light is
    COORD3 mLightPosition;                         // 0x364 of the light that throws the shadows
    EAGL::Colour mIrradianceColour;                 // 0x370 stadium's lighting contribution
    EAGL::Model::Group* mNetGroup;                 // 0x374 the net itself, which can be hidden
    float mNetScale;                               // 0x378 scale from the stadium net model
    cStadiumCameraMan mCameraMen[MAX_CAMERA_MEN];  // 0x37C
    int mCamAlignedCount;                          // 0x53C
    int mCameraManCount;                           // 0x540
    cStadiumCamAligned mCamAligned[MAX_CAM_ALIGNED]; // 0x544
    int mUserAlignedCount;                         // 0x1144
    cStadiumUserAligned mUserAligned[MAX_USER_ALIGNED]; // 0x1160
    cStadiumLocation mBenchPlaces[2][NUM_BENCH_PLACES]; // 0x1B60 the manager's first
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
};

// In progress: the animation client driving the stadium's scoreboard.
class cStadiumScoreboard : public cAnimClient {
public:
    // What the lights that celebrate a home run do.
    enum eDisplayState {
        DISPLAY_CELEBRATE,
        DISPLAY_STOP, // for one frame, which puts the lights out
        DISPLAY_IDLE
    };

    cStadiumScoreboard(cTPScene* scene);
    virtual ~cStadiumScoreboard();
    virtual void UpdateFrame();
    virtual void Update() {}
    void Reset();
    // Shows the home run celebration, and stops showing it.
    void StartCelebration();
    void StopCelebration();
    void WearDirt(int inning);
    void RefreshInningDisplay();

private:
    void ResetDisplay();
    void UpdateDigits();
    void ShowOwnerChoices();
    void SetDirtWear(int wear);

    int mDisplayState;          // 0x24 an eDisplayState
    float mDisplayTime;         // 0x28 when the celebration began, in seconds
};

#endif
