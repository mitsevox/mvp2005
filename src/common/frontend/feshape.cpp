// feshape.cpp: a picture on a menu screen. See feshape.h.
#include "common/frontend/feshape.h"

#include "common/assetmanager/assetmanager.h"
#include "common/frontend/femanager.h"
#include "eagl/tar.h"
#include "unk/native_render_api.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Takes whole turns off an angle.
static inline float WrapAngle(float angle)
{
    return angle - (float)floor(angle * 0.15915494f + 0.5f) * 6.2831855f;
}

// An animation is given as its first and last texture, such as "ab01" and "ab12".
cFEShape::cFEShape(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                   int height, const char* texture, const char* lastTexture, bool animated,
                   int framesPerTexture, bool loops, bool flipX, bool flipY, bool flag8, bool flag9,
                   float alpha, float angle)
    : cFEElement(name, FEELEMENT_SHAPE, depth, visible, enabled, x, y, width, height, flag8, flag9,
                 0, 1.0f),
      mFramesPerTexture(framesPerTexture), mStartFrame(0), mNumberPosition(0), mAnimated(animated),
      mLoops(loops), mFlipX(flipX), mFlipY(flipY), mRotated(false), mUnkBit6(false)
{
    mUnk94 = alpha;
    strcpy(mFirstTexture, texture);
    strcpy(mLastTexture, lastTexture);
    strcpy(mTexture, mFirstTexture);
    cFEElement::SetAlpha(alpha);
    SetAngle(angle);
    if (strcmp(mFirstTexture, mLastTexture) == 0)
        mAnimated = false;
    if (mAnimated) {
        for (mNumberPosition = 0; mNumberPosition <= (int)strlen(mFirstTexture); ++mNumberPosition) {
            if (isdigit(mFirstTexture[mNumberPosition]))
                break;
        }
        mFirstNumber = atoi(&mFirstTexture[mNumberPosition]);
        mTextureCount = atoi(&mLastTexture[mNumberPosition]) - mFirstNumber + 1;
        mStartFrame = cFEManager::sFrameCount;
    }
    mFound = true;
    FindImage();
    mColor.Set(1.0f, 1.0f, 1.0f, 1.0f);
    mInArchive = 0;
}

// The animation starts when the screen is set up, and the picture shows in its own colors.
void cFEShape::Init()
{
    mStartFrame = cFEManager::sFrameCount;
    mColor.Set(1.0f, 1.0f, 1.0f, 1.0f);
}

// An animation goes through the textures whose names end in one number after the other.
void cFEShape::Update()
{
    if (mFound && mInArchive)
        lbl_8061E978->StampArchiveGroup((int)mImage, cFEManager::sFrameCount);
    cFEElement::Update();
    if (mAnimated) {
        bool loops = mLoops;
        if (loops) {
            char format[16];
            char number[4];
            int texture =
                cFEManager::sFrameCount / mFramesPerTexture % mTextureCount + mFirstNumber;
            strncpy(mTexture, mFirstTexture, mNumberPosition);
            mTexture[mNumberPosition] = 0;
            sprintf(format, "%%0%dd", 4 - mNumberPosition);
            sprintf(number, format, texture);
            strcat(mTexture, number);
            FindImage();
        } else if (cFEManager::sFrameCount < mStartFrame + mTextureCount * mFramesPerTexture) {
            char format[16];
            char number[4];
            int texture = (cFEManager::sFrameCount - mStartFrame) / mFramesPerTexture % mTextureCount
                + mFirstNumber;
            strncpy(mTexture, mFirstTexture, mNumberPosition);
            mTexture[mNumberPosition] = 0;
            sprintf(format, "%%0%dd", 4 - mNumberPosition);
            sprintf(number, format, texture);
            strcat(mTexture, number);
            FindImage();
        } else {
            strcpy(mTexture, mLastTexture);
            FindImage();
        }
    }
}

// These textures are drawn without smoothing.
bool cFEShape::IsSharp(const char* texture)
{
    const char* sharpTextures[] = {"fm00", "fm01", "fm02", "fm03", "fm04", "fm05", "fm06",
                                   "fm07", "fm08", "fam8", "fbm8", "fcm8", "fdm8", "fem8",
                                   "ffm8", "fgm8", "fhm8", "fim8", "fh00"};
    unsigned int count = sizeof(sharpTextures) / sizeof(sharpTextures[0]);
    for (unsigned i = 0; i < count; ++i) {
        if (strcmp(texture, sharpTextures[i]) == 0)
            return true;
    }
    return false;
}

// A picture whose place is in parts of the screen is only ever turned by quarters: its texture is.
void cFEShape::Draw()
{
    if (!mVisible)
        return;
    if (mColor.GetColor().w > 0.0f) {
        if (IsSharp(mTexture))
            ((EAGL::TAR*)mImage)->SetFilterMode(EAGL::FM_POINT);
        float x = mX;
        float y = mY;
        float width = mWidth;
        float height = mHeight;
        bool scaled = mUnkBit6;
        if (mAngle == 0.0f || scaled) {
            float pixelWidth = cFEManager::Get()->GetPixelWidth();
            float pixelHeight = cFEManager::Get()->GetPixelHeight();
            x *= pixelWidth;
            y *= pixelHeight;
            width *= pixelWidth;
            height *= pixelHeight;
        }
        if (!mFound)
            FindImage();
        float imageLeft = mImageArea.x;
        float imageTop = mImageArea.y;
        float imageRight = mImageArea.x + mImageArea.z;
        float imageBottom = mImageArea.y + mImageArea.w;
        float left = imageLeft;
        float top = imageTop;
        float right = imageRight;
        float bottom = imageBottom;
        if (mFlipX) {
            left = imageRight;
            right = imageLeft;
        }
        if (mFlipY) {
            top = imageBottom;
            bottom = imageTop;
        }
        if (!scaled) {
            COORD4 area;
            area.x = left;
            area.y = top;
            area.z = right - left;
            area.w = bottom - top;
            unsigned int color = 0xFFFFFF00 | (unsigned int)(mAlpha * 255.0f);
            if (mFound && mInArchive)
                lbl_8061E978->StampArchiveGroup((int)mImage, cFEManager::sFrameCount);
            bool rotated = mRotated;
            if (rotated)
                lbl_8061FEDC->DrawStamp(mImage, &area, mLayer, color, x, y, width, height, mAngle,
                                        mUnkBit8, mUnkBit9);
            else
                lbl_8061FEDC->DrawStamp(mImage, &mImageArea, mLayer, color, x, y, width, height,
                                        0.0f, mUnkBit8, mUnkBit9);
        } else {
            COORD2 corners[4];
            COORD2 textureCorners[4];
            corners[0].x = x;
            corners[0].y = y;
            corners[1].x = x + width;
            corners[1].y = y;
            corners[2].x = x;
            corners[2].y = y + height;
            corners[3].x = x + width;
            corners[3].y = y + height;
            const float epsilon = 0.1f;
            float angle = mAngle;
            if (angle <= epsilon) {
                textureCorners[0].x = left;
                textureCorners[0].y = top;
                textureCorners[1].x = right;
                textureCorners[1].y = top;
                textureCorners[2].x = left;
                textureCorners[2].y = bottom;
                textureCorners[3].x = right;
                textureCorners[3].y = bottom;
            } else if (angle <= 1.5707964f + epsilon) {
                textureCorners[0].x = left;
                textureCorners[0].y = bottom;
                textureCorners[1].x = left;
                textureCorners[1].y = top;
                textureCorners[2].x = right;
                textureCorners[2].y = bottom;
                textureCorners[3].x = right;
                textureCorners[3].y = top;
            } else if (angle <= 3.1415927f + epsilon) {
                textureCorners[0].x = right;
                textureCorners[0].y = bottom;
                textureCorners[1].x = left;
                textureCorners[1].y = bottom;
                textureCorners[2].x = right;
                textureCorners[2].y = top;
                textureCorners[3].x = left;
                textureCorners[3].y = top;
            } else if (angle <= 4.712389f + epsilon) {
                textureCorners[0].x = right;
                textureCorners[0].y = top;
                textureCorners[1].x = right;
                textureCorners[1].y = bottom;
                textureCorners[2].x = left;
                textureCorners[2].y = top;
                textureCorners[3].x = left;
                textureCorners[3].y = bottom;
            }
            if (mFound && mInArchive)
                lbl_8061E978->StampArchiveGroup((int)mImage, cFEManager::sFrameCount);
            cFloatColor color(255, 255, 255, (unsigned int)(mAlpha * 255.0f));
            lbl_8061FEDC->DrawStamp(mImage, corners, textureCorners, mLayer, color, mUnkBit8,
                                    mUnkBit9);
        }
    }
}

// An animation puts its own texture back at the next update.
void cFEShape::SetTexture(const char* name, bool find)
{
    strncpy(mTexture, name, sizeof(mTexture));
    mFound = find;
    if (mFound)
        FindImage();
}

// A change of the element's state starts its animation again.
void cFEShape::SetHighlighted(bool highlighted)
{
    mStartFrame = cFEManager::sFrameCount;
    cFEElement::SetHighlighted(highlighted);
}

// Starts the animation again.
void cFEShape::SetPressed(bool pressed)
{
    mStartFrame = cFEManager::sFrameCount;
    cFEElement::SetPressed(pressed);
}

// Starts the animation again, so that a picture that comes up plays it from the start.
void cFEShape::SetVisible(bool visible)
{
    mStartFrame = cFEManager::sFrameCount;
    cFEElement::SetVisible(visible);
}

// Starts the animation again.
void cFEShape::SetEnabled(bool enabled)
{
    mStartFrame = cFEManager::sFrameCount;
    cFEElement::SetEnabled(enabled);
}

// The color is laid over the texture; white leaves it as it is.
void cFEShape::SetColor(const cFloatColor& color)
{
    mColor = color;
}

// Starts the animation again.
void cFEShape::SetSelected(bool selected)
{
    mStartFrame = cFEManager::sFrameCount;
    cFEElement::SetSelected(selected);
}

// Looks up the texture, and which part of it is the picture.
void cFEShape::FindImage()
{
    cAssetManager* assets = lbl_8061E978;
    mImage = assets->FindShape(mTexture, &mInArchive);
    mImageArea = assets->GetShapeCoordinates(mTexture);
}

// The texture and the animation are the second one's from the start. Only the angle turns evenly.
void cFEShape::Blend(cFEElement* from, cFEElement* to, float amount)
{
    cFEElement::Blend(from, to, amount);
    cFEShape* fromShape = (cFEShape*)from;
    cFEShape* toShape = (cFEShape*)to;
    if (strcmp(mFirstTexture, toShape->mFirstTexture) != 0
        || strcmp(mLastTexture, toShape->mLastTexture) != 0)
        mStartFrame = cFEManager::sFrameCount;
    strcpy(mFirstTexture, toShape->mFirstTexture);
    strcpy(mLastTexture, toShape->mLastTexture);
    mAnimated = toShape->mAnimated;
    mLoops = toShape->mLoops;
    mFramesPerTexture = toShape->mFramesPerTexture;
    mFirstNumber = toShape->mFirstNumber;
    mTextureCount = toShape->mTextureCount;
    mNumberPosition = toShape->mNumberPosition;
    float angle = (toShape->mAngle - fromShape->mAngle) * amount + fromShape->mAngle;
    SetAngle(angle);
}

// Keeps the angle within one turn.
void cFEShape::SetAngle(float angle)
{
    if (angle > 6.2831855f)
        mAngle = WrapAngle(angle);
    else
        mAngle = angle;
    if (mAngle < 0.0f)
        mAngle += 6.2831855f;
    mRotated = true;
}
