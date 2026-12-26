// ferect.cpp: a rectangle on a menu screen. See ferect.h.
#include "common/frontend/ferect.h"

#include "common/assetmanager/assetmanager.h"
#include "common/frontend/femanager.h"
#include "common/render/native_render_api.h"

// The alpha it is made with is the one that it fades up to.
cFERect::cFERect(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                 int height, bool filled, cFloatColor fillColor, bool bordered,
                 cFloatColor borderColor, int borderHeight, int borderWidth, bool flag8, bool flag9,
                 float alpha)
    : cFEElement(name, FEELEMENT_RECT, depth, visible, enabled, x, y, width, height, flag8, flag9,
                 0, 1.0f),
      mFilled(filled), mBordered(bordered), mFillColor(fillColor), mBorderColor(borderColor),
      mBorderHeight(borderHeight), mBorderWidth(borderWidth)
{
    cFERect::SetAlpha(alpha);
    mFullAlpha = alpha;
    LoadImage();
}

// Every rectangle is drawn with the texture "rect".
void cFERect::LoadImage()
{
    cAssetManager* assets = gAssetManager;
    mImage = assets->FindShape("rect", 0);
    mImageArea = assets->GetShapeCoordinates("rect");
}

// The border of a filled rectangle is a larger rectangle behind it; without a filling it is four
// strips.
void cFERect::Draw()
{
    float pixelWidth = cFEManager::Get()->GetPixelWidth();
    float pixelHeight = cFEManager::Get()->GetPixelHeight();
    cFloatColor borderColor = mBorderColor;
    cFloatColor fillColor = mFillColor;
    float alpha = GetAlpha();
    borderColor.ScaleAlpha(alpha);
    fillColor.ScaleAlpha(alpha);
    if (mBordered) {
        int filled = mFilled;
        if (filled) {
            float x = mX * pixelWidth;
            float y = mY * pixelHeight;
            float width = mWidth * pixelWidth;
            float height = mHeight * pixelHeight;
            gRenderManager->DrawStamp(mImage, &mImageArea, mLayer, borderColor, x, y, width, height,
                                    0.0f, mUnkBit8, mUnkBit9);
        } else {
            {
                float x = mX * pixelWidth;
                float y = mY * pixelHeight;
                float width = mWidth * pixelWidth;
                float height = mBorderHeight * pixelHeight;
                gRenderManager->DrawStamp(mImage, &mImageArea, mLayer, borderColor, x, y, width,
                                        height, 0.0f, mUnkBit8, mUnkBit9);
            }
            {
                float x = mX * pixelWidth;
                float y = (mY + mHeight - mBorderHeight) * pixelHeight;
                float width = mWidth * pixelWidth;
                float height = mBorderHeight * pixelHeight;
                gRenderManager->DrawStamp(mImage, &mImageArea, mLayer, borderColor, x, y, width,
                                        height, 0.0f, mUnkBit8, mUnkBit9);
            }
            {
                float x = mX * pixelWidth;
                float y = mY * pixelHeight;
                float width = mBorderWidth * pixelWidth;
                float height = mHeight * pixelHeight;
                gRenderManager->DrawStamp(mImage, &mImageArea, mLayer, borderColor, x, y, width,
                                        height, 0.0f, mUnkBit8, mUnkBit9);
            }
            {
                float x = (mX + mWidth - mBorderWidth) * pixelWidth;
                float y = mY * pixelHeight;
                float width = mBorderWidth * pixelWidth;
                float height = mHeight * pixelHeight;
                gRenderManager->DrawStamp(mImage, &mImageArea, mLayer, borderColor, x, y, width,
                                        height, 0.0f, mUnkBit8, mUnkBit9);
            }
        }
    }
    if (mFilled) {
        float x = (mX + mBorderWidth) * pixelWidth;
        float y = (mY + mBorderHeight) * pixelHeight;
        float width = (mWidth - 2 * mBorderWidth) * pixelWidth;
        float height = (mHeight - 2 * mBorderHeight) * pixelHeight;
        gRenderManager->DrawStamp(mImage, &mImageArea, mLayer, fillColor, x, y, width, height, 0.0f,
                                mUnkBit8, mUnkBit9);
    }
}

// Fades between nothing and the alpha the rectangle was made with.
void cFERect::SetBlendAlpha(float value)
{
    SetAlpha(value * mFullAlpha);
}

// value picks one of 126 colors. Only the first 32 are filled in; the rest are black.
void cFERect::SelectColor(int value)
{
    static const int kColors[126][3] = {
        {144, 0, 40}, {0, 72, 58}, {0, 50, 99}, {0, 71, 134}, {161, 175, 183}, {237, 23, 76},
        {0, 50, 99}, {170, 130, 77}, {185, 4, 33}, {240, 89, 29}, {206, 20, 22}, {0, 17, 53},
        {0, 30, 21}, {0, 90, 156}, {17, 18, 99}, {10, 18, 96}, {0, 48, 115}, {0, 13, 51},
        {238, 78, 27}, {0, 89, 154}, {223, 3, 28}, {176, 52, 39}, {156, 112, 59}, {252, 148, 11},
        {206, 17, 65}, {206, 17, 65}, {0, 123, 143}, {0, 81, 154}, {236, 69, 17}, {205, 16, 65},
        {35, 31, 32}, {35, 31, 32}};
    const int* color = kColors[value];
    cFloatColor fillColor(color[0], color[1], color[2], 255);
    cFloatColor borderColor(255, 255, 255, 255);
    mFillColor = fillColor;
    mBorderColor = borderColor;
}
