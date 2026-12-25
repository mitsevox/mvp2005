// fescreenfactory.h: cFEScreenFactory, which builds a layout's screens from its text file: one line
// per element, "type:value,value,...". It keeps the archive of all layouts in memory and a heap that
// the elements are allocated from. In progress: the code runs from 0x800B85FC to 0x800C1C8C. The
// class is named after the manager's member mScreenFactory, which is EA's; the path and the other
// names are ours (evidence.tsv).
#ifndef FESCREENFACTORY_H
#define FESCREENFACTORY_H

#include "common/frontend/feelement.h"
#include "realcore/realmem.h"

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

    // What the open screens take of it, what everything before them took, and what is left.
    int GetScreenMemory() const { return mFreeBefore - MEM_totalunused(mHeap); }
    int GetOtherMemory() const { return mHeapSize - mFreeBefore; }
    int GetFreeMemory() const { return MEM_totalunused(mHeap); }

private:
    void LoadLayouts(int gameState);
    cFELayout* BuildLayout(const char* name);
    // Reads one file of the layout and adds its screens.
    void ReadFile(const char* name);
    void ParseFile(char* text);
    // Reads one line of the file, and the element on it if it has one. False at the end.
    bool ReadLine(char* line, cFEElement** element);
    void SkipFields(char** text, int count);
    // 0 when the element is not in this version of the game.
    cFEElement* ReadElement(eFEElementType type, char* text, unsigned int depth);
    cFEScreen* ReadScreen(char* text);
    // Makes the screen with this name. The last argument is how many the layout had before it.
    cFEScreen* CreateScreen(const char* screen, const char* name, bool visible, bool enabled, int x,
                            int y, int width, int height, int layer);
    bool ReadPlace(char** text, char* name, bool* visible, bool* enabled, int* x, int* y,
                   int* width, int* height);
    bool IsNewScreen(const char* name);
    void CreateHeap(int kilobytes);
    void ReleaseHeap();

    int mHeap;                 // 0x00 "FE Memory"
    int mFreeBefore;           // 0x04 what was free in it before the layout was built
    int mHeapSize;             // 0x08
    char* mLayouts;            // 0x0C the archive
    cFELayout* mLayout;        // 0x10 the one being built
    cFEScreen* mScreen;        // 0x14 the last one that was read
    void* mHeapMemory;         // 0x18
    char mFileScreen[24];      // 0x1C the screen that is read from another file, and a number
    int mFileNumber;           // 0x34
    int mUnk38;                // 0x38
    int mUnk3C;                // 0x3C
    char mListTexture[8];      // 0x40 a picture or a text for the list above it
    int mListTextId;           // 0x48
    int mFileVersion;          // 0x4C
    bool mSkipping;            // 0x50 the last element was left out, and so is what belongs to it
    unsigned int mSkippedDepth; // 0x54
    int mScreenCount;          // 0x58
    int mGameState;            // 0x5C what the archive was loaded for
    int mReloadLayouts;        // 0x60 read the archive again for every layout
};

// The whole number at the start of a text.
int ReadInt(const char* text);
void LoadShapes(int gameState);
void LoadTeamLogos();

// The names of the pictures of the ballparks, by the numbers of the ballparks' files (stadium.h).
extern const char* gStadiumPictureNames[];

#endif
