// fescreenfactory.h: cFEScreenFactory, which builds a layout's screens from its text file: one line
// per element, "type:value,value,...". It keeps the archive of all layouts in memory and a heap that
// the elements are allocated from. In progress: the code runs from 0x800B85FC to 0x800C1C8C. The
// class is named after the manager's member mScreenFactory, which is EA's; the path and the other
// names are ours (evidence.tsv).
#ifndef FESCREENFACTORY_H
#define FESCREENFACTORY_H

class cFELayout;
class cMemHeap;

class cFEScreenFactory {
public:
    cFEScreenFactory();
    virtual ~cFEScreenFactory();

    void Purge();
    // Loads the fonts, shapes and layouts of a part of the game (eFEGameState).
    void Init(int gameState);
    // What the menus need the first time they come up, which is less.
    void InitFirst(int gameState);
    // Builds the layout with this file name and its screens.
    cFELayout* OpenLayout(const char* name);
    // Reads the archive of layouts from the disc again.
    void ReloadLayouts();

    // How far an element is turned, in radians. Files up to version 77 give a number of quarter
    // turns, later ones degrees.
    float ReadAngle(int value, int version);

    // "FE Memory", what the open screens are built in.
    cMemHeap* GetHeap() const { return (cMemHeap*)mHeap; }

private:
    void LoadLayouts(int gameState);
    cFELayout* BuildLayout(const char* name);
    // Reads one file of the layout and adds its screens.
    void ReadFile(const char* name);
    void CreateHeap(int kilobytes);
    void ReleaseHeap();

    int mHeap;                 // 0x00 "FE Memory"
    int mFreeBefore;           // 0x04 what was free in it before the layout was built
    int mHeapSize;             // 0x08
    char* mLayouts;            // 0x0C the archive
    cFELayout* mLayout;        // 0x10 the one being built
    int mUnk14;                // 0x14
    void* mHeapMemory;         // 0x18
    char mUnk1C[24];           // 0x1C
    int mUnk34;                // 0x34
    int mUnk38;                // 0x38
    int mUnk3C;                // 0x3C
    char mUnk40[8];            // 0x40
    int mUnk48;                // 0x48
    int mFileVersion;          // 0x4C
    char mPad50[8];
    int mUnk58;                // 0x58
    int mGameState;            // 0x5C what the archive was loaded for
    int mReloadLayouts;        // 0x60 read the archive again for every layout
};

// The whole number at the start of a text.
int ReadInt(const char* text);
void LoadShapes(int gameState);
void LoadTeamLogos();

#endif
