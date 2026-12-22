// pcode.h: the command bytes a loaded primitive carries, and what a render method learns from them
// (libeaglSNz.a(pcode.o) in the FIFA 2005 and UEFA CL 04-05 maps). The file name is ours. The
// layouts and names are EA's, from the DWARF in the disc's libmatd.a (InstanceCrowd.o .debug
// offsets; all 25 objects agree).
#ifndef EAGL_PCODE_H
#define EAGL_PCODE_H

namespace EAGL {
struct GeoPrim;
class GeoPrimState;
} // namespace EAGL

namespace EAGLInternal {

// The commands (0x1948A).
enum PCODE {
    nil = 0,
    NOP = 1,
    VARIATION_STRIDE = 2,
    SETUP_VOLATILES = 3,
    TEXTURE_CHANGED = 4,
    SETUP_NOUPLOADS_CONSTANT_SIZE = 5,
    SETUP_NOUPLOADS_VARIABLE_SIZE = 6,
    SETUP_DISPLAYLIST_PTR = 7,
    USE_8BIT_INDICES = 8,
    NUM_PCODE_INSTRUCTIONS = 9
};

// One of a primitive's inputs: how many elements, and where they are (0x186C1).
struct GeoPrimPair {
    int count;
    void* data;
};

// What ProcessPCode works out for one draw (0x1802F). use8bitIndices has an entry for each kind of
// vertex data: 10 is positions, 11 normals, 14 and 15 colours, 16 and up texture coordinates.
struct PCodeData {
    GeoPrimPair* pairs;              // 0x00
    unsigned char* variationStrides; // 0x04
    int* identifier;                 // 0x08
    int compBlockIdx;                // 0x0C
    void** volatileData;             // 0x10
    void** lastVolatileSource;       // 0x14
    int numVolatiles;                // 0x18
    void** noUploadsConstantSize;    // 0x1C
    void** noUploadsVariableSize;    // 0x20
    unsigned char* defaultPCode;     // 0x24
    unsigned char* pDisplayList;     // 0x28
    unsigned int displayListLen;     // 0x2C
    bool textureChange[8];           // 0x30
    bool use8bitIndices[24];         // 0x50
    bool firstPacket;                // 0xB0
    bool newRenderMethod;            // 0xB4
    bool useFastDisplayList;         // 0xB8
    bool handBuilt;                  // 0xBC
};

// What a render method remembers from one draw to the next (0x183E1).
struct StaticData {
    int nVertComponents;         // 0x00
    EAGL::GeoPrimState* state;   // 0x04
    unsigned int vertexFormat;   // 0x08
    bool prevUse8bitIndices[24]; // 0x0C
    bool implicitDisplayList;    // 0x6C
    bool hasColours;             // 0x70
};

} // namespace EAGLInternal

// The display list the next render method fills with vertex indices, and its size.
extern unsigned char* gpDisplayList;
extern int gDisplayListSize;

namespace EAGLInternal {

void ProcessPCode(PCodeData& data, EAGL::GeoPrim* prim, int compBlockPair);

} // namespace EAGLInternal

#endif
