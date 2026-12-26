// beastlight.h: the light in a ballpark. A tuning record says what colour the light of the sky, the
// stadium and the ground has, which lamps there are and where they stand. From those the game works out
// one light for each of four places, and gives it to what stands there. The file name is ours.
#ifndef BEASTLIGHT_H
#define BEASTLIGHT_H

#include "common/parsable.h"
#include "eagl/irradiance.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"

class cActorRenderClient;
class cPresentationView;

// The places in a ballpark that have a light of their own.
enum eLightArea {
    LIGHT_AREA_FIELD,
    LIGHT_AREA_BULLPEN,
    LIGHT_AREA_LEFT_DUGOUT,
    LIGHT_AREA_RIGHT_DUGOUT,
    NUM_LIGHT_AREAS
};

enum { NUM_FLAG_LIGHTS = 3 };

// The lights on the flags, for their shader.
struct cFlagLightBlock {
    // Leaves out the alpha of the colours.
    cFlagLightBlock()
    {
        int i;
        for (i = 0; i < NUM_FLAG_LIGHTS; ++i) {
            mDirections[i].x = mDirections[i].y = mDirections[i].z = mDirections[i].w = 0.0f;
            mColours[i].x = mColours[i].y = mColours[i].z = 0.0f;
        }
        mColours[i].x = mColours[i].y = mColours[i].z = 0.0f;
    }
    void SetLight(int light, const COORD4& direction, const COORD4& colour)
    {
        mDirections[light] = direction;
        mColours[light] = colour;
    }
    void SetLight(int light, const COORD4& direction, const EAGL::FloatColour& colour)
    {
        mDirections[light] = direction;
        mColours[light].x = colour.r;
        mColours[light].y = colour.g;
        mColours[light].z = colour.b;
        mColours[light].w = colour.a;
    }
    void SetAmbient(const EAGL::FloatColour& colour)
    {
        mColours[NUM_FLAG_LIGHTS].x = colour.r;
        mColours[NUM_FLAG_LIGHTS].y = colour.g;
        mColours[NUM_FLAG_LIGHTS].z = colour.b;
        mColours[NUM_FLAG_LIGHTS].w = colour.a;
    }

    COORD4 mDirections[NUM_FLAG_LIGHTS];  // 0x00
    COORD4 mColours[NUM_FLAG_LIGHTS + 1]; // 0x30 the last is the light from everywhere
};
extern cFlagLightBlock FlagLightBlock;

// Where a light comes from, in degrees.
struct cLightAngles {
    float mPitch;
    float mHeading;
};

// The names of the two records' types.
extern const char* gBeastLightTypeName;
extern const char* gBeastIrradBlockTypeName;

// The tuning record. Its members' names follow EA's, from Register. Colours are three numbers from 0 to
// 255 in the text, and from 0 to 1 in the members that the light is worked out from.
class cBeastLight : public cTunables {
public:
    cBeastLight();
    virtual void Register();
    virtual const char* GetName() { return gBeastLightTypeName; }
    virtual unsigned int GetTypeId() { return 0xABA1DAEF; }
    virtual cTunables* Create();
    // Takes over the colours, and lights everything again.
    virtual void OnLoaded(unsigned int nameHash);

    // The ballpark's record.
    static cBeastLight* Get();

    // Works out the light of one place from how the light of the sky, the stadium and the ground is
    // spread. particle is not used.
    void UpdateLight(unsigned int area, float* sky, float* stadium, float* ground, float* particle);
    // Works out the light of the field as a view sees it.
    void UpdateFieldLight(int track, cPresentationView* view);
    // Lights a player's body and head for the area of the ballpark they stand in.
    void LightPlayer(cActorRenderClient* body, cActorRenderClient* head, int area, int isRight,
                     cPresentationView* view, int track, int isScaled, float amount);

private:
    enum {
        NUM_RIM_SIDES = 2,
        NUM_COEFFICIENTS = 10, // of an irradiance
        NUM_DIRECTIONAL_LIGHTS = 8
    };
    // The two lights that shine along the edge of what a view shows.
    enum {
        RIM_LEFT,
        RIM_RIGHT
    };
    struct cViewLight {
        EAGL::Irradiance mIrradiance;
    };

    EAGL::Irradiance& GetViewLight(int area, int side, cPresentationView* view, int track);
    EAGL::Irradiance& ChooseLight(int area, int side, int track, cPresentationView* view);

    cViewLight mFieldLight;       // 0x004 the field's, for the view being drawn
    EAGL::Irradiance mViewLight;  // 0x0A4 the last one worked out for a view
    char mPad144[0x60];           // 0x144 not read yet
    float mSkyWeight[NUM_LIGHT_AREAS];      // 0x1A4
    COORD3 mSkyColour[NUM_LIGHT_AREAS];     // 0x1B4
    float mStadiumWeight[NUM_LIGHT_AREAS];  // 0x1E4
    COORD3 mStadiumColour[NUM_LIGHT_AREAS]; // 0x1F4
    float mGroundWeight[NUM_LIGHT_AREAS];   // 0x224
    COORD3 mGroundColour[NUM_LIGHT_AREAS];  // 0x234
    char mUnk264[0x20];                     // 0x264 only cleared
    float mRimCoefficients[NUM_LIGHT_AREAS][NUM_RIM_SIDES][NUM_COEFFICIENTS]; // 0x284
    cLightAngles mRimAngles[NUM_LIGHT_AREAS][NUM_RIM_SIDES];                  // 0x3C4
    cLightAngles mLightAngles[NUM_LIGHT_AREAS][NUM_DIRECTIONAL_LIGHTS];       // 0x404
    COORD3 mLightColour[NUM_LIGHT_AREAS][NUM_DIRECTIONAL_LIGHTS];             // 0x504
    bool mUseDirectionalLight[NUM_LIGHT_AREAS][NUM_DIRECTIONAL_LIGHTS];       // 0x684
    EAGL::Irradiance mRim[NUM_LIGHT_AREAS][NUM_RIM_SIDES];                    // 0x704

public:
    EAGL::Irradiance mIrradiance[NUM_LIGHT_AREAS]; // 0xC04 the light of each place
    COORD4 mPlayerShadow;                          // 0xE84 its fourth number is how dark it is

private:
    int mSkyRGB[NUM_LIGHT_AREAS][3];                           // 0xE94
    int mStadiumRGB[NUM_LIGHT_AREAS][3];                       // 0xEC4
    int mGroundRGB[NUM_LIGHT_AREAS][3];                        // 0xEF4
    int mParticleRGB[NUM_LIGHT_AREAS][3];                      // 0xF24 not used
    int mLightRGB[NUM_LIGHT_AREAS][NUM_DIRECTIONAL_LIGHTS][3]; // 0xF54
    int mPlayerShadowRGB[3];                                   // 0x10D4
    bool mOverrideFlagLighting;                                // 0x10E0
    cLightAngles mFlagAngles[NUM_FLAG_LIGHTS];                 // 0x10E4
    COORD3 mFlagColour[NUM_FLAG_LIGHTS];                       // 0x10FC
    COORD3 mFlagAmbientColour;                                 // 0x1120
    int mFlagRGB[NUM_FLAG_LIGHTS][3];                          // 0x112C
    int mFlagAmbientRGB[3];                                    // 0x1150
};

// The light that reaches a surface from each direction, as the 30 coefficients that
// Irradiance::InitByHarmonics takes. There is a set for the sky, for the stadium, for the ground and,
// it seems, for particles. The text separates them with commas.
class cIrradCoefficients : public cParsable {
public:
    enum {
        SET_SKY,
        SET_STADIUM,
        SET_GROUND,
        SET_PARTICLE,
        NUM_SETS
    };
    enum { NUM_VALUES = 30 };

    cIrradCoefficients();
    virtual ~cIrradCoefficients();
    virtual void Parse(const char* text, int size);

    float mValues[NUM_SETS][NUM_VALUES];
};

// The tuning record that holds them.
class cBeastIrradBlock : public cTunables {
public:
    cBeastIrradBlock();
    virtual ~cBeastIrradBlock();
    virtual void Register();
    virtual const char* GetName() { return gBeastIrradBlockTypeName; }
    virtual unsigned int GetTypeId() { return 0xC22CAFD4; }
    virtual cTunables* Create();
    // Lights everything again.
    virtual void OnLoaded(unsigned int nameHash);

    cIrradCoefficients mIrradCoefficients; // 0x04
};

// Whether the ballpark's light that was found last is still the right one.
extern int gIsStadiumLightValid;
// Where the light stands that makes a player's shadow.
extern COORD3 gShadowLightPosition;

#endif
