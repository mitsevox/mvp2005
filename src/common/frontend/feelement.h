// feelement.h: what a menu screen is made of. The front end reads each screen's layout from the disc
// and builds a flat list of elements from it (0x800B975C); an element's depth says which group it
// belongs to. "Screen", "Group", "GridGroup" and the other type names are EA's, from the table at
// 0x805BC080. The class names, the members and the methods are ours (evidence.tsv).
#ifndef FEELEMENT_H
#define FEELEMENT_H

class cFEButton;
class cFEFrame;
class cFEGridGroup;
class cFEGroup;
class cFEHScroll;
class cFERect;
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
    FEELEMENT_SKU_SHAPE_LIST,
    FEELEMENT_RECT, // EA's table has no names for the last two
    FEELEMENT_FRAME
};

// One thing on a screen: a picture, a line of text, or a group of them. In progress: virtual
// functions named by their slot are not read yet.
class cFEElement {
public:
    cFEElement(const char* name, eFEElementType type, int depth, bool visible, bool enabled, int x,
               int y, int width, int height, bool absolute, bool keepsX, int layer, float alpha);
    virtual ~cFEElement() {}

    virtual void Draw() = 0;
    // Runs once the layout is loaded; screens look up their elements here.
    virtual void Init() {}
    // Runs once a frame.
    virtual void Update();
    // Moves the element to a place between two frames of the front end.
    virtual void MoveTo(int x, int y, int startFrame, int endFrame);
    virtual int GetMemorySize() { return 0; }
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
    virtual void SetSelected(bool selected);
    virtual void SetLayer(int layer) { mLayer = layer; }
    virtual float GetAlpha() { return mAlpha; }
    virtual void SetAlpha(float alpha) { mAlpha = alpha; }
    virtual void SetBlendAlpha(float value) {}
    virtual bool CheckPointer(cFEScreen* screen);
    virtual bool TakesValue(int value);
    virtual void SetPulsing(bool value) { mPulsing = value; }
    virtual bool IsPulsing() { return mPulsing; }
    virtual void SelectColor(int value) {}
    virtual void SetId(int id);

    // The controller that works the element: its own, or the one of the screen that is up.
    int GetId();
    void SetOwnId(int id);
    void ClearId();
    // Whether the pointer is on the element. The GameCube has no pointer.
    bool IsPointedAt();

    // How far the element is indented in its layout file: what belongs to it comes after it and is
    // indented more.
    unsigned int GetDepth() const { return mDepth; }
    bool IsVisible() const { return mVisible; }
    bool IsEnabled() const { return mEnabled; }
    bool IsHighlighted() const { return mHighlighted; }
    void SetAbsolute(bool value) { mAbsolute = value; }
    void SetFollowsPointer(bool follows) { mFollowsPointer = follows; }
    eFEElementType GetElementType() const { return mType; }

    // The element as what its type says it is.
    cFEScreen* AsScreen();             // 0x800C8030
    cFEButton* AsButton();             // 0x800C8034
    cFEShape* AsShape();               // 0x800C8038
    cFERect* AsRect();                 // 0x800C803C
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
    cFEFrame* AsFrame();               // 0x800C8068
    cFEElement* AsElement();           // 0x800C806C

    // Prints what the element is; the retail game only makes the text.
    void Print();

    int mId; // the controller that works the element, or -1
    cFEElement* mNext;        // the next element of the screen, whatever its depth
    cFEElement* mNextSibling; // the next element of the same group
    char mName[16];
    eFEElementType mType;
    unsigned int mDepth;
    unsigned int mVisible : 1;
    unsigned int mEnabled : 1;
    unsigned int mSelected : 1;
    unsigned int mHighlighted : 1;
    unsigned int mPressed : 1;
    unsigned int mPulsing : 1;
    unsigned int mMoving : 1;
    unsigned int mFollowsPointer : 1; // lit while the pointer is on it
    unsigned int mAbsolute : 1;
    unsigned int mKeepsX : 1;
    unsigned int mUnkBit10 : 1;
    unsigned int mKeepsId : 1; // the id of its group does not reach it
    short mX;
    short mY;
    short mWidth;
    short mHeight;
    short mLayer;
    short mMoveX; // where MoveTo takes the element, and when
    short mMoveY;
    short mMoveStartFrame;
    short mMoveEndFrame;
    float mAlpha;
};

// An element that holds others. What is done to a group is done to everything in it.
class cFEGroup : public cFEElement {
public:
    cFEGroup(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
             int height, bool followsPointer, bool absolute, bool keepsX, float alpha);

    virtual void Draw();
    virtual void Init();
    virtual void SetX(int x);
    virtual void SetY(int y);
    virtual void SetHighlighted(bool highlighted);
    virtual void SetPressed(bool pressed);
    virtual void SetEnabled(bool enabled);
    virtual void SetSelected(bool selected);
    virtual void SetLayer(int layer);
    virtual void SetAlpha(float alpha);
    virtual void SetBlendAlpha(float value);
    virtual bool CheckPointer(cFEScreen* screen);
    virtual void SetPulsing(bool value);
    // Looks an element up by a path of names split by '/'.
    virtual cFEElement* FindPath(const char* path);
    virtual cFEElement* GetPath(const char* path);
    // Looks an element up by name: anywhere below the group, or only straight below it.
    virtual cFEElement* Find(const char* name, bool anyDepth);
    virtual cFEElement* FindType(eFEElementType type, bool anyDepth);
    virtual cFEElement* Get(const char* name, bool anyDepth);
    virtual cFEElement* GetType(eFEElementType type, bool anyDepth);
    // Prints what is in the group.
    virtual void PrintAll();

    cFEElement* mFirstChild;
};

// The screen whose elements are being asked about the pointer (fescreen.cpp), and 0 the rest of the
// time.
extern cFEElement* gAskedScreen;

#endif
