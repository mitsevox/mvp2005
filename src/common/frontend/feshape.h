// feshape.h: the pictures on a menu screen ("Shape" and "ShapeList" in the element type table). The
// class names are EA's type names with the front end's prefix; the rest is ours (evidence.tsv).
#ifndef FESHAPE_H
#define FESHAPE_H

#include "common/frontend/feelement.h"
#include "common/frontend/feitemlist.h"

// One picture, named by the four letters of its texture. In progress: virtual functions named by
// their slot are not read yet.
class cFEShape : public cFEElement {
public:
    // A last texture that differs from the first makes the picture an animation.
    cFEShape(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
             int height, const char* texture, const char* lastTexture, bool unkBit0, int unk50,
             bool unkBit1, bool unkBit3, bool unkBit4, bool flag8, bool flag9, float alpha,
             float unkFloat);

    virtual void Draw();
    virtual void Init();
    virtual void Update();
    virtual void Blend(cFEElement* from, cFEElement* to, float amount);
    virtual void SetVisible(bool visible);
    virtual void SetHighlighted(bool highlighted);
    virtual void SetPressed(bool pressed);
    virtual void SetEnabled(bool enabled);
    virtual void Unk088(bool value);
    virtual void Unk0A8(float value);

    virtual void SetTexture(const char* name, bool unkBit2);
    virtual const char* GetTexture() { return mTexture; }
    virtual void SetUnk6C(const float* values);

private:
    char mPad40[0xA]; // Not read by the code matched so far.
    char mTexture[5];
    char mPad4F[0x49]; // Colors and flags of the drawing, not read yet.
};

// The entries of a shape list.
class cFEShapeItemList : public cFEItemList {
public:
    cFEShapeItemList(bool wraps);

    virtual void Remove(int index);
    virtual void Unk020();
    virtual void Unk038();
    virtual void Unk040();
    virtual void Unk048();
    virtual void Unk050();
    virtual int Unk058();
    virtual void Unk060();
    virtual void Unk088();
    virtual void Unk090();
    virtual void Unk0B0(bool value);
};

// A picture that shows one of several textures, picked by the value each was added with.
class cFEShapeList : public cFEShape {
public:
    cFEShapeList(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                 int height, bool wraps, bool unkBit3, bool unkBit4, bool flag8, bool flag9,
                 float alpha, float unkFloat);

    virtual void Draw();
    virtual void Init();

    virtual void Add(const char* texture, int value, bool unkBit2);
    virtual void Unk100(bool unkBit2);
    virtual const char* GetTextureAt(int index) { return mTextures[index]; }

    cFEItemList* GetItems() { return &mItems; }

private:
    cFEShapeItemList mItems;
    char mTextures[37][5];
    char mPad179[3];
    int mValues[37];
    int mUnk210;
};

#endif
