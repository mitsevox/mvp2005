// renderstates.cpp: the variables that the game shares with its loaded models. A model file names the
// variables its draw code reads, such as "stadium_state", and the loader asks here where each one is.
// Built inside render_all.cpp; the file name is ours.
#include "common/assetmanager/assetmanager.h"
#include "eagl/dlopen.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include "eagl/transform.h"
#include "eagl/viewport.h"
#include "realcore/realmath.h"
#include "realgraph/realshape/shape.h"
#include "common/render/actorrenderclient.h"
#include "common/render/native_render_api.h"
#include "common/render/stadiumrender.h"
#include <string.h>

// How the triangles of each kind of thing are drawn. The names without one of EA's have no use in a
// loaded model.
extern EAGL::GeoPrimState translucent_state;
extern EAGL::GeoPrimState model_gifstate_tristript;
extern EAGL::GeoPrimState lbl_8068E710;
extern EAGL::GeoPrimState jumbo_state;
extern EAGL::GeoPrimState gifstate_tristrip;
extern EAGL::GeoPrimState lbl_8068E7D0;
extern EAGL::GeoPrimState gifstate_tristript;
extern EAGL::GeoPrimState lbl_8068E850;
extern EAGL::GeoPrimState lbl_8068E890;
extern EAGL::GeoPrimState lbl_8068E8D0;
extern EAGL::GeoPrimState sky_state;
extern EAGL::GeoPrimState TextureAndProjectiveShadowState;
extern EAGL::GeoPrimState glower_state;
extern EAGL::GeoPrimState projective_shadow2_state;
extern EAGL::GeoPrimState clip_texture_blend_state;
extern EAGL::GeoPrimState line_no_depth_write_state;
extern EAGL::GeoPrimState stadium_state;
extern EAGL::GeoPrimState env_state;
extern EAGL::GeoPrimState crowd_state;

// What the models' draw code reads: matrices, colours, and where the camera is and looks.
extern COORD4 defaultColours[13];
extern MATRIX4 MVMatrix;
extern COORD4 Weights[20];
extern int PalletMatrix[2];
extern COORD3 ReferenceTriangle[3];
extern COORD4 EnvmapColour;
extern COORD4 field_detail_control;
extern COORD4 gShadowColour;
extern COORD4 GlobalDiffuse;
extern COORD4 JumbotronTextureScaleFactors;
extern COORD4 camera_position;
extern COORD4 eye_vector;
extern COORD4 eye_vector1;
extern COORD4 eye_vector2;
extern COORD4 eye_vector3;
extern char SphereMap[0x58];

extern COORD3 LocalLightDirection;
extern EAGL::Transform TextureProjectionMatrix;
// The other name the models use for the picture on the stadium's big screen.
extern const char* lbl_8061FE8C;

// The speech library's events, which a loaded file can also name.
extern char lbl_8068E674[0x1C];
extern "C" int fn_803BCE64(void* table, const char* name, int* value);

// Finds a variable that a file being loaded names.
void* FindRenderVariable(const char* name, bool& found)
{
    found = true;
    void* value = 0;
    if (strcmp(name, "EAGL::ViewPort::gpModelViewMatrix") == 0)
        value = (void*)EAGL::ViewPort::gpModelViewMatrix;
    if (strcmp(name, "EAGL::ViewPort::gpModelMatrix") == 0)
        value = (void*)EAGL::ViewPort::gpModelMatrix;
    if (strcmp(name, "EAGL::ViewPort::gpModelViewProjectionMatrix") == 0)
        value = (void*)EAGL::ViewPort::gpModelViewProjectionMatrix;
    if (strcmp(name, "gifstate_tristrip") == 0)
        value = &gifstate_tristrip;
    if (strcmp(name, "gifstate_tristript") == 0)
        value = &gifstate_tristript;
    if (strcmp(name, "model_gifstate_tristript") == 0)
        value = &model_gifstate_tristript;
    if (strcmp(name, "jumbo_state") == 0)
        value = &jumbo_state;
    if (strcmp(name, "EAGLAnimationBuffer") == 0)
        value = EAGLAnimationBuffer;
    if (strcmp(name, "EAGL::defaultColours") == 0)
        value = defaultColours;
    if (strcmp(name, "stadium_state") == 0)
        value = &stadium_state;
    if (strcmp(name, "glower_state") == 0)
        value = &glower_state;
    if (strcmp(name, "projective_shadow2_state") == 0)
        value = &projective_shadow2_state;
    if (strcmp(name, "clip_texture_blend_state") == 0)
        value = &clip_texture_blend_state;
    if (strcmp(name, "line_no_depth_write_state") == 0)
        value = &line_no_depth_write_state;
    if (strcmp(name, "translucent_state") == 0)
        value = &translucent_state;
    if (strcmp(name, "env_state") == 0)
        value = &env_state;
    if (strcmp(name, "sky_state") == 0)
        value = &sky_state;
    if (strcmp(name, "TextureAndProjectiveShadowState") == 0)
        value = &TextureAndProjectiveShadowState;
    if (strcmp(name, "camera_position") == 0)
        value = &camera_position;
    if (strcmp(name, "field_detail_control") == 0)
        value = &field_detail_control;
    if (strcmp(name, "eye_vector1") == 0)
        value = &eye_vector1;
    if (strcmp(name, "eye_vector2") == 0)
        value = &eye_vector2;
    if (strcmp(name, "eye_vector3") == 0)
        value = &eye_vector3;
    if (strcmp(name, "GlobalDiffuse") == 0)
        value = &GlobalDiffuse;
    if (strcmp(name, "SphereMap") == 0)
        value = SphereMap;
    static EAGL::GeoPrimState InstanceState;
    if (strcmp(name, "InstanceState") == 0)
        value = &InstanceState;
    if (strcmp(name, "ReferenceTriangle") == 0)
        value = ReferenceTriangle;
    if (strcmp(name, "MVMatrix") == 0)
        value = &MVMatrix;
    if (strcmp(name, "PalletMatrix") == 0)
        value = PalletMatrix;
    if (strcmp(name, "Weights") == 0)
        value = Weights;
    if (strcmp(name, "spectexture") == 0)
        value = lbl_8061E978->GetSpecularTexture();
    if (strcmp(name, "EnvmapColour") == 0)
        value = &EnvmapColour;
    if (strcmp(name, "gShadowColour") == 0)
        value = &gShadowColour;
    if (strcmp(name, "texture_refl") == 0) {
        SHAPE* shape = lbl_8061E978->FindStadiumShape("refl");
        value = new EAGL::TAR(shape);
    }
    if (strcmp(name, "texture_fdtl") == 0) {
        SHAPE* shape = lbl_8061E978->FindStadiumShape("fdtl");
        value = new EAGL::TAR(shape);
    }
    if (strcmp(name, "ProjectiveTextureTAR") == 0)
        return lbl_8061FEDC->GetTextureTarget(0).GetTexture();
    if (strcmp(name, "LocalLightDirection") == 0)
        return &LocalLightDirection;
    if (strcmp(name, "TextureProjectionMatrix") == 0) {
        TextureProjectionMatrix.BuildIdentity();
        return &TextureProjectionMatrix;
    }
    if (strcmp(name, lbl_8061FE8C) == 0 || strcmp(name, "JumbotronTAR") == 0)
        value = lbl_8061E978->GetJumbotronTexture();
    if (strcmp(name, "JumbotronTextureScaleFactors") == 0)
        value = &JumbotronTextureScaleFactors;
    if (strcmp(name, "eye_vector") == 0)
        value = &eye_vector;
    if (strcmp(name, "FlagLightBlock") == 0)
        value = &FlagLightBlock;
    if (strcmp(name, "eye_position") == 0)
        value = &camera_position;
    int event;
    if (fn_803BCE64(lbl_8068E674, name, &event))
        value = (void*)event;
    if (!value)
        found = false;
    return value;
}

// Sets up how everything is drawn, and the lights on the flags.
void cRenderManager::RegisterRenderStates()
{
    lbl_8068E8D0.SetShading(EAGL::S_GOURAUD);
    lbl_8068E8D0.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    lbl_8068E8D0.SetTextureEnable(true);
    lbl_8068E8D0.SetAlphaTestEnable(true);
    lbl_8068E8D0.SetAlphaCompareValue(32);
    lbl_8068E8D0.SetAlphaTestMethod(EAGL::ATM_GEQUAL);

    lbl_8068E890.SetShading(EAGL::S_GOURAUD);
    lbl_8068E890.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    lbl_8068E890.SetTextureEnable(true);
    lbl_8068E890.SetAlphaTestEnable(true);
    lbl_8068E890.SetAlphaCompareValue(32);
    lbl_8068E890.SetAlphaTestMethod(EAGL::ATM_GEQUAL);

    stadium_state.SetShading(EAGL::S_GOURAUD);
    stadium_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    stadium_state.SetTextureEnable(true);
    stadium_state.SetAlphaTestEnable(true);
    stadium_state.SetAlphaCompareValue(32);
    stadium_state.SetAlphaBlendMode(EAGL::ABM_BLEND);
    stadium_state.SetDepthTestMethod(EAGL::DTM_GEQUAL);
    stadium_state.SetAlphaTestMethod(EAGL::ATM_GEQUAL);
    stadium_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    glower_state.SetShading(EAGL::S_GOURAUD);
    glower_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    glower_state.SetTextureEnable(true);
    glower_state.SetAlphaTestEnable(false);
    glower_state.SetAlphaCompareValue(0);
    glower_state.SetAlphaBlendMode(EAGL::ABM_ADD);
    glower_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    projective_shadow2_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    projective_shadow2_state.SetTextureEnable(true);
    projective_shadow2_state.SetAlphaTestEnable(true);
    projective_shadow2_state.SetAlphaBlendMode(EAGL::ABM_SUBTRACT);
    projective_shadow2_state.SetDepthTestMethod(EAGL::DTM_LEQUAL);
    projective_shadow2_state.SetAlphaTestMethod(EAGL::ATM_ALWAYS);
    projective_shadow2_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    clip_texture_blend_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    clip_texture_blend_state.SetTextureEnable(true);
    clip_texture_blend_state.SetAlphaTestEnable(true);
    clip_texture_blend_state.SetAlphaBlendMode(EAGL::ABM_OFF);
    clip_texture_blend_state.SetAlphaCompareValue(63);
    clip_texture_blend_state.SetTransparencyMethod(EAGL::TM_OPAQUE);

    line_no_depth_write_state.SetPrimitiveType(EAGL::PT_LINELIST);
    line_no_depth_write_state.EXTENSION_OBJ.SetZWritesEnable(false);
    line_no_depth_write_state.SetDepthTestMethod(EAGL::DTM_ALWAYS);
    line_no_depth_write_state.SetTransparencyMethod(EAGL::TM_ALPHA);
    line_no_depth_write_state.SetAlphaBlendMode(EAGL::ABM_ADD);
    line_no_depth_write_state.SetAlphaTestEnable(false);

    env_state.SetShading(EAGL::S_GOURAUD);
    env_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    env_state.SetTextureEnable(true);
    env_state.SetDepthTestMethod(EAGL::DTM_GEQUAL);

    sky_state.SetTextureEnable(true);
    sky_state.SetAlphaBlendMode(EAGL::ABM_BLEND);
    sky_state.SetAlphaTestEnable(false);
    sky_state.SetAlphaTestMethod(EAGL::ATM_GREATER);
    sky_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    sky_state.SetDepthTestMethod(EAGL::DTM_ALWAYS);

    TextureAndProjectiveShadowState.SetTextureEnable(true);
    TextureAndProjectiveShadowState.SetAlphaBlendMode(EAGL::ABM_BLEND);
    TextureAndProjectiveShadowState.SetAlphaTestEnable(true);
    TextureAndProjectiveShadowState.SetAlphaTestMethod(EAGL::ATM_GREATER);
    TextureAndProjectiveShadowState.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    TextureAndProjectiveShadowState.SetDepthTestMethod(EAGL::DTM_ALWAYS);

    translucent_state.SetShading(EAGL::S_GOURAUD);
    translucent_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    translucent_state.SetTextureEnable(true);
    translucent_state.SetDepthTestMethod(EAGL::DTM_GEQUAL);
    translucent_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    model_gifstate_tristript.SetShading(EAGL::S_GOURAUD);
    model_gifstate_tristript.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    model_gifstate_tristript.SetTextureEnable(true);
    model_gifstate_tristript.SetAlphaTestEnable(true);
    model_gifstate_tristript.SetTransparencyMethod(EAGL::TM_ALPHA);
    model_gifstate_tristript.SetAlphaBlendMode(EAGL::ABM_BLEND);

    lbl_8068E710.SetShading(EAGL::S_GOURAUD);
    lbl_8068E710.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    lbl_8068E710.SetTextureEnable(true);
    lbl_8068E710.SetAlphaTestEnable(true);
    lbl_8068E710.SetTransparencyMethod(EAGL::TM_ALPHA);
    lbl_8068E710.SetAlphaBlendMode(EAGL::ABM_BLEND);

    jumbo_state.SetShading(EAGL::S_GOURAUD);
    jumbo_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    jumbo_state.SetTextureEnable(true);
    jumbo_state.SetAlphaTestEnable(false);
    jumbo_state.SetTransparencyMethod(EAGL::TM_OPAQUE);
    jumbo_state.SetAlphaBlendMode(EAGL::ABM_OFF);

    gifstate_tristrip.SetShading(EAGL::S_GOURAUD);
    gifstate_tristrip.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);

    lbl_8068E7D0.SetShading(EAGL::S_GOURAUD);
    lbl_8068E7D0.SetPrimitiveType(EAGL::PT_TRIANGLELIST);

    gifstate_tristript.SetShading(EAGL::S_GOURAUD);
    gifstate_tristript.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    gifstate_tristript.SetTextureEnable(true);

    lbl_8068E850.SetShading(EAGL::S_GOURAUD);
    lbl_8068E850.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    lbl_8068E850.SetTextureEnable(true);

    EAGL::GeoPrimState* state = &crowd_state;
    EAGL::DynamicLoader::RegisterVar("crowd_state", state);
    state->SetShading(EAGL::S_GOURAUD);
    state->SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    state->SetTextureEnable(true);
    state->SetDepthTestMethod(EAGL::DTM_LEQUAL);
    state->SetTransparencyMethod(EAGL::TM_OPAQUE);
    state->SetAlphaTestMethod(EAGL::ATM_GREATER);
    state->SetAlphaTestEnable(true);
    state->SetAlphaCompareValue(200);

    COORD4 white = {1.0f, 1.0f, 1.0f, 1.0f};
    COORD4 first = {-0.301511347f, -0.301511347f, 0.301511347f, 1.0f};
    FlagLightBlock.SetLight(0, first, white);
    COORD4 second = {0.301511347f, 0.301511347f, 0.301511347f, 1.0f};
    FlagLightBlock.SetLight(1, second, white);
    COORD4 third = {-0.901511371f, 0.901511371f, -0.901511371f, 1.0f};
    FlagLightBlock.SetLight(2, third, white);
}

// Turns the ballpark's fog on, if it has any, or off.
void cRenderManager::SetFog(int enable)
{
    cBeastStadiumRender* settings = cBeastStadiumRender::Get();
    ::SetFog(settings->GetFog(), settings->IsFogEnabled() && enable);
}

// Takes over the colour of the players' shadows.
void cRenderManager::SetShadowColour(const cBeastLight* light)
{
    gShadowColour = light->mPlayerShadow;
}

// How high the ground is that shadows fall on.
void cRenderManager::SetReferenceHeight(float height)
{
    ReferenceTriangle[0].y = height;
    ReferenceTriangle[1].y = height;
    ReferenceTriangle[2].y = height;
}

// Nothing is left of what it did with the model.
void LightModel(EAGL::Model*)
{
}
