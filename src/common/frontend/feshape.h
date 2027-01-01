// feshape.h: the pictures on a menu screen ("Shape" and "ShapeList" in the element type table). The
// class names are EA's type names with the front end's prefix; the rest is ours (evidence.tsv).
#ifndef FESHAPE_H
#define FESHAPE_H

#include "common/frontend/feelement.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"

namespace EAGL { class TAR; }

// One picture, named by the four letters of its texture. In progress: virtual functions named by
// their slot are not read yet.
class cFEShape : public cFEElement {
public:
    // A last texture that differs from the first makes the picture an animation.
    cFEShape(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
             int height, const char* texture, const char* lastTexture, bool animated,
             int framesPerTexture, bool loops, bool flipX, bool flipY, bool absolute, bool keepsX,
             float alpha, float angle);

    virtual void Draw();
    virtual void Init();
    virtual void Update();
    virtual void Blend(cFEElement* from, cFEElement* to, float amount);
    virtual void SetVisible(bool visible);
    virtual void SetHighlighted(bool highlighted);
    virtual void SetPressed(bool pressed);
    virtual void SetEnabled(bool enabled);
    virtual void SetSelected(bool selected);

    // Without find, the picture looks for the texture whenever it draws.
    virtual void SetTexture(const char* name, bool find);
    virtual const char* GetTexture() { return mTexture; }
    // Fades between nothing and the alpha the picture was made with.
    virtual void SetBlendAlpha(float value) { SetAlpha(value * mFullAlpha); }
    virtual void SetColor(const cFloatColor& color);

    void SetAngle(float angle);
    // The place and size are already parts of the screen and not pixels.
    void SetIsScaled(bool value) { mIsScaled = value; }

private:
    // Whether the texture is one that has to be drawn without smoothing.
    static bool IsSharp(const char* texture); // 0x800D1CA4
    void FindImage();                         // 0x800D24A4

    char mFirstTexture[5];     // 0x40
    char mLastTexture[5];      // 0x45
    char mTexture[5];          // 0x4A the one that shows
    int mFramesPerTexture;     // 0x50
    int mFirstNumber;          // 0x54 the number at the end of the first texture's name
    int mTextureCount;         // 0x58
    int mStartFrame;           // 0x5C
    int mNumberPosition;       // 0x60 where that number starts in the name
    int mInArchive;            // 0x64 the texture comes from a picture archive that is kept in use
    unsigned int mAnimated : 1;
    unsigned int mLoops : 1;
    unsigned int mFound : 1; // mImage is up to date
    unsigned int mFlipX : 1;
    unsigned int mFlipY : 1;
    unsigned int mRotated : 1;
    unsigned int mIsScaled : 1;
    cFloatColor mColor;        // 0x6C
    EAGL::TAR* mImage;         // 0x7C
    COORD4 mImageArea;         // 0x80 the part of the texture that is the picture
    float mAngle;              // 0x90 in radians
    float mFullAlpha;          // 0x94 the alpha it was made with
};

#endif
