// feelement.h: what a menu screen is made of. The front end reads each screen's layout from the disc
// and builds a flat list of elements from it (0x800B975C); an element's depth says which group it
// belongs to. "Screen", "Group", "GridGroup" and the other type names are EA's, from the table at
// 0x805BC080. The class names, the members and the methods are ours (evidence.tsv).
#ifndef FEELEMENT_H
#define FEELEMENT_H

class cFEButton;
class cFEGridGroup;
class cFEGroup;
class cFEHScroll;
class cFEScreen;
class cFEShape;
class cFEShapeList;
class cFESKUShapeList;
class cFESpinGroup;
class cFEText;
class cFETextButton;
class cFETextList;
class cFEVScroll;

// What an element is, in the order of EA's name table.
enum eFEElementType {
    FEELEMENT_SCREEN,
    FEELEMENT_BUTTON,
    FEELEMENT_SHAPE,
    FEELEMENT_GROUP,
    FEELEMENT_TEXT,
    FEELEMENT_TEXT_BUTTON,
    FEELEMENT_HSCROLL,
    FEELEMENT_VSCROLL,
    FEELEMENT_GRID_GROUP,
    FEELEMENT_SHAPE_LIST,
    FEELEMENT_TEXT_LIST,
    FEELEMENT_SPIN_GROUP,
    FEELEMENT_SKU_SHAPE_LIST
};

// One thing on a screen: a picture, a line of text, or a group of them. In progress: virtual
// functions named by their slot are not read yet.
class cFEElement {
public:
    cFEElement(const char* name, eFEElementType type, int depth, bool visible, bool enabled, int x,
               int y, int width, int height, bool flag8, bool flag9, int layer, float alpha);
    virtual ~cFEElement() {}

    virtual void Draw() = 0;
    // Runs once the layout is loaded; screens look up their elements here.
    virtual void Init() {}
    // Runs once a frame.
    virtual void Update();
    virtual void SetColor(int red, int green, int blue, int alpha);
    virtual int Unk030() { return 0; }
    // Places the element between two others: 0 is the first, 1 the second.
    virtual void Blend(cFEElement* from, cFEElement* to, float amount);
    virtual void SetVisible(bool visible);
    virtual void SetX(int x) { mX = x; }
    virtual void SetY(int y) { mY = y; }
    virtual void SetPosition(cFEElement* element) {
        SetX(element->mX);
        SetY(element->mY);
    }
    virtual void SetWidth(int width) { mWidth = width; }
    virtual void SetHeight(int height) { mHeight = height; }
    virtual void SetHighlighted(bool highlighted);
    virtual void SetPressed(bool pressed);
    virtual void SetEnabled(bool enabled);
    virtual void Unk088(bool value);
    virtual void SetLayer(int layer) { mLayer = layer; }
    virtual float GetAlpha() { return mAlpha; }
    virtual void SetAlpha(float alpha) { mAlpha = alpha; }
    virtual void Unk0A8(float value) {}
    virtual bool Unk0B0(int value);
    virtual bool Unk0B8(int value);
    virtual void Unk0C0(bool value) { mUnkBit5 = value; }
    virtual bool Unk0C8() { return mUnkBit5; }
    virtual void Unk0D0() {}
    virtual void SetId(int id);

    bool IsVisible() const { return mVisible; }
    bool IsEnabled() const { return mEnabled; }

    // The element as what its type says it is.
    cFEScreen* AsScreen();             // 0x800C8030
    cFEButton* AsButton();             // 0x800C8034
    cFEShape* AsShape();               // 0x800C8038
    cFEText* AsText();                 // 0x800C8040
    cFEGroup* AsGroup();               // 0x800C8044
    cFETextButton* AsTextButton();     // 0x800C8048
    cFEHScroll* AsHScroll();           // 0x800C804C
    cFEVScroll* AsVScroll();           // 0x800C8050
    cFEShapeList* AsShapeList();       // 0x800C8054
    cFETextList* AsTextList();         // 0x800C8058
    cFESpinGroup* AsSpinGroup();       // 0x800C805C
    cFEGridGroup* AsGridGroup();       // 0x800C8060
    cFESKUShapeList* AsSKUShapeList(); // 0x800C8064

    int mId;
    cFEElement* mNext;        // the next element of the screen, whatever its depth
    cFEElement* mNextSibling; // the next element of the same group
    char mName[16];
    eFEElementType mType;
    unsigned int mDepth;
    unsigned int mVisible : 1;
    unsigned int mEnabled : 1;
    unsigned int mUnkBit2 : 1;
    unsigned int mHighlighted : 1;
    unsigned int mPressed : 1;
    unsigned int mUnkBit5 : 1;
    unsigned int mHasColor : 1;
    unsigned int mUnkBit7 : 1;
    unsigned int mUnkBit8 : 1;
    unsigned int mUnkBit9 : 1;
    unsigned int mUnkBit10 : 1;
    unsigned int mUnkBit11 : 1;
    short mX;
    short mY;
    short mWidth;
    short mHeight;
    short mLayer;
    short mRed;
    short mGreen;
    short mBlue;
    short mColorAlpha;
    float mAlpha;
};

// An element that holds others. What is done to a group is done to everything in it.
class cFEGroup : public cFEElement {
public:
    cFEGroup(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
             int height, bool flag7, bool flag8, bool flag9, float alpha);

    virtual void Draw();
    virtual void Init();
    virtual void SetX(int x);
    virtual void SetY(int y);
    virtual void SetHighlighted(bool highlighted);
    virtual void SetPressed(bool pressed);
    virtual void SetEnabled(bool enabled);
    virtual void Unk088(bool value);
    virtual void SetLayer(int layer);
    virtual void SetAlpha(float alpha);
    virtual void Unk0A8(float value);
    virtual void Unk0C0(bool value);
    // Looks an element up by a path of names split by '/'.
    virtual cFEElement* FindPath(const char* path);
    virtual cFEElement* GetPath(const char* path);
    // Looks an element up by name: anywhere below the group, or only straight below it.
    virtual cFEElement* Find(const char* name, bool anyDepth);
    virtual cFEElement* FindType(eFEElementType type, bool anyDepth);
    virtual cFEElement* Get(const char* name, bool anyDepth);
    virtual cFEElement* GetType(eFEElementType type, bool anyDepth);
    virtual void Unk110();

    cFEElement* mFirstChild;
};

#endif
