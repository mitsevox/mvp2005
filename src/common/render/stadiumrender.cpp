// stadiumrender.cpp: cBeastStadiumRender. See stadiumrender.h. Built inside render_all.cpp.
#include "common/render/stadiumrender.h"

// The hash of the name of the ballpark's record.
unsigned int gStadiumRecordHash = 0;

// There is no fog until a file says so.
cBeastStadiumRender::cBeastStadiumRender() : cTunables(0x10B3208E), mEnableFog(false)
{
    if (gStadiumRecordHash == 0)
        gStadiumRecordHash = 0xCFCDABCE;
}

// A record owns nothing.
cBeastStadiumRender::~cBeastStadiumRender()
{
}

// Lists the fog's settings and the depth of field's.
void cBeastStadiumRender::Register()
{
    SetTag("ren");
    BeginGroup("Fog");
    AddBool("Enable_Fog", &mEnableFog, 0, 0);
    AddIntTriple("Fog_RGB", mFogRGB);
    AddFloat("Fog_Near", &mFog.mNear, "0,1,.001", "0.0");
    AddFloat("Fog_Far", &mFog.mFar, "0,1,.001", "0.0");
    AddFloat("Fog_Density", &mFog.mDensity, 0, 0);
    EndGroup("Fog");
    BeginGroup("DOF");
    AddBool("IsActive", &mIsActive, 0, 0);
    AddFloat("FocalLength", &mFocalLength, "0,10000,0.5", 0);
    AddFloat("Aperture", &mAperture, "0,10000,0.5", 0);
    AddBool("CameraTargetIsFocDist", &mCameraTargetIsFocDist, 0, "0");
    AddFloat("FocusDistance", &mFocusDistance, "0,10000,0.5", 0);
    AddFloat("BlurStrength", &mBlurStrength, "0,10000,0.5", 0);
    EndGroup("DOF");
}

// Makes another record of the same kind.
cTunables* cBeastStadiumRender::Create()
{
    return new (cMemHeap::sMain) cBeastStadiumRender;
}

// The three numbers of the colour stand together in the text, so they are read apart from the rest.
void cBeastStadiumRender::OnLoaded(unsigned int nameHash)
{
    mFog.mRed = mFogRGB[0];
    mFog.mGreen = mFogRGB[1];
    mFog.mBlue = mFogRGB[2];
}

// Finds the ballpark's record among the tuning records.
cBeastStadiumRender* cBeastStadiumRender::Get()
{
    return (cBeastStadiumRender*)cTunablesList::Get()->Find(0x10B3208E, gStadiumRecordHash, 0);
}
