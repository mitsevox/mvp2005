// beastlight.cpp: the light in a ballpark. See beastlight.h. Built inside render_all.cpp.
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scenebase.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/cameraview.h"
#include "eagl/model.h"
#include "gamelib/corelib/geometry.h"
#include "common/render/actorrenderclient.h"
#include "common/render/beastlight.h"
#include "common/render/native_render_api.h"

// The names of the two kinds of record.
const char* gBeastLightTypeName = "cBeastLight";
const char* gBeastIrradBlockTypeName = "cBeastIrradBlock";
// The hash of the name of the ballpark's light.
unsigned int gStadiumLightHash = 0;
// Whether gStadiumLight is still the right one.
int gIsStadiumLightValid = 0;
// The lights on the flags of a ballpark whose record has none of its own.
COORD3 gDefaultFlagLightColours[NUM_FLAG_LIGHTS] = {
    {0.22f, 0.22f, 0.22f}, {0.27f, 0.27f, 0.27f}, {0.25f, 0.25f, 0.25f}
};
COORD3 gDefaultFlagAmbient = {0.1f, 0.1f, 0.1f};
COORD4 gDefaultFlagLightDirections[NUM_FLAG_LIGHTS] = {
    {0.707f, 0.0f, -0.707f, 1.0f}, {0.707f, 0.0f, 0.707f, 1.0f}, {0.0f, 0.0f, -1.0f, 1.0f}
};
// The ballpark's light.
cBeastLight* gStadiumLight = 0;
// Where the light stands that makes a player's shadow. The ballpark's assets set it.
COORD3 gShadowLightPosition = gZeroCoord3;
// Straight ahead, for a light that is turned to where it comes from.
extern const COORD4 lbl_80605618;

// Everything is dark until a file is loaded.
cBeastLight::cBeastLight() : cTunables(0xABA1DAEF), mPlayerShadow(gZeroCoord4), mOverrideFlagLighting(false)
{
    if (gStadiumLightHash == 0)
        gStadiumLightHash = 0x18556765;
    MEM_clear(mSkyWeight, sizeof(mSkyWeight));
    MEM_clear(mStadiumWeight, sizeof(mStadiumWeight));
    MEM_clear(mGroundWeight, sizeof(mGroundWeight));
    MEM_clear(mSkyColour, sizeof(mSkyColour));
    MEM_clear(mStadiumColour, sizeof(mStadiumColour));
    MEM_clear(mGroundColour, sizeof(mGroundColour));
    MEM_clear(mUnk264, sizeof(mUnk264));
    MEM_clear(mRimCoefficients, sizeof(mRimCoefficients));
    MEM_clear(mRimAngles, sizeof(mRimAngles));
    MEM_clear(mLightAngles, sizeof(mLightAngles));
    MEM_clear(mLightColour, sizeof(mLightColour));
    MEM_clear(mUseDirectionalLight, sizeof(mUseDirectionalLight));
    for (unsigned int i = 0; i < NUM_LIGHT_AREAS; ++i)
        mIrradiance[i].Clear();
}

// Lists the lights of each place, the shadow of the players and the lights on the flags.
void cBeastLight::Register()
{
    char group[128];
    char name[128];
    unsigned int i;

    SetTag("lit");
    const char* angleRange = "-360,360,0.1";
    const char* alphaRange = "0,1,.01";
    const char* weightRange = "0,50,0.1";
    const char* areas[NUM_LIGHT_AREAS] = {"", "Bullpen_", "DugoutL_", "DugoutR_"};
    for (unsigned int area = 0; area < NUM_LIGHT_AREAS; ++area) {
        char areaGroup[128];
        sprintf(areaGroup, "%sIrradiance", areas[area]);
        BeginGroup(areaGroup);

        sprintf(group, "%sIR_Rim_Coeffs", areas[area]);
        sprintf(name, "%sIR_Rim_Heading", areas[area]);
        AddFloat(name, &mRimAngles[area][RIM_RIGHT].mHeading, angleRange, 0);
        sprintf(name, "%sIR_Rim_Pitch", areas[area]);
        AddFloat(name, &mRimAngles[area][RIM_RIGHT].mPitch, angleRange, 0);
        BeginGroup(group);
        for (i = 0; i < NUM_COEFFICIENTS; ++i) {
            sprintf(name, "%sIRCoeff%d", areas[area], i + 1);
            AddFloat(name, &mRimCoefficients[area][RIM_RIGHT][i], weightRange, 0);
        }
        EndGroup(group);

        // Only the field has a light on the left.
        if (area == LIGHT_AREA_FIELD) {
            sprintf(group, "%sIR_RimLeft_Coeffs", areas[area]);
            sprintf(name, "%sIR_RimLeft_Heading", areas[area]);
            AddFloat(name, &mRimAngles[area][RIM_LEFT].mHeading, angleRange, 0);
            sprintf(name, "%sIR_RimLeft_Pitch", areas[area]);
            AddFloat(name, &mRimAngles[area][RIM_LEFT].mPitch, angleRange, 0);
            BeginGroup(group);
            for (i = 0; i < NUM_COEFFICIENTS; ++i) {
                sprintf(name, "%sIRLeftCoeff%d", areas[area], i + 1);
                AddFloat(name, &mRimCoefficients[area][RIM_LEFT][i], weightRange, 0);
            }
            EndGroup(group);
        }

        sprintf(group, "%sIR_Sky", areas[area]);
        BeginGroup(group);
        sprintf(name, "%sIR_Sky_Weight", areas[area]);
        AddFloat(name, &mSkyWeight[area], weightRange, 0);
        sprintf(name, "%sIR_Sky_RGB", areas[area]);
        AddIntTriple(name, mSkyRGB[area]);
        EndGroup(group);

        sprintf(group, "%sIR_Stadium", areas[area]);
        BeginGroup(group);
        sprintf(name, "%sIR_Stadium_Weight", areas[area]);
        AddFloat(name, &mStadiumWeight[area], weightRange, 0);
        sprintf(name, "%sIR_Stadium_RGB", areas[area]);
        AddIntTriple(name, mStadiumRGB[area]);
        EndGroup(group);

        sprintf(group, "%sIR_Ground", areas[area]);
        BeginGroup(group);
        sprintf(name, "%sIR_Ground_Weight", areas[area]);
        AddFloat(name, &mGroundWeight[area], weightRange, 0);
        sprintf(name, "%sIR_Ground_RGB", areas[area]);
        AddIntTriple(name, mGroundRGB[area]);
        EndGroup(group);

        // The weight's name is made, but the record has no weight for the particles.
        sprintf(group, "%sIR_Particle", areas[area]);
        BeginGroup(group);
        sprintf(name, "%sIR_Particle_Weight", areas[area]);
        sprintf(name, "%sIR_Particle_RGB", areas[area]);
        AddIntTriple(name, mParticleRGB[area]);
        EndGroup(group);

        sprintf(group, "%sDirectional_Lights", areas[area]);
        BeginGroup(group);
        for (i = 0; i < NUM_DIRECTIONAL_LIGHTS; ++i) {
            char lightName[32];
            sprintf(name, "%sLight%d", areas[area], i + 1);
            BeginGroup(name);
            sprintf(lightName, "%sIR_Use_Dir_Light_%d", areas[area], i + 1);
            AddBool(lightName, &mUseDirectionalLight[area][i], "", "0");
            sprintf(lightName, "%sLight%d_Heading", areas[area], i + 1);
            AddFloat(lightName, &mLightAngles[area][i].mHeading, angleRange, 0);
            sprintf(lightName, "%sLight%d_Pitch", areas[area], i + 1);
            AddFloat(lightName, &mLightAngles[area][i].mPitch, angleRange, 0);
            sprintf(lightName, "%sLight%d_RGB", areas[area], i + 1);
            AddIntTriple(lightName, mLightRGB[area][i]);
            EndGroup(name);
        }
        EndGroup(group);
        EndGroup(areaGroup);
    }

    BeginGroup("PlayerShadow");
    AddIntTriple("PlayerShadow_RGB", mPlayerShadowRGB);
    AddFloat("PlayerShadow_Alpha", &mPlayerShadow.w, alphaRange, 0);
    EndGroup("PlayerShadow");

    BeginGroup("FlagLighting");
    sprintf(name, "OverrideFlagLighting");
    AddBool(name, &mOverrideFlagLighting, "", "0");
    for (i = 0; i < NUM_FLAG_LIGHTS; ++i) {
        sprintf(group, "Flag%i", i + 1);
        BeginGroup(group);
        sprintf(name, "Flag%i_Heading", i + 1);
        AddFloat(name, &mFlagAngles[i].mHeading, angleRange, 0);
        sprintf(name, "Flag%i_Pitch", i + 1);
        AddFloat(name, &mFlagAngles[i].mPitch, angleRange, 0);
        sprintf(name, "Flag%i_RGB", i + 1);
        AddIntTriple(name, mFlagRGB[i]);
        EndGroup(group);
    }
    sprintf(group, "FlagAmbient");
    BeginGroup(group);
    sprintf(name, "FlagAmbientColor");
    AddIntTriple(name, mFlagAmbientRGB);
    EndGroup(group);
    EndGroup("FlagLighting");
}

// Supplies a new light record to the tuning registry.
cTunables* cBeastLight::Create()
{
    return new (gMainHeap) cBeastLight;
}

// Turns a colour from the text into one from 0 to 1.
static void ScaleColour(COORD3& colour, const int* rgb, const float& scale)
{
    colour.x = rgb[0] * scale;
    colour.y = rgb[1] * scale;
    colour.z = rgb[2] * scale;
}

// Takes over the colours, and gives the new light to the players and to their shadows.
void cBeastLight::Slot8(unsigned int nameHash)
{
    float scale = 1.0f / 255.0f;
    int i;
    for (int area = 0; area < NUM_LIGHT_AREAS; ++area) {
        ScaleColour(mSkyColour[area], mSkyRGB[area], scale);
        ScaleColour(mStadiumColour[area], mStadiumRGB[area], scale);
        ScaleColour(mGroundColour[area], mGroundRGB[area], scale);
        for (i = 0; i < NUM_DIRECTIONAL_LIGHTS; ++i)
            ScaleColour(mLightColour[area][i], mLightRGB[area][i], scale);
    }
    mPlayerShadow.x = mPlayerShadowRGB[0] * scale;
    mPlayerShadow.y = mPlayerShadowRGB[1] * scale;
    mPlayerShadow.z = mPlayerShadowRGB[2] * scale;
    for (i = 0; i < NUM_FLAG_LIGHTS; ++i)
        ScaleColour(mFlagColour[i], mFlagRGB[i], scale);
    ScaleColour(mFlagAmbientColour, mFlagAmbientRGB, scale);
    if (gAssetManager)
        gAssetManager->SetActorLighting(this);
    if (gRenderManager)
        gRenderManager->SetShadowColour(this);
    gIsStadiumLightValid = 0;
}

// Adds light of one colour, at half its strength, that is spread as harmonics says. The library packs a
// colour with its red first and AddScaled wants the alpha first, so the alpha goes in as the red. The red
// and the blue change places.
static void AddLight(const COORD3& colour, float* harmonics, float weight, EAGL::Irradiance& result)
{
    EAGL::Irradiance light;
    EAGL::FloatColour half;
    light.InitByHarmonics(harmonics);
    half.Set(1.0f, colour.z * 0.5f, colour.y * 0.5f, colour.x * 0.5f);
    EAGL::Colour packed(half);
    result.AddScaled(light, packed, weight);
}

// Works out the light of one place.
void cBeastLight::UpdateLight(unsigned int area, float* sky, float* stadium, float* ground, float* particle)
{
    unsigned int i;
    COORD4 colour;
    for (i = 0; i < NUM_RIM_SIDES; ++i)
        mRim[area][i].Clear();
    mIrradiance[area].Clear();
    AddLight(mSkyColour[area], sky, mSkyWeight[area], mIrradiance[area]);
    AddLight(mGroundColour[area], ground, mGroundWeight[area], mIrradiance[area]);
    AddLight(mStadiumColour[area], stadium, mStadiumWeight[area], mIrradiance[area]);

    for (i = 0; i < NUM_DIRECTIONAL_LIGHTS; ++i) {
        if (mUseDirectionalLight[area][i]) {
            colour.x = mLightColour[area][i].x;
            colour.y = mLightColour[area][i].y;
            colour.z = mLightColour[area][i].z;
            colour.w = 0.0f;
            EAGL::Transform rotation;
            rotation.BuildSRT(1.0f, 1.0f, 1.0f, mLightAngles[area][i].mPitch, mLightAngles[area][i].mHeading,
                              0.0f, 0.0f, 0.0f, 0.0f);
            COORD4 direction;
            rotation.TransformPoint(lbl_80605618, direction);
            mIrradiance[area].UpdateByDirectionalLight(direction, colour);
        }
    }

    // The light along the edges is in the fourth channel, which has no other use.
    for (i = 0; i < NUM_RIM_SIDES; ++i) {
        for (unsigned int j = 0; j < NUM_COEFFICIENTS; ++j)
            mRim[area][i].mChannels[j][3] = mRimCoefficients[area][i][j] * 0.1f;
        EAGL::Transform rotation;
        rotation.BuildSRT(1.0f, 1.0f, 1.0f, mRimAngles[area][i].mPitch, mRimAngles[area][i].mHeading + 180.0f,
                          0.0f, 0.0f, 0.0f, 0.0f);
        mRim[area][i].Rotate(rotation);
    }

    cFlagLightBlock& flags = FlagLightBlock;
    if (mOverrideFlagLighting) {
        for (i = 0; i < NUM_FLAG_LIGHTS; ++i) {
            EAGL::FloatColour flagColour(mFlagColour[i].x, mFlagColour[i].y, mFlagColour[i].z, 1.0f);
            EAGL::Transform rotation;
            rotation.BuildSRT(1.0f, 1.0f, 1.0f, mFlagAngles[i].mPitch, mFlagAngles[i].mHeading,
                              0.0f, 0.0f, 0.0f, 0.0f);
            COORD4 direction;
            rotation.TransformPoint(lbl_80605618, direction);
            flags.SetLight(i, direction, flagColour);
        }
        EAGL::FloatColour flagColour(mFlagAmbientColour.x, mFlagAmbientColour.y, mFlagAmbientColour.z, 1.0f);
        flags.SetAmbient(flagColour);
    } else {
        for (i = 0; i < NUM_FLAG_LIGHTS; ++i) {
            EAGL::FloatColour flagColour(gDefaultFlagLightColours[i].x, gDefaultFlagLightColours[i].y,
                                         gDefaultFlagLightColours[i].z, 1.0f);
            COORD4 direction;
            direction.x = gDefaultFlagLightDirections[i].x;
            direction.y = gDefaultFlagLightDirections[i].y;
            direction.z = gDefaultFlagLightDirections[i].z;
            direction.w = gDefaultFlagLightDirections[i].w;
            flags.SetLight(i, direction, flagColour);
        }
        EAGL::FloatColour flagColour(gDefaultFlagAmbient.x, gDefaultFlagAmbient.y, gDefaultFlagAmbient.z, 1.0f);
        flags.SetAmbient(flagColour);
    }
    gIsStadiumLightValid = 0;
}

// Works out the light of the field, with its light on the right, as a view sees it.
void cBeastLight::UpdateFieldLight(int track, cPresentationView* view)
{
    mFieldLight.mIrradiance = GetViewLight(LIGHT_AREA_FIELD, RIM_RIGHT, view, track);
}

// Gives the light of a place with one of its two lights along the edge, which stays where it is on the
// screen: it is turned to the way the view looks. track is not used.
EAGL::Irradiance& cBeastLight::GetViewLight(int area, int side, cPresentationView* view, int track)
{
    mViewLight = mRim[area][side];
    EAGL::Transform transform;
    view->mCameraView->CopyViewTransform(&transform);
    mViewLight.Rotate(transform);
    mViewLight.AddScaled(mIrradiance[area], EAGL::Colour(0xFFFFFFFF), 1.0f);
    return mViewLight;
}

// Finds the light for something in a place. The field's light with the one on the right is there already
// for the view being drawn. Another light is worked out only for the main view and the small second
// picture; in the others everything has the field's.
EAGL::Irradiance& cBeastLight::ChooseLight(int area, int side, int track, cPresentationView* view)
{
    if ((area != LIGHT_AREA_FIELD || side != RIM_RIGHT)
        && (track == cSceneBase::kMainLayer || track == cSceneBase::kInsetLayer))
        return GetViewLight(area, side, view, track);
    return mFieldLight.mIrradiance;
}

// Gives the models of a player, or of a thing, the light they are drawn with.
void cBeastLight::LightPlayer(cActorRenderClient* body, cActorRenderClient* head, int area, int isRight,
                              cPresentationView* view, int track, int isScaled, float amount)
{
    EAGL::Irradiance light = ChooseLight(area, isRight, track, view);
    // Something darkened has no light along its edge.
    if (GlobalDiffuse.x < 1.0f || GlobalDiffuse.y < 1.0f || GlobalDiffuse.z < 1.0f) {
        light.mCoefficients[7].w = 0.0f;
        light.mCoefficients[8].w = 0.0f;
        light.mCoefficients[9].w = 0.0f;
    }
    if (isScaled) {
        for (int i = 0; i < NUM_COEFFICIENTS; ++i) {
            light.mCoefficients[i].x *= amount;
            light.mCoefficients[i].y *= amount;
            light.mCoefficients[i].z *= amount;
        }
    }
    cActorRenderClient* clients[2] = {body, head};
    for (int i = 0; i < 2; ++i) {
        if (clients[i]) {
            const RenderModelSnapshot::VariableIterator& end = clients[i]->mShown.Irradiance_end();
            for (RenderModelSnapshot::VariableIterator variable = clients[i]->mShown.Irradiance_begin();
                 variable != end; ++variable) {
                // Both ways give the same.
                if (isScaled)
                    variable->SetValues(&light);
                else
                    variable->SetValues(&light);
            }
        }
    }
}

// Finds the ballpark's light, unless it is known.
cBeastLight* cBeastLight::Get()
{
    if (!gIsStadiumLightValid) {
        gStadiumLight = (cBeastLight*)cTunablesList::Get()->Find(0xABA1DAEF, gStadiumLightHash, 0);
        gIsStadiumLightValid = 1;
    }
    return gStadiumLight;
}

// No light comes from anywhere yet.
cIrradCoefficients::cIrradCoefficients()
{
    MEM_clear(mValues, sizeof(mValues));
}

// The numbers go with the object.
cIrradCoefficients::~cIrradCoefficients()
{
}

// Reads the sets one after another, until the text ends.
void cIrradCoefficients::Parse(const char* text, int size)
{
    const char* token = 0;
    int length = 0;
    const char* cursor = text;
    int remaining = size;
    for (int set = 0; set < NUM_SETS; ++set) {
        for (int i = 0; i < NUM_VALUES; ++i) {
            SplitToken(&cursor, &remaining, ',', &token, &length);
            if (length <= 0)
                return;
            mValues[set][i] = atof(token);
        }
    }
}

// The numbers start out as 0.
cBeastIrradBlock::cBeastIrradBlock() : cTunables(0xC22CAFD4)
{
}

// Lists the numbers.
void cBeastIrradBlock::Register()
{
    SetTag("irb");
    AddParsable("Irradiance", "IrradCoefficients", &mIrradCoefficients, 0);
}

// Lets go of the numbers.
cBeastIrradBlock::~cBeastIrradBlock()
{
}

// Makes another record of the same kind.
cTunables* cBeastIrradBlock::Create()
{
    return new (gMainHeap) cBeastIrradBlock;
}

// Lights the players again, with the ballpark's own light.
void cBeastIrradBlock::Slot8(unsigned int nameHash)
{
    if (gAssetManager)
        gAssetManager->SetActorLighting(0);
}

// The name of the class.
inline const char* cBeastLight::GetName()
{
    return gBeastLightTypeName;
}

// The hash of the name.
inline unsigned int cBeastLight::GetTypeId()
{
    return 0xABA1DAEF;
}

// The name of the class.
inline const char* cBeastIrradBlock::GetName()
{
    return gBeastIrradBlockTypeName;
}

// The hash of the name.
inline unsigned int cBeastIrradBlock::GetTypeId()
{
    return 0xC22CAFD4;
}
