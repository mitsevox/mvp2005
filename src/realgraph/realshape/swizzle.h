#ifndef REALGRAPH_SWIZZLE_H
#define REALGRAPH_SWIZZLE_H

struct SHAPE;

int SHAPE_swizzle32(void* dest, const void* source, int width, int height);
int SHAPE_swizzle16(void* dest, const void* source, int width, int height);
int SHAPE_swizzle8(void* dest, const void* source, int width, int height);
int SHAPE_swizzle4(void* dest, const void* source, int width, int height);

extern "C" int SHAPE_swizzleat(SHAPE* dest, SHAPE* source);
extern "C" SHAPE* SHAPE_swizzle(SHAPE* source);

#endif
