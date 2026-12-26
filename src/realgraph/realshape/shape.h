#ifndef REALGRAPH_SHAPE_H
#define REALGRAPH_SHAPE_H

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x2593C.
enum SHAPE_TYPE_ENUM {
    SSH_P_4 = 0x01,
    SSH_P_8 = 0x02,
    SSH_ARGB_1555 = 0x03,
    SSH_RGB_888 = 0x04,
    SSH_ARGB_8888 = 0x05,
    SSH_DXT1 = 0x60,
    SSH_DXT3 = 0x61,
    SSH_DXT5 = 0x62,
    SSH_ARGB_8888_IPU_TILED = 0x06,
    SSH_CLUT_ARGB_1555 = 0x20,
    SSH_CLUT_ARGB_8888 = 0x21,
    SSH_GST_121 = 0x08,
    SSH_GST_221 = 0x09,
    SSH_GST_421 = 0x0A,
    SSH_GST_821 = 0x0B,
    SSH_GST_122 = 0x0C,
    SSH_GST_222 = 0x0D,
    SSH_GST_422 = 0x0E,
    SSH_GST_822 = 0x0F,
    GSH_P_4 = 0x18,
    GSH_P_8 = 0x19,
    GSH_5A3 = 0x15,
    GSH_RGB_565 = 0x14,
    GSH_ARGB_8888 = 0x16,
    GSH_DXT1 = 0x1E,
    GSH_L_4 = 0x10,
    GSH_L_8 = 0x11,
    GSH_AL_44 = 0x12,
    GSH_AL_88 = 0x13,
    GSH_YUV411 = 0x1C,
    GSH_CLUT_5A3 = 0x32,
    GSH_CLUT_RGB_565 = 0x31,
    GSH_CLUT_AL_88 = 0x30,
    GSH_CLUT_ARGB_8888 = 0x33,
    XSH_P_8 = 0x7B,
    XSH_P_4 = 0x79,
    XSH_P_4H = 0x7A,
    XSH_ARGB_4444 = 0x6D,
    XSH_ARGB_1555 = 0x7E,
    XSH_RGB_565 = 0x78,
    XSH_RGB_888 = 0x7F,
    XSH_ARGB_8888 = 0x7D,
    XSH_DXT1 = 0x60,
    XSH_DXT3 = 0x61,
    XSH_DXT5 = 0x62,
    XSH_A_8 = 0x64,
    XSH_AL_88 = 0x65,
    XSH_YUY2 = 0x68,
    XSH_YUV411 = 0x6C,
    XSH_LVU_655 = 0x67,
    XSH_CLUT_ARGB_8888 = 0x2A,
    FSH_P_4 = 0x79,
    FSH_P_8 = 0x7B,
    FSH_P_4H = 0x7A,
    FSH_ARGB_4444 = 0x6D,
    FSH_ARGB_1555 = 0x7E,
    FSH_RGB_565 = 0x78,
    FSH_RGB_888 = 0x7F,
    FSH_ARGB_8888 = 0x7D,
    FSH_ARGB_6666 = 0x66,
    FSH_ARGB_2101010 = 0x6A,
    FSH_DXT1 = 0x60,
    FSH_DXT3 = 0x61,
    FSH_DXT5 = 0x62,
    FSH_A_8 = 0x64,
    FSH_AL_88 = 0x65,
    FSH_YUY2 = 0x68,
    FSH_YUV411 = 0x6C,
    FSH_MADYUV = 0x63,
    FSH_LVU_655 = 0x67,
    FSH_CLUT_ARGB_1555 = 0x2D,
    FSH_CLUT_RGB_565 = 0x29,
    FSH_CLUT_ARGB_8888 = 0x2A,
    FSH_CLUT_RGB_666 = 0x22,
    FSH_CLUT_RGB_888 = 0x24,
    FSH_CLUT_AXRGB_88565 = 0x2C,
    FSH_CLUT_AXARGB_881555 = 0x2E,
    ASH_P_4 = 0x01,
    ASH_P_8 = 0x02,
    ASH_ARGB_1555 = 0x03,
    ASH_CLUT_ARGB_1555 = 0x20,
    MSH_P_4 = 0x58,
    MSH_P_8 = 0x59,
    MSH_ARGB_1555 = 0x5A,
    MSH_RGB_565 = 0x5B,
    MSH_ARGB_4444 = 0x5C,
    MSH_RGB_888 = 0x5D,
    MSH_ARGB_8888 = 0x5E,
    MSH_CLUT_ARGB_8888 = 0x38,
    SHP_NAME = 0x70,
    SHP_HOT_SPOTS = 0x7C,
    SHP_CLUT_ANIMATION = 0x6E,
    SHP_COMMENT = 0x6F,
    SHP_METAL = 0x69,
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x2475F.
struct SHAPE {
    unsigned int type : 8;
    int next : 24;
    short width;
    short height;
    short centerx;
    short centery;
    unsigned int reserved : 1;
    unsigned int transposed : 1;
    unsigned int swizzled : 1;
    unsigned int referenced : 1;
    int shapex : 12;
    unsigned int mipmaps : 4;
    int shapey : 12;
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x25F85.
struct SHAPETABLEENTRY {
    char id[4];
    int offset;
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x26041.
struct SHAPEFILE {
    char type[4];
    int len;
    int num;
    char creator[4];
    SHAPETABLEENTRY tbl[1];
};

// SHP_COMMENT stores a byte count after the common type and next word.
struct SHAPECOMMENT {
    unsigned int typeAndNext;
    int size;
};

// SHP_HOT_SPOTS stores a count of two-word entries.
struct SHAPEHOTSPOTS {
    unsigned int typeAndNext;
    int count;
};

// One point of a picture. SHP_HOT_SPOTS keeps a list of them.
struct SHAPEHOTSPOT {
    int x;
    int y;
};

// SHP_NAME starts its zero-terminated text after the common header word.
struct SHAPENAME {
    unsigned int typeAndNext;
    char name[1];
};

extern "C" int SHAPE_isclut(int type);
extern "C" int SHAPE_type(int depth);
extern "C" int SHAPE_cluttype(int depth);
extern "C" char* SHAPE_longname(SHAPE* shape);
extern "C" char* SHAPE_comment(SHAPE* shape);
extern "C" char* SHAPE_name(const SHAPEFILE* directory, int index, char* name);
extern "C" int SHAPE_depth(const void* shape);
extern "C" const SHAPE* SHAPE_clut(const SHAPE* shape);
extern "C" SHAPE* SHAPE_clone(SHAPE* shape);
SHAPE* SHAPE_find(SHAPEFILE* directory, const char* name);
SHAPE* SHAPE_find(void* archive, const char* name);
extern "C" SHAPE* SHAPE_create(int width, int height, int bpp, int clutbpp, int mipmaps, int memtype,
                               int commentSize, int metalSize);
extern "C" void SHAPE_destroy(SHAPE* shape);
extern "C" void* SHAPE_hotspots(SHAPE* shape);
extern "C" unsigned int SHAPE_readpixel(const SHAPE* shape, int x, int y, int mip);
extern "C" void SHAPE_writepixel(SHAPE* shape, int x, int y, int mip, unsigned int pixel);
extern "C" int SHAPE_getpixeloffset(const SHAPE* shape, int x, int y, int mipmap);
extern "C" void* SHAPE_getpixeladr(SHAPE* shape, int x, int y, int mipmap);
// Where the shape library gets its memory.
extern void* (*SHAPE_memalloc)(const char* name, int size, int memtype);
extern void* (*SHAPE_memallocalign)(const char* name, int size, int alignment, int offset, int memtype);
extern int (*SHAPE_memfree)(void* pointer);

int SHAPE_size(int type, int width, int height, unsigned int mipmaps, bool swizzled);
extern "C" int SHAPE_size(SHAPE* shape);

// Referenced shapes store a relative data offset after the header.
inline void* INLINESHAPE_data(SHAPE* shp) {
    if (shp->referenced) {
        return (char*)shp + *(int*)(shp + 1);
    }
    return shp + 1;
}

inline const void* INLINESHAPE_data(const SHAPE* shp) {
    if (shp->referenced) {
        return (const char*)shp + *(const int*)(shp + 1);
    }
    return shp + 1;
}

// Directory entries locate shapes relative to the start of their file.
inline SHAPE* INLINESHAPE_pointer(void* shpfile, int shpindex) {
    SHAPEFILE* file = (SHAPEFILE*)shpfile;
    return (SHAPE*)((char*)file + file->tbl[shpindex].offset);
}

// The same shape as INLINESHAPE_pointer gives, by stepping a pointer through the table instead of
// indexing it.
inline SHAPE* GetShape(void* shpfile, int shpindex) {
    SHAPEFILE* file = (SHAPEFILE*)shpfile;
    return (SHAPE*)((char*)file + (file->tbl + shpindex)->offset);
}

// Follows a relative record link, returning null at the end of the chain.
inline SHAPE* NextShape(SHAPE* shape) {
    const int offset = shape->next;
    SHAPE* next = 0;
    if (offset) {
        next = (SHAPE*)((char*)shape + offset);
    }
    return next;
}

inline const SHAPE* NextShape(const SHAPE* shape) {
    const int offset = shape->next;
    const SHAPE* next = 0;
    if (offset) {
        next = (const SHAPE*)((const char*)shape + offset);
    }
    return next;
}

#endif
